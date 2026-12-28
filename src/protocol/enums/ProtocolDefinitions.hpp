#pragma once

#include <cstdint>
#include <string>

// As faixas globais do magic_enum (MAGIC_ENUM_RANGE_MIN/MAX) vêm do pch.hpp
#include <magic_enum/magic_enum.hpp>

namespace ttrace::protocol::enums {

enum CreatureInstanceType : uint8_t {
	UNKNOWN_CREATURE = 97,   // 0x61
	OUTDATED_CREATURE = 98,  // 0x62
	CREATURE = 99,           // 0x63
};

// ============================================================================
// DIRECOES
// ============================================================================
enum Direction : uint8_t {
	DIRECTION_NORTH = 0,
	DIRECTION_EAST = 1,
	DIRECTION_SOUTH = 2,
	DIRECTION_WEST = 3,
	DIRECTION_SOUTHWEST = 4,
	DIRECTION_SOUTHEAST = 5,
	DIRECTION_NORTHWEST = 6,
	DIRECTION_NORTHEAST = 7,
	DIRECTION_NONE = 8
};

// ============================================================================
// MODOS DE COMBATE
// ============================================================================
enum FightMode_t : uint8_t { FIGHTMODE_ATTACK = 1, FIGHTMODE_BALANCED = 2, FIGHTMODE_DEFENSE = 3 };

// ============================================================================
// ACOES DA LOJA
// ============================================================================
enum GameStoreActionType : uint8_t {
	OPEN_HOME = 0,
	OPEN_PREMIUM_BOOST = 1,
	OPEN_CATEGORY = 2,
	OPEN_USEFUL_THINGS = 3,
	OPEN_OFFER = 4,
	OPEN_SEARCH = 5,
};

// ============================================================================
// CLASSES DE FALA (CHAT)
// ============================================================================
enum SpeakClasses : uint8_t {
	TALKTYPE_NONE = 0,
	TALKTYPE_SAY = 1,
	TALKTYPE_WHISPER = 2,
	TALKTYPE_YELL = 3,
	TALKTYPE_PRIVATE_FROM = 4,
	TALKTYPE_PRIVATE_TO = 5,
	TALKTYPE_CHANNEL_MANAGER = 6,
	TALKTYPE_CHANNEL_Y = 7,
	TALKTYPE_CHANNEL_O = 8,
	TALKTYPE_SPELL_USE = 9,
	TALKTYPE_PRIVATE_NP = 10,
	TALKTYPE_NPC_UNKOWN = 11,
	TALKTYPE_PRIVATE_PN = 12,
	TALKTYPE_BROADCAST = 13,
	TALKTYPE_CHANNEL_R1 = 14,
	TALKTYPE_PRIVATE_RED_FROM = 15,
	TALKTYPE_PRIVATE_RED_TO = 16,
	TALKTYPE_MONSTER_SAY = 36,
	TALKTYPE_MONSTER_YELL = 37,
	TALKTYPE_MONSTER_LAST_OLDPROTOCOL = 38,
	// Adicao customizada de alguns servidores (nao esta no Crystal Server),
	// seguindo o mesmo layout de SAY/WHISPER/YELL: U8 type + Position + String.
	TALKTYPE_CUSTOM_52 = 52,
	TALKTYPE_CHANNEL_R2 = 0xFF
};

// ============================================================================
// CLASSES DE MENSAGEM
// ============================================================================
enum MessageClasses : uint8_t {
	MESSAGE_EVENT_ORANGE = 0x13,
	MESSAGE_STATUS_CONSOLE_ORANGE = 0x11,
	MESSAGE_INFO_DESCR = 0x14,
	MESSAGE_DAMAGE_DEALT = 0x17,
	MESSAGE_DAMAGE_RECEIVED = 0x18,
	MESSAGE_HEALED = 0x19,
	MESSAGE_EXPERIENCE = 0x1A,
	MESSAGE_DAMAGE_OTHERS = 0x1B,
	MESSAGE_HEALED_OTHERS = 0x1C,
	MESSAGE_EXPERIENCE_OTHERS = 0x1D,
	MESSAGE_EVENT_ADVANCE = 0x1E,
	MESSAGE_EVENT_DEFAULT = 0x1F,
	MESSAGE_STATUS_DEFAULT = 0x11,
	MESSAGE_LOOT = 0x15,
	MESSAGE_TRADE_NPC = 0x16,
	MESSAGE_GUILD = 0x21,
	MESSAGE_PARTY_MANAGEMENT = 0x22,
	MESSAGE_PARTY = 0x23,
	MESSAGE_EVENT_ADVANCE_NEW = 0x24,
	MESSAGE_LOOK = 0x25,
	MESSAGE_FAILURE = 0x26,
	MESSAGE_BLUE = 0x27,
	MESSAGE_RED = 0x28
};

// ============================================================================
// CATEGORIAS DE OBJETOS
// ============================================================================
enum ObjectCategory_t : uint8_t {
	OBJECTCATEGORY_NONE = 0,
	OBJECTCATEGORY_ARMORS = 1,
	OBJECTCATEGORY_AMULETS = 2,
	OBJECTCATEGORY_BOOTS = 3,
	OBJECTCATEGORY_CONTAINERS = 4,
	OBJECTCATEGORY_DECORATION = 5,
	OBJECTCATEGORY_FOOD = 6,
	OBJECTCATEGORY_HELMETS_HATS = 7,
	OBJECTCATEGORY_LEGS = 8,
	OBJECTCATEGORY_OTHERS = 9,
	OBJECTCATEGORY_POTIONS = 10,
	OBJECTCATEGORY_RINGS = 11,
	OBJECTCATEGORY_RUNES = 12,
	OBJECTCATEGORY_SHIELDS = 13,
	OBJECTCATEGORY_TOOLS = 14,
	OBJECTCATEGORY_VALUABLES = 15,
	OBJECTCATEGORY_AMMO = 16,
	OBJECTCATEGORY_AXES = 17,
	OBJECTCATEGORY_CLUBS = 18,
	OBJECTCATEGORY_DISTANCE_WEAPONS = 19,
	OBJECTCATEGORY_SWORDS = 20,
	OBJECTCATEGORY_WANDS_RODS = 21,
	OBJECTCATEGORY_PREMIUM_SCROLLS = 22,
	OBJECTCATEGORY_TIBIA_COINS = 23,
	OBJECTCATEGORY_CREATURE_PRODUCTS = 24,
	OBJECTCATEGORY_GOLD = 25
};

// ============================================================================
// FILTRO DE LOOT RAPIDO
// ============================================================================
enum QuickLootFilter_t : uint8_t { QUICKLOOTFILTER_OFF = 0, QUICKLOOTFILTER_SKIPPED = 1, QUICKLOOTFILTER_ACCEPTED = 2 };

// ============================================================================
// ACAO DO ANALISADOR DE PARTY
// ============================================================================
enum PartyAnalyzerAction_t : uint8_t {
	PARTYANALYZERACTION_RESET = 0,
	PARTYANALYZERACTION_PRICETYPE = 1,
	PARTYANALYZERACTION_PRICEVALUE = 2
};

// ============================================================================
// TIPO DE HIGHSCORE
// ============================================================================
enum HighscoreType_t : uint8_t { HIGHSCORE_GETENTRIES = 0, HIGHSCORE_OURRANK = 1 };

// ============================================================================
// TIPO DE INSPECAO
// ============================================================================
enum InspectionType_t : uint8_t {
	INSPECT_NORMALOBJECT = 0,
	INSPECT_NPCTRADE = 1,
	INSPECT_PLAYERTRADE = 2,
	INSPECT_CYCLOPEDIA = 3,
	INSPECT_PROFICIENCY = 4
};

// ============================================================================
// CATEGORIA DE BUG
// ============================================================================
enum BugCategory : uint8_t {
	BUG_CATEGORY_MAP = 0,
	BUG_CATEGORY_TYPO = 1,
	BUG_CATEGORY_TECHNICAL = 2,
	BUG_CATEGORY_OTHER = 3
};

// ============================================================================
// ACAO DE PREY
// ============================================================================
enum PreyAction_t : uint8_t {
	PreyAction_ListReroll = 0,
	PreyAction_ListAll = 1,
	PreyAction_ListAll_Selection = 2,
	PreyAction_BonusReroll = 3,
	PreyAction_MonsterSelection = 4,
	PreyAction_Option = 5
};

// ============================================================================
// TIPO DE INFORMACAO DE PERSONAGEM DA CYCLOPEDIA
// ============================================================================
enum CyclopediaCharacterInfoTypeEnums : uint8_t {
	CYCLOPEDIA_INFO_BASE_INFORMATION = 0,
	CYCLOPEDIA_INFO_GENERAL_STATS = 1,
	CYCLOPEDIA_INFO_COMBAT_STATS = 2,
	CYCLOPEDIA_INFO_RECENT_DEATHS = 3,
	CYCLOPEDIA_INFO_RECENT_PVP_KILLS = 4,
	CYCLOPEDIA_INFO_ACHIEVEMENTS = 5,
	CYCLOPEDIA_INFO_ITEM_SUMMARY = 6,
	CYCLOPEDIA_INFO_OUTFITS_MOUNTS = 7,
	CYCLOPEDIA_INFO_STORE_SUMMARY = 8,
	CYCLOPEDIA_INFO_INSPECTION = 9,
	CYCLOPEDIA_INFO_BADGES = 10,
	CYCLOPEDIA_INFO_TITLES = 11,
	CYCLOPEDIA_INFO_WHEEL = 12,
	CYCLOPEDIA_INFO_OFFENCE_STATS = 13,
	CYCLOPEDIA_INFO_DEFENCE_STATS = 14,
	CYCLOPEDIA_INFO_MISC_STATS = 15
};

// ============================================================================
// RACA DO BESTIARIO
// ============================================================================
enum BestiaryType_t : uint8_t { BESTY_RACE_NONE = 0, BESTY_RACE_FIRST = 0, BESTY_RACE_LAST = 5 };

// ============================================================================
// REQUISICAO DE MERCADO
// ============================================================================
enum MarketRequest_t : uint8_t {
	MARKETREQUEST_OWN_HISTORY = 1,
	MARKETREQUEST_OWN_OFFERS = 2,
	MARKETREQUEST_ITEM_BROWSE = 3,
};

// ============================================================================
// JANELA DE IMBUEMENT
// ============================================================================
enum Imbuement_Window_t : uint8_t {
	IMBUEMENT_WINDOW_CHOICE = 0,
	IMBUEMENT_WINDOW_SELECT_ITEM = 1,
	IMBUEMENT_WINDOW_SCROLL = 2,
};

// ============================================================================
// PROFICIENCIA DE ARMA
// ============================================================================
enum WeaponProficiency_t : uint8_t {
	WEAPON_PROFICIENCY_ITEM_INFO = 0,
	WEAPON_PROFICIENCY_LIST_INFO = 1,
	WEAPON_PROFICIENCY_RESET_PERKS = 2,
	WEAPON_PROFICIENCY_APPLY_PERKS = 3,
	// 15.30+
	WEAPON_PROFICIENCY_MODIFY_SLOT = 4,
	WEAPON_PROFICIENCY_REFINE_SLOT = 5,
	WEAPON_PROFICIENCY_MAXIMISE_SLOT = 6,
	WEAPON_PROFICIENCY_RESHAPE_SLOT = 7,
	WEAPON_PROFICIENCY_PICK_OFFER = 8,
	WEAPON_PROFICIENCY_CLEAR_SLOT = 9
};

// ============================================================================
// RUNA DE CHARM
// ============================================================================
enum charmRune_t : uint8_t {
	CHARM_NONE = 0,
	CHARM_WOUND = 1,
	CHARM_ENFLAME = 2,
	CHARM_POISON = 3,
	CHARM_FREEZE = 4,
	CHARM_ZAP = 5,
	CHARM_CURSE = 6,
	CHARM_CRIPPLE = 7,
	CHARM_PARRY = 8,
	CHARM_DODGE = 9,
	CHARM_ADRENALINE = 10,
	CHARM_NUMB = 11,
	CHARM_CLEANSE = 12,
	CHARM_BLESS = 13,
	CHARM_SCAVENGE = 14,
	CHARM_GUT = 15,
	CHARM_LOW = 16
};

// ============================================================================
// TIPOS DE RECURSO
// ============================================================================

enum ResourceTypes : uint8_t {
	RESOURCE_BANK = 0,
	RESOURCE_INVENTORY_MONEY = 1,
	RESOURCE_INVENTORY_CURRENCY_CUSTOM = 2,
	RESOURCE_PREY_CARDS = 10,

