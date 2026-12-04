#pragma once

#include <array>
#include <cstdint>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "extractor/assets/AssetDataProvider.hpp"
#include "extractor/creatures/CreatureStorage.hpp"
#include "extractor/extractors/ItemsDatabaseExtractor.hpp"
#include "extractor/extractors/MonsterDataExtractor.hpp"
#include "extractor/extractors/MonstersDatabaseExtractor.hpp"
#include "extractor/extractors/NPCDataExtractor.hpp"
#include "extractor/extractors/NPCsDatabaseExtractor.hpp"
#include "extractor/extractors/QuestExtractor.hpp"
#include "extractor/filters/ItemFilters.hpp"
#include "extractor/otbm/OTBMWriter.hpp"
#include "extractor/worldmap/WorldMapStorage.hpp"
#include "protocol/ProtocolTypes.hpp"
#include "protocol/parsers/NetworkMessage.hpp"

namespace ttrace::extractor {

using NetworkMessage = ttrace::protocol::parsers::NetworkMessage;
using OutfitData = ttrace::protocol::OutfitData;
using MountData = ttrace::protocol::MountData;
using ItemData = ttrace::protocol::ItemData;
using CreatureIconData = ttrace::protocol::CreatureIconData;
using CreatureIconEntry = ttrace::protocol::CreatureIconEntry;
using CreatureData = ttrace::protocol::CreatureData;

// Representa um frame gravado no arquivo .oxr
struct RecordedFrame {
	uint8_t direction = 0;     // 0 = Client->Server, 1 = Server->Client
	uint64_t timestampMs = 0;  // Timestamp relativo em ms
	std::vector<uint8_t> payload;

	RecordedFrame() = default;
};

class Extractor {
public:
	Extractor() = default;

	// Define o provedor de dados de assets para consultar posicoes de NPCs e dados de monstros
	void setAssetDataProvider(AssetDataProvider* provider);

	// Carrega e processa um arquivo .oxr
	bool extract(const std::string& oxrFile, const std::string& outputDir);

private:
	// Le o cabecalho do arquivo .oxr
	bool readHeader(std::ifstream& file);

	// Le um frame do arquivo
	bool readFrame(std::ifstream& file, RecordedFrame& frame);

	// Processa um frame (decodifica pacotes)
	void processFrame(const RecordedFrame& frame);

	// Processa pacote do servidor
	void processServerPacket(const std::vector<uint8_t>& data);

	// Processa pacote do cliente
	void processClientPacket(const std::vector<uint8_t>& data);

	// Auxiliar para obter nome legivel de um opcode
	std::string opcodeName(uint8_t opcode) const;

	// ========================================
	// Funcoes de Parsing de Protocolo
	// [EXTRACTOR-SYNC] Sincronizado com ServerPackets.hpp
	// Todas as funcoes prefixadas com 'extractGet'
	// ========================================

	// Primitivas de parsing principais - Novas versoes completas retornando dados completos
	OutfitData extractGetOutfitData(NetworkMessage& msg);
	MountData extractGetMountData(NetworkMessage& msg, bool noSkipWithoutMount = false);
	ItemData extractGetItemData(uint16_t itemId, NetworkMessage& msg);
	CreatureIconData extractGetCreatureIconData(NetworkMessage& msg);
	CreatureData extractGetCreatureData(uint16_t creatureType, NetworkMessage& msg);

	// Versoes legadas para compatibilidade (preenchem structs existentes)
	void extractGetOutfit(NetworkMessage& msg, Outfit& outfit);
	void extractGetMount(NetworkMessage& msg, Outfit& outfit);
	ObjectInstance extractGetItem(uint16_t itemId, NetworkMessage& msg);
	void extractGetCreature(uint16_t creatureType, NetworkMessage& msg, const Position& pos, bool store = true);
	void extractGetThing(NetworkMessage& msg, const Position& pos, bool store = true);
	void extractGetThing(uint16_t thingId, NetworkMessage& msg, const Position& pos, bool store = true);

	// Funcoes auxiliares de descricao do mapa
	int extractGetTileDescription(NetworkMessage& msg, const Position& position);
	int extractGetFloorDescription(NetworkMessage& msg, int positionX, int positionY, int positionZ, int width,
	                               int height, int offset, int skip);
	void extractGetMapDescription(int positionX, int positionY, int positionZ, int width, int height,
	                              NetworkMessage& msg);

