#pragma once

#include <cmath>
#include <random>
#include <string>
#include <vector>

#include "CombatTypes.hpp"

namespace ttrace::extractor::combat {

/**
 * Utilitarios de calculo de dano
 */
class DamageCalculator {
public:
	/**
	 * Calcular dano aleatorio entre min e max
	 */
	static int32_t calculateDamage(const DamageInfo& damageInfo) {
		if (damageInfo.useFormula) {
			// Calculo baseado em formula (para magias tipo jogador)
			// -((level * a) + (magicLevel * b)) +/- random(0, c)
			// Para monstros, usamos valores fixos: level=1, magicLevel=1
			double base = -((1.0 * damageInfo.formulaA) + (1.0 * damageInfo.formulaB));
			double randomPart = getRandomDouble(0.0, damageInfo.formulaC);
			return static_cast<int32_t>(base + randomPart);
		} else {
			// Calculo simples de min/max
			return getRandomInt(damageInfo.minDamage, damageInfo.maxDamage);
		}
	}

	/**
	 * Calcular dano medio (util para estatisticas)
	 */
	static int32_t calculateAverageDamage(const DamageInfo& damageInfo) {
		if (damageInfo.useFormula) {
			double base = -((1.0 * damageInfo.formulaA) + (1.0 * damageInfo.formulaB));
			double randomPart = damageInfo.formulaC / 2.0;
			return static_cast<int32_t>(base + randomPart);
		} else {
			return (damageInfo.minDamage + damageInfo.maxDamage) / 2;
		}
	}

private:
	static int32_t getRandomInt(int32_t min, int32_t max) {
		if (min >= max)
			return min;
		static thread_local std::mt19937 gen(std::random_device{}());
		std::uniform_int_distribution<int32_t> dist(min, max);
		return dist(gen);
	}

	static double getRandomDouble(double min, double max) {
		if (min >= max)
			return min;
		static thread_local std::mt19937 gen(std::random_device{}());
		std::uniform_real_distribution<double> dist(min, max);
		return dist(gen);
	}
};

/**
 * Utilitarios geradores de padroes de area
 */
class AreaPatternGenerator {
public:
	/**
	 * Criar padrao de alvo unico (1x1)
	 * Padrao: [2] (somente centro)
	 */
	static std::vector<std::vector<uint8_t>> createSingleTarget() { return {{2}}; }

	/**
	 * Criar padrao de feixe (linha 1xN)
	 * @param range Comprimento do feixe
	 * Exemplo de padrao (range=3): [2][1][1]
	 */
	static std::vector<std::vector<uint8_t>> createBeam(uint8_t range) {
		std::vector<std::vector<uint8_t>> pattern;
		pattern.reserve(range);
		for (auto i = 0; i < range; ++i) {
			pattern.push_back({i == 0 ? uint8_t(2) : uint8_t(1)});
		}
		return pattern;
	}

	/**
	 * Criar padrao de onda (dispersao horizontal 3xN)
	 * @param range Profundidade da onda
	 * Exemplo de padrao (range=2):
	 *   [1][1][1]
	 *   [1][2][1]
	 */
	static std::vector<std::vector<uint8_t>> createWave(uint8_t range) {
		std::vector<std::vector<uint8_t>> pattern;
		for (auto i = 0; i < range; ++i) {
			if (i == 0) {
				pattern.push_back({1, 2, 1});  // Linha central
			} else {
				pattern.push_back({1, 1, 1});  // Outras linhas
			}
		}
		return pattern;
	}

	/**
	 * Criar padrao quadrado (NxN)
	 * @param radius Raio a partir do centro (tamanho total = 2*radius+1)
	 * Exemplo de padrao (radius=1):
	 *   [1][1][1]
	 *   [1][2][1]
	 *   [1][1][1]
	 */
	static std::vector<std::vector<uint8_t>> createSquare(uint8_t radius) {
		uint8_t size = 2 * radius + 1;
		uint8_t center = radius;

		std::vector<std::vector<uint8_t>> pattern(size, std::vector<uint8_t>(size, 1));
		pattern[center][center] = 2;  // Marcar centro

		return pattern;
	}

