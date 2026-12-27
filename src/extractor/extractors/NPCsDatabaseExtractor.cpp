#include "extractor/extractors/NPCsDatabaseExtractor.hpp"

#include <cmath>
#include <set>
#include <spdlog/spdlog.h>
#include <tinyxml2.h>
#include <unordered_set>

#include "utils/StringUtils.hpp"

namespace ttrace::extractor {

void NPCsDatabaseExtractor::registerNPC(const Creature& creature) {
	if (creature.type != CreatureType::NPC) {
		return;
	}

	if (creature.name.empty()) {
		return;
	}

	// Verificar se ja temos um NPC com mesmo nome e posicao de spawn
	// Isto previne entradas de spawn duplicadas quando NPCs respawnam com novos IDs
	for (const auto* existing : m_npcs) {
		if (existing->name == creature.name && existing->spawnPosition.x == creature.spawnPosition.x &&
		    existing->spawnPosition.y == creature.spawnPosition.y &&
		    existing->spawnPosition.z == creature.spawnPosition.z) {
			// Ja registrado este ponto de spawn, pular
			return;
		}
	}

	m_npcs.push_back(&creature);
	m_grouped = false;
}

void NPCsDatabaseExtractor::groupNPCsByProximity() {
	if (m_grouped || m_npcs.empty()) {
		return;
	}

	m_spawnGroups.clear();

	// Rastrear nomes unicos de NPCs para evitar duplicatas ao usar posicoes de assets
	std::unordered_set<std::string> processedNames;

	// Primeiro, tentar obter posicoes dos dados de asset se disponiveis
	if (m_assetProvider && m_assetProvider->hasMapData()) {
		spdlog::info("[NPCsExtractor] Using NPC positions from asset data (map.dat)");

		// Coletar nomes unicos de NPCs da gravacao
		for (const auto* npc : m_npcs) {
			processedNames.insert(npc->name);
		}

		// Para cada nome unico de NPC, obter posicoes dos dados de asset
		for (const auto& npcName : processedNames) {
			auto assetNPCs = m_assetProvider->getAllNPCsByName(npcName);

			if (!assetNPCs.empty()) {
				// Usar posicoes dos dados de asset
				for (const auto& assetNPC : assetNPCs) {
					// Criar um grupo de spawn para cada NPC do asset
					NPCSpawnGroup group;
					group.centerx = assetNPC.x;
					group.centery = assetNPC.y;
					group.centerz = assetNPC.z;
					group.radius = DEFAULT_RADIUS;

					NPCSpawn spawn;
					spawn.name = assetNPC.name;
					spawn.x = assetNPC.x;
					spawn.y = assetNPC.y;
					spawn.z = assetNPC.z;
					spawn.spawntime = DEFAULT_SPAWNTIME;
					spawn.direction = 0;  // Direcao padrao (asset nao possui esta informacao)
					spawn.fromAsset = true;

					group.spawns.push_back(spawn);
					m_spawnGroups.push_back(group);
				}
			} else {
				// Fallback para posicao da gravacao para NPCs nao encontrados nos dados de asset (usar spawn position)
				for (const auto* npc : m_npcs) {
					if (npc->name == npcName) {
						NPCSpawnGroup group;
						group.centerx = npc->spawnPosition.x;
						group.centery = npc->spawnPosition.y;
						group.centerz = npc->spawnPosition.z;
						group.radius = DEFAULT_RADIUS;

						NPCSpawn spawn;
						spawn.name = npc->name;
						spawn.x = npc->spawnPosition.x;
						spawn.y = npc->spawnPosition.y;
						spawn.z = npc->spawnPosition.z;
						spawn.spawntime = DEFAULT_SPAWNTIME;
						spawn.direction = npc->direction;
						spawn.fromAsset = false;

						group.spawns.push_back(spawn);
						m_spawnGroups.push_back(group);
						break;  // Usar apenas primeira ocorrencia quando sem dados de asset
					}
				}
			}
		}

		m_grouped = true;
		spdlog::info("[NPCsExtractor] Created {} spawn groups from asset data", m_spawnGroups.size());
		return;
	}

	// Fallback: Agrupar NPCs por proximidade (comportamento original)
	spdlog::info("[NPCsExtractor] No asset data available, using positions from recording");

	// Conjunto de NPCs ja agrupados
	std::set<const Creature*> grouped;

	for (const auto* npc : m_npcs) {
		if (grouped.find(npc) != grouped.end()) {
			continue;  // Ja agrupado
		}

		// Criar novo grupo
		NPCSpawnGroup group;
		std::vector<const Creature*> groupMembers;
		groupMembers.push_back(npc);
		grouped.insert(npc);

		// Encontrar todos os NPCs proximos (usar spawn position)
		for (const auto* other : m_npcs) {
			if (grouped.find(other) != grouped.end()) {
				continue;
			}

			// Calcular distancia usando spawn position (posicao inicial)
			int32_t dx = npc->spawnPosition.x - other->spawnPosition.x;
			int32_t dy = npc->spawnPosition.y - other->spawnPosition.y;
			int32_t dz = npc->spawnPosition.z - other->spawnPosition.z;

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
			NPCSpawn spawn;
			spawn.name = member->name;
			spawn.x = member->spawnPosition.x - group.centerx;
			spawn.y = member->spawnPosition.y - group.centery;
			spawn.z = member->spawnPosition.z - group.centerz;
			spawn.spawntime = DEFAULT_SPAWNTIME;
			spawn.direction = member->direction;  // 0=Norte, 1=Leste, 2=Sul, 3=Oeste
			spawn.fromAsset = false;

			group.spawns.push_back(spawn);
		}

		m_spawnGroups.push_back(group);
	}

	m_grouped = true;
	spdlog::info("[NPCsExtractor] Grouped {} NPCs into {} spawn groups", m_npcs.size(), m_spawnGroups.size());
}

size_t NPCsDatabaseExtractor::getSpawnGroupCount() const {
	return m_spawnGroups.size();
}

bool NPCsDatabaseExtractor::exportToCrystalXml(const std::string& filepath) {
	try {
		// Agrupar NPCs antes de exportar
		groupNPCsByProximity();

		std::ofstream file(filepath);
		if (!file) {
			spdlog::error("[NPCsExtractor] Failed to open file: {}", filepath);
			return false;
		}

		// Cabecalho
		file << "<?xml version=\"1.0\"?>\n";
		file << "<npcs>\n";

		// Escrever cada grupo
		for (const auto& group : m_spawnGroups) {
			file << "\t<npc centerx=\"" << group.centerx << "\" centery=\"" << group.centery << "\" centerz=\""
			     << group.centerz << "\" radius=\"" << group.radius << "\">\n";

			// Escrever cada spawn no grupo
			for (const auto& spawn : group.spawns) {
				// Ao usar posicoes de assets, spawn.x/y/z sao posicoes absolutas
				// e precisamos gerar deslocamentos relativos (que sao 0 para grupos de NPC unico)
				int32_t offsetX = spawn.fromAsset ? 0 : spawn.x;
				int32_t offsetY = spawn.fromAsset ? 0 : spawn.y;
				int32_t offsetZ = spawn.fromAsset ? 0 : spawn.z;

				file << "\t\t<npc name=\"" << ttrace::utils::strings::xmlEscape(spawn.name) << "\" x=\"" << offsetX << "\" y=\""
				     << offsetY << "\" z=\"" << offsetZ << "\" spawntime=\"" << spawn.spawntime << "\"";

				// Adicionar atributo direction se presente (opcional no formato Crystal Server)
				if (spawn.direction != 0) {
					file << " direction=\"" << static_cast<int>(spawn.direction) << "\"";
				}

				file << "/>\n";
			}

			file << "\t</npc>\n";
		}

		file << "</npcs>\n";
		file.close();

		spdlog::info("[NPCsExtractor] Exported {} spawn groups ({} NPCs) to: {}", m_spawnGroups.size(), m_npcs.size(),
		             filepath);
		return true;
	} catch (const std::exception& e) {
		spdlog::error("[NPCsExtractor] Failed to export: {}", e.what());
		return false;
	}
}

bool NPCsDatabaseExtractor::loadFromCrystalXml(const std::string& filepath) {
	try {
		spdlog::info("[NPCsExtractor] Loading NPCs from: {}", filepath);

		tinyxml2::XMLDocument doc;
		if (doc.LoadFile(filepath.c_str()) != tinyxml2::XML_SUCCESS) {
			spdlog::warn("[NPCsExtractor] Failed to open file: {} (error: {})", filepath,
			             doc.ErrorStr() ? doc.ErrorStr() : "unknown");
			return false;
		}

		// Encontrar elemento raiz <npcs>
		tinyxml2::XMLElement* root = doc.FirstChildElement("npcs");
		if (!root) {
			spdlog::warn("[NPCsExtractor] No <npcs> root element found in: {}", filepath);
			return false;
		}

		m_spawnGroups.clear();
		size_t totalNPCs = 0;

		// Fazer parse de todos os grupos de NPCs
		for (tinyxml2::XMLElement* groupElement = root->FirstChildElement("npc"); groupElement != nullptr;
		     groupElement = groupElement->NextSiblingElement("npc")) {
			NPCSpawnGroup group;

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

			// Fazer parse de todos os spawns de NPCs neste grupo
			for (tinyxml2::XMLElement* spawnElement = groupElement->FirstChildElement("npc"); spawnElement != nullptr;
			     spawnElement = spawnElement->NextSiblingElement("npc")) {
				NPCSpawn spawn;

				// Obter nome do NPC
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
					z = group.centerz;
				}

				// Para NPCs, o formato XML usa deslocamentos a partir do centro
				spawn.x = static_cast<int32_t>(x);
				spawn.y = static_cast<int32_t>(y);
				spawn.z = static_cast<int32_t>(z);

				// Obter atributos opcionais
				int spawntime;
				if (spawnElement->QueryIntAttribute("spawntime", &spawntime) == tinyxml2::XML_SUCCESS) {
					spawn.spawntime = static_cast<uint32_t>(spawntime);
				} else {
					spawn.spawntime = DEFAULT_SPAWNTIME;
				}

				int direction;
				if (spawnElement->QueryIntAttribute("direction", &direction) == tinyxml2::XML_SUCCESS) {
					spawn.direction = static_cast<uint8_t>(direction);
				} else {
					spawn.direction = 0;  // Padrao: Norte
				}

				spawn.fromAsset = false;

				group.spawns.push_back(spawn);
				totalNPCs++;
			}

			if (!group.spawns.empty()) {
				m_spawnGroups.push_back(group);
			}
		}

		m_grouped = true;

		spdlog::info("[NPCsExtractor] Loaded {} spawn groups ({} NPCs) from: {}", m_spawnGroups.size(), totalNPCs,
		             filepath);
		return true;
	} catch (const std::exception& e) {
		spdlog::error("[NPCsExtractor] Failed to load: {}", e.what());
		return false;
	}
}

}  // namespace ttrace::extractor
