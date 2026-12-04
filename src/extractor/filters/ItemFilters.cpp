#include "extractor/filters/ItemFilters.hpp"

#include <tinyxml2.h>

namespace ttrace::extractor::filters {

bool ItemFilters::loadFilters(const std::string& filtersDir) {
	namespace fs = std::filesystem;

	// Caminhos dos arquivos
	std::string ignoreFilePath = filtersDir + "/ItemsIgnore.xml";
	std::string replaceFilePath = filtersDir + "/ItemsReplace.xml";

	// Verifica se o diretório existe
	if (!fs::exists(filtersDir)) {
		spdlog::warn("[ItemFilters] Filters directory not found: {}", filtersDir);
		spdlog::warn("[ItemFilters] No item filters will be applied");
		return true; // Nao e erro fatal
	}

	// Carrega ItemsIgnore.xml (opcional)
	if (fs::exists(ignoreFilePath)) {
		if (!loadIgnoreList(ignoreFilePath)) {
			spdlog::error("[ItemFilters] Failed to load: {}", ignoreFilePath);
			return false;
		}
		spdlog::info("[ItemFilters] Loaded {} items to ignore", m_ignoredItems.size());
	} else {
		spdlog::info("[ItemFilters] ItemsIgnore.xml not found - no items will be ignored");
	}

	// Carrega ItemsReplace.xml (opcional)
	if (fs::exists(replaceFilePath)) {
		if (!loadReplaceList(replaceFilePath)) {
			spdlog::error("[ItemFilters] Failed to load: {}", replaceFilePath);
			return false;
		}
		spdlog::info("[ItemFilters] Loaded {} item replacements", m_replacements.size());
	} else {
		spdlog::info("[ItemFilters] ItemsReplace.xml not found - no items will be replaced");
	}

	return true;
}

bool ItemFilters::loadIgnoreList(const std::string& filePath) {
	tinyxml2::XMLDocument doc;

	if (doc.LoadFile(filePath.c_str()) != tinyxml2::XML_SUCCESS) {
		spdlog::error("[ItemFilters] XML parse error in {}: {}",
					 filePath, doc.ErrorStr());
		return false;
	}

	// Pega o elemento raiz <items>
	tinyxml2::XMLElement* root = doc.FirstChildElement("items");
	if (!root) {
		spdlog::error("[ItemFilters] No <items> root element in {}", filePath);
		return false;
	}

	// Itera sobre todos os elementos <item>
	int count = 0;
	for (tinyxml2::XMLElement* item = root->FirstChildElement("item");
		 item != nullptr;
		 item = item->NextSiblingElement("item"))
	{
		// Lê o atributo "id"
		int itemId;
		if (item->QueryIntAttribute("id", &itemId) != tinyxml2::XML_SUCCESS) {
			spdlog::warn("[ItemFilters] Item without 'id' attribute in {}", filePath);
			continue;
		}

		// Valida o ID
		if (itemId < 0 || itemId > 65535) {
			spdlog::warn("[ItemFilters] Invalid item ID {} in {}", itemId, filePath);
			continue;
		}

		m_ignoredItems.insert(static_cast<uint16_t>(itemId));
		count++;

		// Log opcional do comentário
		const char* comment = item->Attribute("comment");
		if (comment) {
			spdlog::debug("[ItemFilters] Ignore item {}: {}", itemId, comment);
		}
	}

	spdlog::debug("[ItemFilters] Loaded {} ignore entries from {}", count, filePath);
	return true;
}

bool ItemFilters::loadReplaceList(const std::string& filePath) {
	tinyxml2::XMLDocument doc;

	if (doc.LoadFile(filePath.c_str()) != tinyxml2::XML_SUCCESS) {
		spdlog::error("[ItemFilters] XML parse error in {}: {}",
					 filePath, doc.ErrorStr());
		return false;
	}

	// Pega o elemento raiz <items>
	tinyxml2::XMLElement* root = doc.FirstChildElement("items");
	if (!root) {
		spdlog::error("[ItemFilters] No <items> root element in {}", filePath);
		return false;
	}

	// Itera sobre todos os elementos <item>
	int count = 0;
	for (tinyxml2::XMLElement* item = root->FirstChildElement("item");
		 item != nullptr;
		 item = item->NextSiblingElement("item"))
	{
		// Lê os atributos "from" e "to"
		int fromId, toId;
		if (item->QueryIntAttribute("from", &fromId) != tinyxml2::XML_SUCCESS ||
			item->QueryIntAttribute("to", &toId) != tinyxml2::XML_SUCCESS)
		{
			spdlog::warn("[ItemFilters] Item without 'from' or 'to' attribute in {}", filePath);
			continue;
		}

		// Valida os IDs
		if (fromId < 0 || fromId > 65535 || toId < 0 || toId > 65535) {
			spdlog::warn("[ItemFilters] Invalid item IDs {} -> {} in {}",
						fromId, toId, filePath);
			continue;
		}

		m_replacements[static_cast<uint16_t>(fromId)] = static_cast<uint16_t>(toId);
		count++;

		// Log opcional do comentário
		const char* comment = item->Attribute("comment");
		if (comment) {
			spdlog::debug("[ItemFilters] Replace {} -> {}: {}", fromId, toId, comment);
		}
	}

	spdlog::debug("[ItemFilters] Loaded {} replace entries from {}", count, filePath);
	return true;
}

bool ItemFilters::shouldIgnore(uint16_t itemId) const {
	return m_ignoredItems.count(itemId) > 0;
}

uint16_t ItemFilters::applyReplacement(uint16_t itemId) const {
	auto it = m_replacements.find(itemId);
	if (it != m_replacements.end()) {
		return it->second;
	}
	return itemId;
}

std::optional<uint16_t> ItemFilters::processItem(uint16_t itemId) const {
	// 1. Verifica se deve ser ignorado
	if (shouldIgnore(itemId)) {
		return std::nullopt;
	}

	// 2. Aplica substituição (se houver)
	uint16_t finalId = applyReplacement(itemId);

	// 3. Verifica se o ID substituído também deve ser ignorado
	if (finalId != itemId && shouldIgnore(finalId)) {
		return std::nullopt;
	}

	return finalId;
}

} // namespace ttrace::extractor::filters
