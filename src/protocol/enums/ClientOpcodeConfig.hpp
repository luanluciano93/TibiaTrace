#pragma once

#include <cstdint>
#include <unordered_map>
#include "ClientOpcodes.hpp"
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
// Configuracao de Log de Opcodes do Cliente
// ============================================================================
// Cada opcode pode ser individualmente habilitado (true) ou desabilitado (false) para:
// - Log no jogo (saida do console)
// - Exibicao de espacador (separador visual entre pacotes)
//
// Defina como 'false' para desabilitar o log de pacotes frequentes
// que de outra forma poluiriam a saida do log.
// ============================================================================

struct ClientOpcodeConfig {
	bool loggingEnabled;
};

// Mapa de configuracao para todos os opcodes do cliente
// true = log habilitado, false = log desabilitado
inline const std::unordered_map<ClientOpcode, ClientOpcodeConfig> CLIENT_OPCODE_CONFIGS = {
	{ ClientOpcode::CLIENT_PING,                        { false } },
	{ ClientOpcode::CLIENT_PING_BACK,                   { false } },
	{ ClientOpcode::CLIENT_CONNECTION_PING_BACK,        { false } },
	{ ClientOpcode::CLIENT_PENDING_GAME,                { true } },
	{ ClientOpcode::CLIENT_SECONDARY_LOGIN,             { true } },
	{ ClientOpcode::CLIENT_ENTER_GAME,                  { true } },
	{ ClientOpcode::CLIENT_PURCHASE_SORTING,            { true } },
	{ ClientOpcode::CLIENT_QUIT_GAME,                   { true } },
	{ ClientOpcode::CLIENT_PERFORMANCE_METRICS,         { true } },
	{ ClientOpcode::CLIENT_STASH_ACTION,                { true } },
	{ ClientOpcode::CLIENT_DEPOT_SEARCH_RETRIEVE,       { true } },
	{ ClientOpcode::CLIENT_OPEN_DEPOT_SEARCH,           { true } },
	{ ClientOpcode::CLIENT_CLOSE_DEPOT_SEARCH,          { true } },
	{ ClientOpcode::CLIENT_DEPOT_SEARCH_TYPE,           { true } },
	{ ClientOpcode::CLIENT_CYCLOPEDIA_MONSTER_TRACKER,  { true } },
	{ ClientOpcode::CLIENT_PARTY_ANALYZER_ACTION,       { true } },
	{ ClientOpcode::CLIENT_TEAM_FINDER_ASSEMBLE,        { true } },
	{ ClientOpcode::CLIENT_TEAM_FINDER_JOIN,            { true } },
	{ ClientOpcode::CLIENT_PACKET_UNKNOWN,              { true } },
	{ ClientOpcode::CLIENT_INVITE_TO_PARTY,             { true } },
	{ ClientOpcode::CLIENT_JOIN_PARTY,                  { true } },
	{ ClientOpcode::CLIENT_REVOKE_INVITATION,           { true } },
	{ ClientOpcode::CLIENT_PASS_LEADERSHIP,             { true } },
	{ ClientOpcode::CLIENT_LEAVE_PARTY,                 { true } },
	{ ClientOpcode::CLIENT_SHARE_EXPERIENCE,            { true } },
	{ ClientOpcode::CLIENT_DISBAND_PARTY,               { true } },
	{ ClientOpcode::CLIENT_EXTENDED_OPCODE,             { true } },
	{ ClientOpcode::CLIENT_PLAYER_TYPING,               { true } },
	{ ClientOpcode::CLIENT_CLIENT_VERIFICATION,         { true } },
	{ ClientOpcode::CLIENT_CONTAINER_FILTERS,           { true } },
	{ ClientOpcode::CLIENT_TASK_BOARD,                  { true } },
	{ ClientOpcode::CLIENT_IMBUEMENT_DURATIONS,         { true } },
	{ ClientOpcode::CLIENT_OPEN_WHEEL,                  { true } },
	{ ClientOpcode::CLIENT_SAVE_WHEEL,                  { true } },
	{ ClientOpcode::CLIENT_CHECK_CLIENT,                { true } },
	{ ClientOpcode::CLIENT_AUTO_WALK,                   { true } },
	{ ClientOpcode::CLIENT_MOVE_NORTH,                  { false } },
	{ ClientOpcode::CLIENT_MOVE_EAST,                   { false } },
	{ ClientOpcode::CLIENT_MOVE_SOUTH,                  { false } },
	{ ClientOpcode::CLIENT_MOVE_WEST,                   { false } },
	{ ClientOpcode::CLIENT_STOP,                        { true } },
	{ ClientOpcode::CLIENT_MOVE_NORTH_EAST,             { true } },
	{ ClientOpcode::CLIENT_MOVE_SOUTH_EAST,             { true } },
	{ ClientOpcode::CLIENT_MOVE_SOUTH_WEST,             { true } },
	{ ClientOpcode::CLIENT_MOVE_NORTH_WEST,             { true } },
	{ ClientOpcode::CLIENT_TUTORIAL_CHANGE_VOCATION,    { true } },
	{ ClientOpcode::CLIENT_TURN_NORTH,                  { false } },
	{ ClientOpcode::CLIENT_TURN_EAST,                   { false } },
	{ ClientOpcode::CLIENT_TURN_SOUTH,                  { false } },
	{ ClientOpcode::CLIENT_TURN_WEST,                   { false } },
	{ ClientOpcode::CLIENT_TELEPORT,                    { true } },
	{ ClientOpcode::CLIENT_START_OFFLINE_TRAINING,      { true } },
	{ ClientOpcode::CLIENT_CHARACTER_TRADE_CONFIG_ACTION, { true } },
	{ ClientOpcode::CLIENT_EQUIP_ITEM,                  { true } },
	{ ClientOpcode::CLIENT_MOVE_ITEM,                   { true } },
	{ ClientOpcode::CLIENT_USE_ITEM,                    { true } },
	{ ClientOpcode::CLIENT_USE_ITEM_WITH,               { true } },
	{ ClientOpcode::CLIENT_USE_ON_CREATURE,             { true } },
	{ ClientOpcode::CLIENT_ROTATE_ITEM,                 { true } },
	{ ClientOpcode::CLIENT_CONFIGURE_SHOWOFF_SOCKET,    { true } },
	{ ClientOpcode::CLIENT_TOGGLE_WRAP_STATE,           { true } },
	{ ClientOpcode::CLIENT_INSPECT_NPC_TRADE,           { true } },
	{ ClientOpcode::CLIENT_BUY_ITEM,                    { true } },
	{ ClientOpcode::CLIENT_SELL_ITEM,                   { true } },
	{ ClientOpcode::CLIENT_CLOSE_NPC_TRADE,             { true } },
	{ ClientOpcode::CLIENT_REQUEST_TRADE,               { true } },
	{ ClientOpcode::CLIENT_INSPECT_TRADE,               { true } },
	{ ClientOpcode::CLIENT_ACCEPT_TRADE,                { true } },
	{ ClientOpcode::CLIENT_REJECT_TRADE,                { true } },
	{ ClientOpcode::CLIENT_FRIEND_SYSTEM_ACTION,        { true } },
	{ ClientOpcode::CLIENT_CLOSE_CONTAINER,             { true } },
	{ ClientOpcode::CLIENT_UP_CONTAINER,                { true } },
	{ ClientOpcode::CLIENT_OPEN_PARENT_CONTAINER,       { true } },
	{ ClientOpcode::CLIENT_SEEK_IN_CONTAINER,           { true } },
	{ ClientOpcode::CLIENT_EDIT_TEXT,                   { true } },
	{ ClientOpcode::CLIENT_EDIT_LIST,                   { true } },
	{ ClientOpcode::CLIENT_LOOK,                        { true } },
	{ ClientOpcode::CLIENT_LOOK_CREATURE,               { true } },
	{ ClientOpcode::CLIENT_INSPECT_OBJECT,              { true } },
	{ ClientOpcode::CLIENT_INSPECT_PLAYER,              { true } },
	{ ClientOpcode::CLIENT_JOIN_AGGRESSION,             { true } },
	{ ClientOpcode::CLIENT_SET_TACTICS,                 { true } },
	{ ClientOpcode::CLIENT_ATTACK,                      { true } },
	{ ClientOpcode::CLIENT_FOLLOW,                      { true } },
	{ ClientOpcode::CLIENT_CANCEL_ATTACK_AND_FOLLOW,    { true } },
	{ ClientOpcode::CLIENT_QUICK_LOOT,                  { true } },
	{ ClientOpcode::CLIENT_LOOT_CONTAINER,              { true } },
	{ ClientOpcode::CLIENT_QUICK_LOOT_BLACK_WHITELIST,  { true } },
	{ ClientOpcode::CLIENT_TALK,                        { true } },
	{ ClientOpcode::CLIENT_REQUEST_CHANNELS,            { true } },
	{ ClientOpcode::CLIENT_JOIN_CHANNEL,                { true } },
	{ ClientOpcode::CLIENT_LEAVE_CHANNEL,               { true } },
	{ ClientOpcode::CLIENT_PRIVATE_CHANNEL,             { true } },
	{ ClientOpcode::CLIENT_GUILD_MESSAGE,               { true } },
	{ ClientOpcode::CLIENT_EDIT_GUILD_MESSAGE,          { true } },
	{ ClientOpcode::CLIENT_CLOSE_NPC_CHANNEL,           { true } },
	{ ClientOpcode::CLIENT_OPEN_OWN_CHANNEL,            { true } },
	{ ClientOpcode::CLIENT_INVITE_TO_CHANNEL,           { true } },
	{ ClientOpcode::CLIENT_EXCLUDE_FROM_CHANNEL,        { true } },
	{ ClientOpcode::CLIENT_SET_MONSTER_PODIUM,          { true } },
	{ ClientOpcode::CLIENT_CYCLOPEDIA_HOUSE_ACTION,     { true } },
	{ ClientOpcode::CLIENT_CYCLOPEDIA_MAP_ACTION,       { true } },
	{ ClientOpcode::CLIENT_BOSSTIARY_REQUEST,           { true } },
	{ ClientOpcode::CLIENT_BOSSTIARY_SLOTS,             { true } },
	{ ClientOpcode::CLIENT_BOSSTIARY_SLOT_ACTION,       { true } },
	{ ClientOpcode::CLIENT_HIGHSCORES,                  { true } },
	{ ClientOpcode::CLIENT_IMBUEMENT_WINDOW,            { true } },
	{ ClientOpcode::CLIENT_APPLY_IMBUEMENT,             { true } },
	{ ClientOpcode::CLIENT_CLEAR_IMBUEMENT,             { true } },
	{ ClientOpcode::CLIENT_CLOSE_IMBUEMENT_WINDOW,      { true } },
	{ ClientOpcode::CLIENT_WEAPON_PROFICIENCY,          { true } },
	{ ClientOpcode::CLIENT_PREY_REQUEST,                { true } },
	{ ClientOpcode::CLIENT_SOUL_SEALS_FIGHT,             { true } },
	{ ClientOpcode::CLIENT_PREY_ACTION,                 { true } },
	{ ClientOpcode::CLIENT_FORGE_ENTER,                 { true } },
	{ ClientOpcode::CLIENT_FORGE_BROWSE_HISTORY,        { true } },
	{ ClientOpcode::CLIENT_OPERATION_SYSTEM_INFO,       { true } },
	{ ClientOpcode::CLIENT_CLAIM_TOURNAMENT_REWARD,     { true } },
	{ ClientOpcode::CLIENT_TOURNAMENT_INFORMATION,      { true } },
	{ ClientOpcode::CLIENT_SUBSCRIBE_TO_UPDATES,        { true } },
	{ ClientOpcode::CLIENT_TOURNAMENT_LEADERBOARD,      { true } },
	{ ClientOpcode::CLIENT_SELECT_SPELL_AIM,            { false } },
	{ ClientOpcode::CLIENT_GET_TRANSACTION_DETAILS,     { true } },
	{ ClientOpcode::CLIENT_UPDATE_EXIVA_OPTIONS,        { true } },
	{ ClientOpcode::CLIENT_BROWSE_FIELD,                { true } },
	{ ClientOpcode::CLIENT_BLESSINGS_DIALOG,            { true } },
	{ ClientOpcode::CLIENT_TRACK_QUEST,                 { true } },
	{ ClientOpcode::CLIENT_GET_QUEST_LOG,               { true } },
	{ ClientOpcode::CLIENT_GET_QUEST_LINE,              { true } },
	{ ClientOpcode::CLIENT_MARKET_STATISTICS,           { true } },
	{ ClientOpcode::CLIENT_MARKET_LEAVE,                { true } },
	{ ClientOpcode::CLIENT_MARKET_BROWSE,               { true } },
	{ ClientOpcode::CLIENT_MARKET_CREATE,               { true } },
	{ ClientOpcode::CLIENT_MARKET_CANCEL,               { true } },
	{ ClientOpcode::CLIENT_MARKET_ACCEPT,               { true } },
	{ ClientOpcode::CLIENT_REQUEST_OUTFIT,              { true } },
	{ ClientOpcode::CLIENT_SET_OUTFIT,                  { true } },
	{ ClientOpcode::CLIENT_MOUNT,                       { true } },
	{ ClientOpcode::CLIENT_OPEN_REWARD_WALL,            { true } },
	{ ClientOpcode::CLIENT_DAILY_REWARD_HISTORY,        { true } },
	{ ClientOpcode::CLIENT_COLLECT_DAILY_REWARD,        { true } },
	{ ClientOpcode::CLIENT_COLLECT_ALL_REWARD,          { true } },
	{ ClientOpcode::CLIENT_VIP_ADD,                     { true } },
	{ ClientOpcode::CLIENT_VIP_REMOVE,                  { true } },
	{ ClientOpcode::CLIENT_VIP_EDIT,                    { true } },
	{ ClientOpcode::CLIENT_VIP_GROUP_ACTION,            { true } },
	{ ClientOpcode::CLIENT_MARK_GAME_NEWS_AS_READ,      { true } },
	{ ClientOpcode::CLIENT_BESTIARY_RACES,              { true } },
	{ ClientOpcode::CLIENT_BESTIARY_OVERVIEW,           { true } },
	{ ClientOpcode::CLIENT_BESTIARY_SEARCH,             { true } },
	{ ClientOpcode::CLIENT_CYCLOPEDIA_BUY_CHARM,        { true } },
	{ ClientOpcode::CLIENT_CYCLOPEDIA_CHARACTER_INFO,   { true } },
	{ ClientOpcode::CLIENT_BUG_REPORT,                  { true } },
	{ ClientOpcode::CLIENT_WHEEL_GEM_ACTION,            { true } },
	{ ClientOpcode::CLIENT_RULE_VIOLATION_REPORT,       { true } },
	{ ClientOpcode::CLIENT_GET_OFFER_DESCRIPTION,       { true } },
	{ ClientOpcode::CLIENT_STORE_EVENT,                 { true } },
	{ ClientOpcode::CLIENT_FEATURE_EVENT,               { true } },
	{ ClientOpcode::CLIENT_OPEN_STORE,                  { true } },
	{ ClientOpcode::CLIENT_REQUEST_STORE_OFFERS,        { true } },
	{ ClientOpcode::CLIENT_BUY_STORE_OFFER,             { true } },
	{ ClientOpcode::CLIENT_OPEN_TRANSACTION_HISTORY,    { true } },
	{ ClientOpcode::CLIENT_GET_TRANSACTION_HISTORY,     { true } },
	{ ClientOpcode::CLIENT_SET_HIRELING_NAME,           { true } },
	{ ClientOpcode::CLIENT_RESOURCE_BALANCE,            { true } },
	{ ClientOpcode::CLIENT_GREET,                       { true } },
	{ ClientOpcode::CLIENT_TRANSFER_CURRENCY,           { true } },
	{ ClientOpcode::CLIENT_GET_OBJECT_INFO,             { true } },
	{ ClientOpcode::CLIENT_ANSWER_MODAL_DIALOG,         { true } },
};

