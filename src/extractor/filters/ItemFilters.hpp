#pragma once

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>

namespace ttrace::extractor::filters {

/**
 * @brief Gerencia filtros de itens para exportação de mapas
 *
 * Carrega e aplica filtros de ItemsIgnore.xml e ItemsReplace.xml
 * para controlar quais itens são exportados e como são mapeados.
 */
class ItemFilters {
public:
	/**
	 * @brief Carrega os arquivos de filtros do diretório especificado
	 * @param filtersDir Diretório contendo ItemsIgnore.xml e ItemsReplace.xml
	 * @return true se os arquivos foram carregados com sucesso (ou não existem)
	 */
	bool loadFilters(const std::string& filtersDir = "data/filters");

	/**
	 * @brief Verifica se um item deve ser ignorado (não exportado)
	 * @param itemId ID do item a verificar
	 * @return true se o item deve ser ignorado
	 */
	bool shouldIgnore(uint16_t itemId) const;

	/**
	 * @brief Aplica substituição de ID se houver mapeamento
	 * @param itemId ID original do item
	 * @return ID substituído ou o ID original se não houver substituição
	 */
	uint16_t applyReplacement(uint16_t itemId) const;

	/**
	 * @brief Aplica todos os filtros em um item
	 * @param itemId ID original do item
	 * @return ID do item após substituição, ou std::nullopt se deve ser ignorado
	 */
	std::optional<uint16_t> processItem(uint16_t itemId) const;

	/**
	 * @brief Retorna estatísticas dos filtros carregados
	 */
	size_t getIgnoreCount() const { return m_ignoredItems.size(); }

	size_t getReplaceCount() const { return m_replacements.size(); }

private:
	/**
	 * @brief Carrega o arquivo ItemsIgnore.xml
	 */
	bool loadIgnoreList(const std::string& filePath);

	/**
	 * @brief Carrega o arquivo ItemsReplace.xml
	 */
	bool loadReplaceList(const std::string& filePath);

	// Conjunto de IDs de itens a serem ignorados
	std::set<uint16_t> m_ignoredItems;

	// Mapa de substituições: [ID original] -> [ID novo]
	std::unordered_map<uint16_t, uint16_t> m_replacements;
};

}  // namespace ttrace::extractor::filters
