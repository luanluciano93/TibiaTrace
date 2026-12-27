#include "extractor/extractors/ItemsDatabaseExtractor.hpp"

#include <algorithm>
#include <fstream>
#include <functional>
#include <limits>
#include <regex>
#include <spdlog/spdlog.h>
#include <sstream>

#include "appearances.pb.h"
#include "protocol/items/ItemDatabase.hpp"
#include "utils/StringUtils.hpp"

/**
 * ItemsDatabaseExtractor - Mescla dados de itens de multiplas fontes
 *
 * Fontes de dados (ordem de prioridade, maior vence):
 * 1. Base items.xml - Template com atributos predefinidos
 * 2. Appearances.dat (protobuf) - Definicoes de itens do cliente
 * 3. Observacoes em tempo de execucao - Descricoes "Look at" e dados de pacotes
 *
 * Ao exportar, os atributos sao mesclados com fontes de maior prioridade
 * sobrescrevendo as de menor prioridade.
 */

namespace ttrace::extractor {

bool ItemsDatabaseExtractor::loadBaseItemsXml(const std::string& filepath) {
	spdlog::info("[ItemsExtractor] Loading base items.xml from: {}", filepath);
	bool result = m_baseXmlLoader.loadFromFile(filepath);
	if (result) {
		spdlog::info("[ItemsExtractor] Base items.xml loaded with {} items", m_baseXmlLoader.getItemCount());
	} else {
		spdlog::warn("[ItemsExtractor] Failed to load base items.xml, will export without base template");
	}
	return result;
}

ItemInfo& ItemsDatabaseExtractor::getOrCreateItem(uint16_t itemId) {
	auto& item = m_items[itemId];
	if (item.id == 0) {
		item.id = itemId;
	}
	return item;
}

const ItemInfo* ItemsDatabaseExtractor::getItem(uint16_t itemId) const {
	auto it = m_items.find(itemId);
	if (it != m_items.end()) {
		return &it->second;
	}
	return nullptr;
}

std::string ItemsDatabaseExtractor::weaponTypeToString(int weaponType) const {
	switch (weaponType) {
	case 1:
		return "sword";
	case 2:
		return "axe";
	case 3:
		return "club";
	case 4:
		return "fist";
	case 5:
		return "distance";  // arco
	case 6:
		return "distance";  // besta
	case 7:
		return "wand";  // varinha/cajado
	case 8:
		return "ammunition";  // arremesso
	default:
		return "";
	}
}

std::string ItemsDatabaseExtractor::vocationToString(int vocation) const {
	switch (vocation) {
	case -1:
		return "all";
	case 0:
		return "none";
	case 1:
		return "knight";
	case 2:
		return "paladin";
	case 3:
		return "sorcerer";
	case 4:
		return "druid";
	case 5:
		return "monk";
	case 10:
		return "promoted";
	default:
		return "";
	}
}

std::string ItemsDatabaseExtractor::clothSlotToString(uint32_t slot) const {
	// Valores comuns de slot de vestimenta do cliente Tibia
	switch (slot) {
	case 1:
		return "head";
	case 2:
		return "necklace";
	case 3:
		return "backpack";
	case 4:
		return "body";
	case 5:
		return "right-hand";
	case 6:
		return "left-hand";
	case 7:
		return "legs";
	case 8:
		return "feet";
	case 9:
		return "ring";
	case 10:
		return "ammo";
	case 11:
		return "two-handed";
	default:
		return "";
	}
}

std::string ItemsDatabaseExtractor::marketCategoryToString(int category) const {
	// Categorias do mercado mapeadas para valores primarytype do Crystal Server
	switch (category) {
	case 1:
		return "armors";
	case 2:
		return "amulets";
	case 3:
		return "boots";
	case 4:
		return "containers";
	case 5:
		return "decoration";
	case 6:
		return "food";
	case 7:
		return "helmets";
	case 8:
		return "legs";
	case 9:
		return "others";
	case 10:
		return "potions";
	case 11:
		return "rings";
	case 12:
		return "runes";
	case 13:
		return "shields";
	case 14:
		return "tools";
	case 15:
		return "valuables";
	case 16:
		return "ammunition";
	case 17:
		return "axes";
	case 18:
		return "clubs";
	case 19:
		return "distance weapons";
	case 20:
		return "swords";
	case 21:
		return "wands and rods";
	case 22:
		return "premium scrolls";
	case 23:
		return "tibia coins";
	case 24:
		return "creature products";
	case 25:
		return "quiver";
	case 26:
		return "soul cores";
	case 27:
		return "fist weapons";
	default:
		return "";
	}
}

int ItemsDatabaseExtractor::validateAndFixItem(ItemInfo& item, std::map<std::string, std::string>& attrMap) {
	int issues = 0;

	// Auxiliar para verificar se o atributo existe (verificacao de chave sem diferenciar maiusculas/minusculas)
	auto hasAttr = [&attrMap](const std::string& key) -> bool {
		// Verificar correspondencia exata primeiro
		if (attrMap.count(key) > 0)
			return true;
		// Verificar sem diferenciar maiusculas/minusculas
		std::string lowerKey = key;
		std::transform(lowerKey.begin(), lowerKey.end(), lowerKey.begin(), ::tolower);
		for (const auto& [k, v] : attrMap) {
			std::string lk = k;
			std::transform(lk.begin(), lk.end(), lk.begin(), ::tolower);
			if (lk == lowerKey)
				return true;
		}
		return false;
	};

	auto hasAttrValue = [&attrMap](const std::string& key, const std::string& value) -> bool {
		auto it = attrMap.find(key);
		if (it != attrMap.end() && it->second == value)
			return true;
		// Verificar variacoes de maiusculas/minusculas
		for (const auto& [k, v] : attrMap) {
			std::string lk = k;
			std::transform(lk.begin(), lk.end(), lk.begin(), ::tolower);
			std::string lkey = key;
			std::transform(lkey.begin(), lkey.end(), lkey.begin(), ::tolower);
			if (lk == lkey && v == value)
				return true;
		}
		return false;
	};

	// NOTA: Esta funcao apenas valida e registra avisos.
	// A adicao de atributos e tratada em buildMergedAttributes com checkAndSetAttr
	// que verifica corretamente atributos aninhados antes de adicionar.

	// 1. isRotatable -> requer atributo rotateto
	if (item.isRotatable && !hasAttr("rotateto") && !hasAttr("rotateTo")) {
		spdlog::warn("[ItemsXML] Item {} '{}': has rotate flag but missing 'rotateto' attribute", item.id, item.name);
		issues++;
	}

	// 2. isWrap -> requer atributo wrapableto
	if (item.isWrap && !hasAttr("wrapableto") && !hasAttr("wrapableTo")) {
		spdlog::warn("[ItemsXML] Item {} '{}': has wrap flag but missing 'wrapableto' attribute", item.id, item.name);
		issues++;
	}

	// 3. minimumLevel -> requer atributo level (ja tratado por checkAndSetAttr)
	if (item.minimumLevel > 0 && !hasAttr("level")) {
		spdlog::warn("[ItemsXML] Item {} '{}': has minimumLevel={} but missing 'level' attribute", item.id, item.name,
		             item.minimumLevel);
		issues++;
	}

	// 4. isAmmo -> requer atributo slot="ammo"
	if (item.isAmmo && !hasAttrValue("slot", "ammo") && !hasAttrValue("slotType", "ammo")) {
		spdlog::warn("[ItemsXML] Item {} '{}': has ammo flag but missing slot='ammo' attribute", item.id, item.name);
		issues++;
	}

	// 5. weaponType -> requer atributo weaponType (ja tratado por checkAndSetAttr)
	if (item.weaponType > 0 && !item.weaponTypeName.empty() && !hasAttr("weaponType")) {
		spdlog::warn("[ItemsXML] Item {} '{}': has weaponType={} but missing 'weaponType' attribute", item.id, item.name,
		             item.weaponTypeName);
		issues++;
	}

	// 6. maxTextLength -> requer atributo maxtextlen (se escrevivel)
	if ((item.isWriteable || item.isWriteOnce) && item.maxTextLength > 0 && !hasAttr("maxtextlen") &&
	    !hasAttr("maxTextLen")) {
		spdlog::warn("[ItemsXML] Item {} '{}': is writeable with maxTextLength={} but missing 'maxtextlen'", item.id,
		             item.name, item.maxTextLength);
		issues++;
	}

	// 7. clothSlot -> requer atributo slot (ja tratado por checkAndSetAttr para slotType)
	if (item.clothSlot > 0 && !item.slotType.empty() && !hasAttr("slot") && !hasAttr("slotType")) {
		spdlog::warn("[ItemsXML] Item {} '{}': has clothSlot={} but missing 'slot' attribute", item.id, item.name,
		             item.slotType);
		issues++;
	}

	// 8. imbuementSlots -> requer atributo imbuementslot
	if (item.imbuementSlots > 0 && !hasAttr("imbuementslot")) {
		spdlog::warn("[ItemsXML] Item {} '{}': has imbuementSlots={} but missing 'imbuementslot'", item.id, item.name,
		             item.imbuementSlots);
		issues++;
	}

	// 9. isWriteable -> requer atributo writeable
	if ((item.isWriteable || item.isWriteOnce) && !hasAttr("writeable")) {
		spdlog::warn("[ItemsXML] Item {} '{}': has write flag but missing 'writeable' attribute", item.id, item.name);
		issues++;
	}

	// 10. marketCategory -> requer atributo primarytype
	if (item.marketCategory > 0) {
		std::string expectedType = marketCategoryToString(item.marketCategory);
		if (!expectedType.empty() && !hasAttr("primarytype")) {
			spdlog::warn("[ItemsXML] Item {} '{}': has marketCategory={} but missing 'primarytype'", item.id, item.name,
			             expectedType);
			issues++;
		}
	}

	// 11. isCorpse -> requer atributo corpse
	if (item.isCorpse && !hasAttr("corpse")) {
		spdlog::warn("[ItemsXML] Item {} '{}': has corpse flag but missing 'corpse' attribute", item.id, item.name);
		issues++;
	}

	return issues;
}

static std::string normalizeDescription(std::string value) {
	ttrace::utils::strings::trim(value);
	if (value.empty()) {
		return value;
	}

	std::replace(value.begin(), value.end(), '"', '\'');

	char lastChar = value.back();
	if (lastChar != '.' && lastChar != '!' && lastChar != '?') {
		value.push_back('.');
	}

	return value;
}

void ItemsDatabaseExtractor::extractFromProtobuf(ItemInfo& item, uint16_t itemId) {
	auto& db = ttrace::protocol::items::ItemDatabase::getInstance();
	if (!db.isLoaded()) {
		return;
	}

	const auto* appearance = db.getAppearance(itemId);
	if (!appearance) {
		return;
	}

	item.fromProtobuf = true;

	// Obter nome do protobuf (tem prioridade sobre o XML base)
	if (appearance->has_name()) {
		std::string protoName = appearance->name();
		if (!protoName.empty()) {
			item.name = protoName;
		}
	}

	// Obter descricao do protobuf (assets)
	if (appearance->has_description()) {
		std::string protoDescription = appearance->description();
		if (!protoDescription.empty()) {
			auto normalizedDescription = normalizeDescription(protoDescription);
			item.description = std::move(normalizedDescription);
		}
	}

	// Processar flags - extrair apenas o que o Crystal Server suporta
	if (!appearance->has_flags()) {
		return;
	}

	const auto& flags = appearance->flags();

	// Flags de tipo (para type="container", type="fluid", type="splash")
	item.isContainer = flags.container();
	item.isFluidContainer = flags.liquidcontainer();
	item.isSplash = flags.liquidpool();

	// Flags de escrita (para writeable="1", maxtextlen="X")
	if (flags.has_write()) {
		item.isWriteable = true;
		item.maxTextLength = flags.write().max_text_length();
	}
	if (flags.has_write_once()) {
		item.isWriteOnce = true;
		if (item.maxTextLength == 0) {
			item.maxTextLength = flags.write_once().max_text_length_once();
		}
	}

	// Nivel minimo (para level="X")
	if (flags.has_minimum_level()) {
		item.minimumLevel = flags.minimum_level();
	}

	// Tipo de arma (para weaponType="sword", etc)
	if (flags.has_weapon_type()) {
		item.weaponType = static_cast<int>(flags.weapon_type());
		if (item.weaponTypeName.empty()) {
			item.weaponTypeName = weaponTypeToString(item.weaponType);
		}
	}

	// Slot de vestimenta (para slotType="head", etc)
	if (flags.has_clothes()) {
		item.clothSlot = flags.clothes().slot();
		if (item.slotType.empty()) {
			item.slotType = clothSlotToString(item.clothSlot);
		}
	}

	// Slots de imbuement (para imbuementslot="X")
	if (flags.has_imbueable()) {
		item.imbuementSlots = flags.imbueable().slot_count();
	}

	// Flags de validacao - usadas para verificar se o XML base tem atributos obrigatorios
	item.isRotatable = flags.rotate();  // valida atributo rotateto
	item.isWrap = flags.wrap();         // valida atributo wrapableto
	item.isAmmo = flags.ammo();         // valida atributo slot="ammo"
	item.isCorpse = flags.corpse();     // adiciona atributo corpse se ausente

	// Categoria do mercado (para validacao de primarytype)
	if (flags.has_market()) {
		item.marketCategory = static_cast<int>(flags.market().category());
	}

	// Restricoes de vocacao (para vocation="knight,paladin")
	for (int i = 0; i < flags.restrict_to_vocation_size(); ++i) {
		item.vocations.push_back(static_cast<int>(flags.restrict_to_vocation(i)));
	}

	// Definir tipo com base nas flags
	if (item.type.empty()) {
		if (item.isContainer) {
			item.type = "container";
		} else if (item.isFluidContainer) {
			item.type = "fluid";
		} else if (item.isSplash) {
			item.type = "splash";
		}
	}
}

void ItemsDatabaseExtractor::registerItemSeen(uint16_t itemId) {
	if (itemId == 0 || itemId >= 0xFF00) {
		return;
	}

	auto& item = m_items[itemId];
	item.id = itemId;
	item.seenCount++;

	// Extrair dados abrangentes do protobuf se ainda nao feito
	if (!item.fromProtobuf) {
		extractFromProtobuf(item, itemId);
	}
}

void ItemsDatabaseExtractor::parseItemDescription(const std::string& description) {
	if (description.find("You see") == std::string::npos) {
		return;
	}

	std::regex nameRegex(R"(You see (?:a|an|the) ([^.(]+))");
	std::smatch match;

	std::string itemName;
	if (std::regex_search(description, match, nameRegex)) {
		itemName = match[1].str();
		itemName.erase(itemName.find_last_not_of(" \n\r\t") + 1);
	}

	if (itemName.empty()) {
		return;
	}

	ItemInfo* targetItem = nullptr;
	uint16_t targetId = 0;

	// Encontrar item existente com este nome
	for (auto& [id, item] : m_items) {
		if (item.name == itemName) {
			targetItem = &item;
			targetId = id;
			break;
		}
	}

	// Criar novo item se nao encontrado
	if (!targetItem) {
		static uint16_t tempId = 50000;
		targetId = tempId++;

		auto& item = m_items[targetId];
		item.id = targetId;
		item.name = itemName;
		targetItem = &item;
	}

	targetItem->lookCount++;
	parseLookDescription(*targetItem, description);

	spdlog::debug("[ItemsDB] Parsed item: {} (ID: {})", itemName, targetId);
}

void ItemsDatabaseExtractor::parseLookDescription(ItemInfo& item, const std::string& description) {
	if (item.name.empty()) {
		std::regex nameRegex(R"(You see (?:a|an) ([^.(]+))");
		std::smatch match;
		if (std::regex_search(description, match, nameRegex)) {
			item.name = match[1].str();
			item.name.erase(item.name.find_last_not_of(" \n\r\t") + 1);
		}
	}

	item.weight = extractWeight(description);
	extractAttributes(item, description);
	determineArticle(item);
	determineWeaponType(item);

	// Detectar container
	if (description.find("Vol:") != std::string::npos) {
		std::regex volRegex(R"(Vol:(\d+))");
		std::smatch match;
		if (std::regex_search(description, match, volRegex)) {
			item.containerSize = static_cast<uint16_t>(std::stoi(match[1].str()));
			item.type = "container";
			item.isContainer = true;
		}
	}

	// Detectar chaves
	if (description.find("key") != std::string::npos && description.find("(Key:") != std::string::npos) {
		item.type = "key";
	}
}

uint16_t ItemsDatabaseExtractor::extractWeight(const std::string& description) {
	std::regex weightRegex(R"(It weighs (\d+)\.(\d+) oz)");
	std::smatch match;

	if (std::regex_search(description, match, weightRegex)) {
		int whole = std::stoi(match[1].str());
		int decimal = std::stoi(match[2].str());
		return static_cast<uint16_t>(whole * 100 + decimal);
	}

	return 0;
}

void ItemsDatabaseExtractor::extractAttributes(ItemInfo& item, const std::string& description) {
	std::smatch match;

	// Armadura
	std::regex armorRegex(R"(\(Arm:(\d+)\))");
	if (std::regex_search(description, match, armorRegex)) {
		item.armor = static_cast<int16_t>(std::stoi(match[1].str()));
	}

	// Ataque
	std::regex attackRegex(R"(\(Atk:(\d+)\))");
	if (std::regex_search(description, match, attackRegex)) {
		item.attack = static_cast<int16_t>(std::stoi(match[1].str()));
	}

	// Defesa
	std::regex defenseRegex(R"(\(Def:(\d+)\))");
	if (std::regex_search(description, match, defenseRegex)) {
		item.defense = static_cast<int16_t>(std::stoi(match[1].str()));
	}

	// Defesa extra
	std::regex extraDefRegex(R"(\+(\d+)\))");
	if (std::regex_search(description, match, extraDefRegex)) {
		item.extraDefense = static_cast<int16_t>(std::stoi(match[1].str()));
	}

	// Cargas
	std::regex chargesRegex(R"(has (\d+) charges? left)");
	if (std::regex_search(description, match, chargesRegex)) {
		item.charges = static_cast<uint16_t>(std::stoi(match[1].str()));
	}

	// Alcance
	std::regex rangeRegex(R"(\(Range:(\d+)\))");
	if (std::regex_search(description, match, rangeRegex)) {
		item.range = static_cast<uint16_t>(std::stoi(match[1].str()));
	}

	// Chance de acerto
	std::regex hitChanceRegex(R"((\d+)% hit chance)");
	if (std::regex_search(description, match, hitChanceRegex)) {
		item.hitChance = static_cast<int16_t>(std::stoi(match[1].str()));
	}

	// Requisito de nivel da descricao
	std::regex levelRegex(R"(level (\d+))");
	if (std::regex_search(description, match, levelRegex)) {
		uint32_t descLevel = static_cast<uint32_t>(std::stoul(match[1].str()));
		if (item.minimumLevel == 0 || descLevel > item.minimumLevel) {
			item.minimumLevel = descLevel;
		}
	}
}

void ItemsDatabaseExtractor::determineArticle(ItemInfo& item) {
	if (item.name.empty()) {
		return;
	}

	std::string firstChar = item.name.substr(0, 1);
	std::transform(firstChar.begin(), firstChar.end(), firstChar.begin(), ::tolower);

	if (firstChar == "a" || firstChar == "e" || firstChar == "i" || firstChar == "o" || firstChar == "u") {
		item.article = "an";
	} else {
		item.article = "a";
	}

	if (item.name.find("the ") == 0) {
		item.article = "";
	}
}

void ItemsDatabaseExtractor::determineWeaponType(ItemInfo& item) {
	// Pular se ja definido pelo protobuf
	if (!item.weaponTypeName.empty()) {
		return;
	}

	// Fallback para deteccao heuristica
	std::string nameLower = item.name;
	std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);