	RESOURCE_REWARD_COLLECTION = 20,
	RESOURCE_REWARD_STREAK = 21,

	RESOURCE_CHARM = 30,
	RESOURCE_MINOR_CHARM = 31,
	RESOURCE_MAX_CHARM = 32,
	RESOURCE_MAX_MINOR_CHARM = 33,

	RESOURCE_TASK_HUNTING = 50,
	RESOURCE_NPC_TRADE_QUEST_FLAG_CURRENCY = 60,
	RESOURCE_FORGE_DUST = 70,
	RESOURCE_FORGE_SLIVER = 71,
	RESOURCE_FORGE_CORES = 72,
	RESOURCE_LUNAR_ASCENSION_ORB = 73,

	// Tibia 15.20+: tipo novo, nome ainda nao identificado.
	// Decodificacao da wire (log de 2026-05-03): 1 byte op + 1 byte type
	// + 4 bytes u32 = 6 bytes total (mesmo formato de BOUNTY/SOULSEALS).
	RESOURCE_UNKNOWN_80 = 80,

	RESOURCE_LESSER_GEMS = 81,
	RESOURCE_REGULAR_GEMS = 82,
	RESOURCE_GREATER_GEMS = 83,
	RESOURCE_LESSER_FRAGMENT = 84,
	RESOURCE_GREATER_FRAGMENT = 85,
	RESOURCE_BOUNTY_POINTS = 86,
	RESOURCE_SOULSEALS_POINTS = 87,
};

enum ScreenshotAndBannerTypes : uint8_t {
	SCREENSHOT_AND_BANNER_TYPE_NONE = 0,
	SCREENSHOT_AND_BANNER_TYPE_BANNER_INFO = 1,
	SCREENSHOT_AND_BANNER_TYPE_ACHIEVEMENT = 2,
	SCREENSHOT_AND_BANNER_TYPE_TITLE = 3,
	SCREENSHOT_AND_BANNER_TYPE_LEVEL = 4,
	SCREENSHOT_AND_BANNER_TYPE_SKILL = 5,
	SCREENSHOT_AND_BANNER_TYPE_BESTIARY_PROGRESS = 6,
	SCREENSHOT_AND_BANNER_TYPE_BOSSTIARY_PROGRESS = 7,
	SCREENSHOT_AND_BANNER_TYPE_QUEST = 8,
	SCREENSHOT_AND_BANNER_TYPE_COSMETIC = 9,
	SCREENSHOT_AND_BANNER_TYPE_PROFICIENCY = 10,
	SCREENSHOT_AND_BANNER_TYPE_BOUNTY_TASK = 11,
	SCREENSHOT_AND_BANNER_TYPE_WEEKLY_TASK_SPECIFIC = 12,
	SCREENSHOT_AND_BANNER_TYPE_SPELL = 13,
	SCREENSHOT_AND_BANNER_TYPE_LEADER_MONSTER = 14
};

enum BannerTypes : uint8_t {
	BANNER_TYPE_NONE = 0,
	BANNER_TYPE_BOSSDEFEATED = 1,
	BANNER_TYPE_DEATHPVE = 2,  // depreciado, agora dispara por mensagem de morte
	BANNER_TYPE_DEATHPVP = 3,  // depreciado, agora dispara por mensagem de morte
	BANNER_TYPE_PLAYERKILLASSIST = 4,
	BANNER_TYPE_PLAYERKILL = 5,
	BANNER_TYPE_PLAYERATTACKING = 6,
	BANNER_TYPE_TREASUREFOUND = 7,
	BANNER_TYPE_GIFTOFLIFE = 8,

