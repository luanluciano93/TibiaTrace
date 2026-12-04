#include "extractor/extractors/MonstersDatabaseExtractor.hpp"
#include "utils/StringUtils.hpp"

#include <cmath>
#include <set>
#include <tinyxml2.h>
#include <spdlog/spdlog.h>

namespace ttrace::extractor {

void MonstersDatabaseExtractor::registerMonster(const Creature& creature) {
	if (creature.type != CreatureType::Monster) {
		return;
	}

	if (creature.name.empty()) {
		return;
	}

	// Verificar se ja temos um monstro com mesmo nome e posicao de spawn
	// Isto previne entradas de spawn duplicadas quando monstros respawnam com novos IDs
	for (const auto* existing : m_monsters) {
		if (existing->name == creature.name &&
			existing->spawnPosition.x == creature.spawnPosition.x &&
			existing->spawnPosition.y == creature.spawnPosition.y &&
			existing->spawnPosition.z == creature.spawnPosition.z) {
			// Ja registrado este ponto de spawn, pular
			return;
		}
	}

	m_monsters.push_back(&creature);
	m_grouped = false;
}

void MonstersDatabaseExtractor::groupMonstersByProximity() {
	if (m_grouped || m_monsters.empty()) {
		return;
	}

	m_spawnGroups.clear();

	// Conjunto de monstros ja agrupados
	std::set<const Creature*> grouped;

	for (const auto* monster : m_monsters) {
		if (grouped.find(monster) != grouped.end()) {
			continue; // Ja agrupado
		}

		// Criar novo grupo
		MonsterSpawnGroup group;
		std::vector<const Creature*> groupMembers;
		groupMembers.push_back(monster);
		grouped.insert(monster);

		// Encontrar todos os monstros proximos (usar spawn position)
		for (const auto* other : m_monsters) {
			if (grouped.find(other) != grouped.end()) {
				continue;
			}

			// Calcular distancia usando spawn position (posicao inicial)
			int32_t dx = monster->spawnPosition.x - other->spawnPosition.x;
			int32_t dy = monster->spawnPosition.y - other->spawnPosition.y;
			int32_t dz = monster->spawnPosition.z - other->spawnPosition.z;

			// Mesmo andar e dentro da distancia
			if (dz == 0 && std::abs(dx) <= GROUPING_DISTANCE && std::abs(dy) <= GROUPING_DISTANCE) {
				groupMembers.push_back(other);
				grouped.insert(other);
			}
		}

		// Calcular centro do grupo (usar spawn position, nao posicao atual)
		int64_t sumX = 0, sumY = 0, sumZ = 0;
		for (const auto* member : groupMembers) {
			sumX += member->spawnPosition.x;
			sumY += member->spawnPosition.y;
			sumZ += member->spawnPosition.z;
		}

		group.centerx = static_cast<int32_t>(sumX / groupMembers.size());
		group.centery = static_cast<int32_t>(sumY / groupMembers.size());
		group.centerz = static_cast<int32_t>(sumZ / groupMembers.size());

		// Calcular raio (distancia maxima do centro)
		int32_t maxDist = 0;
		for (const auto* member : groupMembers) {
			int32_t dx = std::abs(member->spawnPosition.x - group.centerx);
			int32_t dy = std::abs(member->spawnPosition.y - group.centery);
			int32_t dist = std::max(dx, dy);
			maxDist = std::max(maxDist, dist);
		}
		group.radius = std::max(static_cast<uint16_t>(maxDist), DEFAULT_RADIUS);

		// Adicionar spawns ao grupo
		for (const auto* member : groupMembers) {
			MonsterSpawn spawn;
			spawn.name = member->name;
			spawn.x = static_cast<int16_t>(member->spawnPosition.x - group.centerx);
			spawn.y = static_cast<int16_t>(member->spawnPosition.y - group.centery);
			spawn.z = static_cast<int16_t>(member->spawnPosition.z - group.centerz);
			spawn.spawntime = DEFAULT_SPAWNTIME;

			// Tentar obter raceid do staticdata.dat
			if (m_assetProvider && m_assetProvider->hasStaticData()) {
				// Primeiro verificar se e um boss
				if (m_assetProvider->isBoss(member->name)) {
					spawn.isBoss = true;
					auto bossId = m_assetProvider->getBossIdByName(member->name);
					if (bossId) {
						spawn.bossId = *bossId;
					}
				}

				// Obter raceid do monstro (bosses podem tambem ter uma entrada de monstro)
				auto raceId = m_assetProvider->getMonsterRaceIdByName(member->name);
				if (raceId) {
					spawn.raceid = *raceId;
				}
			}

			group.spawns.push_back(spawn);
		}

		m_spawnGroups.push_back(group);
	}

	m_grouped = true;
	spdlog::info("[MonstersExtractor] Grouped {} monsters into {} spawn groups",
				 m_monsters.size(), m_spawnGroups.size());
}

size_t MonstersDatabaseExtractor::getSpawnGroupCount() const {
	return m_spawnGroups.size();
}

bool MonstersDatabaseExtractor::exportToCanaryXml(const std::string& filepath) {
	try {
		// Agrupar monstros antes de exportar
		groupMonstersByProximity();

		std::ofstream file(filepath);
		if (!file) {
			spdlog::error("[MonstersExtractor] Failed to open file: {}", filepath);
			return false;
		}

		// Cabecalho
		file << "<?xml version=\"1.0\"?>\n";
		file << "<monsters>\n";

		// Escrever cada grupo
		for (const auto& group : m_spawnGroups) {
			file << "\t<monster centerx=\"" << group.centerx
				 << "\" centery=\"" << group.centery
				 << "\" centerz=\"" << group.centerz
				 << "\" radius=\"" << group.radius << "\">\n";

			// Escrever cada spawn no grupo
			for (const auto& spawn : group.spawns) {
				file << "\t\t<monster name=\""
					 << ttrace::utils::strings::xmlEscape(spawn.name)
					 << "\" x=\"" << spawn.x
					 << "\" y=\"" << spawn.y
					 << "\" z=\"" << spawn.z
					 << "\" spawntime=\"" << spawn.spawntime << "\" />\n";
			}

			file << "\t</monster>\n";
		}

		file << "</monsters>\n";
		file.close();

		spdlog::info("[MonstersExtractor] Exported {} spawn groups ({} monsters) to: {}",
					 m_spawnGroups.size(), m_monsters.size(), filepath);
		return true;
	} catch (const std::exception& e) {
		spdlog::error("[MonstersExtractor] Failed to export: {}", e.what());
		return false;
	}
}

bool MonstersDatabaseExtractor::loadFromCanaryXml(const std::string& filepath) {
	try {
		spdlog::info("[MonstersExtractor] Loading monsters from: {}", filepath);

		tinyxml2::XMLDocument doc;
		if (doc.LoadFile(filepath.c_str()) != tinyxml2::XML_SUCCESS) {
			spdlog::warn("[MonstersExtractor] Failed to open file: {} (error: {})",
						 filepath, doc.ErrorStr() ? doc.ErrorStr() : "unknown");
			return false;
		}

		// Encontrar elemento raiz <monsters>
		tinyxml2::XMLElement* root = doc.FirstChildElement("monsters");
		if (!root) {
			spdlog::warn("[MonstersExtractor] No <monsters> root element found in: {}", filepath);
			return false;
		}

		m_spawnGroups.clear();
		size_t totalMonsters = 0;

		// Fazer parse de todos os grupos de monstros
		for (tinyxml2::XMLElement* groupElement = root->FirstChildElement("monster");
			 groupElement != nullptr;
			 groupElement = groupElement->NextSiblingElement("monster")) {

			MonsterSpawnGroup group;

			// Obter atributos do grupo
			if (groupElement->QueryIntAttribute("centerx", &group.centerx) != tinyxml2::XML_SUCCESS) {
				continue;
			}
			if (groupElement->QueryIntAttribute("centery", &group.centery) != tinyxml2::XML_SUCCESS) {
				continue;
			}
			if (groupElement->QueryIntAttribute("centerz", &group.centerz) != tinyxml2::XML_SUCCESS) {
				continue;
			}

			int radius;
			if (groupElement->QueryIntAttribute("radius", &radius) != tinyxml2::XML_SUCCESS) {
				group.radius = DEFAULT_RADIUS;
			} else {
				group.radius = static_cast<uint16_t>(radius);
			}

			// Fazer parse de todos os spawns de monstros neste grupo
			for (tinyxml2::XMLElement* spawnElement = groupElement->FirstChildElement("monster");
				 spawnElement != nullptr;
				 spawnElement = spawnElement->NextSiblingElement("monster")) {

				MonsterSpawn spawn;

				// Obter nome do monstro
				const char* name = spawnElement->Attribute("name");
				if (!name) {
					continue;
				}
				spawn.name = name;

				// Obter deslocamentos de posicao
				int x, y, z;
				if (spawnElement->QueryIntAttribute("x", &x) != tinyxml2::XML_SUCCESS) {
					continue;
				}
				if (spawnElement->QueryIntAttribute("y", &y) != tinyxml2::XML_SUCCESS) {
					continue;
				}
				if (spawnElement->QueryIntAttribute("z", &z) != tinyxml2::XML_SUCCESS) {
					z = 0;
				}

				spawn.x = static_cast<int16_t>(x);
				spawn.y = static_cast<int16_t>(y);
				spawn.z = static_cast<int16_t>(z);

				// Obter atributos opcionais
				int spawntime;
				if (spawnElement->QueryIntAttribute("spawntime", &spawntime) == tinyxml2::XML_SUCCESS) {
					spawn.spawntime = static_cast<uint32_t>(spawntime);
				} else {
					spawn.spawntime = DEFAULT_SPAWNTIME;
				}

				int raceid;
				if (spawnElement->QueryIntAttribute("raceid", &raceid) == tinyxml2::XML_SUCCESS) {
					spawn.raceid = static_cast<uint32_t>(raceid);
				}

				const char* isBossStr = spawnElement->Attribute("isboss");
				if (isBossStr && std::string(isBossStr) == "true") {
					spawn.isBoss = true;
				}

				int bossid;
				if (spawnElement->QueryIntAttribute("bossid", &bossid) == tinyxml2::XML_SUCCESS) {
					spawn.bossId = static_cast<uint32_t>(bossid);
				}

				group.spawns.push_back(spawn);
				totalMonsters++;
			}

			if (!group.spawns.empty()) {
				m_spawnGroups.push_back(group);
			}
		}

		m_grouped = true;

		spdlog::info("[MonstersExtractor] Loaded {} spawn groups ({} monsters) from: {}",
					 m_spawnGroups.size(), totalMonsters, filepath);
		return true;
	} catch (const std::exception& e) {
		spdlog::error("[MonstersExtractor] Failed to load: {}", e.what());
		return false;
	}
}

} // namespace ttrace::extractor
