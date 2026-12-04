#pragma once

#include <chrono>
#include <cstdint>
#include <map>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace ttrace::web {

// ============================================================================
// Structs de captura por pacote (thread-local, acumulados durante parsing)
// ============================================================================

struct CapturedExpEvent {
	uint64_t rawExp = 0;
	uint64_t finalExp = 0;
};

struct CapturedKillEvent {
	std::string monsterName;
	std::vector<uint16_t> lootItemIds;
};

struct CapturedImpactEvent {
	uint8_t analyzerType = 0;  // 1=dealt, 2=received
	uint32_t amount = 0;
	uint8_t effect = 0;
	std::string target;
};

struct CapturedSupplyEvent {
	uint16_t itemId = 0;
	std::string itemName;
};

struct CapturedLootEvent {
	uint16_t itemId = 0;
	std::string itemName;
};

struct CapturedPartyAnalyzerEvent {
	uint32_t startTime = 0;
	uint32_t leaderId = 0;
	uint8_t lootType = 0;

	struct Member {
		uint32_t memberId = 0;
		std::string name;
		bool isOnline = false;
		uint64_t lootPrice = 0;
		uint64_t supplyPrice = 0;
		uint64_t damage = 0;
		uint64_t healing = 0;
	};

	std::vector<Member> members;
};

struct CapturedBestiaryEvent {
	uint16_t raceId = 0;
	std::string monsterName;
	uint32_t killCount = 0;
	uint16_t firstUnlock = 0;
	uint16_t secondUnlock = 0;
	uint16_t lastUnlock = 0;
	uint8_t status = 0;  // 0-3 progress
	bool isBoss = false;
};

struct CapturedPreyEvent {
	uint8_t slotId = 0;       // 0-2
	uint8_t state = 0;        // 0=locked,1=inactive,2=active,3-6=selection
	std::string monsterName;  // so quando state==2 (active)
	uint8_t bonusType = 0;
	uint16_t bonusValue = 0;
	uint8_t bonusGrade = 0;
	uint16_t timeLeft = 0;  // minutos
};

struct CapturedMarketEvent {
	uint8_t type = 0;  // 1=browse item, 2=own offers, 3=own history
	uint16_t itemId = 0;
	std::string itemName;
	uint32_t buyOfferCount = 0;
	uint32_t sellOfferCount = 0;
	uint64_t bestBuyPrice = 0;
	uint64_t bestSellPrice = 0;
};

// ============================================================================
// Buffers thread-local de captura
// ============================================================================

inline thread_local std::vector<CapturedExpEvent> g_capturedExpEvents;
inline thread_local std::vector<CapturedKillEvent> g_capturedKillEvents;
inline thread_local std::vector<CapturedImpactEvent> g_capturedImpactEvents;
inline thread_local std::vector<CapturedSupplyEvent> g_capturedSupplyEvents;
inline thread_local std::vector<CapturedLootEvent> g_capturedLootEvents;
inline thread_local std::vector<CapturedPartyAnalyzerEvent> g_capturedPartyEvents;
inline thread_local std::vector<CapturedBestiaryEvent> g_capturedBestiaryEvents;
inline thread_local std::vector<CapturedPreyEvent> g_capturedPreyEvents;
inline thread_local std::vector<CapturedMarketEvent> g_capturedMarketEvents;

// ============================================================================
// Funcoes de captura (chamadas pelos parsers)
// ============================================================================

inline void captureExpEvent(uint64_t rawExp, uint64_t finalExp) {
	g_capturedExpEvents.push_back({rawExp, finalExp});
}

inline void captureKillEvent(const std::string& monsterName, const std::vector<uint16_t>& lootItemIds) {
	g_capturedKillEvents.push_back({monsterName, lootItemIds});
}

inline void captureImpactEvent(uint8_t analyzerType, uint32_t amount, uint8_t effect, const std::string& target = "") {
	g_capturedImpactEvents.push_back({analyzerType, amount, effect, target});
}