	// popups que so aparecem para personagens sem vocacao
	BANNER_TYPE_ATTACKSTOPPED = 9,
	BANNER_TYPE_CAPACITYLIMIT = 10,
	BANNER_TYPE_OUTOFAMMO = 11,
	BANNER_TYPE_TARGETTOOCLOSE = 12,
	BANNER_TYPE_OUTOFSOULPOINTS = 13,
	BANNER_TYPE_TUTORIALCOMPLETE = 14  // novo popup de conclusao do tutorial "off to new shores"
};

enum CyclopediaMapDataTypes : uint8_t {
	MINI_MAP_MARKER = 0,
	DISCOVERY_DATA = 1,
	ACTIVE_RAID = 2,
	IMMINENT_RAID_MAIN_AREA = 3,
	IMMINENT_RAID_SUBAREA = 4,
	SET_DISCOVERY_AREA = 5,
	PASSAGE = 6,
	SUBAREA_MONSTERS = 7,
	MONSTER_BESTIARY = 8,
	DONATIONS = 9,
	SET_CURRENT_AREA = 10,
	SET_EXPLORING_AREA = 11,
};

// Subtipos do pacote SERVER_FRIEND_SYSTEM_DATA (0x74)
enum FriendSystemDataTypes : uint8_t {
	FRIEND_SYSTEM_DATA_ERROR = 0,
	FRIEND_SYSTEM_DATA_NEW_INVITATION = 1,
	FRIEND_SYSTEM_DATA_LIST = 2,
	FRIEND_SYSTEM_DATA_INVITATIONS = 3,
	FRIEND_SYSTEM_DATA_BLACKLIST = 4,
	FRIEND_SYSTEM_DATA_PROFILE = 5,
	FRIEND_SYSTEM_DATA_BADGES = 6,
	FRIEND_SYSTEM_DATA_NEW_FRIEND = 7,
	FRIEND_SYSTEM_DATA_SETTINGS = 8,
};

enum SkillsEnums : int8_t {
	SKILL_NONE = -1,
	SKILL_FIST = 0,
	SKILL_CLUB = 1,
	SKILL_SWORD = 2,
	SKILL_AXE = 3,
	SKILL_DISTANCE = 4,
	SKILL_SHIELD = 5,
	SKILL_FISHING = 6,
	SKILL_CRITICAL_HIT_CHANCE = 7,
	SKILL_CRITICAL_HIT_DAMAGE = 8,
	SKILL_LIFE_LEECH_CHANCE = 9,
	SKILL_LIFE_LEECH_AMOUNT = 10,
	SKILL_MANA_LEECH_CHANCE = 11,
	SKILL_MANA_LEECH_AMOUNT = 12,

