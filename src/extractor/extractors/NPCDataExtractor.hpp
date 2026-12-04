#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "extractor/creatures/Creature.hpp"

namespace ttrace::extractor {

/**
 * Estrutura para armazenar dados unicos de NPCs extraidos dos pacotes.
 * Nota: Apenas dados disponiveis nos pacotes de rede sao capturados.
 * Dialogos/keywords e outros comportamentos de NPCs nao podem ser extraidos
 * dos pacotes e precisam ser preenchidos manualmente.
 */
struct NPCData {
	std::string name;

	// Dados de outfit (disponiveis nos pacotes)
	uint16_t lookType = 0;
	uint16_t lookTypeEx = 0;  // ID do item quando usa item como outfit
	uint8_t lookHead = 0;
	uint8_t lookBody = 0;
	uint8_t lookLegs = 0;
	uint8_t lookFeet = 0;
	uint8_t lookAddons = 0;
	uint16_t lookMount = 0;
	uint8_t lookMountHead = 0;
	uint8_t lookMountBody = 0;
	uint8_t lookMountLegs = 0;
	uint8_t lookMountFeet = 0;

	// Direcao que o NPC estava virado
	uint8_t direction = 0;  // 0=Norte, 1=Leste, 2=Sul, 3=Oeste

	// Tipo de balao de fala (0=Nenhum, 1=Normal, 2=Comercio, 3=Quest, 4=QuestTrader, 5=Viajante, 7=Hireling)
	uint8_t speechBubble = 0;

	// Informacoes de luz
	uint8_t lightLevel = 0;  // Intensidade da luz (0-255)
	uint8_t lightColor = 0;  // Cor da luz

	// Estatisticas
	uint16_t speed = 200;

	// Informacoes de posicao (para referencia)
	int32_t firstSeenX = 0;
	int32_t firstSeenY = 0;
	int32_t firstSeenZ = 0;

	// Contagem de vezes que este NPC foi visto (para estatisticas)
	uint32_t seenCount = 0;

	// Vozes (falas aleatorias dos pacotes SERVER_TALK)
	std::vector<std::string> voices;
};

/**
 * Extrai dados unicos de NPCs para gerar arquivos Lua/XML de NPCs.
 * Agrupa NPCs por nome e coleta os dados mais completos disponiveis.
 */
class NPCDataExtractor {
public:
	NPCDataExtractor() = default;

	// Registra um NPC a partir dos dados de criatura capturados
	void registerNPC(const Creature& creature);

	// Registra uma voz/fala do pacote SERVER_TALK
	// speakerName: nome do NPC falando
	// text: o texto da fala
	void registerVoice(const std::string& speakerName, const std::string& text);

	// Exportar para arquivos Lua individuais (formato NPC do servidor Canary)
	// Cria um arquivo por NPC no diretorio especificado
	bool exportToLuaFiles(const std::string& directory);

	// Estatisticas
	size_t getUniqueNPCCount() const { return m_npcs.size(); }

	// Obter todos os NPCs unicos
	const std::map<std::string, NPCData>& getNPCs() const { return m_npcs; }

private:
	// Mapa de nome do NPC (minusculo) -> NPCData
	std::map<std::string, NPCData> m_npcs;
};

}  // namespace ttrace::extractor
