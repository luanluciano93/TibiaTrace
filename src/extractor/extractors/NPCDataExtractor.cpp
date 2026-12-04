#include "extractor/extractors/NPCDataExtractor.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <spdlog/spdlog.h>

#include "utils/StringUtils.hpp"

namespace ttrace::extractor {

void NPCDataExtractor::registerNPC(const Creature& creature) {
	if (creature.type != CreatureType::NPC) {
		return;
	}

	if (creature.name.empty()) {
		return;
	}

	// Usar nome em minusculo como chave para agrupamento
	std::string key = ttrace::utils::strings::toLower(creature.name);

	auto it = m_npcs.find(key);
	if (it == m_npcs.end()) {
		// Novo NPC - adicionar ao mapa
		NPCData data;
		data.name = creature.name;  // Manter maiusculas originais para exibicao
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
		data.direction = creature.direction;
		data.speechBubble = creature.speechBubble;
		data.lightLevel = creature.lightLevel;
		data.lightColor = creature.lightColor;
		data.speed = creature.speed;
		data.firstSeenX = creature.position.x;
		data.firstSeenY = creature.position.y;
		data.firstSeenZ = creature.position.z;
		data.seenCount = 1;

		m_npcs[key] = data;
	} else {
		// NPC existente - atualizar se temos dados melhores
		NPCData& data = it->second;
		data.seenCount++;

		// Atualizar outfit se atual esta vazio mas novo tem dados
		if (data.lookType == 0 && data.lookTypeEx == 0 && creature.outfit.hasOutfit()) {
			data.lookType = creature.outfit.lookType;
			data.lookTypeEx = creature.outfit.lookTypeEx;
			data.lookHead = creature.outfit.lookHead;
			data.lookBody = creature.outfit.lookBody;
			data.lookLegs = creature.outfit.lookLegs;
			data.lookFeet = creature.outfit.lookFeet;
			data.lookAddons = creature.outfit.lookAddons;
		}

		// Atualizar luz se atual esta vazia mas nova tem dados
		if (data.lightLevel == 0 && creature.lightLevel != 0) {
			data.lightLevel = creature.lightLevel;
			data.lightColor = creature.lightColor;
		}

		// Atualizar speechBubble se atual e 0 mas novo tem dados
		if (data.speechBubble == 0 && creature.speechBubble != 0) {
			data.speechBubble = creature.speechBubble;
		}

		// Atualizar direcao se atual e 0 mas nova tem dados
		if (data.direction == 0 && creature.direction != 0) {
			data.direction = creature.direction;
		}
	}
}

void NPCDataExtractor::registerVoice(const std::string& speakerName, const std::string& text) {
	if (speakerName.empty() || text.empty()) {
		return;
	}

	// Usar nome em minusculo como chave para agrupamento
	std::string key = ttrace::utils::strings::toLower(speakerName);

	auto it = m_npcs.find(key);
	if (it == m_npcs.end()) {
		// NPC ainda nao visto - criar entrada apenas com a voz
		NPCData data;
		data.name = speakerName;
		data.voices.push_back(text);
		m_npcs[key] = data;
		spdlog::debug("[NPCDataExtractor] New NPC from voice: '{}' - '{}'", speakerName, text.substr(0, 50));
	} else {
		// NPC existente - adicionar voz se ainda nao presente
		NPCData& data = it->second;

		// Verificar se esta voz ja esta registrada (evitar duplicatas)
		auto voiceIt = std::find(data.voices.begin(), data.voices.end(), text);
		if (voiceIt == data.voices.end()) {
			data.voices.push_back(text);
			spdlog::debug("[NPCDataExtractor] Added voice to '{}': '{}'", speakerName, text.substr(0, 50));
		}
	}
}

bool NPCDataExtractor::exportToLuaFiles(const std::string& directory) {
	try {
		// Criar o diretorio se nao existir
		std::error_code ec;
		std::filesystem::create_directories(directory, ec);
		if (ec) {
			spdlog::error("[NPCDataExtractor] Failed to create directory: {} - {}", directory, ec.message());
			return false;
		}

		size_t exportedCount = 0;

		for (const auto& [key, npc] : m_npcs) {
			// Criar nome de arquivo a partir do nome do NPC (minusculo, espacos para underscores)
			std::string filename = npc.name;
			std::transform(filename.begin(), filename.end(), filename.begin(),
			               [](unsigned char c) { return std::tolower(c); });
			std::replace(filename.begin(), filename.end(), ' ', '_');
			// Remover caracteres nao-alfanumericos exceto underscores
			filename.erase(std::remove_if(filename.begin(), filename.end(),
			                              [](unsigned char c) { return !std::isalnum(c) && c != '_'; }),
			               filename.end());

			std::string filepath = directory + "/" + filename + ".lua";

			std::ofstream file(filepath);
			if (!file) {
				spdlog::error("[NPCDataExtractor] Failed to open file: {}", filepath);
				continue;
			}

			file << "local internalNpcName = \"" << npc.name << "\"\n";
			file << "local npcType = Game.createNpcType(internalNpcName)\n";
			file << "local npcConfig = {}\n\n";

			file << "npcConfig.name = internalNpcName\n";
			file << "npcConfig.description = internalNpcName\n\n";

			file << "npcConfig.health = 100\n";
			file << "npcConfig.maxHealth = npcConfig.health\n";
			file << "-- npcConfig.walkInterval = 2000  -- TODO\n";
			file << "-- npcConfig.walkRadius = 2  -- TODO\n\n";

			// Aparencia
			file << "npcConfig.outfit = {\n";
			if (npc.lookTypeEx != 0) {
				// Outfit de item (sprite e um item, nao um outfit de criatura)
				file << "\tlookTypeEx = " << npc.lookTypeEx << ",\n";
			} else {
				file << "\tlookType = " << npc.lookType << ",\n";
				file << "\tlookHead = " << static_cast<int>(npc.lookHead) << ",\n";
				file << "\tlookBody = " << static_cast<int>(npc.lookBody) << ",\n";
				file << "\tlookLegs = " << static_cast<int>(npc.lookLegs) << ",\n";
				file << "\tlookFeet = " << static_cast<int>(npc.lookFeet) << ",\n";
				file << "\tlookAddons = " << static_cast<int>(npc.lookAddons) << ",\n";
			}
			file << "}\n\n";

			// Flags (sinalizadores)
			file << "npcConfig.flags = {\n";
			file << "\tfloorchange = false,\n";
			file << "}\n\n";

			// Tipo de balao de fala
			file << "npcConfig.speechBubble = " << static_cast<int>(npc.speechBubble) << "\n\n";

			// Luz
			file << "npcConfig.light = {\n";
			file << "\tlevel = " << static_cast<int>(npc.lightLevel) << ",\n";
			file << "\tcolor = " << static_cast<int>(npc.lightColor) << ",\n";
			file << "}\n\n";

			// Vozes
			file << "npcConfig.voices = {\n";
			file << "\tinterval = 15000,\n";
			file << "\tchance = 50,\n";
			if (!npc.voices.empty()) {
				for (const auto& voice : npc.voices) {
					// Escapar aspas no texto da voz
					std::string escapedVoice = voice;
					size_t pos = 0;
					while ((pos = escapedVoice.find('"', pos)) != std::string::npos) {
						escapedVoice.replace(pos, 1, "\\\"");
						pos += 2;
					}
					file << "\t{ text = \"" << escapedVoice << "\" },\n";
				}
			} else {
				file << "\t-- TODO: Add voices\n";
			}
			file << "}\n\n";

			// Handlers padrao de NPC
			file << "local keywordHandler = KeywordHandler:new()\n";
			file << "local npcHandler = NpcHandler:new(keywordHandler)\n\n";

			file << "npcType.onThink = function(npc, interval)\n";
			file << "\tnpcHandler:onThink(npc, interval)\n";
			file << "end\n\n";

			file << "npcType.onAppear = function(npc, creature)\n";
			file << "\tnpcHandler:onAppear(npc, creature)\n";
			file << "end\n\n";

			file << "npcType.onDisappear = function(npc, creature)\n";
			file << "\tnpcHandler:onDisappear(npc, creature)\n";
			file << "end\n\n";

			file << "npcType.onMove = function(npc, creature, fromPosition, toPosition)\n";
			file << "\tnpcHandler:onMove(npc, creature, fromPosition, toPosition)\n";
			file << "end\n\n";

			file << "npcType.onSay = function(npc, creature, type, message)\n";
			file << "\tnpcHandler:onSay(npc, creature, type, message)\n";
			file << "end\n\n";

			file << "npcType.onCloseChannel = function(npc, creature)\n";
			file << "\tnpcHandler:onCloseChannel(npc, creature)\n";
			file << "end\n\n";

			// Palavras-chave
			file << "-- TODO: Add keywords\n";
			file
			    << "-- keywordHandler:addKeyword({ \"name\" }, StdModule.say, { npcHandler = npcHandler, text = \"My name is "
			    << npc.name << ".\" })\n";
			file << "-- keywordHandler:addKeyword({ \"job\" }, StdModule.say, { npcHandler = npcHandler, text = \"\" })  -- "
			        "TODO\n";
			file << "-- keywordHandler:addKeyword({ \"help\" }, StdModule.say, { npcHandler = npcHandler, text = \"\" })  -- "
			        "TODO\n\n";

			// Mensagens
			file << "-- npcHandler:setMessage(MESSAGE_GREET, \"Hello there, |PLAYERNAME|!\")  -- TODO\n";
			file << "-- npcHandler:setMessage(MESSAGE_FAREWELL, \"Goodbye!\")  -- TODO\n";
			file << "-- npcHandler:setMessage(MESSAGE_WALKAWAY, \"Goodbye!\")  -- TODO\n\n";

			file << "npcHandler:addModule(FocusModule:new(), npcConfig.name, true, true, true)\n\n";

			file << "npcType:register(npcConfig)\n";

			file.close();
			exportedCount++;
		}

		spdlog::info("[NPCDataExtractor] Exported {} NPC files to: {}", exportedCount, directory);
		return exportedCount > 0 || m_npcs.empty();
	} catch (const std::exception& e) {
		spdlog::error("[NPCDataExtractor] Failed to export: {}", e.what());
		return false;
	}
}

}  // namespace ttrace::extractor