// ============================================================================
// Funcoes Auxiliares
// ============================================================================

/**
 * @brief Verificar se o log esta habilitado para um opcode especifico do cliente
 * @param opcode O opcode do cliente a verificar
 * @return verdadeiro se o log esta habilitado para este opcode, falso caso contrario
 * @note Tambem verifica constantes globais de log de Constants.hpp
 */
inline bool isClientOpcodeLoggingEnabled(ClientOpcode opcode) {
	// Verificar toggles globais primeiro (usando if constexpr para evitar aviso C4127)
	if constexpr (!ttrace::utils::constants::PACKET_LOGGING_ENABLED ||
		!ttrace::utils::constants::CLIENT_PACKET_LOGGING_ENABLED) {
		return false;
	}

	auto it = CLIENT_OPCODE_CONFIGS.find(opcode);
	if (it != CLIENT_OPCODE_CONFIGS.end()) {
		return it->second.loggingEnabled;
	}
	// Padrao habilitado para opcodes desconhecidos
	return true;
}

/**
 * @brief Verificar se o log esta habilitado para um opcode especifico do cliente (por valor bruto)
 * @param opcodeValue O valor bruto do opcode a verificar
 * @return verdadeiro se o log esta habilitado para este opcode, falso caso contrario
 */
inline bool isClientOpcodeLoggingEnabled(uint8_t opcodeValue) {
	return isClientOpcodeLoggingEnabled(static_cast<ClientOpcode>(opcodeValue));
}

