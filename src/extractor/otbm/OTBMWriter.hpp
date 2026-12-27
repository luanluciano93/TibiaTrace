#pragma once

#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

#include "extractor/worldmap/WorldMapStorage.hpp"

namespace ttrace::extractor {

// Declaracoes antecipadas
namespace filters {
class ItemFilters;
}

using Position = ttrace::protocol::Position;

// Tipos de noh OTBM
enum class OTBMNodeType : uint8_t {
	ROOT = 0,  // Noh raiz - compativel com RME (Crystal Server pula o byte de tipo)
	MAP_DATA = 2,
	TILE_AREA = 4,
	TILE = 5,
	ITEM = 6,
	TOWNS = 12,
	TOWN = 13,
	HOUSETILE = 14,
	WAYPOINTS = 15,
	WAYPOINT = 16
};

// Atributos OTBM
enum class OTBMAttribute : uint8_t {
	DESCRIPTION = 1,
	EXT_FILE = 2,
	TILE_FLAGS = 3,
	ACTION_ID = 4,
	UNIQUE_ID = 5,
	TEXT = 6,
	DESC = 7,
	TELE_DEST = 8,
	ITEM = 9,
	DEPOT_ID = 10,
	EXT_SPAWN_MONSTER_FILE = 11,
	RUNE_CHARGES = 12,
	EXT_HOUSE_FILE = 13,
	HOUSEDOORID = 14,
	COUNT = 15,
	DURATION = 16,
	DECAYING_STATE = 17,
	WRITTENDATE = 18,
	WRITTENBY = 19,
	SLEEPERGUID = 20,
	SLEEPSTART = 21,
	CHARGES = 22,
	EXT_SPAWN_NPC_FILE = 23,
	EXT_ZONE_FILE = 24
};

class OTBMWriter {
public:
	OTBMWriter() = default;

	// Abre arquivo para escrita
	bool open(const std::string& filename);

	// Fecha o arquivo
	void close();

	// Escreve o cabeçalho OTBM
	void writeHeader(const std::string& description = "TibiaTrace Map Export", uint16_t width = 65535,
	                 uint16_t height = 65535);

	// Escreve o mapa completo
	void writeMap(const WorldMapStorage& worldMap, const std::string& mapDescription = "",
	              const filters::ItemFilters* itemFilters = nullptr);

	// Finaliza o arquivo
	void finalize();

private:
	// Inicia um nó
	void startNode(OTBMNodeType type);

	// Finaliza um nó
	void endNode();

	// Escreve um byte RAW (sem escape) - usado para marcadores estruturais
	void writeRawByte(uint8_t value);

	// Escreve um byte (com escape se necessário) - usado para dados
	void writeByte(uint8_t value);

	// Escreve uint16_t (com escape)
	void writeU16(uint16_t value);

	// Escreve uint32_t (com escape)
	void writeU32(uint32_t value);

	// Escreve uint16_t RAW (sem escape) - usado para campos estruturais do header
	void writeRawU16(uint16_t value);

	// Escreve uint32_t RAW (sem escape) - usado para campos estruturais do header
	void writeRawU32(uint32_t value);

	// Escreve string
	void writeString(const std::string& str);

	// Escreve atributo
	void writeAttribute(OTBMAttribute attr, const std::string& value);
	void writeAttribute(OTBMAttribute attr, uint32_t value);

	// Escreve posição
	void writePosition(const Position& pos);

	// Escreve um tile
	void writeTile(const Position& pos, const Field& field);

	// Escreve um item
	void writeItem(const ObjectInstance& obj);

	// Escreve área de tiles (tiles agrupados por região)
	void writeTileArea(uint16_t baseX, uint16_t baseY, uint8_t z,
	                   const std::vector<std::pair<Position, const Field*>>& tiles);

private:
	std::ofstream m_file;
	bool m_isOpen = false;

	// Filtros de itens (opcional)
	const filters::ItemFilters* m_itemFilters = nullptr;

	// Constantes OTBM
	static constexpr uint32_t OTBM_VERSION = 4;  // MAP_OTBM_4 - compatível com Crystal Server e RME
	static constexpr uint8_t OTBM_NODE_START = 0xFE;
	static constexpr uint8_t OTBM_NODE_END = 0xFF;
	static constexpr uint8_t OTBM_ESCAPE = 0xFD;
};

}  // namespace ttrace::extractor