	SKILL_MAGLEVEL = 13,
	SKILL_LEVEL = 14,

	SKILL_FIRST = SKILL_FIST,
	SKILL_LAST = SKILL_MANA_LEECH_AMOUNT
};

enum BannerSkillsEnums : uint8_t {
	BANNER_SKILL_MAGLEVEL = 1,
	BANNER_SKILL_SWORD = 2,
	BANNER_SKILL_CLUB = 3,
	BANNER_SKILL_AXE = 4,
	BANNER_SKILL_FIST = 5,
	BANNER_SKILL_DISTANCE = 6,
	BANNER_SKILL_SHIELD = 7,
	BANNER_SKILL_FISHING = 8,
	BANNER_NEW_BOSSTIARY = 9,
};

enum CyclopediaSkillsEnums : uint8_t {
	CYCLOPEDIA_SKILL_MAGLEVEL = 1,
	CYCLOPEDIA_SKILL_SHIELD = 6,
	CYCLOPEDIA_SKILL_DISTANCE = 7,
	CYCLOPEDIA_SKILL_SWORD = 8,
	CYCLOPEDIA_SKILL_CLUB = 9,
	CYCLOPEDIA_SKILL_AXE = 10,
	CYCLOPEDIA_SKILL_FIST = 11,
	CYCLOPEDIA_SKILL_FISHING = 13,
};

enum ImpactAnalyzerType : uint8_t {
	ANALYZER_HEAL = 0,
	ANALYZER_DAMAGE_DEALT = 1,
	ANALYZER_DAMAGE_RECEIVED = 2,
};

enum CombatEnums : uint8_t {
	COMBAT_PHYSICALDAMAGE = 0,
	COMBAT_ENERGYDAMAGE = 1,
	COMBAT_EARTHDAMAGE = 2,
	COMBAT_FIREDAMAGE = 3,
	COMBAT_UNDEFINEDDAMAGE = 4,
	COMBAT_LIFEDRAIN = 5,
	COMBAT_MANADRAIN = 6,
	COMBAT_HEALING = 7,
	COMBAT_DROWNDAMAGE = 8,
	COMBAT_ICEDAMAGE = 9,
	COMBAT_HOLYDAMAGE = 10,
	COMBAT_DEATHDAMAGE = 11,
	COMBAT_AGONYDAMAGE = 12,
	COMBAT_NEUTRALDAMAGE = 13,

