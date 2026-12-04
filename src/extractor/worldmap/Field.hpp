#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace ttrace::extractor {

// Representa um objeto no tile (pode ser item ou criatura)
struct ObjectInstance {
	// AVISO: Isto armazena CLIENT ID (do protocolo Tibia), nao SERVER ID!
	// O formato OTBM requer SERVER IDs. Conversao necessaria via arquivo OTB.
	// Veja docs/CLIENT_ID_VS_SERVER_ID.md para detalhes.
	uint16_t id = 0;   // ID do Item ou ID da Criatura (CLIENT ID!)
	uint8_t data = 0;  // Contagem da pilha, subtipo, etc
	bool isCreature = false;

	ObjectInstance() = default;

	ObjectInstance(uint16_t id_, uint8_t data_ = 0, bool isCreature_ = false)
	    : id(id_), data(data_), isCreature(isCreature_) {}
};

// Flags do tile (podem ser combinadas com bitwise OR)
enum class TileFlags : uint32_t {
	NONE = 0,
	PROTECTION_ZONE = 1 << 0,  // Zona de protecao (PZ)
	DEPRECATED = 1 << 1,       // Descontinuado
	NO_PVP_ZONE = 1 << 2,      // Zona sem PvP
	NO_LOGOUT = 1 << 3,        // Nao permite logout
	PVP_ZONE = 1 << 4,         // Zona PvP
	REFRESH = 1 << 5           // Zona de refresh
};

// Field representa um tile no mapa (pode conter até 10 objetos empilhados)
class Field {
public:
	static constexpr size_t MAX_OBJECTS = 10;

	Field() = default;

	// Flags do tile
	void setFlags(uint32_t flags) { m_flags = flags; }

	uint32_t getFlags() const { return m_flags; }

	bool hasFlags() const { return m_flags != 0; }

	// Adiciona um objeto ao tile
	bool putObject(const ObjectInstance& obj) {
		if (m_objects.size() >= MAX_OBJECTS) {
			return false;
		}
		m_objects.push_back(obj);
		return true;
	}

	// Remove um objeto do tile por indice
	bool deleteObject(size_t index) {
		if (index >= m_objects.size()) {
			return false;
		}
		m_objects.erase(m_objects.begin() + static_cast<std::ptrdiff_t>(index));
		return true;
	}

	bool replaceObject(size_t index, const ObjectInstance& obj) {
		if (index >= m_objects.size()) {
			return false;
		}
		m_objects[index] = obj;
		return true;
	}

	bool insertObject(size_t index, const ObjectInstance& obj) {
		if (m_objects.size() >= MAX_OBJECTS) {
			return false;
		}

		const size_t clampedIndex = std::min(index, m_objects.size());
		m_objects.insert(m_objects.begin() + static_cast<std::ptrdiff_t>(clampedIndex), obj);
		return true;
	}

	// Obtem objeto por indice
	ObjectInstance* getObject(size_t index) {
		if (index >= m_objects.size()) {
			return nullptr;
		}
		return &m_objects[index];
	}

	const ObjectInstance* getObject(size_t index) const {
		if (index >= m_objects.size()) {
			return nullptr;
		}
		return &m_objects[index];
	}

	// Retorna o numero de objetos no tile
	size_t getObjectCount() const { return m_objects.size(); }

	// Limpa todos os objetos
	void clear() { m_objects.clear(); }

	// Verifica se o tile esta vazio
	bool isEmpty() const { return m_objects.empty(); }

	// Acesso direto aos objetos
	const std::vector<ObjectInstance>& getObjects() const { return m_objects; }

private:
	std::vector<ObjectInstance> m_objects;
	uint32_t m_flags = 0;  // Flags do tile (protecao, PvP, etc)
};

}  // namespace ttrace::extractor
