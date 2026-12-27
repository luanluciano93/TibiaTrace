#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "extractor/assets/AssetDataProvider.hpp"
#include "extractor/creatures/Creature.hpp"

namespace ttrace::extractor {

struct NPCSpawn {
	std::string name;
	int32_t x = 0;            // Posicao absoluta X (ou deslocamento relativo do centro se sem dados de asset)
	int32_t y = 0;            // Posicao absoluta Y (ou deslocamento relativo do centro se sem dados de asset)
	int32_t z = 0;            // Posicao absoluta Z (ou deslocamento relativo do centro se sem dados de asset)
	uint32_t spawntime = 60;  // Tempo de respawn em segundos (padrao 60)
	uint8_t direction = 0;    // 0=Norte, 1=Leste, 2=Sul, 3=Oeste
	bool fromAsset = false;   // Verdadeiro se a posicao vem dos dados de asset (map.dat)
};

struct NPCSpawnGroup {
	int32_t centerx = 0;
	int32_t centery = 0;
	int32_t centerz = 0;
	uint16_t radius = 0;
	std::vector<NPCSpawn> spawns;
};

class NPCsDatabaseExtractor {
public:
	NPCsDatabaseExtractor() = default;

	// Definir o provedor de dados de assets para buscar posicoes reais de NPCs
	void setAssetDataProvider(const AssetDataProvider* provider) { m_assetProvider = provider; }

	// Registra uma posicao de spawn de NPC
	void registerNPC(const Creature& creature);

	// Exporta para o formato XML de NPCs do Crystal Server
	bool exportToCrystalXml(const std::string& filepath);

	// Importa do formato XML de NPCs do Crystal Server
	bool loadFromCrystalXml(const std::string& filepath);

	// Estatisticas
	size_t getNPCCount() const { return m_npcs.size(); }

	size_t getSpawnGroupCount() const;

private:
	void groupNPCsByProximity();
	std::vector<const Creature*> m_npcs;
	std::vector<NPCSpawnGroup> m_spawnGroups;
	bool m_grouped = false;

	const AssetDataProvider* m_assetProvider = nullptr;

	static constexpr uint16_t DEFAULT_RADIUS = 1;
	static constexpr uint32_t DEFAULT_SPAWNTIME = 60;
	static constexpr int32_t GROUPING_DISTANCE = 10;  // Quadrados (NPCs geralmente ficam mais proximos)
};

}  // namespace ttrace::extractor