	/**
	 * Criar padrao circular (area circular aproximada)
	 * @param radius Raio do circulo
	 * Exemplo de padrao (radius=2):
	 *   [0][1][1][1][0]
	 *   [1][1][1][1][1]
	 *   [1][1][2][1][1]
	 *   [1][1][1][1][1]
	 *   [0][1][1][1][0]
	 */
	static std::vector<std::vector<uint8_t>> createCircle(uint8_t radius) {
		uint8_t size = 2 * radius + 1;
		int8_t center = radius;

		std::vector<std::vector<uint8_t>> pattern(size, std::vector<uint8_t>(size, 0));

		for (int8_t y = 0; y < static_cast<int8_t>(size); ++y) {
			for (int8_t x = 0; x < static_cast<int8_t>(size); ++x) {
				int8_t dx = x - center;
				int8_t dy = y - center;
				double distance = std::sqrt(dx * dx + dy * dy);

				if (distance <= radius) {
					pattern[y][x] = (x == center && y == center) ? 2 : 1;
				}
			}
		}

		return pattern;
	}

	/**
	 * Criar padrao de cruz (+)
	 * @param radius Comprimento do braco a partir do centro
	 * Exemplo de padrao (radius=1):
	 *   [0][1][0]
	 *   [1][2][1]
	 *   [0][1][0]
	 */
	static std::vector<std::vector<uint8_t>> createCross(uint8_t radius) {
		uint8_t size = 2 * radius + 1;
		uint8_t center = radius;

		std::vector<std::vector<uint8_t>> pattern(size, std::vector<uint8_t>(size, 0));

		// Linhas horizontal e vertical
		for (auto i = 0; i < size; ++i) {
			pattern[center][i] = 1;  // Horizontal
			pattern[i][center] = 1;  // Vertical
		}
		pattern[center][center] = 2;  // Centro

		return pattern;
	}

	/**
	 * Criar padrao de cruz diagonal (X)
	 * @param radius Comprimento do braco a partir do centro
	 * Exemplo de padrao (radius=1):
	 *   [1][0][1]
	 *   [0][2][0]
	 *   [1][0][1]
	 */
	static std::vector<std::vector<uint8_t>> createDiagonalCross(uint8_t radius) {
		uint8_t size = 2 * radius + 1;
		uint8_t center = radius;

		std::vector<std::vector<uint8_t>> pattern(size, std::vector<uint8_t>(size, 0));

		// Linhas diagonais
		for (auto i = 0; i < size; ++i) {
			pattern[i][i] = 1;             // Superior-esquerdo ao inferior-direito
			pattern[i][size - 1 - i] = 1;  // Superior-direito ao inferior-esquerdo
		}
		pattern[center][center] = 2;  // Centro

		return pattern;
	}

	/**
	 * Criar padrao de cone (area triangular)
	 * @param range Comprimento do cone
	 * Exemplo de padrao (range=3):
	 *   [0][0][1][0][0]
	 *   [0][1][1][1][0]
	 *   [1][1][2][1][1]
	 */
	static std::vector<std::vector<uint8_t>> createCone(uint8_t range) {
		std::vector<std::vector<uint8_t>> pattern;

		for (uint8_t i = 0; i < range; ++i) {
			uint8_t width = 2 * (range - i) - 1;
			uint8_t offset = i;

			std::vector<uint8_t> row(2 * range - 1, 0);
			for (auto j = 0; j < width; ++j) {
				row[offset + j] = 1;
			}

			// Marcar centro na primeira linha
			if (i == 0) {
				row[range - 1] = 2;
			}

			pattern.push_back(row);
		}

		return pattern;
	}

	/**
	 * Criar padrao de anel (formato rosquinha, excluindo centro)
	 * @param radius Raio do anel
	 * Exemplo de padrao (radius=2):
	 *   [0][1][1][1][0]
	 *   [1][1][1][1][1]
	 *   [1][1][2][1][1]  (2 = posicao do conjurador, nao afetado)
	 *   [1][1][1][1][1]
	 *   [0][1][1][1][0]
	 */
	static std::vector<std::vector<uint8_t>> createRing(uint8_t radius) {
		auto pattern = createCircle(radius);

		// Encontrar e marcar centro como posicao do conjurador (2) mas nao afetado pela magia
		uint8_t center = radius;
		if (center < pattern.size() && center < pattern[center].size()) {
			pattern[center][center] = 2;  // Posicao do conjurador
		}

		return pattern;
	}

