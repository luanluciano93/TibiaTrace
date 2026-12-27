#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "extractor/extractors/ItemsXmlLoader.hpp"

namespace ttrace::extractor {

struct ItemAttribute {
	std::string key;
	std::string value;
	std::vector<ItemAttribute> children;  // Para atributos aninhados
};

/**
 * Informacoes estendidas de item combinando dados de multiplas fontes:
 * 1. Base items.xml (menor prioridade)
 * 2. Dados protobuf do Appearances.dat
 * 3. Bytes de pacotes / observacoes em tempo de execucao (maior prioridade)
 *
 * Inclui campos para:
 * - Extracao de dados do appearances.dat
 * - Validacao contra o items.xml base (reporta atributos ausentes)
 * - Observacoes em tempo de execucao (descricoes de look, pacotes)
 */
struct ItemInfo {
	uint16_t id = 0;
	std::string name;
	std::string article;  // "a", "an", "" (artigos em ingles)
	std::vector<ItemAttribute> attributes;

	// == Dados extraidos do appearances.dat (protobuf) ==
	bool fromProtobuf = false;  // Flag indicando que dados do protobuf foram carregados
	std::string description;    // Descricao dos assets/protobuf

	// Flags de tipo (para type="container", type="fluid", type="splash")
	bool isContainer = false;       // flag container
	bool isFluidContainer = false;  // flag liquidcontainer
	bool isSplash = false;          // flag liquidpool

	// Flags de escrita (para writeable="1", maxtextlen="X")
	bool isWriteable = false;    // flag write -> valida atributo writeable
	bool isWriteOnce = false;    // flag write_once
	uint32_t maxTextLength = 0;  // Para itens escreviveis -> valida atributo maxtextlen

	// Dados de equipamento
	int weaponType = 0;           // Enum WEAPON_TYPE -> valida atributo weaponType
	std::string weaponTypeName;   // "sword", "axe", "club", "distance", "wand", "ammunition"
	uint32_t clothSlot = 0;       // Enum de slot de equipamento -> valida atributo slot
	std::string slotType;         // "head", "body", "legs", "feet", "ring", etc
	uint32_t minimumLevel = 0;    // Requisito de nivel -> valida atributo level
	uint32_t imbuementSlots = 0;  // Quantidade de slots de imbuement -> valida atributo imbuementslot

	// Flags de validacao do protobuf (usadas para verificar se o XML base tem atributos obrigatorios)
	bool isRotatable = false;  // flag rotate -> valida existencia do atributo rotateto
	bool isWrap = false;       // flag wrap -> valida existencia do atributo wrapableto
	bool isAmmo = false;       // flag ammo -> valida existencia do atributo slot="ammo"
	bool isCorpse = false;     // flag corpse -> adiciona atributo corpse se ausente
	int marketCategory = 0;    // market.category -> valida existencia do atributo primarytype

	// Restricoes de vocacao (para vocation="knight,paladin")
	std::vector<int> vocations;  // Valores do enum VOCATION

	// Classificacao de tipo (para type="key", type="magicfield", etc)
	std::string type;

	// == Dados extraidos de descricoes "look" e bytes de pacotes ==
	// Estes sao atributos suportados pelo Crystal Server extraidos de observacoes em tempo de execucao
	uint16_t weight = 0;         // Peso em 1/100 oz (para weight="X")
	int16_t armor = 0;           // Valor de armadura (para armor="X")
	int16_t attack = 0;          // Valor de ataque (para attack="X")
	int16_t defense = 0;         // Valor de defesa (para defense="X")
	int16_t extraDefense = 0;    // Defesa extra (para extradef="X")
	uint16_t charges = 0;        // Cargas/usos (para charges="X")
	uint16_t containerSize = 0;  // Capacidade do container (para containersize="X")
	uint16_t range = 0;          // Alcance de ataque (para range="X")
	int16_t hitChance = 0;       // Porcentagem de chance de acerto (para hitchance="X")

