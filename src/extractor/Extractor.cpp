#include "extractor/Extractor.hpp"

#include <algorithm>

#include "protocol/enums/ServerOpcodes.hpp"
#include "protocol/parsers/NetworkMessage.hpp"
#include "utils/Constants.hpp"
#ifndef MAGIC_ENUM_RANGE_MIN
#define MAGIC_ENUM_RANGE_MIN 0
#endif
#ifndef MAGIC_ENUM_RANGE_MAX
#define MAGIC_ENUM_RANGE_MAX 255
#endif
#include <filesystem>
#include <fstream>
#include <magic_enum/magic_enum.hpp>
#include <set>
#include <spdlog/spdlog.h>
#include <vector>

namespace ttrace::extractor {

void Extractor::setAssetDataProvider(AssetDataProvider* provider) {
	m_assetProvider = provider;
	// Tambem define o provedor nos extratores de banco de dados
	m_npcsDatabase.setAssetDataProvider(provider);
	m_monstersDatabase.setAssetDataProvider(provider);
	m_monsterDataExtractor.setAssetDataProvider(provider);
}

namespace {

// Tenta encontrar items.xml em multiplas localizacoes possiveis
std::string findItemsXmlPath() {
	namespace fs = std::filesystem;

	// Constroi caminhos usando std::filesystem::path para compatibilidade multiplataforma
	std::vector<fs::path> searchPaths;

	// Diretorio atual
	searchPaths.push_back(fs::path("data") / "items" / "items.xml");
	searchPaths.push_back(fs::path(".") / "data" / "items" / "items.xml");

	// Relativo a varias profundidades de diretorio de build (1-5 niveis acima)
	for (int levels = 1; levels <= 5; ++levels) {
		fs::path basePath;
		for (int i = 0; i < levels; ++i) {
			basePath /= "..";
		}
		searchPaths.push_back(basePath / "data" / "items" / "items.xml");
	}

	// items.xml direto no diretorio atual ou nos diretorios pai
	searchPaths.push_back(fs::path(".") / "items.xml");
	searchPaths.push_back(fs::path("..") / "items.xml");
	searchPaths.push_back(fs::path("..") / ".." / "items.xml");

	spdlog::info("[Extractor] Current working directory: {}", fs::current_path().string());

	for (const auto& path : searchPaths) {
		if (fs::exists(path)) {
			spdlog::info("[Extractor] Found items.xml at: {}", fs::absolute(path).string());
			return path.string();
		}
	}

	// Registra todos os caminhos pesquisados para depuracao
	spdlog::warn("[Extractor] items.xml not found in any of the following paths:");
	for (const auto& path : searchPaths) {
		spdlog::warn("[Extractor]   - {} (absolute: {})", path.string(), fs::absolute(path).string());
	}

	// Retorna caminho padrao mesmo se nao encontrado (mostrara mensagem de erro adequada)
	return (fs::path("data") / "items" / "items.xml").string();
}

// Converte string de versao do cliente (ex: "15.13") para versao do protocolo (ex: 1511)
uint16_t clientVersionToProtocol(const std::string& clientVersion) {
	if (clientVersion.empty()) {
		spdlog::warn("[Extractor] Empty client version, using default protocol 1511");
		return 1511;
	}

	// Parseia formato "XX.YY"
	size_t dotPos = clientVersion.find('.');
	if (dotPos == std::string::npos) {
		spdlog::warn("[Extractor] Invalid version format: '{}', using default 1511", clientVersion);
		return 1511;
	}

	try {
		int major = std::stoi(clientVersion.substr(0, dotPos));
		int minor = std::stoi(clientVersion.substr(dotPos + 1));
		uint16_t protocol = static_cast<uint16_t>(major * 100 + minor);
		spdlog::info("[Extractor] Client version '{}' -> protocol {}", clientVersion, protocol);
		return protocol;
	} catch (const std::exception& e) {
		spdlog::warn("[Extractor] Error converting version '{}': {}, using default 1511", clientVersion, e.what());
		return 1511;
	}
}
}  // namespace

std::string Extractor::opcodeName(uint8_t opcode) const {
	const auto name = magic_enum::enum_name(static_cast<ttrace::protocol::enums::ServerOpcode>(opcode));
	if (!name.empty()) {
		return std::string(name);
	}
	return "UNKNOWN";
}

using ttrace::protocol::enums::ServerOpcode;
using ttrace::utils::constants::MAP_HEIGHT;
using ttrace::utils::constants::MAP_INIT_SURFACE_LAYER;
using ttrace::utils::constants::MAP_LAYER_VIEW_LIMIT;
using ttrace::utils::constants::MAP_MAX_CLIENT_VIEW_PORT_X;
using ttrace::utils::constants::MAP_MAX_CLIENT_VIEW_PORT_Y;
using ttrace::utils::constants::MAP_MAX_LAYERS;
using ttrace::utils::constants::MAP_RANGE_BOTTOM;
using ttrace::utils::constants::MAP_RANGE_LEFT;
using ttrace::utils::constants::MAP_RANGE_RIGHT;
using ttrace::utils::constants::MAP_RANGE_TOP;
using ttrace::utils::constants::MAP_WIDTH;

bool Extractor::readHeader(std::ifstream& file) {
	// Ler magic "OXR1"
	char magic[4];
	file.read(magic, 4);
	if (!file || std::string(magic, 4) != "OXR1") {
		spdlog::error("[Extractor] Magic invalido ou arquivo corrompido");
		return false;
	}

	// Versao do layout
	uint16_t layoutVersion = 0;
	file.read(reinterpret_cast<char*>(&layoutVersion), sizeof(layoutVersion));

	if (layoutVersion == 1) {
		// Formato antigo (versao 1): possui flags e chaves XTEA
		// Flags
		uint8_t flags = 0;
		file.read(reinterpret_cast<char*>(&flags), sizeof(flags));
		m_encrypted = (flags & 0x01) != 0;
		m_hasXtea = (flags & 0x02) != 0;

		// Reservado
		uint16_t reserved = 0;
		file.read(reinterpret_cast<char*>(&reserved), sizeof(reserved));

		// Porta do proxy do jogo
		file.read(reinterpret_cast<char*>(&m_gameProxyPort), sizeof(m_gameProxyPort));

		// String da versao do cliente
		uint16_t versionLen = 0;
		file.read(reinterpret_cast<char*>(&versionLen), sizeof(versionLen));
		if (versionLen > 0 && versionLen < 1024) {
			std::vector<char> versionBuf(versionLen);
			file.read(versionBuf.data(), versionLen);
			m_clientVersion = std::string(versionBuf.begin(), versionBuf.end());
		}

		// String da URL de login
		uint16_t urlLen = 0;
		file.read(reinterpret_cast<char*>(&urlLen), sizeof(urlLen));
		if (urlLen > 0 && urlLen < 2048) {
			std::vector<char> urlBuf(urlLen);
			file.read(urlBuf.data(), urlLen);
			m_loginUrl = std::string(urlBuf.begin(), urlBuf.end());
		}

		// Chaves XTEA (16 bytes = 4 uint32_t)
		file.read(reinterpret_cast<char*>(m_xteaKeys.data()), 16);

		spdlog::info("[Extractor] Format version: 1 (encrypted packets)");
		spdlog::info("[Extractor] Criptografado: {}", m_encrypted ? "Sim" : "Nao");
		spdlog::info("[Extractor] Tem XTEA: {}", m_hasXtea ? "Sim" : "Nao");

	} else if (layoutVersion == 2) {
		// Formato novo (versao 2): pacotes descriptografados, sem flags/XTEA
		// Reservado
		uint16_t reserved = 0;
		file.read(reinterpret_cast<char*>(&reserved), sizeof(reserved));

		// Porta do proxy do jogo
		file.read(reinterpret_cast<char*>(&m_gameProxyPort), sizeof(m_gameProxyPort));

		// String da versao do cliente
		uint16_t versionLen = 0;
		file.read(reinterpret_cast<char*>(&versionLen), sizeof(versionLen));
		if (versionLen > 0 && versionLen < 1024) {
			std::vector<char> versionBuf(versionLen);
			file.read(versionBuf.data(), versionLen);
			m_clientVersion = std::string(versionBuf.begin(), versionBuf.end());
		}

		// String da URL de login
		uint16_t urlLen = 0;
		file.read(reinterpret_cast<char*>(&urlLen), sizeof(urlLen));
		if (urlLen > 0 && urlLen < 2048) {
			std::vector<char> urlBuf(urlLen);
			file.read(urlBuf.data(), urlLen);
			m_loginUrl = std::string(urlBuf.begin(), urlBuf.end());
		}

		// SEM chaves XTEA na versao 2 - pacotes ja estao descriptografados
		m_encrypted = false;
		m_hasXtea = false;

		spdlog::info("[Extractor] Format version: 2 (decrypted packets - no decryption needed)");

	} else {
		spdlog::error("[Extractor] Unknown layout version: {}", layoutVersion);
		return false;
	}

	if (!file) {
		spdlog::error("[Extractor] Erro ao ler cabecalho");
		return false;
	}

	// Converte versao do cliente para versao do protocolo
	m_protocolVersion = clientVersionToProtocol(m_clientVersion);

	spdlog::info("[Extractor] Versao do cliente: {}", m_clientVersion);
	spdlog::info("[Extractor] Versao do protocolo: {}", m_protocolVersion);
	spdlog::info("[Extractor] Login URL: {}", m_loginUrl);
	spdlog::info("[Extractor] Porta do proxy: {}", m_gameProxyPort);

	return true;
}

bool Extractor::readFrame(std::ifstream& file, RecordedFrame& frame) {
	// Ler direção (1 byte)
	file.read(reinterpret_cast<char*>(&frame.direction), sizeof(frame.direction));
	if (!file || file.eof()) {
		return false;
	}

	// Ler timestamp (8 bytes)
	file.read(reinterpret_cast<char*>(&frame.timestampMs), sizeof(frame.timestampMs));
	if (!file) {
		return false;
	}

	// Ler tamanho do payload (4 bytes)
	uint32_t payloadSize = 0;
	file.read(reinterpret_cast<char*>(&payloadSize), sizeof(payloadSize));
	if (!file) {
		return false;
	}

	// Validar tamanho (máximo 64KB para segurança)
	if (payloadSize == 0 || payloadSize > 65536) {
		spdlog::warn("[Extractor] Tamanho de payload suspeito: {}", payloadSize);
		return false;
	}

	// Ler payload
	frame.payload.resize(payloadSize);
	file.read(reinterpret_cast<char*>(frame.payload.data()), payloadSize);
	if (!file) {
		return false;
	}

	return true;
}

void Extractor::processFrame(const RecordedFrame& frame) {
	m_totalFrames++;

	if (frame.direction == 0) {
		// Cliente -> Servidor
		m_clientFrames++;
		processClientPacket(frame.payload);
	} else if (frame.direction == 1) {
		// Servidor -> Cliente
		m_serverFrames++;
		processServerPacket(frame.payload);
	}
}

// processClientPacket e processServerPacket agora estão em PacketParser.cpp

bool Extractor::exportMap(const std::string& outputDir) {
	std::error_code ec;
	std::filesystem::create_directories(outputDir, ec);
	if (ec) {
		spdlog::error("[Extractor] Falha ao criar diretorio: {}", outputDir);
		return false;
	}

	std::string otbmPath = outputDir + "/map.otbm";

	// Calcula dimensoes do mapa para o cabecalho OTBM
	uint16_t mapWidth = 65535;   // Maximo padrao
	uint16_t mapHeight = 65535;  // Maximo padrao

	if (m_worldMap.getFieldCount() > 0) {
		// Encontra coordenadas maximas para definir dimensoes corretas do mapa
		uint16_t maxX = 0, maxY = 0;
		for (const auto& [key, field] : m_worldMap.getFields()) {
			uint16_t x = static_cast<uint16_t>(key & 0xFFFF);
			uint16_t y = static_cast<uint16_t>((key >> 16) & 0xFFFF);
			if (x > maxX)
				maxX = x;
			if (y > maxY)
				maxY = y;
		}
		// Adiciona margem para dimensoes do mapa (compatibilidade com editor)
		mapWidth = maxX + 256;
		mapHeight = maxY + 256;
	}

	OTBMWriter writer;
	if (!writer.open(otbmPath)) {
		spdlog::error("[Extractor] Falha ao criar arquivo OTBM: {}", otbmPath);
		return false;
	}

	writer.writeHeader("TibiaTrace Extracted Map", mapWidth, mapHeight);
	writer.writeMap(m_worldMap, "Extracted from .oxr recording", &m_itemFilters);
	writer.finalize();

	// Cria arquivos externos vazios que o RME espera (se ainda nao existirem)
	// map-monster.xml e map-npc.xml sao criados por suas proprias funcoes de exportacao,
	// mas map-house.xml e map-zones.xml precisam de stubs vazios
	auto createEmptyXmlIfMissing = [&](const std::string& filename, const std::string& rootTag) {
		std::string path = outputDir + "/" + filename;
		if (!std::filesystem::exists(path)) {
			std::ofstream f(path);
			if (f) {
				f << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
				f << "<" << rootTag << " />\n";
				f.close();
				spdlog::info("[Extractor] Created empty {}", filename);
			}
		}
	};

	createEmptyXmlIfMissing("map-house.xml", "houses");
	createEmptyXmlIfMissing("map-zones.xml", "zones");
	createEmptyXmlIfMissing("map-monster.xml", "spawns");
	createEmptyXmlIfMissing("map-npc.xml", "spawns");

	spdlog::info("[Extractor] Mapa exportado para: {}", otbmPath);
	return true;
}

bool Extractor::exportItemsDatabase(const std::string& outputDir) {
	std::error_code ec;
	std::filesystem::create_directories(outputDir, ec);

	std::string itemsPath = outputDir + "/items.xml";

	if (m_itemsDatabase.exportToCrystalXml(itemsPath)) {
		spdlog::info("[Extractor] Items database exportado para: {}", itemsPath);
		return true;
	}

	return false;
}

bool Extractor::exportQuests(const std::string& outputDir) {
	std::error_code ec;
	std::filesystem::create_directories(outputDir, ec);

	std::string questsPath = outputDir + "/quests.xml";

	if (m_questExtractor.exportToXml(questsPath)) {
		spdlog::info("[Extractor] Quests exportadas para: {}", questsPath);
		return true;
	}

	return false;
}

void Extractor::loadExistingData(const std::string& outputDir) {
	namespace fs = std::filesystem;

	// Tenta carregar map-monster.xml existente
	fs::path monstersPath = fs::path(outputDir) / "map-monster.xml";
	if (fs::exists(monstersPath)) {
		spdlog::info("[Extractor] Loading existing monsters from: {}", monstersPath.string());
		if (m_monstersDatabase.loadFromCrystalXml(monstersPath.string())) {
			spdlog::info("[Extractor] Successfully loaded existing monsters");
		} else {
			spdlog::warn("[Extractor] Failed to load existing monsters file");
		}
	}

	// Tenta carregar map-npc.xml existente
	fs::path npcsPath = fs::path(outputDir) / "map-npc.xml";
	if (fs::exists(npcsPath)) {
		spdlog::info("[Extractor] Loading existing NPCs from: {}", npcsPath.string());
		if (m_npcsDatabase.loadFromCrystalXml(npcsPath.string())) {
			spdlog::info("[Extractor] Successfully loaded existing NPCs");
		} else {
			spdlog::warn("[Extractor] Failed to load existing NPCs file");
		}
	}

	// Tenta carregar quests.xml existente
	fs::path questsPath = fs::path(outputDir) / "quests.xml";
	if (fs::exists(questsPath)) {
		spdlog::info("[Extractor] Loading existing quests from: {}", questsPath.string());
		if (m_questExtractor.loadFromXml(questsPath.string())) {
			spdlog::info("[Extractor] Successfully loaded existing quests");
		} else {
			spdlog::warn("[Extractor] Failed to load existing quests file");
		}
	}
}

bool Extractor::exportMonstersDatabase(const std::string& outputDir) {
	std::error_code ec;
	std::filesystem::create_directories(outputDir, ec);

	// Registrar todos os monstros no extrator
	auto monsters = m_creatures.getCreaturesByType(CreatureType::Monster);
	for (const auto* monster : monsters) {
		if (monster) {
			m_monstersDatabase.registerMonster(*monster);
		}
	}

	// Nome baseado no mapa: map.otbm -> map-monster.xml
	std::string monstersPath = outputDir + "/map-monster.xml";

	if (m_monstersDatabase.exportToCrystalXml(monstersPath)) {
		spdlog::info("[Extractor] Monsters database exportado para: {}", monstersPath);
		return true;
	}

	return false;
}

bool Extractor::exportNPCsDatabase(const std::string& outputDir) {
	std::error_code ec;
	std::filesystem::create_directories(outputDir, ec);

	// Registrar todos os NPCs no extrator
	auto npcs = m_creatures.getCreaturesByType(CreatureType::NPC);
	for (const auto* npc : npcs) {
		if (npc) {
			m_npcsDatabase.registerNPC(*npc);
		}
	}

	// Nome baseado no mapa: map.otbm -> map-npc.xml
	std::string npcsPath = outputDir + "/map-npc.xml";

	if (m_npcsDatabase.exportToCrystalXml(npcsPath)) {
		spdlog::info("[Extractor] NPCs database exportado para: {}", npcsPath);
		return true;
	}

	return false;
}

bool Extractor::exportMonstersData(const std::string& outputDir) {
	std::error_code ec;
	std::filesystem::create_directories(outputDir, ec);

	// Registrar todos os monstros unicos no extrator
	auto monsters = m_creatures.getCreaturesByType(CreatureType::Monster);
	for (const auto* monster : monsters) {
		if (monster) {
			m_monsterDataExtractor.registerMonster(*monster);
		}
	}

	// Exportar para arquivos Lua individuais (um por monstro, no padrao Crystal Server)
	std::string monstersDir = outputDir + "/monsters";
	if (m_monsterDataExtractor.exportToLuaFiles(monstersDir)) {
		spdlog::info("[Extractor] Arquivos de monstros exportados para: {}", monstersDir);
		return true;
	}

	return false;
}

bool Extractor::exportNPCsData(const std::string& outputDir) {
	std::error_code ec;
	std::filesystem::create_directories(outputDir, ec);

	// Registrar todos os NPCs unicos no extrator
	auto npcs = m_creatures.getCreaturesByType(CreatureType::NPC);
	for (const auto* npc : npcs) {
		if (npc) {
			m_npcDataExtractor.registerNPC(*npc);
		}
	}

	// Exportar para arquivos Lua individuais (um por NPC, no padrao Crystal Server)
	std::string npcsDir = outputDir + "/npcs";
	if (m_npcDataExtractor.exportToLuaFiles(npcsDir)) {
		spdlog::info("[Extractor] Arquivos de NPCs exportados para: {}", npcsDir);
		return true;
	}

	return false;
}

bool Extractor::extract(const std::string& oxrFile, const std::string& outputDir) {
	spdlog::info("[Extractor] Iniciando extracao de: {}", oxrFile);

	std::ifstream file(oxrFile, std::ios::binary);
	if (!file) {
		spdlog::error("[Extractor] Falha ao abrir arquivo: {}", oxrFile);
		return false;
	}

	// Ler cabeçalho
	if (!readHeader(file)) {
		return false;
	}

	// Carregar filtros de itens
	spdlog::info("[Extractor] Carregando filtros de itens...");
	if (!m_itemFilters.loadFilters("data/filters")) {
		spdlog::warn("[Extractor] Falha ao carregar filtros - continuando sem filtros");
	}

	// Carregar items.xml base para merge na exportação
	std::string itemsXmlPath = findItemsXmlPath();
	spdlog::info("[Extractor] Carregando items.xml base para merge: {}", itemsXmlPath);
	m_itemsDatabase.loadBaseItemsXml(itemsXmlPath);

	// Carregar dados existentes de criaturas (se houver)
	spdlog::info("[Extractor] Carregando dados existentes de criaturas...");
	loadExistingData(outputDir);

	spdlog::info("[Extractor] Processando frames...");

	// Ler e processar todos os frames
	RecordedFrame frame;
	while (readFrame(file, frame)) {
		processFrame(frame);

		// Log de progresso a cada 1000 frames
		if (m_totalFrames % 1000 == 0) {
			spdlog::info("[Extractor] Processados {} frames...", m_totalFrames);
		}
	}

	file.close();

	spdlog::info("[Extractor] ========== ESTATISTICAS ==========");
	spdlog::info("[Extractor] Total de frames: {}", m_totalFrames);
	spdlog::info("[Extractor] Frames cliente->servidor: {}", m_clientFrames);
	spdlog::info("[Extractor] Frames servidor->cliente: {}", m_serverFrames);
	spdlog::info("[Extractor] Tiles no mapa: {}", m_worldMap.getFieldCount());
	spdlog::info("[Extractor] Criaturas encontradas: {}", m_creatures.getCount());

	// Diagnostico: Verifica opcodes relacionados ao login para entender o estado da gravacao
	bool hasLoginChallenge = m_opcodeCount.count(0x1F) > 0;
	bool hasLoginSuccess = m_opcodeCount.count(0x17) > 0;
	bool hasEnterGame = m_opcodeCount.count(0x0F) > 0;
	bool hasMapDescription = m_opcodeCount.count(0x64) > 0;
	bool hasFloorDescription = m_opcodeCount.count(0x4B) > 0;

	if (hasLoginChallenge || hasLoginSuccess || hasEnterGame) {
		spdlog::info("[Extractor] ========== STATUS DO LOGIN ==========");
		if (hasLoginChallenge)
			spdlog::info("[Extractor]   LOGIN_CHALLENGE (0x1F): detectado - login INICIADO");
		if (hasLoginSuccess)
			spdlog::info("[Extractor]   LOGIN_SUCCESS (0x17): detectado - login ACEITO");
		if (hasEnterGame)
			spdlog::info("[Extractor]   ENTER_GAME (0x0F): detectado - entrando no jogo");
		if (hasMapDescription)
			spdlog::info("[Extractor]   MAP_DESCRIPTION (0x64): detectado - mapa enviado");
		if (hasFloorDescription)
			spdlog::info("[Extractor]   FLOOR_DESCRIPTION (0x4B): detectado - dados de andar");

		if (hasLoginChallenge && !hasLoginSuccess) {
			spdlog::warn("[Extractor]   Status: Login INICIADO mas NAO COMPLETADO");
			spdlog::warn("[Extractor]   Acao: Grave por MAIS TEMPO apos fazer login!");
		} else if (hasLoginSuccess && !hasMapDescription && !hasFloorDescription) {
			spdlog::warn("[Extractor]   Status: Login completo mas SEM pacote de mapa");
			spdlog::warn("[Extractor]   Possivel causa: Servidor customizado com protocolo modificado");
		}
		spdlog::info("[Extractor] ============================================");
	}

	// Mostrar resumo dos opcodes recebidos
	if (!m_opcodeCount.empty()) {
		spdlog::info("[Extractor] ========== OPCODES RECEBIDOS ==========");

		// Criar vetor para ordenar por contagem
		std::vector<std::pair<uint8_t, size_t>> opcodes(m_opcodeCount.begin(), m_opcodeCount.end());
		std::sort(opcodes.begin(), opcodes.end(), [](const auto& a, const auto& b) { return a.second > b.second; });

		// Calcular total de pacotes
		size_t totalPackets = 0;
		for (const auto& [opcode, freq] : opcodes) {
			totalPackets += freq;
		}

		spdlog::info("[Extractor] Total: {} pacotes, {} tipos de opcode diferentes", totalPackets, opcodes.size());

		// Definir opcodes tratados (os que temos case no switch)
		std::set<uint8_t> handledOpcodes = {
		    0x64,  // SERVER_MAP_DESCRIPTION
		    0x65,  // SERVER_MAP_MOVE_NORTH
		    0x66,  // SERVER_MAP_MOVE_EAST
		    0x67,  // SERVER_MAP_MOVE_SOUTH
		    0x68,  // SERVER_MAP_MOVE_WEST
		    0xBE,  // SERVER_FLOOR_CHANGE_UP
		    0xBF,  // SERVER_FLOOR_CHANGE_DOWN
		    0x69,  // SERVER_TILE_UPDATE_THING
		    0x6A,  // SERVER_TILE_ADD_THING
		    0x6C,  // SERVER_TILE_REMOVE_THING
		    0x6D,  // SERVER_MOVE_CREATURE
		    0xB4   // SERVER_TEXT_MESSAGE
		};

		size_t handledPackets = 0;
		size_t unhandledPackets = 0;
		for (const auto& [opcode, freq] : opcodes) {
			if (handledOpcodes.count(opcode)) {
				handledPackets += freq;
			} else {
				unhandledPackets += freq;
			}
		}

		double handledPercent = totalPackets > 0 ? (100.0 * handledPackets / totalPackets) : 0.0;
		spdlog::info("[Extractor] Tratados: {} pacotes ({:.1f}%), Não tratados: {} pacotes ({:.1f}%)", handledPackets,
		             handledPercent, unhandledPackets, 100.0 - handledPercent);

		// Mostrar os 20 opcodes mais comuns
		spdlog::info("[Extractor] Top 20 opcodes mais frequentes:");
		size_t count = 0;
		for (const auto& [opcode, freq] : opcodes) {
			if (count++ >= 20)
				break;
			const char* status = handledOpcodes.count(opcode) ? "TRATADO" : "ignorado";
			spdlog::info("[Extractor]   0x{:02X} ({:3d}) [{:30}]: {:6} vezes [{}]", opcode, static_cast<int>(opcode),
			             opcodeName(opcode), freq, status);
		}

		if (opcodes.size() > 20) {
			spdlog::info("[Extractor] ... e {} outros tipos de opcode", opcodes.size() - 20);
		}

		spdlog::info("[Extractor] =======================================");
	}

	spdlog::info("[Extractor] ====================================");

	// Exportar resultados
	spdlog::info("[Extractor] Exportando resultados...");

	if (m_worldMap.getFieldCount() > 0) {
		exportMap(outputDir);
	} else {
		spdlog::warn("[Extractor] ========================================");
		spdlog::warn("[Extractor] NENHUM TILE DE MAPA FOI CAPTURADO!");
		spdlog::warn("[Extractor] ========================================");

		// Verificar se há opcodes de mapa na gravação
		bool hasMapDescriptionOpcodes = m_opcodeCount.count(0x64) > 0 || m_opcodeCount.count(0x4B) > 0;
		bool hasMapMovement = m_opcodeCount.count(0x65) > 0 || m_opcodeCount.count(0x66) > 0 ||
		                      m_opcodeCount.count(0x67) > 0 || m_opcodeCount.count(0x68) > 0;

		if (!hasMapDescriptionOpcodes && !hasMapMovement) {
			spdlog::warn("[Extractor] ");
			spdlog::warn("[Extractor] Causa provavel: Gravacao iniciada APOS o login");
			spdlog::warn("[Extractor] ");
			spdlog::warn("[Extractor] Para capturar o mapa corretamente:");
			spdlog::warn("[Extractor]   1. Feche o cliente Tibia completamente");
			spdlog::warn("[Extractor]   2. Inicie o TibiaTrace em modo Sniffer");
			spdlog::warn("[Extractor]   3. Faca login no jogo (APOS iniciar a gravacao)");
			spdlog::warn("[Extractor]   4. Ande pelo mapa que deseja extrair");
			spdlog::warn("[Extractor]   5. Pare a gravacao e extraia o arquivo .oxr");
			spdlog::warn("[Extractor] ");
			spdlog::warn("[Extractor] IMPORTANTE: O pacote de mapa completo (SERVER_MAP_DESCRIPTION)");
			spdlog::warn("[Extractor]			 so e enviado durante o LOGIN no jogo!");
		} else {
			spdlog::warn("[Extractor] Opcodes de mapa foram recebidos mas nao geraram tiles.");
			spdlog::warn("[Extractor] Isso pode indicar um problema de parsing ou formato customizado.");
			spdlog::warn("[Extractor] Verifique se o servidor usa protocolo customizado.");
		}

		spdlog::warn("[Extractor] ========================================");
	}

	// Exporta monstros/NPCs se capturamos criaturas OU carregamos dados existentes
	bool hasMonsterData = m_creatures.getCount() > 0 || m_monstersDatabase.getSpawnGroupCount() > 0;
	bool hasNPCData = m_creatures.getCount() > 0 || m_npcsDatabase.getSpawnGroupCount() > 0;

	if (hasMonsterData) {
		exportMonstersDatabase(outputDir);
	}

	if (hasNPCData) {
		exportNPCsDatabase(outputDir);
	}

	// Exporta dados detalhados apenas para criaturas capturadas (nao carregadas do XML)
	if (m_creatures.getCount() > 0) {
		exportMonstersData(outputDir);
		exportNPCsData(outputDir);
	}

	// Exportar items database (se houver items vistos OU base XML carregado)
	if (m_itemsDatabase.getKnownItemsCount() > 0 || m_itemsDatabase.hasBaseXml()) {
		exportItemsDatabase(outputDir);
	}

	// Exportar quests (se houver quests capturadas)
	if (m_questExtractor.getQuestCount() > 0) {
		exportQuests(outputDir);
	}

	spdlog::info("[Extractor] Extracao concluida!");
	return true;
}

}  // namespace ttrace::extractor
