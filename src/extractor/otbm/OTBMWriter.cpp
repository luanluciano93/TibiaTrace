#include "extractor/otbm/OTBMWriter.hpp"

#include "protocol/items/ItemDatabase.hpp"

namespace ttrace::extractor {

bool OTBMWriter::open(const std::string& filename) {
	m_file.open(filename, std::ios::binary);
	if (!m_file) {
		spdlog::error("[OTBMWriter] Falha ao abrir arquivo: {}", filename);
		return false;
	}

	m_isOpen = true;
	return true;
}

void OTBMWriter::close() {
	if (m_file.is_open()) {
		m_file.close();
	}
	m_isOpen = false;
}

void OTBMWriter::writeRawByte(uint8_t value) {
	if (!m_isOpen)
		return;
	m_file.put(static_cast<char>(value));
}

void OTBMWriter::writeByte(uint8_t value) {
	if (!m_isOpen)
		return;

	// Escapar bytes especiais
	if (value == OTBM_NODE_START || value == OTBM_NODE_END || value == OTBM_ESCAPE) {
		m_file.put(static_cast<char>(OTBM_ESCAPE));
	}

	m_file.put(static_cast<char>(value));
}

void OTBMWriter::writeU16(uint16_t value) {
	writeByte(static_cast<uint8_t>(value & 0xFF));
	writeByte(static_cast<uint8_t>((value >> 8) & 0xFF));
}

void OTBMWriter::writeU32(uint32_t value) {
	writeByte(static_cast<uint8_t>(value & 0xFF));
	writeByte(static_cast<uint8_t>((value >> 8) & 0xFF));
	writeByte(static_cast<uint8_t>((value >> 16) & 0xFF));
	writeByte(static_cast<uint8_t>((value >> 24) & 0xFF));
}

void OTBMWriter::writeRawU16(uint16_t value) {
	writeRawByte(static_cast<uint8_t>(value & 0xFF));
	writeRawByte(static_cast<uint8_t>((value >> 8) & 0xFF));
}

void OTBMWriter::writeRawU32(uint32_t value) {
	writeRawByte(static_cast<uint8_t>(value & 0xFF));
	writeRawByte(static_cast<uint8_t>((value >> 8) & 0xFF));
	writeRawByte(static_cast<uint8_t>((value >> 16) & 0xFF));
	writeRawByte(static_cast<uint8_t>((value >> 24) & 0xFF));
}

void OTBMWriter::writeString(const std::string& str) {
	// O comprimento é lido com getU16() (com escape), então deve ser escapado
	writeU16(static_cast<uint16_t>(str.size()));
	// O conteúdo da string é lido RAW pelo Crystal Server (m_pos += len, sem escape).
	// Portanto NÃO deve ser escapado para manter compatibilidade.
	// Nota: strings normais de OTBM (descriptions, filenames) nunca contêm
	// bytes 0xFD/0xFE/0xFF, então não há risco prático.
	for (char c : str) {
		writeRawByte(static_cast<uint8_t>(c));
	}
}

void OTBMWriter::writePosition(const Position& pos) {
	writeU16(pos.x);
	writeU16(pos.y);
	writeByte(pos.z);
}

void OTBMWriter::startNode(OTBMNodeType type) {
	if (!m_isOpen)
		return;
	// NODE_START não deve ser escapado - é um marcador estrutural
	writeRawByte(OTBM_NODE_START);
	writeByte(static_cast<uint8_t>(type));
}

void OTBMWriter::endNode() {
	if (!m_isOpen)
		return;
	// NODE_END não deve ser escapado - é um marcador estrutural
	writeRawByte(OTBM_NODE_END);
}

void OTBMWriter::writeAttribute(OTBMAttribute attr, const std::string& value) {
	writeByte(static_cast<uint8_t>(attr));
	writeString(value);
}

void OTBMWriter::writeAttribute(OTBMAttribute attr, uint32_t value) {
	writeByte(static_cast<uint8_t>(attr));
	writeU32(value);
}

void OTBMWriter::writeHeader(const std::string& /*description*/, uint16_t width, uint16_t height) {
	if (!m_isOpen)
		return;

	// Magic bytes do OTBM: 0x00 0x00 0x00 0x00 (ou "OTBM")
	// Estes bytes NÃO devem ser escapados - ficam ANTES de qualquer node
	writeRawByte(0x00);
	writeRawByte(0x00);
	writeRawByte(0x00);
	writeRawByte(0x00);

	// Root node (tipo 0 - compatível com RME e Crystal Server)
	startNode(OTBMNodeType::ROOT);

	// Todos os dados DENTRO de um node devem ser escapados!
	// O leitor (FileStream::getU16/getU32) aplica escape quando m_nodes > 0,
	// então o escritor DEVE escapar bytes 0xFD/0xFE/0xFF nos dados.
	writeU32(OTBM_VERSION);

	// Map dimensions
	writeU16(width);
	writeU16(height);

	// Major/Minor version items (versão 3+ requerida)
	writeU32(3);  // Major version items
	writeU32(0);  // Minor version items

	// IMPORTANTE: NÃO fechamos o ROOT aqui!
	// O MAP_DATA será filho do ROOT

	spdlog::info("[OTBMWriter] Cabecalho escrito (ROOT node aberto) - Dimensoes: {}x{}", width, height);
}

void OTBMWriter::writeItem(const ObjectInstance& obj) {
	if (obj.isCreature) {
		// Não exportamos criaturas como items
		return;
	}

	startNode(OTBMNodeType::ITEM);

	// AVISO CRITICO: obj.id contem CLIENT ID, mas OTBM requer SERVER ID!
	// Isso ira gerar um OTBM INCORRETO que nao funcionara em servidores OpenTibia padrao.
	// TODO: Implementar carregador OTB para converter Client ID -> Server ID
	// Veja docs/CLIENT_ID_VS_SERVER_ID.md para detalhes.
	writeU16(obj.id);  // Escrevendo CLIENT ID (deveria ser SERVER ID)

	// Obtem informacoes do item do banco de dados para determinar quais atributos escrever
	const auto& itemDb = ttrace::protocol::items::ItemDatabase::getInstance();
	const auto& itemType = itemDb.getItemDatabase(obj.id);

	// Escreve atributos do item baseado no tipo e dados do item
	// IMPORTANTE: Tamanhos devem corresponder ao que o RME espera:
	//   COUNT (15) = uint8, CHARGES (22) = uint16, RUNE_CHARGES (12) = uint8
	if (obj.data > 0) {
		// Para items empilhaveis, containers de fluido/splashes: escreve COUNT como uint8
		if (itemType.stackable || itemType.isFluidContainer || itemType.isSplash) {
			writeByte(static_cast<uint8_t>(OTBMAttribute::COUNT));
			writeByte(static_cast<uint8_t>(obj.data));
		}
		// Para items com cargas (wearOut): escreve CHARGES como uint16
		else if (itemType.wearOut) {
			writeByte(static_cast<uint8_t>(OTBMAttribute::CHARGES));
			writeU16(static_cast<uint16_t>(obj.data));
		}
		// Caso generico: usa COUNT como uint8
		else {
			writeByte(static_cast<uint8_t>(OTBMAttribute::COUNT));
			writeByte(static_cast<uint8_t>(obj.data));
		}
	}

	endNode();
}

void OTBMWriter::writeTile(const Position& pos, const Field& field) {
	// Tile deve ter pelo menos um objeto não-criatura OU flags
	// Se não tiver nada (ou só criaturas), não escrever o tile

	// Contar objetos não-criaturas
	size_t nonCreatureCount = 0;
	for (size_t i = 0; i < field.getObjectCount(); ++i) {
		const ObjectInstance* obj = field.getObject(i);
		if (obj && !obj->isCreature) {
			nonCreatureCount++;
		}
	}

	if (nonCreatureCount == 0 && !field.hasFlags()) {
		return;
	}

	startNode(OTBMNodeType::TILE);

	// Posição relativa ao tile area (apenas x e y locais)
	// A posição completa é definida pela área
	writeByte(static_cast<uint8_t>(pos.x & 0xFF));
	writeByte(static_cast<uint8_t>(pos.y & 0xFF));

	// Escrever tile flags se houver
	if (field.hasFlags()) {
		writeByte(static_cast<uint8_t>(OTBMAttribute::TILE_FLAGS));
		writeU32(field.getFlags());
	}

	// Escrever objetos do tile
	// O PRIMEIRO item não-criatura deve ser escrito como atributo OTBM_ATTR_ITEM (ground)
	// Os demais items não-criaturas são escritos como nós OTBM_ITEM

	size_t objectCount = field.getObjectCount();
	bool groundWritten = false;

	spdlog::debug("[OTBMWriter] Escrevendo tile ({},{},{}) com {} objetos", pos.x, pos.y, pos.z, objectCount);

	for (size_t i = 0; i < objectCount; ++i) {
		const ObjectInstance* obj = field.getObject(i);
		if (!obj || obj->isCreature) {
			continue;  // Ignora criaturas
		}

		if (!groundWritten) {
			// Primeiro item não-criatura = ground item (chão)
			// Escrever como atributo, não como nó
			spdlog::debug("[OTBMWriter]   -> Ground tile: ID {}", obj->id);
			writeByte(static_cast<uint8_t>(OTBMAttribute::ITEM));
			// AVISO: Escrevendo CLIENT ID (deveria ser SERVER ID)
			writeU16(obj->id);
			groundWritten = true;
		} else {
			// Demais items = items normais do tile
			spdlog::debug("[OTBMWriter]   -> Item no tile: ID {}", obj->id);
			writeItem(*obj);
		}
	}

	endNode();
}

void OTBMWriter::writeTileArea(uint16_t baseX, uint16_t baseY, uint8_t z,
                               const std::vector<std::pair<Position, const Field*>>& tiles) {
	if (tiles.empty()) {
		return;
	}

	startNode(OTBMNodeType::TILE_AREA);

	// Coordenadas base DEVEM ser escapadas - o leitor usa getU16/getU8
	// que aplicam escape handling quando dentro de um node (m_nodes > 0).
	// Se não escapar, coordenadas com bytes 0xFD/0xFE/0xFF corrompem o mapa.
	writeU16(baseX);
	writeU16(baseY);
	writeByte(z);

	for (const auto& [pos, field] : tiles) {
		if (field && !field->isEmpty()) {
			writeTile(pos, *field);
		}
	}

	endNode();
}

void OTBMWriter::writeMap(const WorldMapStorage& worldMap, const std::string& mapDescription,
                          const filters::ItemFilters* itemFilters) {
	if (!m_isOpen)
		return;

	// Armazena filtros para uso posterior
	m_itemFilters = itemFilters;

	spdlog::info("[OTBMWriter] Iniciando exportacao de {} tiles", worldMap.getFieldCount());
	spdlog::warn("[OTBMWriter] WARNING: Exporting with CLIENT IDs (not SERVER IDs)!");
	spdlog::warn("[OTBMWriter] OTBM will NOT work on standard OpenTibia servers without conversion");
	spdlog::warn("[OTBMWriter] See docs/CLIENT_ID_VS_SERVER_ID.md for details");

	// Calcula limites reais do mapa a partir dos tiles capturados
	uint16_t minX = 65535, maxX = 0;
	uint16_t minY = 65535, maxY = 0;
	uint8_t minZ = 255, maxZ = 0;

	for (const auto& [key, field] : worldMap.getFields()) {
		uint16_t x = static_cast<uint16_t>(key & 0xFFFF);
		uint16_t y = static_cast<uint16_t>((key >> 16) & 0xFFFF);
		uint8_t z = static_cast<uint8_t>((key >> 32) & 0xFF);

		if (x < minX)
			minX = x;
		if (x > maxX)
			maxX = x;
		if (y < minY)
			minY = y;
		if (y > maxY)
			maxY = y;
		if (z < minZ)
			minZ = z;
		if (z > maxZ)
			maxZ = z;
	}

	spdlog::info("[OTBMWriter] ========================================");
	spdlog::info("[OTBMWriter] MAPA CAPTURADO - COORDENADAS:");
	spdlog::info("[OTBMWriter]   X: {} ate {} (largura: {} tiles)", minX, maxX, maxX - minX + 1);
	spdlog::info("[OTBMWriter]   Y: {} ate {} (altura: {} tiles)", minY, maxY, maxY - minY + 1);
	spdlog::info("[OTBMWriter]   Z: {} ate {} ({} andares)", minZ, maxZ, maxZ - minZ + 1);
	spdlog::info("[OTBMWriter] ========================================");
	spdlog::info("[OTBMWriter] ");
	spdlog::info("[OTBMWriter] IMPORTANTE - Como abrir no Remere's Map Editor:");
	spdlog::info("[OTBMWriter]   1. Abra o arquivo map.otbm");
	spdlog::info("[OTBMWriter]   2. Pressione CTRL+G (Go To Position)");
	spdlog::info("[OTBMWriter]   3. Digite as coordenadas: X={}, Y={}, Z={}", minX, minY, minZ);
	spdlog::info("[OTBMWriter]   4. O mapa capturado estara visivel nessa posicao!");
	spdlog::info("[OTBMWriter] ========================================");

	// Noh de dados do mapa (filho do ROOT que ja esta aberto)
	startNode(OTBMNodeType::MAP_DATA);

	// Descrição do mapa com aviso sobre Client IDs
	std::string fullDescription = mapDescription;
	if (!fullDescription.empty()) {
		fullDescription += " | ";
	}
	fullDescription += "WARNING: Contains CLIENT IDs - Conversion to SERVER IDs required for standard OpenTibia servers";
	writeAttribute(OTBMAttribute::DESCRIPTION, fullDescription);

	// Arquivos externos referenciados pelo mapa (RME requer estes)
	writeAttribute(OTBMAttribute::EXT_SPAWN_MONSTER_FILE, std::string("map-monster.xml"));
	writeAttribute(OTBMAttribute::EXT_SPAWN_NPC_FILE, std::string("map-npc.xml"));
	writeAttribute(OTBMAttribute::EXT_HOUSE_FILE, std::string("map-house.xml"));
	writeAttribute(OTBMAttribute::EXT_ZONE_FILE, std::string("map-zones.xml"));

	// Agrupa tiles por areas (256x256)
	std::map<uint32_t, std::vector<std::pair<Position, const Field*>>> areas;

	for (const auto& [key, field] : worldMap.getFields()) {
		// Converte key de volta para posicao
		uint16_t x = static_cast<uint16_t>(key & 0xFFFF);
		uint16_t y = static_cast<uint16_t>((key >> 16) & 0xFFFF);
		uint8_t z = static_cast<uint8_t>((key >> 32) & 0xFF);
		Position pos{x, y, z};

		// Calcula area base (256x256 tiles por area)
		uint16_t areaX = (x / 256) * 256;
		uint16_t areaY = (y / 256) * 256;
		uint32_t areaKey = (static_cast<uint32_t>(z) << 24) | (static_cast<uint32_t>(areaY / 256) << 12) |
		                   static_cast<uint32_t>(areaX / 256);

		areas[areaKey].emplace_back(pos, field.get());
	}

	spdlog::info("[OTBMWriter] Exportando {} areas", areas.size());

	// Escreve cada area de tiles
	for (const auto& [areaKey, tiles] : areas) {
		uint8_t z = static_cast<uint8_t>((areaKey >> 24) & 0xFF);
		uint16_t areaY = static_cast<uint16_t>(((areaKey >> 12) & 0xFFF) * 256);
		uint16_t areaX = static_cast<uint16_t>((areaKey & 0xFFF) * 256);

		writeTileArea(areaX, areaY, z, tiles);
	}

	// Noh de cidades (obrigatorio mesmo que vazio)
	startNode(OTBMNodeType::TOWNS);
	endNode();

	// Noh de waypoints (obrigatorio para versao 2+)
	startNode(OTBMNodeType::WAYPOINTS);
	endNode();

	endNode();  // Fecha noh MAP_DATA

	spdlog::info("[OTBMWriter] MAP_DATA exportado com sucesso");
}

void OTBMWriter::finalize() {
	if (m_isOpen) {
		// Fechar o ROOT node (aberto em writeHeader)
		endNode();

		m_file.flush();
		close();

		spdlog::info("[OTBMWriter] Arquivo OTBM finalizado (ROOT node fechado)");
	}
}

}  // namespace ttrace::extractor