inline void captureSupplyEvent(uint16_t itemId, const std::string& itemName) {
	g_capturedSupplyEvents.push_back({itemId, itemName});
}

inline void captureLootEvent(uint16_t itemId, const std::string& itemName) {
	g_capturedLootEvents.push_back({itemId, itemName});
}

inline void capturePartyAnalyzerEvent(const CapturedPartyAnalyzerEvent& event) {
	g_capturedPartyEvents.push_back(event);
}

inline void captureBestiaryEvent(const CapturedBestiaryEvent& event) {
	g_capturedBestiaryEvents.push_back(event);
}

inline void capturePreyEvent(const CapturedPreyEvent& event) {
	g_capturedPreyEvents.push_back(event);
}

inline void captureMarketEvent(const CapturedMarketEvent& event) {
	g_capturedMarketEvents.push_back(event);
}

/// Limpa todos os buffers de captura de tracker
inline void clearTrackerCaptures() {
	g_capturedExpEvents.clear();
	g_capturedKillEvents.clear();
	g_capturedImpactEvents.clear();
	g_capturedSupplyEvents.clear();
	g_capturedLootEvents.clear();
	g_capturedPartyEvents.clear();
	g_capturedBestiaryEvents.clear();
	g_capturedPreyEvents.clear();
	g_capturedMarketEvents.clear();
}

// ============================================================================
// Estado agregado dos trackers (mantido pelo WebServer)
// ============================================================================

struct TrackerState {
	// XP Tracker
	uint64_t totalRawExp = 0;
	uint64_t totalFinalExp = 0;
	uint64_t expEventCount = 0;
	std::chrono::steady_clock::time_point firstExpTime{};
	std::chrono::steady_clock::time_point lastExpTime{};

	// Kill Tracker: nome -> contagem
	std::map<std::string, uint32_t> monsterKills;

	// Impact Tracker
	uint64_t totalDamageDealt = 0;
	uint64_t totalDamageReceived = 0;
	uint32_t damageDealtEvents = 0;
	uint32_t damageReceivedEvents = 0;

	// Supply e Loot Tracker
	struct ItemEntry {
		uint16_t itemId = 0;
		std::string name;
		uint32_t count = 0;
	};

	std::map<uint16_t, ItemEntry> suppliesUsed;
	std::map<uint16_t, ItemEntry> itemsLooted;

	// Party Hunt Analyzer (ultimo snapshot completo do servidor)
	CapturedPartyAnalyzerEvent lastPartyData;
	bool hasPartyData = false;

	// Bestiary Tracker: raceId -> entry
	struct BestiaryEntry {
		uint16_t raceId = 0;
		std::string monsterName;
		uint32_t killCount = 0;
		uint16_t firstUnlock = 0;
		uint16_t secondUnlock = 0;
		uint16_t lastUnlock = 0;
		uint8_t status = 0;
		bool isBoss = false;
	};

	std::map<uint16_t, BestiaryEntry> bestiaryEntries;

	// Prey Tracker: slotId -> slot
	struct PreySlot {
		uint8_t slotId = 0;
		uint8_t state = 0;
		std::string monsterName;
		uint8_t bonusType = 0;
		uint16_t bonusValue = 0;
		uint8_t bonusGrade = 0;
		uint16_t timeLeft = 0;
	};

	std::map<uint8_t, PreySlot> preySlots;

	// Market Tracker: itemId -> ultima consulta
	struct MarketOffer {
		uint16_t itemId = 0;
		std::string itemName;
		uint64_t bestBuyPrice = 0;
		uint64_t bestSellPrice = 0;
		uint32_t buyOfferCount = 0;
		uint32_t sellOfferCount = 0;
	};

	std::map<uint16_t, MarketOffer> marketOffers;