	COMBAT_COUNT = 14,

	// Somente leitura do servidor
	COMBAT_NONE = 255
};

enum CreatureTypeEnums : uint8_t {
	CREATURETYPE_PLAYER = 0,
	CREATURETYPE_MONSTER = 1,
	CREATURETYPE_NPC = 2,
	CREATURETYPE_SUMMON_PLAYER = 3,
	CREATURETYPE_SUMMON_OTHERS = 4,
	CREATURETYPE_HIDDEN = 5,
};

enum TaskBoardEnums : uint8_t {
	BOUNTY_TASKS = 0,
	WEEKLY_TASKS = 1,
	TASK_CHANGE_DIFFICULTY = 2,
	REROLL_TASKS = 3,
	REROLL_TASKS_2 = 3,
	CLAIM_DAILY = 4,
	TASK_SELECTED = 5,
	CLAIM_REWARD = 6,
	BOUNTY_TALISMAN_UPGRADE = 7,
	DELIVERY_TASKS_DELIVER = 8,
	WEEKLY_TASKS_SELECT_DIFICULTY = 9,
	HUNTING_TASK_SHOP = 10,
	HUNTING_TASK_SHOP_BUY_OFFER = 11,
	PREFERRED_LIST_UNLOCKED = 12,
	PREFERRED_LIST_PREFERRED_CLEAR = 13,
	PREFERRED_LIST_UNWANTED_CLEAR = 14,
	PREFERRED_LIST_PREFERRED_ASSIGN = 15,
	PREFERRED_LIST_UNWANTED_ASSIGN = 16,
};

}  // namespace ttrace::protocol::enums

// SKILL_NONE (-1) fica fora da faixa global do magic_enum (0 a 255, ver pch.hpp),
// e a partir da magic_enum 0.10 isso não compila mais: SkillsEnums ganha uma faixa própria.
namespace magic_enum::customize {
template <>
struct enum_range<ttrace::protocol::enums::SkillsEnums> {
	static constexpr int min = ttrace::protocol::enums::SKILL_NONE;
	static constexpr int max = ttrace::protocol::enums::SKILL_LEVEL;
};
}  // namespace magic_enum::customize