	// Estatisticas
	uint32_t seenCount = 0;  // Vezes visto em pacotes
	uint32_t lookCount = 0;  // Vezes "olhado"
};

/**
 * Extrai informacoes do banco de dados de itens a partir de observacoes de gameplay e mescla
 * com os dados do items.xml base.
 *
 * Esta classe combina dados de multiplas fontes de forma inteligente (ordem de prioridade):
 * 1. Base items.xml: Template com atributos predefinidos (menor prioridade)
 * 2. Protobuf (appearances.dat): Pre-popula nome, descricao, tipo de arma, flags
 * 3. Descricoes "Look at": Extrai estatisticas detalhadas (armadura, ataque, defesa, etc.)
 * 4. Observacoes de bytes de pacotes: Dados extraidos em tempo de execucao (maior prioridade)
 *
 * Ao exportar:
 * - Comeca com os atributos do items.xml base
 * - Sobrescreve/adiciona atributos do appearances.dat
 * - Sobrescreve/adiciona atributos das observacoes em tempo de execucao
 */
class ItemsDatabaseExtractor {
public:
	ItemsDatabaseExtractor() = default;

	/**
	 * Carrega o items.xml base para usar como template durante a exportacao
	 * @param filepath Caminho para o items.xml base
	 * @return true se carregado com sucesso (false significa que uma base vazia sera usada)
	 */
	bool loadBaseItemsXml(const std::string& filepath);

	/**
	 * Registra que um item foi visto (pre-popula a partir do protobuf se disponivel)
	 * Isto extrai dados abrangentes do appearances.dat
	 */
	void registerItemSeen(uint16_t itemId);

	/**
	 * Faz o parse do texto de descricao "look at" e extrai informacoes
	 */
	void parseItemDescription(const std::string& description);

	/**
	 * Exporta para o formato items.xml do Crystal Server
	 * Mescla XML base + dados protobuf + observacoes em tempo de execucao
	 * @param filepath Caminho do arquivo de saida
	 * @return true se a exportacao foi bem-sucedida
	 */
	bool exportToCrystalXml(const std::string& filepath);

	/**
	 * Obtem referencia para um item (cria se nao existir)
	 */
	ItemInfo& getOrCreateItem(uint16_t itemId);

	/**
	 * Obtem informacoes do item por ID
	 */
	const ItemInfo* getItem(uint16_t itemId) const;

	// Estatisticas
	size_t getKnownItemsCount() const { return m_items.size(); }

	bool hasBaseXml() const { return m_baseXmlLoader.isLoaded(); }

private:
	void parseLookDescription(ItemInfo& item, const std::string& description);
	uint16_t extractWeight(const std::string& description);
	void extractAttributes(ItemInfo& item, const std::string& description);
	void determineArticle(ItemInfo& item);
	void determineWeaponType(ItemInfo& item);

	/**
	 * Constroi a lista final de atributos para exportacao, mesclando todas as fontes de dados
	 */
	void buildMergedAttributes(ItemInfo& item, const BaseItemInfo* baseItem);

	/**
	 * Extrai dados abrangentes do protobuf para um item
	 */
	void extractFromProtobuf(ItemInfo& item, uint16_t itemId);

	/**
	 * Converte enum de tipo de arma para string
	 */
	std::string weaponTypeToString(int weaponType) const;

	/**
	 * Converte enum de vocacao para string
	 */
	std::string vocationToString(int vocation) const;

	/**
	 * Converte slot de vestimenta para string
	 */
	std::string clothSlotToString(uint32_t slot) const;

	/**
	 * Converte categoria do mercado para string primarytype
	 */
	std::string marketCategoryToString(int category) const;

	/**
	 * Valida o item contra o XML base e reporta/corrige atributos ausentes
	 * Retorna o numero de problemas encontrados
	 */
	int validateAndFixItem(ItemInfo& item, std::map<std::string, std::string>& attrMap);

	std::map<uint16_t, ItemInfo> m_items;
	ItemsXmlLoader m_baseXmlLoader;
};

}  // namespace ttrace::extractor