	/**
	 * Criar informacoes de area a partir do padrao
	 */
	static AreaInfo createAreaFromPattern(AreaType type, uint8_t param) {
		AreaInfo area;
		area.type = type;

		switch (type) {
		case AreaType::SINGLE_TARGET:
			area.customPattern = createSingleTarget();
			area.range = 1;
			break;
		case AreaType::BEAM:
			area.customPattern = createBeam(param);
			area.range = param;
			break;
		case AreaType::WAVE:
			area.customPattern = createWave(param);
			area.range = param;
			area.width = 3;
			break;
		case AreaType::SQUARE:
			area.customPattern = createSquare(param);
			area.radius = param;
			break;
		case AreaType::CIRCLE:
			area.customPattern = createCircle(param);
			area.radius = param;
			break;
		case AreaType::CROSS:
			area.customPattern = createCross(param);
			area.radius = param;
			break;
		case AreaType::DIAGONAL:
			area.customPattern = createDiagonalCross(param);
			area.radius = param;
			break;
		case AreaType::CONE:
			area.customPattern = createCone(param);
			area.range = param;
			break;
		case AreaType::RING:
			area.customPattern = createRing(param);
			area.radius = param;
			break;
		default:
			area.customPattern = createSingleTarget();
			break;
		}

		return area;
	}
};

/**
 * Auxiliar de construcao de magias para criacao facil de magias
 */
class SpellBuilder {
public:
	SpellBuilder(const std::string& name) { spell.name = name; }

	SpellBuilder& setInterval(uint32_t ms) {
		spell.interval = ms;
		return *this;
	}

	SpellBuilder& setChance(uint8_t pct) {
		spell.chance = pct;
		return *this;
	}

	SpellBuilder& setRange(uint8_t sqms) {
		spell.range = sqms;
		return *this;
	}

	SpellBuilder& setDamage(int32_t min, int32_t max, CombatType type) {
		spell.damage.minDamage = min;
		spell.damage.maxDamage = max;
		spell.damage.combatType = type;
		spell.damage.useFormula = false;
		return *this;
	}

	SpellBuilder& setDamageFormula(double a, double b, double c, CombatType type) {
		spell.damage.formulaA = a;
		spell.damage.formulaB = b;
		spell.damage.formulaC = c;
		spell.damage.combatType = type;
		spell.damage.useFormula = true;
		return *this;
	}

	SpellBuilder& setArea(AreaType type, uint8_t param = 1) {
		spell.area = AreaPatternGenerator::createAreaFromPattern(type, param);
		return *this;
	}

	SpellBuilder& setTargetType(TargetType type) {
		spell.targetType = type;
		return *this;
	}

	SpellBuilder& setNeedTarget(bool need) {
		spell.needTarget = need;
		return *this;
	}

	SpellBuilder& setNeedDirection(bool need) {
		spell.needDirection = need;
		return *this;
	}

	SpellBuilder& setBlockable(bool block) {
		spell.blockable = block;
		return *this;
	}

	SpellBuilder& setAggressive(bool aggro) {
		spell.aggressive = aggro;
		return *this;
	}

	SpellBuilder& setEffects(uint16_t shoot, uint16_t area, uint16_t impact = 0) {
		spell.shootEffect = shoot;
		spell.areaEffect = area;
		spell.impactEffect = impact;
		return *this;
	}

	SpellBuilder& setSoundEffect(uint16_t sound) {
		spell.soundEffect = sound;
		return *this;
	}

	SpellBuilder& setMelee() {
		spell.isMelee = true;
		spell.range = 1;
		spell.needTarget = true;
		return *this;
	}

	SpellBuilder& setDistance() {
		spell.isDistance = true;
		spell.isMelee = false;
		return *this;
	}

	SpellBuilder& setSpell() {
		spell.isSpell = true;
		spell.isMelee = false;
		return *this;
	}

	SpellBuilder& setSupport() {
		spell.isSupport = true;
		spell.aggressive = false;
		return *this;
	}

	SpellBuilder& addCondition(const std::string& type, uint32_t duration, int32_t tickDmg = 0, uint32_t tickInt = 0) {
		ConditionInfo condition;
		condition.conditionType = type;
		condition.duration = duration;
		condition.tickDamage = tickDmg;
		condition.tickInterval = tickInt;
		spell.conditions.push_back(condition);
		return *this;
	}

	SpellData build() { return spell; }

private:
	SpellData spell;
};

}  // namespace ttrace::extractor::combat