	/// Serializa para JSON
	nlohmann::json toJson() const {
		nlohmann::json j;

		// XP
		j["xp"]["totalRawExp"] = totalRawExp;
		j["xp"]["totalFinalExp"] = totalFinalExp;
		j["xp"]["eventCount"] = expEventCount;

		double xpPerHour = 0;
		if (expEventCount > 0 && firstExpTime != std::chrono::steady_clock::time_point{}) {
			auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(lastExpTime - firstExpTime).count();
			if (elapsed > 0) {
				xpPerHour = static_cast<double>(totalFinalExp) / static_cast<double>(elapsed) * 3600.0;
			}
		}
		j["xp"]["xpPerHour"] = static_cast<uint64_t>(xpPerHour);

		// Kills
		j["kills"] = nlohmann::json::array();
		for (const auto& [name, count] : monsterKills) {
			j["kills"].push_back({{"name", name}, {"count", count}});
		}

		// Impact
		j["impact"]["damageDealt"] = totalDamageDealt;
		j["impact"]["damageReceived"] = totalDamageReceived;
		j["impact"]["damageDealtEvents"] = damageDealtEvents;
		j["impact"]["damageReceivedEvents"] = damageReceivedEvents;

		// Supplies
		j["supplies"] = nlohmann::json::array();
		for (const auto& [id, entry] : suppliesUsed) {
			j["supplies"].push_back({{"itemId", entry.itemId}, {"name", entry.name}, {"count", entry.count}});
		}

		// Loot
		j["loot"] = nlohmann::json::array();
		for (const auto& [id, entry] : itemsLooted) {
			j["loot"].push_back({{"itemId", entry.itemId}, {"name", entry.name}, {"count", entry.count}});
		}

		// Party
		if (hasPartyData) {
			nlohmann::json pj;
			pj["startTime"] = lastPartyData.startTime;
			pj["leaderId"] = lastPartyData.leaderId;
			pj["lootType"] = lastPartyData.lootType;
			pj["members"] = nlohmann::json::array();
			for (const auto& m : lastPartyData.members) {
				pj["members"].push_back({{"memberId", m.memberId},
				                         {"name", m.name},
				                         {"isOnline", m.isOnline},
				                         {"lootPrice", m.lootPrice},
				                         {"supplyPrice", m.supplyPrice},
				                         {"damage", m.damage},
				                         {"healing", m.healing}});
			}
			j["party"] = pj;
		} else {
			j["party"] = nullptr;
		}

		// Bestiary
		j["bestiary"] = nlohmann::json::array();
		for (const auto& [id, entry] : bestiaryEntries) {
			j["bestiary"].push_back({{"raceId", entry.raceId},
			                         {"name", entry.monsterName},
			                         {"killCount", entry.killCount},
			                         {"firstUnlock", entry.firstUnlock},
			                         {"secondUnlock", entry.secondUnlock},
			                         {"lastUnlock", entry.lastUnlock},
			                         {"status", entry.status},
			                         {"isBoss", entry.isBoss}});
		}

		// Prey
		j["prey"] = nlohmann::json::array();
		for (const auto& [id, slot] : preySlots) {
			j["prey"].push_back({{"slotId", slot.slotId},
			                     {"state", slot.state},
			                     {"monsterName", slot.monsterName},
			                     {"bonusType", slot.bonusType},
			                     {"bonusValue", slot.bonusValue},
			                     {"bonusGrade", slot.bonusGrade},
			                     {"timeLeft", slot.timeLeft}});
		}

		// Market
		j["market"] = nlohmann::json::array();
		for (const auto& [id, offer] : marketOffers) {
			j["market"].push_back({{"itemId", offer.itemId},
			                       {"name", offer.itemName},
			                       {"bestBuyPrice", offer.bestBuyPrice},
			                       {"bestSellPrice", offer.bestSellPrice},
			                       {"buyOfferCount", offer.buyOfferCount},
			                       {"sellOfferCount", offer.sellOfferCount}});
		}

		return j;
	}

	/// Reseta todo o estado
	void reset() { *this = TrackerState{}; }
};

}  // namespace ttrace::web
