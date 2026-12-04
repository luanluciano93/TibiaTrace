#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace ttrace::extractor {

/**
 * Representa um atributo XML com par chave-valor e atributos aninhados opcionais.
 * Preserva a ordem original e a estrutura aninhada.
 */
struct XmlAttribute {
	std::string key;
	std::string value;
	std::vector<XmlAttribute> children;  // Para atributos aninhados
};

/**
 * Representa um intervalo de itens do items.xml base (suporta fromid/toid)
 */
struct BaseItemRange {
	uint16_t fromId = 0;
	uint16_t toId = 0;
	std::string name;
	std::string article;
	std::vector<XmlAttribute> attributes;  // Preserva ordem e aninhamento
};

/**
 * Representa um item carregado do items.xml base
 */
struct BaseItemInfo {
	uint16_t id = 0;
	std::string name;
	std::string article;
	std::vector<XmlAttribute> attributes;  // Ordenado, preserva aninhamento
	uint16_t rangeFromId = 0;              // Inicio do intervalo original (0 se item unico)
	uint16_t rangeToId = 0;                // Fim do intervalo original (0 se item unico)

	bool hasAttribute(const std::string& key) const {
		for (const auto& attr : attributes) {
			if (attr.key == key)
				return true;
		}
		return false;
	}

	std::string getAttribute(const std::string& key) const {
		for (const auto& attr : attributes) {
			if (attr.key == key)
				return attr.value;
		}
		return "";
	}
};

/**
 * Carrega e gerencia o items.xml base para mesclagem com dados extraidos.
 */
class ItemsXmlLoader {
public:
	ItemsXmlLoader() = default;

	bool loadFromFile(const std::string& filepath);

	const BaseItemInfo* getBaseItem(uint16_t itemId) const;
	BaseItemInfo& getOrCreateBaseItem(uint16_t itemId);
	bool hasItem(uint16_t itemId) const;

	const std::map<uint16_t, BaseItemInfo>& getAllItems() const { return m_items; }

	const std::vector<BaseItemRange>& getOriginalRanges() const { return m_ranges; }

	size_t getItemCount() const { return m_items.size(); }

	bool isLoaded() const { return m_loaded; }

	const std::string& getLoadedPath() const { return m_loadedPath; }

private:
	std::map<uint16_t, BaseItemInfo> m_items;
	std::vector<BaseItemRange> m_ranges;  // Intervalos originais do XML
	bool m_loaded = false;
	std::string m_loadedPath;
};

}  // namespace ttrace::extractor