	if (item.attack > 0) {
		if (nameLower.find("sword") != std::string::npos) {
			item.weaponTypeName = "sword";
		} else if (nameLower.find("axe") != std::string::npos) {
			item.weaponTypeName = "axe";
		} else if (nameLower.find("club") != std::string::npos || nameLower.find("hammer") != std::string::npos ||
		           nameLower.find("mace") != std::string::npos) {
			item.weaponTypeName = "club";
		} else if (nameLower.find("bow") != std::string::npos || nameLower.find("crossbow") != std::string::npos) {
			item.weaponTypeName = "distance";
		} else if (nameLower.find("wand") != std::string::npos || nameLower.find("rod") != std::string::npos) {
			item.weaponTypeName = "wand";
		} else if (nameLower.find("arrow") != std::string::npos || nameLower.find("bolt") != std::string::npos) {
			item.weaponTypeName = "ammunition";
		}
	}
}

/**
 * Auxiliar para converter XmlAttribute (do XML base) para ItemAttribute (para exportacao)
 */
static ItemAttribute xmlAttrToItemAttr(const XmlAttribute& xmlAttr) {
	ItemAttribute attr;
	attr.key = xmlAttr.key;
	attr.value = xmlAttr.value;
	// Converter filhos recursivamente
	for (const auto& child : xmlAttr.children) {
		attr.children.push_back(xmlAttrToItemAttr(child));
	}
	return attr;
}

