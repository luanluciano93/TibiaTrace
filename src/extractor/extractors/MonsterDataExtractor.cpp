#include "extractor/extractors/MonsterDataExtractor.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <spdlog/spdlog.h>

#include "extractor/combat/CombatUtils.hpp"
#include "extractor/extractors/CreatureSoundMapper.hpp"
#include "protocol/items/ItemDatabase.hpp"
#include "utils/StringUtils.hpp"

namespace ttrace::extractor {

namespace {
/**
 * Funcao auxiliar para exportar padrao de area para formato Lua
 */
std::string exportAreaPattern(const combat::AreaInfo& area) {
	if (area.customPattern.empty()) {
		return "nil";
	}

	std::string result = "{\n";
	for (const auto& row : area.customPattern) {
		result += "\t\t\t";
		for (size_t i = 0; i < row.size(); ++i) {
			result += std::to_string(row[i]);
			if (i < row.size() - 1)
				result += ", ";
		}
		result += ",\n";
	}
	result += "\t\t}";
	return result;
}

/**
 * Funcao auxiliar para exportar um unico feitico/ataque para formato Lua
 */
void exportSpellToLua(std::ofstream& file, const combat::SpellData& spell, bool isFirst) {
	using namespace combat;

	if (!isFirst)
		file << ",\n";

	file << "\t{\n";
	file << "\t\tname = \"" << spell.name << "\",\n";

	// Temporizacao
	file << "\t\tinterval = " << spell.interval << ",\n";
	file << "\t\tchance = " << static_cast<int>(spell.chance) << ",\n";

	// Dano
	if (spell.isMelee) {
		// Corpo a corpo usa atributos de skill e ataque
		file << "\t\tskill = " << spell.damage.minDamage << ",\n";
		file << "\t\tattack = " << spell.damage.maxDamage << ",\n";
	} else {
		// Feiticos usam dano min/max
		file << "\t\tminDamage = " << spell.damage.minDamage << ",\n";
		file << "\t\tmaxDamage = " << spell.damage.maxDamage << ",\n";
	}

	// Tipo de combate
	file << "\t\tcombatType = " << combatTypeToString(spell.damage.combatType) << ",\n";

	// Alcance
	if (spell.range > 1) {
		file << "\t\trange = " << static_cast<int>(spell.range) << ",\n";
	}

	// Tipo de alvo
	if (spell.targetType != TargetType::SINGLE) {
		file << "\t\ttargetType = \"" << targetTypeToString(spell.targetType) << "\",\n";
	}

	// Area de efeito
	if (spell.area.type != AreaType::SINGLE_TARGET) {
		file << "\t\tareaType = \"" << areaTypeToString(spell.area.type) << "\",\n";
		if (spell.area.radius > 0) {
			file << "\t\tradius = " << static_cast<int>(spell.area.radius) << ",\n";
		}
		if (!spell.area.customPattern.empty()) {
			file << "\t\tarea = " << exportAreaPattern(spell.area) << ",\n";
		}
	}

	// Efeitos
	if (spell.shootEffect > 0) {
		file << "\t\tshootEffect = " << spell.shootEffect << ",\n";
	}
	if (spell.areaEffect > 0) {
		file << "\t\tareaEffect = " << spell.areaEffect << ",\n";
	}
	if (spell.impactEffect > 0) {
		file << "\t\timpactEffect = " << spell.impactEffect << ",\n";
	}

	// Condicoes
	if (!spell.conditions.empty()) {
		file << "\t\tconditions = {\n";
		for (size_t i = 0; i < spell.conditions.size(); ++i) {
			const auto& cond = spell.conditions[i];
			file << "\t\t\t{\n";
			file << "\t\t\t\ttype = \"" << cond.conditionType << "\",\n";
			file << "\t\t\t\tduration = " << cond.duration << ",\n";
			if (cond.tickDamage != 0) {
				file << "\t\t\t\ttickDamage = " << cond.tickDamage << ",\n";
			}
			if (cond.tickInterval != 0) {
				file << "\t\t\t\ttickInterval = " << cond.tickInterval << ",\n";
			}
			file << "\t\t\t}";
			if (i < spell.conditions.size() - 1)
				file << ",";
			file << "\n";
		}
		file << "\t\t},\n";
	}

	// Sinalizadores
	if (spell.needDirection) {
		file << "\t\tneedDirection = true,\n";
	}
	if (!spell.blockable) {
		file << "\t\tblockable = false,\n";
	}

	file << "\t}";
}
}  // anonymous namespace

void MonsterDataExtractor::registerMonster(const Creature& creature) {
	if (creature.type != CreatureType::Monster) {
		return;
	}

	if (creature.name.empty()) {
		return;
	}

	// Usar nome em minusculas como chave para agrupamento
	std::string key = ttrace::utils::strings::toLower(creature.name);

	auto it = m_monsters.find(key);
	if (it == m_monsters.end()) {
		// Novo monstro - adicionar ao mapa
		MonsterData data;
		data.name = creature.name;  // Manter maiusculas/minusculas originais para exibicao
		data.lookType = creature.outfit.lookType;
		data.lookTypeEx = creature.outfit.lookTypeEx;
		data.lookHead = creature.outfit.lookHead;
		data.lookBody = creature.outfit.lookBody;
		data.lookLegs = creature.outfit.lookLegs;
		data.lookFeet = creature.outfit.lookFeet;
		data.lookAddons = creature.outfit.lookAddons;
		data.lookMount = creature.outfit.lookMount;
		data.lookMountHead = creature.outfit.lookMountHead;
		data.lookMountBody = creature.outfit.lookMountBody;
		data.lookMountLegs = creature.outfit.lookMountLegs;
		data.lookMountFeet = creature.outfit.lookMountFeet;
		data.health = creature.health;
		data.speed = creature.speed;
		data.lightLevel = creature.lightLevel;
		data.lightColor = creature.lightColor;
		data.firstSeenX = creature.position.x;
		data.firstSeenY = creature.position.y;
		data.firstSeenZ = creature.position.z;
		data.isUnpassable = creature.isUnpassable;
		data.seenCount = 1;

		// Obter raceid e info de boss dos dados de assets
		if (m_assetProvider && m_assetProvider->hasStaticData()) {
			// Verificar se e um boss
			if (m_assetProvider->isBoss(creature.name)) {
				data.isBoss = true;
				auto bossId = m_assetProvider->getBossIdByName(creature.name);
				if (bossId) {
					data.bossId = *bossId;
				}
			}

			// Obter raceid do monstro
			auto raceId = m_assetProvider->getMonsterRaceIdByName(creature.name);
			if (raceId) {
				data.raceid = *raceId;
			}
		}

		m_monsters[key] = data;
	} else {
		// Monstro existente - atualizar se temos dados melhores
		MonsterData& data = it->second;
		data.seenCount++;

		// Atualizar velocidade se temos um valor mais alto (pode estar com haste)
		// Mantemos a velocidade menor como base
		if (creature.speed > 0 && (data.speed == 0 || creature.speed < data.speed)) {
			data.speed = creature.speed;
		}

		// Atualizar vida se vemos uma % maior (significa que vimos com vida mais cheia)
		if (creature.health > data.health) {
			data.health = creature.health;
		}

		// Atualizar luz se temos dados e o atual esta vazio
		if (data.lightLevel == 0 && creature.lightLevel != 0) {
			data.lightLevel = creature.lightLevel;
			data.lightColor = creature.lightColor;
		}

		// Atualizar outfit se o atual esta vazio mas o novo tem dados
		if (data.lookType == 0 && data.lookTypeEx == 0 && creature.outfit.hasOutfit()) {
			data.lookType = creature.outfit.lookType;
			data.lookTypeEx = creature.outfit.lookTypeEx;
			data.lookHead = creature.outfit.lookHead;
			data.lookBody = creature.outfit.lookBody;
			data.lookLegs = creature.outfit.lookLegs;
			data.lookFeet = creature.outfit.lookFeet;
			data.lookAddons = creature.outfit.lookAddons;
		}

		// Atualizar raceid e info de boss se ainda nao definidos
		if (data.raceid == 0 && m_assetProvider && m_assetProvider->hasStaticData()) {
			// Verificar se e um boss
			if (!data.isBoss && m_assetProvider->isBoss(creature.name)) {
				data.isBoss = true;
				auto bossId = m_assetProvider->getBossIdByName(creature.name);
				if (bossId) {
					data.bossId = *bossId;
				}
			}

			// Obter raceid do monstro
			auto raceId = m_assetProvider->getMonsterRaceIdByName(creature.name);
			if (raceId) {
				data.raceid = *raceId;
			}
		}
	}
}

void MonsterDataExtractor::registerLoot(const std::string& monsterName, uint16_t lookType, uint16_t lookTypeEx,
                                        const std::vector<std::pair<uint16_t, uint8_t>>& items) {
	if (monsterName.empty()) {
		return;
	}

	// Usar nome em minusculas como chave para agrupamento
	std::string key = ttrace::utils::strings::toLower(monsterName);

	auto it = m_monsters.find(key);
	if (it == m_monsters.end()) {
		// Monstro ainda nao visto - criar entrada a partir dos dados do KillTracker
		MonsterData data;
		data.name = monsterName;
		data.lookType = lookType;
		data.lookTypeEx = lookTypeEx;
		data.killCount = 1;

		// Obter raceid e info de boss dos dados de assets
		if (m_assetProvider && m_assetProvider->hasStaticData()) {
			// Verificar se e um boss
			if (m_assetProvider->isBoss(monsterName)) {
				data.isBoss = true;
				auto bossId = m_assetProvider->getBossIdByName(monsterName);
				if (bossId) {
					data.bossId = *bossId;
				}
			}

			// Obter raceid do monstro
			auto raceId = m_assetProvider->getMonsterRaceIdByName(monsterName);
			if (raceId) {
				data.raceid = *raceId;
			}
		}

		// Adicionar itens de loot
		for (const auto& [itemId, count] : items) {
			LootItem lootItem;
			lootItem.itemId = itemId;
			lootItem.count = count;
			lootItem.dropCount = 1;
			data.loot[itemId] = lootItem;
		}

		m_monsters[key] = data;
		spdlog::debug("[MonsterDataExtractor] New monster from KillTracker: '{}' with {} loot items", monsterName,
		              items.size());
	} else {
		// Monstro existente - atualizar dados de loot
		MonsterData& data = it->second;
		data.killCount++;

		// Atualizar outfit se nao tinhamos
		if (data.lookType == 0 && data.lookTypeEx == 0) {
			if (lookType != 0) {
				data.lookType = lookType;
			}
			if (lookTypeEx != 0) {
				data.lookTypeEx = lookTypeEx;
			}
		}

		// Atualizar raceid e info de boss se ainda nao definidos
		if (data.raceid == 0 && m_assetProvider && m_assetProvider->hasStaticData()) {
			// Verificar se e um boss
			if (!data.isBoss && m_assetProvider->isBoss(monsterName)) {
				data.isBoss = true;
				auto bossId = m_assetProvider->getBossIdByName(monsterName);
				if (bossId) {
					data.bossId = *bossId;
				}
			}

			// Obter raceid do monstro
			auto raceId = m_assetProvider->getMonsterRaceIdByName(monsterName);
			if (raceId) {
				data.raceid = *raceId;
			}
		}

		// Atualizar itens de loot
		for (const auto& [itemId, count] : items) {
			auto lootIt = data.loot.find(itemId);
			if (lootIt == data.loot.end()) {
				// Novo item de loot
				LootItem lootItem;
				lootItem.itemId = itemId;
				lootItem.count = count;
				lootItem.dropCount = 1;
				data.loot[itemId] = lootItem;
			} else {
				// Item existente - atualizar contagem e contagem de drops
				lootIt->second.dropCount++;
				// Manter contagem maxima vista
				if (count > lootIt->second.count) {
					lootIt->second.count = count;
				}
			}
		}

		spdlog::debug("[MonsterDataExtractor] Updated loot for '{}': {} total kills, {} unique items", monsterName,
		              data.killCount, data.loot.size());
	}
}

bool MonsterDataExtractor::exportToLuaFiles(const std::string& directory) {
	try {
		// Criar o diretorio se nao existir
		std::error_code ec;
		std::filesystem::create_directories(directory, ec);
		if (ec) {
			spdlog::error("[MonsterDataExtractor] Failed to create directory: {} - {}", directory, ec.message());
			return false;
		}

		size_t exportedCount = 0;

		for (const auto& [key, monster] : m_monsters) {
			// Criar nome de arquivo a partir do nome do monstro (minusculas, espacos para underscores)
			std::string filename = monster.name;
			std::transform(filename.begin(), filename.end(), filename.begin(),
			               [](unsigned char c) { return std::tolower(c); });
			std::replace(filename.begin(), filename.end(), ' ', '_');
			// Remover quaisquer caracteres nao alfanumericos exceto underscores
			filename.erase(std::remove_if(filename.begin(), filename.end(),
			                              [](unsigned char c) { return !std::isalnum(c) && c != '_'; }),
			               filename.end());

			std::string filepath = directory + "/" + filename + ".lua";

			std::ofstream file(filepath);
			if (!file) {
				spdlog::error("[MonsterDataExtractor] Failed to open file: {}", filepath);
				continue;
			}

			file << "local mType = Game.createMonsterType(\"" << monster.name << "\")\n";
			file << "local monster = {}\n\n";

			file << "monster.description = \"" << monster.name << "\"\n";

			// Incluir raceid OU bosstiary (bosses usam bossRaceId, nao raceid)
			if (monster.isBoss && monster.bossId > 0) {
				// Boss usa estrutura bosstiary ao inves de raceid
				file << "monster.bosstiary = {\n";
				file << "\tbossRaceId = " << monster.bossId << ",\n";
				file << "\t-- bossRace = RARITY_BANE,  -- TODO: RARITY_BANE, RARITY_ARCHFOE, RARITY_NEMESIS\n";
				file << "}\n";
			} else if (monster.raceid > 0) {
				// Monstro regular usa raceid
				file << "monster.raceid = " << monster.raceid << "\n";
			} else {
				file << "-- monster.raceid = 0  -- TODO: raceid not found in staticdata.dat\n";
			}

			file << "-- monster.experience = 0  -- TODO\n";

			// Aparencia
			file << "monster.outfit = {\n";
			if (monster.lookTypeEx != 0) {
				// Outfit de item (sprite e um item, nao um outfit de criatura)
				file << "\tlookTypeEx = " << monster.lookTypeEx << ",\n";
			} else {
				file << "\tlookType = " << monster.lookType << ",\n";
				file << "\tlookHead = " << static_cast<int>(monster.lookHead) << ",\n";
				file << "\tlookBody = " << static_cast<int>(monster.lookBody) << ",\n";
				file << "\tlookLegs = " << static_cast<int>(monster.lookLegs) << ",\n";
				file << "\tlookFeet = " << static_cast<int>(monster.lookFeet) << ",\n";
				file << "\tlookAddons = " << static_cast<int>(monster.lookAddons) << ",\n";
				file << "\tlookMount = " << monster.lookMount << ",\n";
			}
			file << "}\n\n";

			// Vida - temos apenas porcentagem, precisa ser estimado
			file << "-- monster.health = 100  -- TODO (max % seen: " << monster.health << "%)\n";
			file << "-- monster.maxHealth = 100  -- TODO\n";
			file << "-- monster.race = \"blood\"  -- TODO (blood, venom, undead, fire, energy)\n";
			file << "-- monster.corpse = 0  -- TODO\n";
			file << "monster.speed = " << monster.speed << "\n";
			file << "-- monster.manaCost = 0  -- TODO\n\n";

			// Mudar alvo
			file << "-- monster.changeTarget = {  -- TODO\n";
			file << "--\tinterval = 4000,\n";
			file << "--\tchance = 10,\n";
			file << "-- }\n\n";

			// Estrategias
			file << "-- monster.strategiesTarget = {  -- TODO\n";
			file << "--\tnearest = 70,\n";
			file << "--\thealth = 20,\n";
			file << "--\tdamage = 10,\n";
			file << "-- }\n\n";

			// Sinalizadores
			file << "monster.flags = {\n";
			file << "\t-- summonable = false,  -- TODO\n";
			file << "\tattackable = true,\n";
			file << "\t-- hostile = true,  -- TODO\n";
			file << "\t-- convinceable = false,  -- TODO\n";
			file << "\t-- pushable = false,  -- TODO\n";
			file << "\t-- rewardBoss = false,  -- TODO\n";
			file << "\t-- illusionable = false,  -- TODO\n";
			file << "\t-- canPushItems = true,  -- TODO\n";
			file << "\t-- canPushCreatures = true,  -- TODO\n";
			file << "\t-- staticAttackChance = 90,  -- TODO\n";
			file << "\t-- targetDistance = 1,  -- TODO\n";
			file << "\t-- runHealth = 0,  -- TODO\n";
			file << "\thealthHidden = false,\n";
			file << "\tisBlockable = " << (monster.isUnpassable ? "true" : "false") << ",\n";
			file << "\t-- canWalkOnEnergy = false,  -- TODO\n";
			file << "\t-- canWalkOnFire = false,  -- TODO\n";
			file << "\t-- canWalkOnPoison = false,  -- TODO\n";
			file << "}\n\n";

			// Luz
			file << "monster.light = {\n";
			file << "\tlevel = " << static_cast<int>(monster.lightLevel) << ",\n";
			file << "\tcolor = " << static_cast<int>(monster.lightColor) << ",\n";
			file << "}\n\n";

			// Vozes
			file << "-- monster.voices = {  -- TODO\n";
			file << "--\tinterval = 5000,\n";
			file << "--\tchance = 10,\n";
			file << "-- }\n\n";

			// Saque
			if (monster.killCount > 0) {
				file << "-- Loot generated based on " << monster.killCount << " kill(s)\n";
			}
			file << "monster.loot = {\n";
			if (!monster.loot.empty()) {
				auto& itemDb = ttrace::protocol::items::ItemDatabase::getInstance();

				for (const auto& [itemId, lootItem] : monster.loot) {
					// Calcular chance estimada (dropCount / killCount * 100000)
					uint32_t estimatedChance = 100000;  // Padrao 100%
					if (monster.killCount > 0) {
						estimatedChance = static_cast<uint32_t>((static_cast<double>(lootItem.dropCount) / monster.killCount) *
						                                        100000);
						if (estimatedChance < 1)
							estimatedChance = 1;
						if (estimatedChance > 100000)
							estimatedChance = 100000;
					}

					// Obter nome do item do banco de dados
					std::string itemName = itemDb.getItemName(lootItem.itemId);

					file << "\t{ name = \"" << itemName << "\", chance = " << estimatedChance;
					if (lootItem.count > 1) {
						file << ", maxCount = " << static_cast<int>(lootItem.count);
					}
					file << " },  -- id: " << lootItem.itemId << "\n";
				}
			} else {
				file << "\t-- TODO: Add loot\n";
			}
			file << "}\n\n";

			// Ataques
			file << "monster.attacks = {\n";
			if (!monster.attacks.empty()) {
				for (size_t i = 0; i < monster.attacks.size(); ++i) {
					exportSpellToLua(file, monster.attacks[i], i == 0);
					file << "\n";
				}
			} else {
				file << "\t-- TODO: Add attacks\n";
				file << "\t-- Example: { name = \"melee\", interval = 2000, chance = 100, skill = 10, attack = 10 },\n";
			}
			file << "}\n\n";

			// Defesas
			file << "-- monster.defenses = {  -- TODO\n";
			file << "--\tdefense = 5,\n";
			file << "--\tarmor = 5,\n";
			file << "--\tmitigation = 0.00,\n";
			file << "-- }\n\n";

			// Elementos
			file << "-- monster.elements = {  -- TODO\n";
			file << "--\t{ type = COMBAT_PHYSICALDAMAGE, percent = 0 },\n";
			file << "--\t{ type = COMBAT_ENERGYDAMAGE, percent = 0 },\n";
			file << "--\t{ type = COMBAT_EARTHDAMAGE, percent = 0 },\n";
			file << "--\t{ type = COMBAT_FIREDAMAGE, percent = 0 },\n";
			file << "--\t{ type = COMBAT_LIFEDRAIN, percent = 0 },\n";
			file << "--\t{ type = COMBAT_MANADRAIN, percent = 0 },\n";
			file << "--\t{ type = COMBAT_DROWNDAMAGE, percent = 0 },\n";
			file << "--\t{ type = COMBAT_ICEDAMAGE, percent = 0 },\n";
			file << "--\t{ type = COMBAT_HOLYDAMAGE, percent = 0 },\n";
			file << "--\t{ type = COMBAT_DEATHDAMAGE, percent = 0 },\n";
			file << "-- }\n\n";

			// Imunidades
			file << "-- monster.immunities = {  -- TODO\n";
			file << "--\t{ type = \"paralyze\", condition = false },\n";
			file << "--\t{ type = \"outfit\", condition = false },\n";
			file << "--\t{ type = \"invisible\", condition = false },\n";
			file << "--\t{ type = \"bleed\", condition = false },\n";
			file << "-- }\n\n";

			// Sons (mapeados a partir do padrao de nome da criatura)
			CreatureSoundInfo soundInfo = CreatureSoundMapper::getSoundByName(monster.name);
			file << "monster.sounds = {\n";
			file << "\t-- Sound category: " << soundInfo.category << "\n";
			file << "\tbark = " << soundInfo.barkSoundId << ",  -- Creature noise (idle/aggro)\n";
			file << "\tdeath = " << soundInfo.deathSoundId << ",  -- Death sound\n";
			file << "\t-- Note: Sound IDs are from ESoundEffectType enum (sounds-common.proto)\n";
			file << "\t-- Bark sounds: 2500-2544, Death sounds: 2600-2644\n";
			file << "}\n\n";

			file << "mType:register(monster)\n";

			file.close();
			exportedCount++;
		}

		spdlog::info("[MonsterDataExtractor] Exported {} monster files to: {}", exportedCount, directory);
		return exportedCount > 0 || m_monsters.empty();
	} catch (const std::exception& e) {
		spdlog::error("[MonsterDataExtractor] Failed to export: {}", e.what());
		return false;
	}
}

}  // namespace ttrace::extractor
