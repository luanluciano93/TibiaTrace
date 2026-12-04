#pragma once

#include "extractor/creatures/Creature.hpp"

#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace ttrace::extractor {

// CreatureStorage armazena ate 2600 criaturas visiveis
class CreatureStorage {
public:
	static constexpr size_t MAX_CREATURES = 2600;

	CreatureStorage() = default;

	// Adiciona ou substitui uma criatura
	bool addCreature(uint32_t id, const Creature& creature) {
		if (m_creatures.size() >= MAX_CREATURES && m_creatures.find(id) == m_creatures.end()) {
			return false;  // Limite de criaturas atingido
		}

		m_creatures[id] = std::make_unique<Creature>(creature);
		return true;
	}

	// Obtem uma criatura por ID
	Creature* getCreature(uint32_t id) {
		auto it = m_creatures.find(id);
		if (it != m_creatures.end()) {
			return it->second.get();
		}
		return nullptr;
	}

	const Creature* getCreature(uint32_t id) const {
		auto it = m_creatures.find(id);
		if (it != m_creatures.end()) {
			return it->second.get();
		}
		return nullptr;
	}

	// Remove uma criatura
	bool removeCreature(uint32_t id) {
		return m_creatures.erase(id) > 0;
	}

	// Limpa todas as criaturas
	void clear() {
		m_creatures.clear();
	}

	// Retorna o numero de criaturas armazenadas
	size_t getCount() const {
		return m_creatures.size();
	}

	// Obtem todas as criaturas
	std::vector<Creature*> getAllCreatures() {
		std::vector<Creature*> creatures;
		creatures.reserve(m_creatures.size());

		for (const auto& [id, creature] : m_creatures) {
			creatures.push_back(creature.get());
		}

		return creatures;
	}

	std::vector<const Creature*> getAllCreatures() const {
		std::vector<const Creature*> creatures;
		creatures.reserve(m_creatures.size());

		for (const auto& [id, creature] : m_creatures) {
			creatures.push_back(creature.get());
		}

		return creatures;
	}

	// Filtra criaturas por tipo
	std::vector<const Creature*> getCreaturesByType(CreatureType type) const {
		std::vector<const Creature*> creatures;

		for (const auto& [id, creature] : m_creatures) {
			if (creature->type == type) {
				creatures.push_back(creature.get());
			}
		}

		return creatures;
	}

private:
	std::map<uint32_t, std::unique_ptr<Creature>> m_creatures;
};

} // namespace ttrace::extractor
