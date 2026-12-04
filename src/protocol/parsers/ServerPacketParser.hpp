#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "protocol/codec/SessionState.hpp"

// Declaracao antecipada
namespace ttrace::recorder {
class SessionRecorder;
}

namespace ttrace::protocol::parsers {

class ServerPacketParser {
public:
	// Retorna o numero de bytes consumidos do buffer
	// Retorna 0 se nao ha dados suficientes para processar um pacote completo
	static size_t parseServerMessage(ttrace::protocol::codec::SessionState& session,
	                                 std::span<const uint8_t> chunkMessageBuffer,
	                                 ttrace::recorder::SessionRecorder* recorder = nullptr);

	// Parseia um unico pacote de servidor ja decriptado (para Watch/Replay mode)
	static void parseDecryptedServerPacket(uint16_t protocolVersion, std::span<const uint8_t> packetData);
};

}  // namespace ttrace::protocol::parsers
