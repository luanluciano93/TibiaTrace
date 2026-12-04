#include "extractor/extractors/ItemsXmlLoader.hpp"

#include <spdlog/spdlog.h>
#include <tinyxml2.h>

namespace ttrace::extractor {

/**
 * Faz o parse recursivo do elemento de atributo e seus filhos, preservando a ordem
 */
static void parseAttributeElement(tinyxml2::XMLElement* attrElement, std::vector<XmlAttribute>& attributes) {
	if (!attrElement)
		return;

	const char* key = attrElement->Attribute("key");
	const char* value = attrElement->Attribute("value");

	if (!key)
		return;

	XmlAttribute attr;
	attr.key = key;
	attr.value = value ? value : "";

	// Fazer parse recursivo de atributos aninhados (filhos) preservando a ordem
	for (tinyxml2::XMLElement* child = attrElement->FirstChildElement("attribute"); child != nullptr;
	     child = child->NextSiblingElement("attribute")) {
		parseAttributeElement(child, attr.children);
	}

	attributes.push_back(attr);
}

bool ItemsXmlLoader::loadFromFile(const std::string& filepath) {
	spdlog::info("[ItemsXmlLoader] Loading base items.xml from: {}", filepath);

	tinyxml2::XMLDocument doc;
	if (doc.LoadFile(filepath.c_str()) != tinyxml2::XML_SUCCESS) {
		spdlog::warn("[ItemsXmlLoader] Failed to open base items.xml: {} (error: {})", filepath,
		             doc.ErrorStr() ? doc.ErrorStr() : "unknown");
		m_loaded = false;
		return false;
	}

	tinyxml2::XMLElement* root = doc.FirstChildElement("items");
	if (!root) {
		spdlog::warn("[ItemsXmlLoader] No <items> root element found in: {}", filepath);
		m_loaded = false;
		return false;
	}

	m_items.clear();
	m_ranges.clear();

	// Fazer parse de todos os elementos <item>
	for (tinyxml2::XMLElement* itemElement = root->FirstChildElement("item"); itemElement != nullptr;
	     itemElement = itemElement->NextSiblingElement("item")) {
		// Obter ID do item (unico ou intervalo)
		int singleId = 0;
		int fromId = 0, toId = 0;

		bool hasSingleId = (itemElement->QueryIntAttribute("id", &singleId) == tinyxml2::XML_SUCCESS);
		bool hasFromId = (itemElement->QueryIntAttribute("fromid", &fromId) == tinyxml2::XML_SUCCESS);
		bool hasToId = (itemElement->QueryIntAttribute("toid", &toId) == tinyxml2::XML_SUCCESS);

		uint16_t startId = 0, endId = 0;

		if (hasSingleId) {
			startId = endId = static_cast<uint16_t>(singleId);
		} else if (hasFromId && hasToId) {
			startId = static_cast<uint16_t>(fromId);
			endId = static_cast<uint16_t>(toId);
		} else {
			continue;  // Pular itens invalidos
		}

		// Obter nome e artigo
		const char* name = itemElement->Attribute("name");
		const char* article = itemElement->Attribute("article");

		// Fazer parse de todos os atributos em ordem (preservando aninhamento)
		std::vector<XmlAttribute> attributes;
		for (tinyxml2::XMLElement* attrElement = itemElement->FirstChildElement("attribute"); attrElement != nullptr;
		     attrElement = attrElement->NextSiblingElement("attribute")) {
			parseAttributeElement(attrElement, attributes);
		}

		// Armazenar o intervalo original
		BaseItemRange range;
		range.fromId = startId;
		range.toId = endId;
		range.name = name ? name : "";
		range.article = article ? article : "";
		range.attributes = attributes;
		m_ranges.push_back(range);

		// Criar itens para o intervalo de IDs (todos compartilhando os mesmos atributos)
		for (auto id = startId; id <= endId; ++id) {
			BaseItemInfo& item = m_items[id];
			item.id = id;
			item.name = name ? name : "";
			item.article = article ? article : "";
			item.attributes = attributes;  // Copia preserva ordem e aninhamento
			item.rangeFromId = startId;
			item.rangeToId = endId;
		}
	}

	m_loaded = true;
	m_loadedPath = filepath;

	spdlog::info("[ItemsXmlLoader] Loaded {} items ({} ranges) from {}", m_items.size(), m_ranges.size(), filepath);
	return true;
}

const BaseItemInfo* ItemsXmlLoader::getBaseItem(uint16_t itemId) const {
	auto it = m_items.find(itemId);
	if (it != m_items.end()) {
		return &it->second;
	}
	return nullptr;
}

BaseItemInfo& ItemsXmlLoader::getOrCreateBaseItem(uint16_t itemId) {
	auto& item = m_items[itemId];
	if (item.id == 0) {
		item.id = itemId;
	}
	return item;
}

bool ItemsXmlLoader::hasItem(uint16_t itemId) const {
	return m_items.find(itemId) != m_items.end();
}

}  // namespace ttrace::extractor