/**
 * Auxiliar para encontrar valor de atributo recursivamente (busca atributos aninhados tambem)
 * Retorna string vazia se nao encontrado
 */
static std::string findAttrValueRecursive(const std::vector<ItemAttribute>& attrs, const std::string& key) {
	std::string lowerKey = key;
	std::transform(lowerKey.begin(), lowerKey.end(), lowerKey.begin(), ::tolower);

	for (const auto& attr : attrs) {
		std::string lk = attr.key;
		std::transform(lk.begin(), lk.end(), lk.begin(), ::tolower);
		if (lk == lowerKey) {
			return attr.value;
		}
		// Buscar nos filhos
		std::string childResult = findAttrValueRecursive(attr.children, key);
		if (!childResult.empty()) {
			return childResult;
		}
	}
	return "";
}

/**
 * Auxiliar para atualizar valor de atributo recursivamente (busca atributos aninhados tambem)
 * Retorna true se encontrado e atualizado
 */
static bool updateAttrValueRecursive(std::vector<ItemAttribute>& attrs, const std::string& key,
                                     const std::string& newValue) {
	std::string lowerKey = key;
	std::transform(lowerKey.begin(), lowerKey.end(), lowerKey.begin(), ::tolower);

	for (auto& attr : attrs) {
		std::string lk = attr.key;
		std::transform(lk.begin(), lk.end(), lk.begin(), ::tolower);
		if (lk == lowerKey) {
			attr.value = newValue;
			return true;
		}
		// Buscar nos filhos
		if (updateAttrValueRecursive(attr.children, key, newValue)) {
			return true;
		}
	}
	return false;
}

