#pragma once

#include <cstdint>
#include <unordered_map>
#include "ServerOpcodes.hpp"
#include "utils/Constants.hpp"

// Garantir que os macros de range do magic_enum estejam definidos antes da inclusao
#ifndef MAGIC_ENUM_RANGE_MIN
#define MAGIC_ENUM_RANGE_MIN 0
#endif
#ifndef MAGIC_ENUM_RANGE_MAX
#define MAGIC_ENUM_RANGE_MAX 255
#endif
#include <magic_enum.hpp>

namespace ttrace::protocol::enums {

// ============================================================================
// Configuracao de Log de Opcodes do Servidor
// ============================================================================
// Cada opcode pode ser individualmente habilitado (true) ou desabilitado (false) para:
// - Log no jogo (saida do console)
// - Exibicao de espacador (separador visual entre pacotes)
//
// Defina como 'false' para desabilitar o log de pacotes frequentes
// que de outra forma poluiriam a saida do log.
// ============================================================================

struct ServerOpcodeConfig {
	bool loggingEnabled;
};

// Mapa de configuracao para todos os opcodes do servidor
// true = log habilitado, false = log desabilitado
inline const std::unordered_map<ServerOpcode, ServerOpcodeConfig> SERVER_OPCODE_CONFIGS = {
	{ ServerOpcode::SERVER_PING,                              { false } },
	{ ServerOpcode::SERVER_PING_BACK,                         { false } },
	{ ServerOpcode::SERVER_TIBIA_TIME,                        { false } },
	{ ServerOpcode::SERVER_QUEST_LIST,                        { false } },
	{ ServerOpcode::SERVER_LOGIN_OR_PENDING_STATE,            { true } },
	{ ServerOpcode::SERVER_GM_ACTIONS,                        { true } },
	{ ServerOpcode::SERVER_ENTER_GAME,                        { true } },
	{ ServerOpcode::SERVER_UPDATE_NEEDED,                     { true } },
	{ ServerOpcode::SERVER_LOGIN_ERROR,                       { true } },
	{ ServerOpcode::SERVER_LOGIN_ADVICE,                      { true } },
	{ ServerOpcode::SERVER_LOGIN_WAIT,                        { true } },
	{ ServerOpcode::SERVER_LOGIN_SUCCESS,                     { true } },
	{ ServerOpcode::SERVER_SESSION_END,                       { true } },
	{ ServerOpcode::SERVER_STORE_BUTTON_INDICATORS,           { true } },
	{ ServerOpcode::SERVER_BUG_REPORT,                        { true } },
	{ ServerOpcode::SERVER_MULTI_OFFLINE_TRAINING_DIALOG,     { true } },
	{ ServerOpcode::SERVER_NPC_DIALOG_OPTIONS,                { true } },
	{ ServerOpcode::SERVER_LOGIN_CHALLENGE,                   { true } },
	{ ServerOpcode::SERVER_DEATH,                             { true } },
	{ ServerOpcode::SERVER_SUPPLY_STASH,                      { true } },
	{ ServerOpcode::SERVER_SPECIAL_CONTAINER,                 { true } },
	{ ServerOpcode::SERVER_PARTY_ANALYZER,                    { true } },
	{ ServerOpcode::SERVER_TEAM_FINDER_LEADER,                { true } },
	{ ServerOpcode::SERVER_TEAM_FINDER_LIST,                  { true } },
	{ ServerOpcode::SERVER_EXTENDED_OPCODE,                   { true } },
	{ ServerOpcode::SERVER_CHANGE_MAP_AWARE_RANGE,            { true } },
	{ ServerOpcode::SERVER_ATTACHED_EFFECT,                   { true } },
	{ ServerOpcode::SERVER_DETACH_EFFECT,                     { true } },
	{ ServerOpcode::SERVER_CREATURE_SHADER,                   { true } },
	{ ServerOpcode::SERVER_MAP_SHADER,                        { true } },
	{ ServerOpcode::SERVER_CREATURE_TYPING,                   { true } },
	{ ServerOpcode::SERVER_FEATURES,                          { true } },
	{ ServerOpcode::SERVER_FLOOR_DESCRIPTION,                 { true } },
	{ ServerOpcode::SERVER_TASK_BOARD,                        { true } },
	{ ServerOpcode::SERVER_WEAPON_PROFICIENCY_EXPERIENCE,     { true } },
	{ ServerOpcode::SERVER_IMBUEMENT_DURATIONS,               { false } },
	{ ServerOpcode::SERVER_PASSIVE_COOLDOWN,                  { true } },
	{ ServerOpcode::SERVER_OPEN_WHEEL,                        { true } },
	{ ServerOpcode::SERVER_BOSSTIARY_DATA,                    { true } },
	{ ServerOpcode::SERVER_BOSSTIARY_SLOTS,                   { true } },
	{ ServerOpcode::SERVER_BOSSTIARY_INFO,                    { true } },
	{ ServerOpcode::SERVER_BOSSTIARY_COOLDOWN_TIMER,          { true } },
	{ ServerOpcode::SERVER_SEND_CLIENT_CHECK,                 { true } },
	{ ServerOpcode::SERVER_MAP_DESCRIPTION,                   { true } },
	{ ServerOpcode::SERVER_MAP_MOVE_NORTH,                    { false } },
	{ ServerOpcode::SERVER_MAP_MOVE_EAST,                     { false } },
	{ ServerOpcode::SERVER_MAP_MOVE_SOUTH,                    { false } },
	{ ServerOpcode::SERVER_MAP_MOVE_WEST,                     { false } },
	{ ServerOpcode::SERVER_UPDATE_TILE,                       { true } },
	{ ServerOpcode::SERVER_TILE_ADD_THING,                    { false } },
	{ ServerOpcode::SERVER_TILE_UPDATE_THING,                 { false } },
	{ ServerOpcode::SERVER_TILE_REMOVE_THING,                 { true } },
	{ ServerOpcode::SERVER_MOVE_CREATURE,                     { false } },
	{ ServerOpcode::SERVER_FLOOR_CHANGE_UP,                   { true } },
	{ ServerOpcode::SERVER_FLOOR_CHANGE_DOWN,                 { true } },
	{ ServerOpcode::SERVER_OPEN_CONTAINER,                    { true } },
	{ ServerOpcode::SERVER_CLOSE_CONTAINER,                   { true } },
	{ ServerOpcode::SERVER_CREATE_CONTAINER,                  { true } },
	{ ServerOpcode::SERVER_CHANGE_IN_CONTAINER,               { false } },
	{ ServerOpcode::SERVER_DELETE_IN_CONTAINER,               { true } },
	{ ServerOpcode::SERVER_LOOT_CONTAINERS,                   { true } },
	{ ServerOpcode::SERVER_SCREENSHOT_AND_BANNER,             { true } },
	{ ServerOpcode::SERVER_ITEM_INSPECTION,                   { true } },
	{ ServerOpcode::SERVER_INSPECTION_STATE,                  { true } },
	{ ServerOpcode::SERVER_SET_INVENTORY,                     { true } },
	{ ServerOpcode::SERVER_DELETE_INVENTORY,                  { true } },
	{ ServerOpcode::SERVER_OPEN_NPC_TRADE,                    { true } },
	{ ServerOpcode::SERVER_PLAYER_GOODS,                      { true } },
	{ ServerOpcode::SERVER_CLOSE_NPC_TRADE,                   { true } },
	{ ServerOpcode::SERVER_OWN_TRADE,                         { true } },
	{ ServerOpcode::SERVER_COUNTER_TRADE,                     { true } },
	{ ServerOpcode::SERVER_CLOSE_TRADE,                       { true } },
	{ ServerOpcode::SERVER_WORLD_LIGHT,                       { false } },
	{ ServerOpcode::SERVER_MAGIC_EFFECT,                      { false } },
	{ ServerOpcode::SERVER_ANIMATED_TEXT,                     { true } },
	{ ServerOpcode::SERVER_START_AND_STOP_MUSIC,              { true } },
	{ ServerOpcode::SERVER_FORGING_DATA,                      { true } },
	{ ServerOpcode::SERVER_TRAPPERS,                          { true } },
	{ ServerOpcode::SERVER_BROWSE_FORGE_HISTORY,              { true } },
	{ ServerOpcode::SERVER_CLOSE_FORGE_WINDOW,                { true } },
	{ ServerOpcode::SERVER_FORGE_RESULT,                      { true } },
	{ ServerOpcode::SERVER_CREATURE_UPDATE_INFO,              { true } },
	{ ServerOpcode::SERVER_CREATURE_DATA,                     { false } },
	{ ServerOpcode::SERVER_CREATURE_LIGHT,                    { true } },
	{ ServerOpcode::SERVER_CREATURE_OUTFIT,                   { true } },
	{ ServerOpcode::SERVER_CREATURE_SPEED,                    { true } },
	{ ServerOpcode::SERVER_CREATURE_SKULL,                    { true } },
	{ ServerOpcode::SERVER_CREATURE_SHIELD,                   { true } },
	{ ServerOpcode::SERVER_CREATURE_WALKTHROUGH,              { true } },
	{ ServerOpcode::SERVER_CREATURE_SQUARE,                   { false } },
	{ ServerOpcode::SERVER_PLAYER_HELPERS,                    { true } },
	{ ServerOpcode::SERVER_CREATURE_TYPE,                     { true } },
	{ ServerOpcode::SERVER_EDIT_TEXT,                         { true } },
	{ ServerOpcode::SERVER_EDIT_LIST,                         { true } },
	{ ServerOpcode::SERVER_SEND_GAME_NEWS,                    { true } },
	{ ServerOpcode::SERVER_DEPOT_SEARCH_DETAIL,               { true } },
	{ ServerOpcode::SERVER_CLOSE_DEPOT_SEARCH,                { true } },
	{ ServerOpcode::SERVER_SEND_BLESS_DIALOG,                 { true } },
	{ ServerOpcode::SERVER_BLESSINGS,                         { true } },
	{ ServerOpcode::SERVER_PRESET,                            { true } },
	{ ServerOpcode::SERVER_PREMIUM_TRIGGER,                   { true } },
	{ ServerOpcode::SERVER_PLAYER_DATA_BASIC,                 { true } },
	{ ServerOpcode::SERVER_PLAYER_STATS,                      { false } },
	{ ServerOpcode::SERVER_PLAYER_SKILLS,                     { false } },
	{ ServerOpcode::SERVER_PLAYER_FLAGS,                      { true } },
	{ ServerOpcode::SERVER_PLAYER_INVENTORY,                  { false } },
	{ ServerOpcode::SERVER_CANCEL_ATTACK,                     { true } },
	{ ServerOpcode::SERVER_SPELL_DELAY,                       { true } },
	{ ServerOpcode::SERVER_SPELL_GROUP_DELAY,                 { true } },
	{ ServerOpcode::SERVER_MULTI_USE_DELAY,                   { true } },
	{ ServerOpcode::SERVER_FIGHT_MODES,                       { true } },
	{ ServerOpcode::SERVER_SET_STORE_DEEP_LINK,               { true } },
	{ ServerOpcode::SERVER_SEND_RESTING_AREA_STATE,           { true } },
	{ ServerOpcode::SERVER_TALK,                              { false } },
	{ ServerOpcode::SERVER_CHANNELS_DIALOG,                   { true } },
	{ ServerOpcode::SERVER_CHANNEL,                           { true } },
	{ ServerOpcode::SERVER_OPEN_PRIVATE_CHANNEL,              { true } },
	{ ServerOpcode::SERVER_RULE_VIOLATION_CHANNEL,            { true } },
	{ ServerOpcode::SERVER_GOLDEN_OUTFIT_MEMORIAL,            { true } },
	{ ServerOpcode::SERVER_HIGHSCORES,                        { true } },
	{ ServerOpcode::SERVER_CREATE_PRIVATE_CHANNEL,            { true } },
	{ ServerOpcode::SERVER_CLOSE_PRIVATE,                     { true } },
	{ ServerOpcode::SERVER_CHANNEL_EVENT,                     { true } },
	{ ServerOpcode::SERVER_EXPERIENCE_TRACKER,                { true } },
	{ ServerOpcode::SERVER_QUEST_TRACKER,                     { true } },
	{ ServerOpcode::SERVER_KILL_TRACKER,                      { true } },
	{ ServerOpcode::SERVER_SEND_UPDATE_IMPACT_TRACKER,        { true } },
	{ ServerOpcode::SERVER_SEND_UPDATE_SUPPLY_TRACKER,        { true } },
	{ ServerOpcode::SERVER_SEND_UPDATE_LOOT_TRACKER,          { true } },
	{ ServerOpcode::SERVER_TEXT_MESSAGE,                      { true } },
	{ ServerOpcode::SERVER_CANCEL_WALK,                       { true } },
	{ ServerOpcode::SERVER_WALK_WAIT,                         { true } },
	{ ServerOpcode::SERVER_UNJUSTIFIED_STATS,                 { true } },
	{ ServerOpcode::SERVER_PVP_SITUATIONS,                    { true } },
	{ ServerOpcode::SERVER_BESTIARY_REFRESH_TRACKER,          { true } },
	{ ServerOpcode::SERVER_SOUL_SEALS_WINDOW,                 { true } },
	{ ServerOpcode::SERVER_TASK_HUNTING_DATA,                 { true } },
	{ ServerOpcode::SERVER_BESTIARY_RACES,                    { true } },
	{ ServerOpcode::SERVER_BESTIARY_OVERVIEW,                 { true } },
	{ ServerOpcode::SERVER_BESTIARY_MONSTER_DATA,             { true } },
	{ ServerOpcode::SERVER_BESTIARY_CHARMS_DATA,              { true } },
	{ ServerOpcode::SERVER_BESTIARY_ENTRY_CHANGED,            { true } },
	{ ServerOpcode::SERVER_MONK_STATUS,                       { true } },
	{ ServerOpcode::SERVER_MONSTER_PODIUM_WINDOW,             { true } },
	{ ServerOpcode::SERVER_CYCLOPEDIA_HOUSE_AUCTION_MESSAGE,  { true } },
	{ ServerOpcode::SERVER_WEAPON_PROFICIENCY_INFO,           { true } },
	{ ServerOpcode::SERVER_TOURNAMENT_LEADERBOARD,            { true } },
	{ ServerOpcode::SERVER_HIRELING_NAME_CHANGE,              { true } },
	{ ServerOpcode::SERVER_CYCLOPEDIA_HOUSES_INFO,            { false } },
	{ ServerOpcode::SERVER_CYCLOPEDIA_HOUSE_LIST,             { true } },
	{ ServerOpcode::SERVER_CYCLOPEDIA_CHARACTER_INFO_DATA,    { true } },
	{ ServerOpcode::SERVER_CHOOSE_OUTFIT,                     { true } },
	{ ServerOpcode::SERVER_UPDATE_EXIVA_SETTINGS,             { true } },
	{ ServerOpcode::SERVER_SEND_ITEMS_PRICE,                  { true } },
	{ ServerOpcode::SERVER_ITEM_INFO,                         { true } },
	{ ServerOpcode::SERVER_VIP_ADD,                           { true } },
	{ ServerOpcode::SERVER_VIP_STATE,                         { true } },
	{ ServerOpcode::SERVER_VIP_LOGOUT,                        { true } },
	{ ServerOpcode::SERVER_TUTORIAL,                          { true } },
	{ ServerOpcode::SERVER_CYCLOPEDIA_MAP_DATA,               { true } },
	{ ServerOpcode::SERVER_SEND_DAILY_REWARD_COLLECTION_STATE, { true } },
	{ ServerOpcode::SERVER_SEND_OPEN_REWARD_WALL,             { true } },
	{ ServerOpcode::SERVER_SEND_DAILY_REWARD,                 { true } },
	{ ServerOpcode::SERVER_SEND_REWARD_HISTORY,               { true } },
	{ ServerOpcode::SERVER_COIN_BALANCE,                      { true } },
	{ ServerOpcode::SERVER_STORE_ERROR,                       { true } },
	{ ServerOpcode::SERVER_REQUEST_PURCHASE_DATA,             { true } },
	{ ServerOpcode::SERVER_COIN_BALANCE_UPDATING,             { true } },
	{ ServerOpcode::SERVER_STORE,                             { true } },
	{ ServerOpcode::SERVER_STORE_OFFERS,                      { true } },
	{ ServerOpcode::SERVER_STORE_TRANSACTION_HISTORY,         { true } },
	{ ServerOpcode::SERVER_STORE_COMPLETE_PURCHASE,           { true } },
	{ ServerOpcode::SERVER_BOSSTIARY_ENTRY_CHANGED,           { true } },
	{ ServerOpcode::SERVER_SEND_PREY_TIME_LEFT,               { true } },
	{ ServerOpcode::SERVER_SEND_PREY_DATA,                    { true } },
	{ ServerOpcode::SERVER_SEND_PREY_REROLL_PRICE,            { true } },
	{ ServerOpcode::SERVER_SEND_SHOW_DESCRIPTION,             { true } },
	{ ServerOpcode::SERVER_SEND_IMBUEMENT_WINDOW,             { true } },
	{ ServerOpcode::SERVER_SEND_CLOSE_IMBUEMENT_WINDOW,       { true } },
	{ ServerOpcode::SERVER_SEND_ERROR,                        { true } },
	{ ServerOpcode::SERVER_RESOURCE_BALANCE,                  { true } },
	{ ServerOpcode::SERVER_QUEST_LINE,                        { true } },
	{ ServerOpcode::SERVER_MARKET_ENTER,                      { true } },
	{ ServerOpcode::SERVER_MARKET_LEAVE,                      { true } },
	{ ServerOpcode::SERVER_MARKET_DETAIL,                     { true } },
	{ ServerOpcode::SERVER_MARKET_BROWSE,                     { true } },
	{ ServerOpcode::SERVER_MODAL_DIALOG,                      { true } },
};

// ============================================================================
// Funcoes Auxiliares
// ============================================================================

/**
 * @brief Verificar se o log esta habilitado para um opcode especifico do servidor
 * @param opcode O opcode do servidor a verificar
 * @return verdadeiro se o log esta habilitado para este opcode, falso caso contrario
 * @note Tambem verifica constantes globais de log de Constants.hpp
 */
inline bool isServerOpcodeLoggingEnabled(ServerOpcode opcode) {
	// Verificar toggles globais primeiro (usando if constexpr para evitar aviso C4127)
	if constexpr (!ttrace::utils::constants::PACKET_LOGGING_ENABLED ||
		!ttrace::utils::constants::SERVER_PACKET_LOGGING_ENABLED) {
		return false;
	}

	auto it = SERVER_OPCODE_CONFIGS.find(opcode);
	if (it != SERVER_OPCODE_CONFIGS.end()) {
		return it->second.loggingEnabled;
	}
	// Padrao habilitado para opcodes desconhecidos
	return true;
}

/**
 * @brief Verificar se o log esta habilitado para um opcode especifico do servidor (por valor bruto)
 * @param opcodeValue O valor bruto do opcode a verificar
 * @return verdadeiro se o log esta habilitado para este opcode, falso caso contrario
 */
inline bool isServerOpcodeLoggingEnabled(uint8_t opcodeValue) {
	return isServerOpcodeLoggingEnabled(static_cast<ServerOpcode>(opcodeValue));
}

/**
 * @brief Verificar se o espacador deve ser adicionado para um opcode especifico do servidor
 * @param opcode O opcode do servidor a verificar
 * @return verdadeiro se o espacador deve ser adicionado, falso caso contrario
 * @note Tambem verifica constante global de espacador de Constants.hpp
 */
inline bool shouldAddServerSpacer(ServerOpcode opcode) {
	// Verificar toggles globais primeiro (usando if constexpr para evitar aviso C4127)
	if constexpr (!ttrace::utils::constants::PACKET_SPACER_ENABLED ||
		!ttrace::utils::constants::PACKET_LOGGING_ENABLED ||
		!ttrace::utils::constants::SERVER_PACKET_LOGGING_ENABLED) {
		return false;
	}

	// Usar a mesma configuracao do log
	auto it = SERVER_OPCODE_CONFIGS.find(opcode);
	if (it != SERVER_OPCODE_CONFIGS.end()) {
		return it->second.loggingEnabled;
	}
	// Padrao habilitado para opcodes desconhecidos
	return true;
}

/**
 * @brief Verificar se o espacador deve ser adicionado para um opcode especifico do servidor (por valor bruto)
 * @param opcodeValue O valor bruto do opcode a verificar
 * @return verdadeiro se o espacador deve ser adicionado, falso caso contrario
 */
inline bool shouldAddServerSpacer(uint8_t opcodeValue) {
	auto opcode = magic_enum::enum_cast<ServerOpcode>(opcodeValue);
	if (opcode.has_value()) {
		return shouldAddServerSpacer(opcode.value());
	}
	return ttrace::utils::constants::PACKET_SPACER_ENABLED;
}

} // namespace ttrace::protocol::enums
