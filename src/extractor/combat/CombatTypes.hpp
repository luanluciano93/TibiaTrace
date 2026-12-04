#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ttrace::extractor::combat {

/**
 * Tipos de elementos de combate correspondentes aos tipos de dano do Tibia
 * Baseado nas constantes COMBAT_* do servidor Canary
 */
enum class CombatType : uint8_t {
	PHYSICAL = 0,      // Dano fisico (corpo a corpo, distancia)
	ENERGY = 1,        // Dano de energia (azul/roxo)
	EARTH = 2,         // Dano de terra/veneno (verde)
	FIRE = 3,          // Dano de fogo (laranja/vermelho)
	UNDEFINED = 4,     // Dano indefinido/sem tipo
	LIFEDRAIN = 5,     // Drenar vida (vermelho)
	MANADRAIN = 6,     // Drenar mana (azul)
	HEALING = 7,       // Cura (roxo/azul)
	DROWN = 8,         // Dano de afogamento
	ICE = 9,           // Dano de gelo (azul claro)
	HOLY = 10,         // Dano sagrado (amarelo)
	DEATH = 11,        // Dano de morte/maldicao (roxo escuro)
	NONE = 255         // Sem tipo de dano
};

/**
 * Tipos de formato de area de efeito
 * Define o padrao do efeito de ataque/magia
 */
enum class AreaType : uint8_t {
	SINGLE_TARGET = 0,    // Alvo unico (1x1)
	BEAM = 1,             // Feixe em linha (1xN)
	WAVE = 2,             // Onda (3xN ou dispersao horizontal similar)
	SQUARE = 3,           // Area quadrada (NxN)
	CIRCLE = 4,           // Area circular
	CROSS = 5,            // Padrao de cruz (+)
	DIAGONAL = 6,         // Cruz diagonal (padrao X)
	CONE = 7,             // Formato de cone
	RING = 8,             // Anel ao redor do conjurador (formato rosquinha)
	CUSTOM = 255          // Padrao personalizado
};

/**
 * Tipo de alvo de ataque/magia
 */
enum class TargetType : uint8_t {
	SELF = 0,             // Conjura em si mesmo
	SINGLE = 1,           // Alvo unico (precisa de alvo)
	AREA = 2,             // Efeito de area (baseado no chao)
	DIRECTION = 3         // Direcional (feixe, onda, cone)
};

/**
 * Informacoes de calculo de dano
 */
struct DamageInfo {
	int32_t minDamage = 0;        // Dano minimo
	int32_t maxDamage = 0;        // Dano maximo
	CombatType combatType = CombatType::PHYSICAL;

	// Suporte a formula (opcional, para calculos complexos)
	bool useFormula = false;       // Se true, usa formula ao inves de min/max
	double formulaA = 0.0;         // Formula: -((level * a) + (magicLevel * b)) +/- random(0, c)
	double formulaB = 0.0;
	double formulaC = 0.0;
};

/**
 * Definicao de area de efeito
 */
struct AreaInfo {
	AreaType type = AreaType::SINGLE_TARGET;
	uint8_t range = 1;             // Alcance em SQMs (para BEAM, CONE, etc.)
	uint8_t radius = 0;            // Raio para CIRCLE, SQUARE, RING
	uint8_t width = 1;             // Largura para WAVE, BEAM

	// Para padroes personalizados (representacao em matriz)
	// 1 = afetado, 0 = nao afetado, 2 = centro
	std::vector<std::vector<uint8_t>> customPattern;
};

/**
 * Condicao/Efeito aplicado por magia (veneno, queimadura, etc.)
 */
struct ConditionInfo {
	std::string conditionType;     // "poison", "fire", "energy", "bleed", "paralyze", etc.
	uint32_t duration = 0;         // Duracao em milissegundos
	int32_t tickDamage = 0;        // Dano por tick (para DoTs)
	uint32_t tickInterval = 0;     // Intervalo entre ticks em milissegundos
};

/**
 * Definicao completa de ataque/magia
 */
struct SpellData {
	std::string name;              // Nome da magia/ataque (ex.: "melee", "fireball", "explosion")

	// Temporizacao
	uint32_t interval = 2000;      // Tempo de recarga em milissegundos
	uint8_t chance = 100;          // Chance de conjurar (0-100)

	// Dano
	DamageInfo damage;

	// Area
	AreaInfo area;
	TargetType targetType = TargetType::SINGLE;

	// Alcance
	uint8_t range = 1;             // Alcance maximo em SQMs (0 = corpo a corpo/somente si mesmo)

	// Condicoes
	std::vector<ConditionInfo> conditions;

	// Flags de combate
	bool needTarget = true;        // Requer um alvo
	bool needDirection = false;    // Requer direcao (para feixes, ondas)
	bool blockable = true;         // Pode ser bloqueado por paredes/obstaculos
	bool aggressive = true;        // Conta como acao agressiva

	// Visual/Audio
	uint16_t shootEffect = 0;      // ID do efeito de projetil/distancia
	uint16_t areaEffect = 0;       // ID do efeito magico de area
	uint16_t impactEffect = 0;     // ID do efeito de impacto
	uint16_t soundEffect = 0;      // ID do efeito sonoro

	// Propriedades especiais
	bool isMelee = false;          // E um ataque corpo a corpo
	bool isDistance = false;       // E um ataque a distancia
	bool isSpell = false;          // E uma magia
	bool isSupport = false;        // E uma magia de suporte (cura, buff, etc.)
};

/**
 * Funcoes auxiliares para converter enums em strings
 */
inline std::string combatTypeToString(CombatType type) {
	switch (type) {
		case CombatType::PHYSICAL: return "COMBAT_PHYSICALDAMAGE";
		case CombatType::ENERGY: return "COMBAT_ENERGYDAMAGE";
		case CombatType::EARTH: return "COMBAT_EARTHDAMAGE";
		case CombatType::FIRE: return "COMBAT_FIREDAMAGE";
		case CombatType::UNDEFINED: return "COMBAT_UNDEFINEDDAMAGE";
		case CombatType::LIFEDRAIN: return "COMBAT_LIFEDRAIN";
		case CombatType::MANADRAIN: return "COMBAT_MANADRAIN";
		case CombatType::HEALING: return "COMBAT_HEALING";
		case CombatType::DROWN: return "COMBAT_DROWNDAMAGE";
		case CombatType::ICE: return "COMBAT_ICEDAMAGE";
		case CombatType::HOLY: return "COMBAT_HOLYDAMAGE";
		case CombatType::DEATH: return "COMBAT_DEATHDAMAGE";
		case CombatType::NONE: return "COMBAT_NONE";
		default: return "COMBAT_PHYSICALDAMAGE";
	}
}

inline std::string areaTypeToString(AreaType type) {
	switch (type) {
		case AreaType::SINGLE_TARGET: return "single";
		case AreaType::BEAM: return "beam";
		case AreaType::WAVE: return "wave";
		case AreaType::SQUARE: return "square";
		case AreaType::CIRCLE: return "circle";
		case AreaType::CROSS: return "cross";
		case AreaType::DIAGONAL: return "diagonal";
		case AreaType::CONE: return "cone";
		case AreaType::RING: return "ring";
		case AreaType::CUSTOM: return "custom";
		default: return "single";
	}
}

inline std::string targetTypeToString(TargetType type) {
	switch (type) {
		case TargetType::SELF: return "self";
		case TargetType::SINGLE: return "single";
		case TargetType::AREA: return "area";
		case TargetType::DIRECTION: return "direction";
		default: return "single";
	}
}

} // namespace ttrace::extractor::combat