/**
 * Auxiliar para preencher um mapa com todos os atributos incluindo aninhados (para validacao)
 */
static void fillAttrMapRecursive(const std::vector<ItemAttribute>& attrs, std::map<std::string, std::string>& attrMap) {
	for (const auto& attr : attrs) {
		attrMap[attr.key] = attr.value;
		// Tambem adicionar filhos
		fillAttrMapRecursive(attr.children, attrMap);
	}
}

void ItemsDatabaseExtractor::buildMergedAttributes(ItemInfo& item, const BaseItemInfo* baseItem) {
	// Usar vetor para preservar ordem dos atributos e estrutura aninhada do XML base
	std::vector<ItemAttribute> orderedAttrs;

	// Auxiliar para encontrar indice de atributo no nivel superior (sem diferenciar maiusculas/minusculas)
	auto findAttrIndex = [&orderedAttrs](const std::string& key) -> int {
		std::string lowerKey = key;
		std::transform(lowerKey.begin(), lowerKey.end(), lowerKey.begin(), ::tolower);
		for (size_t i = 0; i < orderedAttrs.size(); ++i) {
			std::string lk = orderedAttrs[i].key;
			std::transform(lk.begin(), lk.end(), lk.begin(), ::tolower);
			if (lk == lowerKey)
				return static_cast<int>(i);
		}
		return -1;
	};

	// Auxiliar para definir ou adicionar atributo simples (preservando ordem)
	auto setAttr = [&](const std::string& key, const std::string& value) {
		if (value.empty())
			return;
		int idx = findAttrIndex(key);
		if (idx >= 0) {
			// Atualizar existente - manter maiusculas/minusculas originais da chave, atualizar valor
			orderedAttrs[idx].value = value;
		} else {
			// Adicionar novo no final
			ItemAttribute attr;
			attr.key = key;
			attr.value = value;
			orderedAttrs.push_back(attr);
		}
	};

	// 1. Primeiro, carregar TODOS os atributos do XML base (preservando ordem e aninhamento)
	if (baseItem) {
		for (const auto& xmlAttr : baseItem->attributes) {
			orderedAttrs.push_back(xmlAttrToItemAttr(xmlAttr));
		}
	}

	// 2. Comparar e registrar diferencas de nome entre appearances e XML base
	if (baseItem && item.fromProtobuf && !item.name.empty() && !baseItem->name.empty()) {
		if (item.name != baseItem->name) {
			spdlog::info("[ItemsXML] Item {}: name differs - appearances='{}' vs base='{}'", item.id, item.name,
			             baseItem->name);
		}
	}

	// Auxiliar para verificar e definir atributo (verifica aninhados primeiro, so adiciona se nao encontrado)
	auto checkAndSetAttr = [&](const std::string& key, const std::string& value, const std::string& displayName) {
		if (value.empty())
			return;

		std::string existingValue = findAttrValueRecursive(orderedAttrs, key);
		if (!existingValue.empty()) {
			// Encontrado em atributos aninhados
			if (existingValue != value) {
				spdlog::warn("[ItemsXML] Item {} '{}': {} differs - appearances='{}' vs base='{}' - updating", item.id,
				             item.name, displayName, value, existingValue);
				updateAttrValueRecursive(orderedAttrs, key, value);
			}
			// Nao adicionar no nivel superior se ja existe aninhado
		} else {
			// Nao encontrado aninhado, adicionar no nivel superior
			setAttr(key, value);
		}
	};

	// 3. Entao, adicionar/sobrescrever APENAS com dados protobuf que correspondem a atributos do Crystal Server
	if (item.fromProtobuf) {
		if (!item.description.empty()) {
			checkAndSetAttr("description", item.description, "description");
		}
		if (!item.type.empty()) {
			setAttr("type", item.type);
		}

		// weaponType - verificar aninhados primeiro
		if (!item.weaponTypeName.empty()) {
			checkAndSetAttr("weaponType", item.weaponTypeName, "weaponType");
		}

		// slotType/slot - verificar aninhados primeiro
		if (!item.slotType.empty()) {
			std::string existingSlot = findAttrValueRecursive(orderedAttrs, "slot");
			std::string existingSlotType = findAttrValueRecursive(orderedAttrs, "slotType");

			if (!existingSlot.empty()) {
				// Encontrado atributo 'slot' aninhado
				if (existingSlot != item.slotType) {
					spdlog::warn("[ItemsXML] Item {} '{}': slot differs - appearances='{}' vs base='{}' - updating", item.id,
					             item.name, item.slotType, existingSlot);
					updateAttrValueRecursive(orderedAttrs, "slot", item.slotType);
				}
				// Nao adicionar slotType se slot ja existe
			} else if (!existingSlotType.empty()) {
				// Encontrado slotType existente
				if (existingSlotType != item.slotType) {
					spdlog::warn("[ItemsXML] Item {} '{}': slotType differs - appearances='{}' vs base='{}' - updating", item.id,
					             item.name, item.slotType, existingSlotType);
					setAttr("slotType", item.slotType);
				}
			} else {
				// Nenhum slot ou slotType existe, adicionar slotType
				setAttr("slotType", item.slotType);
			}
		}

		if (item.imbuementSlots > 0) {
			setAttr("imbuementslot", std::to_string(item.imbuementSlots));
		}
		if (item.isWriteable || item.isWriteOnce) {
			setAttr("writeable", "1");
			if (item.maxTextLength > 0) {
				setAttr("maxtextlen", std::to_string(item.maxTextLength));
			}
		}

		// vocacao - verificar aninhados primeiro
		if (!item.vocations.empty()) {
			std::string vocStr;
			for (size_t i = 0; i < item.vocations.size(); ++i) {
				if (i > 0)
					vocStr += ",";
				std::string vs = vocationToString(item.vocations[i]);
				if (!vs.empty())
					vocStr += vs;
			}
			if (!vocStr.empty()) {
				checkAndSetAttr("vocation", vocStr, "vocation");
			}
		}
	}

	// 4. Adicionar/sobrescrever com observacoes em tempo de execucao (maior prioridade)
	if (item.weight > 0) {
		setAttr("weight", std::to_string(item.weight));
	}
	if (item.armor > 0) {
		setAttr("armor", std::to_string(item.armor));
	}
	if (item.attack > 0) {
		setAttr("attack", std::to_string(item.attack));
	}
	if (item.defense > 0) {
		setAttr("defense", std::to_string(item.defense));
	}
	if (item.extraDefense > 0) {
		setAttr("extradef", std::to_string(item.extraDefense));
	}
	if (item.containerSize > 0) {
		setAttr("containersize", std::to_string(item.containerSize));
	}
	if (item.charges > 0) {
		setAttr("charges", std::to_string(item.charges));
	}
	if (item.range > 0) {
		setAttr("range", std::to_string(item.range));
	}
	if (item.hitChance > 0) {
		setAttr("hitchance", std::to_string(item.hitChance));
	}

	// level - verificar aninhados primeiro
	if (item.minimumLevel > 0) {
		checkAndSetAttr("level", std::to_string(item.minimumLevel), "level");
	}

	// 5. Validar atributos com base nas flags do protobuf (apenas registra avisos, nao adiciona)
	if (item.fromProtobuf) {
		std::map<std::string, std::string> attrMap;
		fillAttrMapRecursive(orderedAttrs, attrMap);
		validateAndFixItem(item, attrMap);
	}

	// Definir atributos finais (preservando estrutura aninhada)
	item.attributes = std::move(orderedAttrs);
}