/**
 * @brief Verificar se o espacador deve ser adicionado para um opcode especifico do cliente
 * @param opcode O opcode do cliente a verificar
 * @return verdadeiro se o espacador deve ser adicionado, falso caso contrario
 * @note Tambem verifica constante global de espacador de Constants.hpp
 */
inline bool shouldAddClientSpacer(ClientOpcode opcode) {
	// Verificar toggles globais primeiro (usando if constexpr para evitar aviso C4127)
	if constexpr (!ttrace::utils::constants::PACKET_SPACER_ENABLED ||
		!ttrace::utils::constants::PACKET_LOGGING_ENABLED ||
		!ttrace::utils::constants::CLIENT_PACKET_LOGGING_ENABLED) {
		return false;
	}

	// Usar a mesma configuracao do log
	auto it = CLIENT_OPCODE_CONFIGS.find(opcode);
	if (it != CLIENT_OPCODE_CONFIGS.end()) {
		return it->second.loggingEnabled;
	}
	// Padrao habilitado para opcodes desconhecidos
	return true;
}

/**
 * @brief Verificar se o espacador deve ser adicionado para um opcode especifico do cliente (por valor bruto)
 * @param opcodeValue O valor bruto do opcode a verificar
 * @return verdadeiro se o espacador deve ser adicionado, falso caso contrario
 */
inline bool shouldAddClientSpacer(uint8_t opcodeValue) {
	auto opcode = magic_enum::enum_cast<ClientOpcode>(opcodeValue);
	if (opcode.has_value()) {
		return shouldAddClientSpacer(opcode.value());
	}
	return ttrace::utils::constants::PACKET_SPACER_ENABLED;
}

} // namespace ttrace::protocol::enums
