#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "extractor/assets/AssetDataProvider.hpp"
#include "extractor/creatures/Creature.hpp"

namespace ttrace::extractor {

struct MonsterSpawn {
	std::string name;
	int16_t x = 0;            // Deslocamento relativo do centro
	int16_t y = 0;            // Deslocamento relativo do centro
	int16_t z = 0;            // Deslocamento relativo do centro
	uint32_t spawntime = 60;  // Tempo de respawn em segundos (padrao 60)
	uint32_t raceid = 0;      // ID de raca do monstro do staticdata.dat
	bool isBoss = false;      // Verdadeiro se esta criatura e um boss
	uint32_t bossId = 0;      // ID do boss do staticdata.dat (se isBoss for verdadeiro)
};

struct MonsterSpawnGroup {
	int32_t centerx = 0;
	int32_t centery = 0;
	int32_t centerz = 0;
	uint16_t radius = 0;
	std::vector<MonsterSpawn> spawns;
};

class MonstersDatabaseExtractor {
public:
	MonstersDatabaseExtractor() = default;

	// Definir o provedor de dados de assets para buscar raceids de monstros e IDs de boss
	void setAssetDataProvider(const AssetDataProvider* provider) { m_assetProvider = provider; }

	// Registra uma posicao de spawn de monstro
	void registerMonster(const Creature& creature);

	// Exporta para o formato XML de monstros do Crystal Server
	bool exportToCrystalXml(const std::string& filepath);

	// Importa do formato XML de monstros do Crystal Server
	bool loadFromCrystalXml(const std::string& filepath);

	// Estatisticas
	size_t getMonsterCount() const { return m_monsters.size(); }

	size_t getSpawnGroupCount() const;

private:
	void groupMonstersByProximity();
	std::vector<const Creature*> m_monsters;
	std::vector<MonsterSpawnGroup> m_spawnGroups;
	bool m_grouped = false;

	const AssetDataProvider* m_assetProvider = nullptr;

	static constexpr uint16_t DEFAULT_RADIUS = 5;
	static constexpr uint32_t DEFAULT_SPAWNTIME = 60;
	static constexpr int32_t GROUPING_DISTANCE = 15;  // Quadrados
};

}  // namespace ttrace::extractor