bool ItemsDatabaseExtractor::exportToCrystalXml(const std::string& filepath) {
	try {
		std::ofstream file(filepath);
		if (!file) {
			spdlog::error("[ItemsExtractor] Failed to open file: {}", filepath);
			return false;
		}

		// Cabecalho
		file << "<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?>\n";
		file << "<items>\n";

		// Auxiliar para escrever atributos recursivamente (trata atributos aninhados)
		std::function<void(const std::vector<ItemAttribute>&, int)> writeAttributes;
		writeAttributes = [&file, &writeAttributes](const std::vector<ItemAttribute>& attrs, int indent) {
			std::string indentStr(indent, '\t');
			for (const auto& attr : attrs) {
				if (attr.children.empty()) {
					// Atributo simples - tag auto-fechante
					file << indentStr << "<attribute key=\"" << ttrace::utils::strings::xmlEscape(attr.key) << "\" value=\""
					     << ttrace::utils::strings::xmlEscape(attr.value) << "\"/>\n";
				} else {
					// Atributo aninhado - tem filhos
					file << indentStr << "<attribute key=\"" << ttrace::utils::strings::xmlEscape(attr.key) << "\" value=\""
					     << ttrace::utils::strings::xmlEscape(attr.value) << "\">\n";
					// Escrever filhos com indentacao aumentada
					writeAttributes(attr.children, indent + 1);
					file << indentStr << "</attribute>\n";
				}
			}
		};

		// Auxiliar para escrever um unico item ou intervalo
		auto writeItem = [&file, &writeAttributes](uint16_t fromId, uint16_t toId, const std::string& article,
		                                           const std::string& name, const std::vector<ItemAttribute>& attributes) {
			if (fromId == toId) {
				file << "\t<item id=\"" << fromId << "\"";
			} else {
				file << "\t<item fromid=\"" << fromId << "\" toid=\"" << toId << "\"";
			}

			if (!article.empty()) {
				file << " article=\"" << ttrace::utils::strings::xmlEscape(article) << "\"";
			}

			file << " name=\"" << ttrace::utils::strings::xmlEscape(name) << "\"";

			if (attributes.empty()) {
				file << "/>\n";
			} else {
				file << ">\n";
				writeAttributes(attributes, 2);
				file << "\t</item>\n";
			}
		};

		// Coletar TODOS os IDs de itens de todas as fontes
		std::set<uint32_t> allIds;

		// Dos itens extraidos
		for (const auto& [id, item] : m_items) {
			allIds.insert(id);
		}

		// Do XML base
		for (const auto& [id, baseItem] : m_baseXmlLoader.getAllItems()) {
			allIds.insert(id);
		}

		// Do appearances.dat (itens com nomes)
		auto& db = ttrace::protocol::items::ItemDatabase::getInstance();
		if (db.isLoaded()) {
			for (auto id : db.getAllItemIds()) {
				std::string name = db.getItemName(id);
				if (!name.empty()) {
					allIds.insert(id);
				}
			}
		}

		// Ordenar todos os IDs
		std::vector<uint32_t> sortedIds(allIds.begin(), allIds.end());
		std::sort(sortedIds.begin(), sortedIds.end());

		// Construir mapa de itens processados
		struct ProcessedItem {
			uint16_t id = 0;
			std::string name;
			std::string article;
			std::vector<ItemAttribute> attributes;
			uint16_t originalRangeFrom = 0;  // Info de intervalo original do XML base
			uint16_t originalRangeTo = 0;
		};

		std::map<uint16_t, ProcessedItem> processedItems;

		for (auto rawId : sortedIds) {
			if (rawId == 0 || rawId > std::numeric_limits<uint16_t>::max()) {
				continue;
			}
			uint16_t id = static_cast<uint16_t>(rawId);

			ItemInfo itemCopy;
			auto extractedIt = m_items.find(id);
			if (extractedIt != m_items.end()) {
				itemCopy = extractedIt->second;
			} else {
				itemCopy.id = id;
				extractFromProtobuf(itemCopy, id);
			}

			const BaseItemInfo* baseItem = m_baseXmlLoader.getBaseItem(id);
			if (baseItem) {
				if (itemCopy.name.empty())
					itemCopy.name = baseItem->name;
				if (itemCopy.article.empty())
					itemCopy.article = baseItem->article;
			}

			if (itemCopy.name.empty())
				continue;

			buildMergedAttributes(itemCopy, baseItem);

			ProcessedItem pi;
			pi.id = id;
			pi.name = itemCopy.name;
			pi.article = itemCopy.article;
			pi.attributes = itemCopy.attributes;
			if (baseItem) {
				pi.originalRangeFrom = baseItem->rangeFromId;
				pi.originalRangeTo = baseItem->rangeToId;
			}
			processedItems[id] = pi;
		}

		// Auxiliar para comparar atributos (incluindo filhos aninhados)
		std::function<bool(const std::vector<ItemAttribute>&, const std::vector<ItemAttribute>&)> attrsEqual;
		attrsEqual = [&attrsEqual](const std::vector<ItemAttribute>& a, const std::vector<ItemAttribute>& b) -> bool {
			if (a.size() != b.size())
				return false;
			for (size_t i = 0; i < a.size(); ++i) {
				if (a[i].key != b[i].key || a[i].value != b[i].value)
					return false;
				if (!attrsEqual(a[i].children, b[i].children))
					return false;
			}
			return true;
		};

		// Escrever itens em ordem de ID, preservando intervalos originais quando possivel
		std::set<uint16_t> writtenIds;
		size_t exportedCount = 0;

		for (auto it = processedItems.begin(); it != processedItems.end();) {
			const auto& current = it->second;

			// Verificar se este item pertence a um intervalo original que deve ser preservado
			if (current.originalRangeFrom > 0 && current.id == current.originalRangeFrom) {
				// Este e o inicio de um intervalo original - verificar se podemos mante-lo como intervalo
				bool keepAsRange = true;
				uint16_t rangeEnd = current.originalRangeTo;

				// Verificar se todos os itens no intervalo tem as mesmas propriedades
				for (auto rid = current.originalRangeFrom; rid <= rangeEnd && keepAsRange; ++rid) {
					auto rit = processedItems.find(rid);
					if (rit == processedItems.end()) {
						keepAsRange = false;
					} else if (rit->second.name != current.name || rit->second.article != current.article ||
					           !attrsEqual(rit->second.attributes, current.attributes)) {
						keepAsRange = false;
					}
				}

				if (keepAsRange) {
					// Escrever como intervalo
					writeItem(current.originalRangeFrom, rangeEnd, current.article, current.name, current.attributes);
					for (auto rid = current.originalRangeFrom; rid <= rangeEnd; ++rid) {
						writtenIds.insert(rid);
						exportedCount++;
					}
					// Pular para apos o intervalo
					while (it != processedItems.end() && it->first <= rangeEnd) {
						++it;
					}
					continue;
				}
			}

			// Escrever como item individual se ainda nao escrito
			if (!writtenIds.count(current.id)) {
				writeItem(current.id, current.id, current.article, current.name, current.attributes);
				writtenIds.insert(current.id);
				exportedCount++;
			}
			++it;
		}

		file << "</items>\n";
		file.close();

		spdlog::info("[ItemsExtractor] Exported {} items to Crystal Server format: {}", exportedCount, filepath);

		if (m_baseXmlLoader.isLoaded()) {
			spdlog::info("[ItemsExtractor] Merged with {} base items from {}", m_baseXmlLoader.getItemCount(),
			             m_baseXmlLoader.getLoadedPath());
		}

		return true;

	} catch (const std::exception& e) {
		spdlog::error("[ItemsExtractor] Failed to export: {}", e.what());
		return false;
	}
}

}  // namespace ttrace::extractor
