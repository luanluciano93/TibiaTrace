#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "extractor/assets/AssetDataProvider.hpp"
#include "extractor/combat/CombatTypes.hpp"
#include "extractor/creatures/Creature.hpp"

namespace ttrace::extractor {

/**
 * Estrutura para armazenar dados de item de loot de pacotes KillTracker.
 */
struct LootItem {
	uint16_t itemId = 0;
	uint8_t count = 1;
	uint32_t dropCount = 0;  // Quantas vezes este item dropou (para calculo de chance)
};

/**
 * Estrutura para armazenar dados unicos de monstro extraidos de pacotes.
 * Nota: Apenas dados disponiveis em pacotes de rede sao capturados.
 * Campos como experiencia, ataques, etc. nao podem ser extraidos
 * de pacotes e precisam ser preenchidos manualmente.
 */
struct MonsterData {
	std::string name;

	// Dados de outfit (disponiveis nos pacotes)
	uint16_t lookType = 0;
	uint16_t lookTypeEx = 0;  // ID do item quando usando item como outfit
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

	// Estatisticas (parcialmente disponiveis nos pacotes)
	uint16_t health = 100;  // Porcentagem de vida vista (armazenamos o maximo visto, 100 = vida cheia)
	uint16_t speed = 200;   // Velocidade base

	// Info de luz
	uint8_t lightLevel = 0;  // Intensidade da luz (0-255)
	uint8_t lightColor = 0;  // Cor da luz

	// Info de posicao (para referencia)
	int32_t firstSeenX = 0;
	int32_t firstSeenY = 0;
	int32_t firstSeenZ = 0;

	// Passabilidade
	bool isUnpassable = false;

	// Contagem de quantas vezes este monstro foi visto (para estatisticas)
	uint32_t seenCount = 0;

	// Dados de loot (de pacotes KillTracker)
	std::map<uint16_t, LootItem> loot;  // itemId -> LootItem
	uint32_t killCount = 0;             // Total de kills rastreadas (para calculo de chance)

	// Dados estaticos dos assets (staticdata.dat)
	uint32_t raceid = 0;  // ID de raca do monstro
	bool isBoss = false;  // Verdadeiro se esta criatura e um boss
	uint32_t bossId = 0;  // ID do boss (se isBoss for verdadeiro)

	// Dados de combate (ataques e feiticos)
	// Nota: Estes devem ser preenchidos manualmente pois nao podem ser extraidos de pacotes
	std::vector<combat::SpellData> attacks;
};

/**
 * Extrai dados unicos de monstros para gerar arquivos Lua/XML de monstros.
 * Agrupa monstros por nome e coleta os dados mais completos disponiveis.
 */
class MonsterDataExtractor {
public:
	MonsterDataExtractor() = default;

	// Definir o provedor de dados de assets para buscar raceids de monstros e IDs de boss
	void setAssetDataProvider(const AssetDataProvider* provider) { m_assetProvider = provider; }

	// Registra um monstro a partir dos dados de criatura capturados
	void registerMonster(const Creature& creature);

	// Registra loot de pacote KillTracker
	void registerLoot(const std::string& monsterName, uint16_t lookType, uint16_t lookTypeEx,
	                  const std::vector<std::pair<uint16_t, uint8_t>>& items);

	// Exportar para arquivos Lua individuais (formato de monstro do servidor Canary)
	// Cria um arquivo por monstro no diretorio especificado
	bool exportToLuaFiles(const std::string& directory);

	// Estatisticas
	size_t getUniqueMonsterCount() const { return m_monsters.size(); }

	// Obter todos os monstros unicos
	const std::map<std::string, MonsterData>& getMonsters() const { return m_monsters; }

private:
	// Mapa de nome de monstro (minusculo) -> MonsterData
	std::map<std::string, MonsterData> m_monsters;

	// Provedor de dados de assets para buscar raceids e IDs de boss
	const AssetDataProvider* m_assetProvider = nullptr;
};

}  // namespace ttrace::extractor
