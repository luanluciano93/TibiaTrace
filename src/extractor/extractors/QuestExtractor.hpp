#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ttrace::extractor {

struct QuestMission {
	uint16_t missionId = 0;
	std::string name;
	std::string description;
};

struct QuestEntry {
	uint16_t questId = 0;
	std::string name;
	bool completed = false;
	std::vector<QuestMission> missions;
};

class QuestExtractor {
public:
	QuestExtractor() = default;

	// Chamado por SERVER_QUEST_LIST - registra quests com nome e status
	void registerQuestList(uint16_t questId, const std::string& name, bool completed);

	// Chamado por SERVER_QUEST_LINE - registra missoes de uma quest
	void registerQuestMissions(uint16_t questId, const std::vector<QuestMission>& missions);

	// Chamado por SERVER_QUEST_TRACKER - registra quest+missao do tracker
	void registerTrackedQuest(uint16_t questId, const std::string& questName, uint16_t missionId,
	                          const std::string& missionName, const std::string& missionDesc);

	// Exporta para XML
	bool exportToXml(const std::string& filepath);

	// Importa XML existente (merge)
	bool loadFromXml(const std::string& filepath);

	// Estatisticas
	size_t getQuestCount() const { return m_quests.size(); }

	size_t getTotalMissionCount() const;

private:
	std::map<uint16_t, QuestEntry> m_quests;  // questId -> QuestEntry
};

}  // namespace ttrace::extractor
