#include "extractor/extractors/QuestExtractor.hpp"

#include <fstream>
#include <spdlog/spdlog.h>
#include <tinyxml2.h>

#include "utils/StringUtils.hpp"

namespace ttrace::extractor {

void QuestExtractor::registerQuestList(uint16_t questId, const std::string& name, bool completed) {
	auto& quest = m_quests[questId];
	quest.questId = questId;
	quest.name = name;
	quest.completed = completed;
}

void QuestExtractor::registerQuestMissions(uint16_t questId, const std::vector<QuestMission>& missions) {
	auto& quest = m_quests[questId];
	quest.questId = questId;

	for (const auto& mission : missions) {
		bool found = false;
		for (auto& existing : quest.missions) {
			if (existing.missionId == mission.missionId) {
				existing.name = mission.name;
				existing.description = mission.description;
				found = true;
				break;
			}
		}
		if (!found) {
			quest.missions.push_back(mission);
		}
	}
}

void QuestExtractor::registerTrackedQuest(uint16_t questId, const std::string& questName, uint16_t missionId,
                                          const std::string& missionName, const std::string& missionDesc) {
	auto& quest = m_quests[questId];
	quest.questId = questId;
	if (!questName.empty()) {
		quest.name = questName;
	}

	bool found = false;
	for (auto& existing : quest.missions) {
		if (existing.missionId == missionId) {
			existing.name = missionName;
			existing.description = missionDesc;
			found = true;
			break;
		}
	}
	if (!found) {
		quest.missions.push_back({missionId, missionName, missionDesc});
	}
}

size_t QuestExtractor::getTotalMissionCount() const {
	size_t total = 0;
	for (const auto& [id, quest] : m_quests) {
		total += quest.missions.size();
	}
	return total;
}

bool QuestExtractor::exportToXml(const std::string& filepath) {
	try {
		std::ofstream file(filepath);
		if (!file) {
			spdlog::error("[QuestExtractor] Failed to open file: {}", filepath);
			return false;
		}

		file << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
		file << "<quests>\n";

		for (const auto& [id, quest] : m_quests) {
			file << "\t<quest id=\"" << quest.questId << "\" name=\"" << ttrace::utils::strings::xmlEscape(quest.name)
			     << "\" completed=\"" << (quest.completed ? "true" : "false") << "\"";

			if (quest.missions.empty()) {
				file << "/>\n";
			} else {
				file << ">\n";
				for (const auto& mission : quest.missions) {
					file << "\t\t<mission id=\"" << mission.missionId << "\" name=\""
					     << ttrace::utils::strings::xmlEscape(mission.name) << "\">\n";
					file << "\t\t\t<description>" << ttrace::utils::strings::xmlEscape(mission.description) << "</description>\n";
					file << "\t\t</mission>\n";
				}
				file << "\t</quest>\n";
			}
		}

		file << "</quests>\n";
		file.close();

		spdlog::info("[QuestExtractor] Exported {} quests ({} missions) to: {}", m_quests.size(), getTotalMissionCount(),
		             filepath);
		return true;
	} catch (const std::exception& e) {
		spdlog::error("[QuestExtractor] Failed to export: {}", e.what());
		return false;
	}
}

bool QuestExtractor::loadFromXml(const std::string& filepath) {
	try {
		spdlog::info("[QuestExtractor] Loading quests from: {}", filepath);

		tinyxml2::XMLDocument doc;
		if (doc.LoadFile(filepath.c_str()) != tinyxml2::XML_SUCCESS) {
			spdlog::warn("[QuestExtractor] Failed to open file: {} (error: {})", filepath,
			             doc.ErrorStr() ? doc.ErrorStr() : "unknown");
			return false;
		}

		tinyxml2::XMLElement* root = doc.FirstChildElement("quests");
		if (!root) {
			spdlog::warn("[QuestExtractor] No <quests> root element found in: {}", filepath);
			return false;
		}

		size_t loadedQuests = 0;
		size_t loadedMissions = 0;

		for (tinyxml2::XMLElement* questElem = root->FirstChildElement("quest"); questElem != nullptr;
		     questElem = questElem->NextSiblingElement("quest")) {
			int questId = 0;
			if (questElem->QueryIntAttribute("id", &questId) != tinyxml2::XML_SUCCESS) {
				continue;
			}

			const char* name = questElem->Attribute("name");
			const char* completedStr = questElem->Attribute("completed");
			bool completed = completedStr && std::string(completedStr) == "true";

			auto& quest = m_quests[static_cast<uint16_t>(questId)];
			quest.questId = static_cast<uint16_t>(questId);
			if (name) {
				quest.name = name;
			}
			quest.completed = completed;
			++loadedQuests;

			for (tinyxml2::XMLElement* missionElem = questElem->FirstChildElement("mission"); missionElem != nullptr;
			     missionElem = missionElem->NextSiblingElement("mission")) {
				int missionId = 0;
				if (missionElem->QueryIntAttribute("id", &missionId) != tinyxml2::XML_SUCCESS) {
					continue;
				}

				const char* missionName = missionElem->Attribute("name");

				std::string desc;
				tinyxml2::XMLElement* descElem = missionElem->FirstChildElement("description");
				if (descElem && descElem->GetText()) {
					desc = descElem->GetText();
				}

				bool found = false;
				for (auto& existing : quest.missions) {
					if (existing.missionId == static_cast<uint16_t>(missionId)) {
						if (missionName)
							existing.name = missionName;
						if (!desc.empty())
							existing.description = desc;
						found = true;
						break;
					}
				}
				if (!found) {
					QuestMission mission;
					mission.missionId = static_cast<uint16_t>(missionId);
					if (missionName)
						mission.name = missionName;
					mission.description = desc;
					quest.missions.push_back(mission);
					++loadedMissions;
				}
			}
		}

		spdlog::info("[QuestExtractor] Loaded {} quests ({} missions) from: {}", loadedQuests, loadedMissions, filepath);
		return true;
	} catch (const std::exception& e) {
		spdlog::error("[QuestExtractor] Failed to load: {}", e.what());
		return false;
	}
}

}  // namespace ttrace::extractor
