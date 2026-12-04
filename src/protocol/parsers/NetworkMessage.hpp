#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "protocol/Position.hpp"

namespace ttrace::protocol::parsers {

class NetworkMessage {
public:
	explicit NetworkMessage(uint16_t protocolVersion, std::span<const uint8_t> buf, size_t currentPacketOffset = 0,
	                        std::span<const uint8_t> fullMessage = {})
	    : m_protocolVersion(protocolVersion), m_buffer(buf), m_fullMessage(fullMessage.empty() ? buf : fullMessage),
	      m_position(0), m_currentPacketOffset(currentPacketOffset) {}

	uint8_t getOpcode() const { return m_opcode; }

	void setOpcode(uint8_t newOpcode) { m_opcode = newOpcode; }

	std::string_view getOpcodeName() const { return m_opcodeName; }

	void setOpcodeName(std::string_view newOpcodeName) { m_opcodeName = newOpcodeName; }

	// Estado do buffer
	inline size_t getProtocolVersion() const { return m_protocolVersion; }

	inline size_t getBufferPosition() const { return m_position; }

	inline size_t getLength() const { return m_buffer.size(); }

	inline size_t remaining() const { return m_buffer.size() - m_position; }

	inline bool canRead(size_t n) const { return remaining() >= n; }

	inline void seek(size_t pos) { m_position = (pos <= m_buffer.size()) ? pos : m_buffer.size(); }

	inline std::span<const uint8_t> getBuffer() const { return m_buffer; }

	inline std::span<const uint8_t> getRemainingBuffer() const { return m_buffer.subspan(m_position); }

	inline const uint8_t* getBufferData() const { return m_buffer.data(); }

	inline const uint8_t* getCurrentData() const { return m_buffer.data() + m_position; }

	inline size_t getCurrentPacketOffset() const { return m_currentPacketOffset; }

	inline const uint8_t* getFullMessageData() const { return m_fullMessage.data(); }

	inline size_t getFullMessageLength() const { return m_fullMessage.size(); }

	// Inteiros Little-Endian - retornam valores diretamente
	uint8_t getU8();
	uint16_t getU16();
	uint32_t getU32();
	uint64_t getU64();

	// Peek (le sem avancar a posicao)
	uint8_t peekU8() const;
	uint16_t peekU16() const;

	// Inteiros com sinal (Little-Endian)
	int8_t getI8();
	int16_t getI16();
	int32_t getI32();
	int64_t getI64();

	// Outros tipos de dados
	bool getBool();
	double getDouble();

	// Strings (prefixadas por tamanho)
	std::string getString();  // 2 bytes de tamanho (Little-Endian)

	// Bytes brutos
	std::vector<uint8_t> getBytes(size_t n);

	// Avanco de posicao
	void skipBytes(size_t n);

	bool readBytes(size_t n, std::vector<uint8_t>& out);

	// Posicao no mapa (x,y,z)
	ttrace::protocol::Position getPosition();

private:
	uint16_t m_protocolVersion;
	uint8_t m_opcode{0};
	std::string m_opcodeName = "UNKNOWN";
	std::span<const uint8_t> m_buffer;
	std::span<const uint8_t> m_fullMessage;
	size_t m_position{0};
	size_t m_currentPacketOffset{0};

	void checkCanRead(size_t n) const {
		if (!canRead(n)) {
			throw std::runtime_error("NetworkMessage: attempted to read beyond buffer bounds");
		}
	}
};

}  // namespace ttrace::protocol::parsers
