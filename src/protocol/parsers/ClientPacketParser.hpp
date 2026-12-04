#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "protocol/codec/SessionState.hpp"
#include "protocol/enums/ClientOpcodes.hpp"
#include "protocol/parsers/NetworkMessage.hpp"
#include "utils/Constants.hpp"

// Declaracao antecipada
namespace ttrace::recorder {
class SessionRecorder;
}

namespace ttrace::protocol::parsers {

class ClientPacketParser {
public:
	static std::optional<std::vector<uint8_t>> parseClientMessage(ttrace::protocol::codec::SessionState& session,
	                                                              std::span<const uint8_t> chunkMessageBuffer,
	                                                              ttrace::recorder::SessionRecorder* recorder = nullptr);

	// Parseia um unico pacote de cliente ja decriptado (para Watch/Replay mode)
	static void parseDecryptedClientPacket(uint16_t protocolVersion, std::span<const uint8_t> packetData);
};

}  // namespace ttrace::protocol::parsers
