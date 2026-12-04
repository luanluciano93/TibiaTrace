#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace ttrace::extractor {

// Dados de posicao de NPC do map.dat
struct NPCAssetData {
	std::string name;
	int32_t x = 0;
	int32_t y = 0;
	int32_t z = 0;
	uint32_t subareaId = 0;
};

// Dados de monstro do staticdata.dat
struct MonsterAssetData {
	uint32_t raceid = 0;
	std::string name;
	uint32_t looktype = 0;
	uint32_t lookaddon = 0;
	uint32_t lookitem = 0;
	uint32_t lookhead = 0;
	uint32_t lookbody = 0;
	uint32_t looklegs = 0;
	uint32_t lookfeet = 0;
};

// Dados de boss do staticdata.dat
struct BossAssetData {
	uint32_t id = 0;
	std::string name;
	uint32_t looktype = 0;
	uint32_t lookaddon = 0;
	uint32_t lookitem = 0;
	uint32_t lookhead = 0;
	uint32_t lookbody = 0;
	uint32_t looklegs = 0;
	uint32_t lookfeet = 0;
};

// Fornece acesso a dados estaticos de assets (map.dat e staticdata.dat)
class AssetDataProvider {
public:
	// Padrao Singleton para acesso global
	static AssetDataProvider& getInstance() {
		static AssetDataProvider instance;
		return instance;
	}

	AssetDataProvider(const AssetDataProvider&) = delete;
	AssetDataProvider& operator=(const AssetDataProvider&) = delete;

private:
	AssetDataProvider() = default;

public:
	// Carrega posicoes de NPCs do arquivo map-*.dat
	bool loadMapData(const std::string& mapFilePath);

	// Carrega dados de monstros e bosses do arquivo staticdata-*.dat
	bool loadStaticData(const std::string& staticDataFilePath);

	// Obtem posicao do NPC por nome (sem diferenciar maiusculas/minusculas)
	// Retorna o primeiro NPC encontrado com esse nome
	std::optional<NPCAssetData> getNPCByName(const std::string& name) const;

	// Obtem todos os NPCs com um determinado nome (sem diferenciar maiusculas/minusculas)
	// Alguns NPCs podem aparecer varias vezes em localizacoes diferentes
	std::vector<NPCAssetData> getAllNPCsByName(const std::string& name) const;

	// Obtem dados do monstro por nome (sem diferenciar maiusculas/minusculas)
	std::optional<MonsterAssetData> getMonsterByName(const std::string& name) const;

	// Obtem raceid do monstro por nome (sem diferenciar maiusculas/minusculas)
	std::optional<uint32_t> getMonsterRaceIdByName(const std::string& name) const;

	// Obtem nome do monstro por raceid
	std::string getMonsterNameByRaceId(uint32_t raceId) const;

	// Obtem dados do boss por nome (sem diferenciar maiusculas/minusculas)
	std::optional<BossAssetData> getBossByName(const std::string& name) const;

	// Obtem ID do boss por nome (sem diferenciar maiusculas/minusculas)
	std::optional<uint32_t> getBossIdByName(const std::string& name) const;

	// Verifica se o nome de uma criatura e um boss
	bool isBoss(const std::string& name) const;

	// Estatisticas
	size_t getNPCCount() const { return m_npcs.size(); }

	size_t getMonsterCount() const { return m_monsters.size(); }

	size_t getBossCount() const { return m_bosses.size(); }

	bool hasMapData() const { return m_mapDataLoaded; }

	bool hasStaticData() const { return m_staticDataLoaded; }

private:
	// Auxiliar para normalizar nomes para comparacao (minusculas)
	static std::string normalizeName(const std::string& name);

	// Dados de NPC indexados por nome normalizado
	std::multimap<std::string, NPCAssetData> m_npcs;

	// Dados de monstro indexados por nome normalizado
	std::map<std::string, MonsterAssetData> m_monsters;

	// Dados de monstro indexados por raceid para consultas rapidas
	std::map<uint32_t, std::string> m_monstersByRaceId;

	// Dados de boss indexados por nome normalizado
	std::map<std::string, BossAssetData> m_bosses;

	bool m_mapDataLoaded = false;
	bool m_staticDataLoaded = false;
};

}  // namespace ttrace::extractor
