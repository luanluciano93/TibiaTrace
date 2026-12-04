#include "extractor/assets/AssetDataProvider.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <spdlog/spdlog.h>

#include "map.pb.h"
#include "staticdata.pb.h"

namespace ttrace::extractor {

std::string AssetDataProvider::normalizeName(const std::string& name) {
	std::string normalized;
	normalized.reserve(name.size());
	for (char c : name) {
		normalized += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return normalized;
}

bool AssetDataProvider::loadMapData(const std::string& mapFilePath) {
	std::fstream fileStream(mapFilePath, std::ios::in | std::ios::binary);
	if (!fileStream.is_open()) {
		spdlog::warn("[AssetDataProvider] Failed to open map file: {}", mapFilePath);
		return false;
	}

	tibia::protobuf::map::Map mapData;
	if (!mapData.ParseFromIstream(&fileStream)) {
		spdlog::error("[AssetDataProvider] Failed to parse map file: {}", mapFilePath);
		return false;
	}
	fileStream.close();

	// Carrega posicoes de NPCs
	m_npcs.clear();
	for (int i = 0; i < mapData.npcs_size(); ++i) {
		const auto& npc = mapData.npcs(i);

		NPCAssetData data;
		if (npc.has_name()) {
			data.name = npc.name();
		}
		if (npc.has_tile_coordinate()) {
			const auto& coord = npc.tile_coordinate();
			data.x = coord.x();
			data.y = coord.y();
			data.z = coord.z();
		}
		if (npc.has_subarea_id()) {
			data.subareaId = npc.subarea_id();
		}

		if (!data.name.empty()) {
			std::string normalizedName = normalizeName(data.name);
			m_npcs.emplace(normalizedName, data);
		}
	}

	m_mapDataLoaded = true;
	spdlog::info("[AssetDataProvider] Loaded {} NPC positions from map data", m_npcs.size());
	return true;
}

bool AssetDataProvider::loadStaticData(const std::string& staticDataFilePath) {
	std::fstream fileStream(staticDataFilePath, std::ios::in | std::ios::binary);
	if (!fileStream.is_open()) {
		spdlog::warn("[AssetDataProvider] Failed to open staticdata file: {}", staticDataFilePath);
		return false;
	}

	tibia::protobuf::staticdata::StaticData staticData;
	if (!staticData.ParseFromIstream(&fileStream)) {
		spdlog::error("[AssetDataProvider] Failed to parse staticdata file: {}", staticDataFilePath);
		return false;
	}
	fileStream.close();

	// Carrega dados de monstros
	m_monsters.clear();
	m_monstersByRaceId.clear();
	for (int i = 0; i < staticData.monster_size(); ++i) {
		const auto& monster = staticData.monster(i);

		MonsterAssetData data;
		if (monster.has_raceid()) {
			data.raceid = monster.raceid();
		}
		if (monster.has_name()) {
			data.name = monster.name();
		}
		if (monster.has_appearance_type()) {
			const auto& app = monster.appearance_type();
			if (app.has_outfittype())
				data.looktype = app.outfittype();
			if (app.has_outfitaddon())
				data.lookaddon = app.outfitaddon();
			if (app.has_itemtype())
				data.lookitem = app.itemtype();
			if (app.has_colors()) {
				const auto& colors = app.colors();
				if (colors.has_lookhead())
					data.lookhead = colors.lookhead();
				if (colors.has_lookbody())
					data.lookbody = colors.lookbody();
				if (colors.has_looklegs())
					data.looklegs = colors.looklegs();
				if (colors.has_lookfeet())
					data.lookfeet = colors.lookfeet();
			}
		}

		if (!data.name.empty()) {
			std::string normalizedName = normalizeName(data.name);
			m_monsters[normalizedName] = data;
			// Tambem indexa por raceid para consultas reversas
			if (data.raceid > 0) {
				m_monstersByRaceId[data.raceid] = data.name;
			}
		}
	}

	// Carrega dados de bosses
	m_bosses.clear();
	for (int i = 0; i < staticData.boss_size(); ++i) {
		const auto& boss = staticData.boss(i);

		BossAssetData data;
		if (boss.has_id()) {
			data.id = boss.id();
		}
		if (boss.has_name()) {
			data.name = boss.name();
		}
		if (boss.has_appearance_type()) {
			const auto& app = boss.appearance_type();
			if (app.has_outfittype())
				data.looktype = app.outfittype();
			if (app.has_outfitaddon())
				data.lookaddon = app.outfitaddon();
			if (app.has_itemtype())
				data.lookitem = app.itemtype();
			if (app.has_colors()) {
				const auto& colors = app.colors();
				if (colors.has_lookhead())
					data.lookhead = colors.lookhead();
				if (colors.has_lookbody())
					data.lookbody = colors.lookbody();
				if (colors.has_looklegs())
					data.looklegs = colors.looklegs();
				if (colors.has_lookfeet())
					data.lookfeet = colors.lookfeet();
			}
		}

		if (!data.name.empty()) {
			std::string normalizedName = normalizeName(data.name);
			m_bosses[normalizedName] = data;
		}
	}

	m_staticDataLoaded = true;
	spdlog::info("[AssetDataProvider] Loaded {} monsters and {} bosses from static data", m_monsters.size(),
	             m_bosses.size());

	// Registra alguns nomes de monstros de exemplo para depuracao
	if (spdlog::get_level() <= spdlog::level::debug) {
		int sampleCount = 0;
		for (const auto& [normalizedName, data] : m_monsters) {
			if (sampleCount++ >= 5)
				break;
			spdlog::debug("[AssetDataProvider] Sample monster: '{}' (normalized: '{}') -> raceid={}", data.name,
			              normalizedName, data.raceid);
		}
	}

	return true;
}

std::optional<NPCAssetData> AssetDataProvider::getNPCByName(const std::string& name) const {
	std::string normalizedName = normalizeName(name);
	auto it = m_npcs.find(normalizedName);
	if (it != m_npcs.end()) {
		return it->second;
	}
	return std::nullopt;
}

std::vector<NPCAssetData> AssetDataProvider::getAllNPCsByName(const std::string& name) const {
	std::vector<NPCAssetData> result;
	std::string normalizedName = normalizeName(name);
	auto range = m_npcs.equal_range(normalizedName);
	for (auto it = range.first; it != range.second; ++it) {
		result.push_back(it->second);
	}
	return result;
}

std::optional<MonsterAssetData> AssetDataProvider::getMonsterByName(const std::string& name) const {
	std::string normalizedName = normalizeName(name);
	auto it = m_monsters.find(normalizedName);
	if (it != m_monsters.end()) {
		return it->second;
	}
	return std::nullopt;
}

std::optional<uint32_t> AssetDataProvider::getMonsterRaceIdByName(const std::string& name) const {
	auto monster = getMonsterByName(name);
	if (monster) {
		if (monster->raceid > 0) {
			return monster->raceid;
		} else {
			spdlog::debug("[AssetDataProvider] Monster '{}' found but has raceid=0", name);
		}
	} else {
		spdlog::debug("[AssetDataProvider] Monster '{}' not found in staticdata (normalized: '{}')", name,
		              normalizeName(name));
	}
	return std::nullopt;
}

std::string AssetDataProvider::getMonsterNameByRaceId(uint32_t raceId) const {
	auto it = m_monstersByRaceId.find(raceId);
	if (it != m_monstersByRaceId.end()) {
		return it->second;
	}
	return "";
}

std::optional<BossAssetData> AssetDataProvider::getBossByName(const std::string& name) const {
	std::string normalizedName = normalizeName(name);
	auto it = m_bosses.find(normalizedName);
	if (it != m_bosses.end()) {
		return it->second;
	}
	return std::nullopt;
}

std::optional<uint32_t> AssetDataProvider::getBossIdByName(const std::string& name) const {
	auto boss = getBossByName(name);
	if (boss) {
		return boss->id;
	}
	return std::nullopt;
}

bool AssetDataProvider::isBoss(const std::string& name) const {
	std::string normalizedName = normalizeName(name);
	return m_bosses.find(normalizedName) != m_bosses.end();
}

}  // namespace ttrace::extractor
