#pragma once

#include "extractor/worldmap/Field.hpp"
#include "protocol/Position.hpp"
#include <vector>

#include <cstdint>
#include <map>
#include <memory>

namespace ttrace::extractor {

using Position = ttrace::protocol::Position;

// WorldMapStorage armazena o mapa completo do mundo
// Diferente do TibiaAPI que usa uma janela de 18x14, armazenamos tudo
// para facilitar a extracao completa do mapa
class WorldMapStorage {
public:
	WorldMapStorage() = default;

	// Obtem ou cria um Field na posicao especificada
	Field* getOrCreateField(const Position& pos) {
		uint64_t key = makeKey(pos);
		auto it = m_fields.find(key);
		if (it != m_fields.end()) {
			return it->second.get();
		}

		auto field = std::make_unique<Field>();
		Field* fieldPtr = field.get();
		m_fields[key] = std::move(field);
		return fieldPtr;
	}

	// Obtem um Field existente (retorna nullptr se nao existir)
	Field* getField(const Position& pos) {
		uint64_t key = makeKey(pos);
		auto it = m_fields.find(key);
		if (it != m_fields.end()) {
			return it->second.get();
		}
		return nullptr;
	}

	const Field* getField(const Position& pos) const {
		uint64_t key = makeKey(pos);
		auto it = m_fields.find(key);
		if (it != m_fields.end()) {
			return it->second.get();
		}
		return nullptr;
	}

	// Remove um Field
	void removeField(const Position& pos) {
		uint64_t key = makeKey(pos);
		m_fields.erase(key);
	}

	// Limpa todo o mapa
	void clear() {
		m_fields.clear();
	}

	// Retorna todas as posicoes armazenadas
	std::vector<Position> getAllPositions() const {
		std::vector<Position> positions;
		positions.reserve(m_fields.size());

		for (const auto& [key, field] : m_fields) {
			positions.push_back(keyToPosition(key));
		}

		return positions;
	}

	// Retorna o número total de tiles armazenados
	size_t getFieldCount() const {
		return m_fields.size();
	}

	// Acesso direto ao mapa (para iteracao)
	const std::map<uint64_t, std::unique_ptr<Field>>& getFields() const {
		return m_fields;
	}

private:
	// Cria uma chave unica para a posicao (x, y, z)
	static uint64_t makeKey(const Position& pos) {
		return (static_cast<uint64_t>(pos.z) << 32) |
			   (static_cast<uint64_t>(pos.y) << 16) |
			   static_cast<uint64_t>(pos.x);
	}

	// Converte chave de volta para posicao
	static Position keyToPosition(uint64_t key) {
		Position pos;
		pos.x = static_cast<uint16_t>(key & 0xFFFF);
		pos.y = static_cast<uint16_t>((key >> 16) & 0xFFFF);
		pos.z = static_cast<uint8_t>((key >> 32) & 0xFF);
		return pos;
	}

	std::map<uint64_t, std::unique_ptr<Field>> m_fields;
};

} // namespace ttrace::extractor
