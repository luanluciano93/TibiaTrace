#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ttrace::protocol {

// ============================================================================
// OutfitData - Dados de getOutfit()
// [SYNC] getOutfit em ServerPackets.hpp
// ============================================================================
struct OutfitData {
	uint16_t lookType = 0;
	uint16_t lookTypeEx = 0;  // ID do item quando usado como outfit (quando lookType == 0)
	uint8_t lookHead = 0;
	uint8_t lookBody = 0;
	uint8_t lookLegs = 0;
	uint8_t lookFeet = 0;
	uint8_t lookAddons = 0;

	bool hasOutfit() const { return lookType != 0 || lookTypeEx != 0; }

	bool isItemOutfit() const { return lookType == 0 && lookTypeEx != 0; }
};

// ============================================================================
// MountData - Dados de getMount()
// [SYNC] getMount em ServerPackets.hpp
// ============================================================================
struct MountData {
	uint16_t lookMount = 0;
	uint8_t lookMountHead = 0;
	uint8_t lookMountBody = 0;
	uint8_t lookMountLegs = 0;
	uint8_t lookMountFeet = 0;

	bool hasMount() const { return lookMount != 0; }
};

// ============================================================================
// CreatureIconData - Entrada unica de icone de getCreatureIcon()
// [SYNC] getCreatureIcon em ServerPackets.hpp
// ============================================================================
struct CreatureIconEntry {
	uint8_t icon = 0;
	uint8_t iconCategory = 0;
	uint16_t iconCount = 0;
};

struct CreatureIconData {
	std::vector<CreatureIconEntry> icons;

	bool hasIcons() const { return !icons.empty(); }

	uint8_t count() const { return static_cast<uint8_t>(icons.size()); }
};

// ============================================================================
// ContainerData - Dados de tipo de container para itens
// ============================================================================
struct ContainerData {
	uint8_t containerType = 0;
	uint32_t lootCategoryFlags = 0;  // Para containerType 1 (LootContainer)
	uint32_t quiverAmount = 0;       // Para containerType 2 (Quiver)
	uint32_t managerLoot = 0;        // Para containerType 3, 9 (Manager)
	uint32_t managerObtain = 0;      // Para containerType 3, 9 (Manager)
	uint32_t obtainObtain = 0;       // Para containerType 8 (Obtain)
	uint32_t lootFlags = 0;          // Para containerType 11
	uint32_t ammoTotal = 0;          // Para containerType 11
	uint32_t obtainFlags = 0;        // Para containerType 11
};

// ============================================================================
// PodiumData - Dados especificos de podio
// ============================================================================
struct PodiumData {
	OutfitData outfit;
	MountData mount;
	uint8_t lookDirection = 0;
	bool podiumVisible = false;
};

// ============================================================================
// ItemData - Dados completos de getItem()
// [SYNC] getItem em ServerPackets.hpp
// ============================================================================
struct ItemData {
	uint16_t itemId = 0;
	uint8_t count = 1;       // Para itens empilhaveis
	uint8_t fluidType = 0;   // Para containers de fluido/splash
	uint8_t tier = 0;        // Para itens com upgradeClassification
	uint32_t decayTime = 0;  // Para itens com clockExpire/expire/expireStop
	bool isTimerBrandNew = false;
	uint32_t charges = 0;  // Para itens com wearOut
	bool isChargeBrandNew = false;
	uint16_t decoKitId = 0;  // Para itens decoKit (ID do item embrulhado)

	// Dados especificos de container
	bool isContainer = false;
	ContainerData containerData;

	// Dados especificos de podio
	bool isPodium = false;
	PodiumData podiumData;

	// Metadados
	bool isValid = false;           // Verdadeiro se o item foi parseado com sucesso
	bool existsInDatabase = false;  // Verdadeiro se o item existe no ItemDatabase
};

// ============================================================================
// CreatureData - Dados completos de getCreature()
// [SYNC] getCreature em ServerPackets.hpp
// ============================================================================
struct CreatureData {
	// Tipo de instancia (do protocolo)
	uint16_t instanceType = 0;  // UNKNOWN_CREATURE, OUTDATED_CREATURE, CREATURE

	// Identificacao basica
	uint32_t creatureId = 0;
	uint32_t removeId = 0;     // Para UNKNOWN_CREATURE (criatura a remover)
	uint8_t creatureType = 0;  // Player, Monster, NPC, Summon, etc.
	uint32_t masterId = 0;     // Para invocacoes
	std::string name;

	// Vida e movimento
	uint8_t healthPercent = 0;
	uint8_t direction = 0;  // 0=Norte, 1=Leste, 2=Sul, 3=Oeste
	uint16_t stepSpeed = 0;
	bool canWalkthroughEx = false;

	// Aparencia
	OutfitData outfit;
	MountData mount;

	// Informacao de luz
	uint8_t lightLevel = 0;
	uint8_t lightColor = 0;

	// Icones
	CreatureIconData icons;

	// Indicadores de status
	uint8_t skull = 0;        // Caveira de PK
	uint8_t partyShield = 0;  // Status de party
	uint8_t guildEmblem = 0;  // Emblema de guild

	// Informacao de tipo adicional
	uint8_t creatureType2 = 0;     // Tipo secundario de criatura
	uint8_t vocationClientId = 0;  // Para jogadores

	// Elementos de UI
	uint8_t speechBubble = 0;    // Tipo de balao de fala
	uint8_t markUnmarked = 0;    // Indicador de marca
	uint8_t inspectionType = 0;  // Tipo de inspecao

	// Metadados
	bool isValid = false;  // Verdadeiro se a criatura foi parseada com sucesso

	bool isKnown() const { return instanceType == 0x61; }  // OUTDATED_CREATURE

	bool isUnknown() const { return instanceType == 0x62; }  // UNKNOWN_CREATURE

	bool isSimple() const { return instanceType == 0x63; }  // CREATURE
};

}  // namespace ttrace::protocol