	// Manipuladores de pacotes
	void extractServerSendMapDescription(NetworkMessage& msg);  // SERVER_MAP_DESCRIPTION - 0x64
	void extractGetMapMoveNorth(NetworkMessage& msg);           // SERVER_MAP_MOVE_NORTH - 0x65
	void extractGetMapMoveEast(NetworkMessage& msg);            // SERVER_MAP_MOVE_EAST - 0x66
	void extractGetMapMoveSouth(NetworkMessage& msg);           // SERVER_MAP_MOVE_SOUTH - 0x67
	void extractGetMapMoveWest(NetworkMessage& msg);            // SERVER_MAP_MOVE_WEST - 0x68
	void extractGetFloorChangeUp(NetworkMessage& msg);          // SERVER_FLOOR_CHANGE_UP - 0xBE
	void extractGetFloorChangeDown(NetworkMessage& msg);        // SERVER_FLOOR_CHANGE_DOWN - 0xBF
	void extractGetTileUpdateThing(NetworkMessage& msg);        // SERVER_TILE_UPDATE_THING - 0x6B
	void extractGetTileRemoveThing(NetworkMessage& msg);        // SERVER_TILE_REMOVE_THING - 0x6C
	void extractGetTileAddThing(NetworkMessage& msg);           // SERVER_TILE_ADD_THING - 0x6A
	void extractServerSendMoveCreature(NetworkMessage& msg);    // SERVER_MOVE_CREATURE - 0x6D
	void extractServerSendKillTracker(NetworkMessage& msg);     // SERVER_KILL_TRACKER - 0xD1
	void extractServerTalk(NetworkMessage& msg);                // SERVER_TALK - 0xAA
	void extractServerSendQuestList(NetworkMessage& msg);       // SERVER_QUEST_LIST - 0xF0
	void extractServerSendQuestLine(NetworkMessage& msg);       // SERVER_QUEST_LINE - 0xF1
	void extractServerSendQuestTracker(NetworkMessage& msg);    // SERVER_QUEST_TRACKER - 0xD0

	// Importa mapas/criaturas existentes (se disponíveis)
	void loadExistingData(const std::string& outputDir);

	// Exporta o mapa para OTBM
	bool exportMap(const std::string& outputDir);

	// Exporta items database
	bool exportItemsDatabase(const std::string& outputDir);

	// Exporta monsters database
	bool exportMonstersDatabase(const std::string& outputDir);

	// Exporta NPCs database
	bool exportNPCsDatabase(const std::string& outputDir);

	// Exporta dados de monstros para formato Lua (para preenchimento de XML/Lua)
	bool exportMonstersData(const std::string& outputDir);

	// Exporta dados de NPCs para formato Lua (para preenchimento de XML/Lua)
	bool exportNPCsData(const std::string& outputDir);

	// Exporta quests para XML
	bool exportQuests(const std::string& outputDir);

private:
	// Informacoes do cabecalho
	std::string m_clientVersion;
	uint16_t m_protocolVersion = 0;  // Versao do protocolo extraida da versao do cliente (ex: "15.13" -> 1511)
	std::string m_loginUrl;
	uint16_t m_gameProxyPort = 0;
	bool m_encrypted = false;
	bool m_hasXtea = false;
	std::array<uint32_t, 4> m_xteaKeys = {0, 0, 0, 0};

	// Armazenamento
	WorldMapStorage m_worldMap;
	CreatureStorage m_creatures;
	ItemsDatabaseExtractor m_itemsDatabase;
	MonstersDatabaseExtractor m_monstersDatabase;
	NPCsDatabaseExtractor m_npcsDatabase;
	MonsterDataExtractor m_monsterDataExtractor;
	NPCDataExtractor m_npcDataExtractor;
	QuestExtractor m_questExtractor;

	// Filtros de itens
	filters::ItemFilters m_itemFilters;

	// Provedor de dados de assets para posicoes de NPCs e dados de monstros
	AssetDataProvider* m_assetProvider = nullptr;

	// Posicao do jogador (para contexto de posicao relativa)
	Position m_playerPosition;

	// Estatisticas
	size_t m_totalFrames = 0;
	size_t m_serverFrames = 0;
	size_t m_clientFrames = 0;
	std::map<uint8_t, size_t> m_opcodeCount;
};

}  // namespace ttrace::extractor
