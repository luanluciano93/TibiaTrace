#include "protocol/parsers/NetworkMessage.hpp"

#include <cmath>
#include <cstring>
#include <limits>

namespace ttrace::protocol::parsers {

// ============================================================================
// METODOS DE LEITURA
// ============================================================================

uint8_t NetworkMessage::getU8() {
	checkCanRead(1);
	return m_buffer[m_position++];
}

uint16_t NetworkMessage::getU16() {
	checkCanRead(2);
	uint16_t value = static_cast<uint16_t>(m_buffer[m_position]) | (static_cast<uint16_t>(m_buffer[m_position + 1]) << 8);
	m_position += 2;
	return value;
}

uint8_t NetworkMessage::peekU8() const {
	if (!canRead(1)) {
		return 0;
	}
	return m_buffer[m_position];
}

uint16_t NetworkMessage::peekU16() const {
	if (!canRead(2)) {
		return 0;
	}
	return static_cast<uint16_t>(m_buffer[m_position]) | (static_cast<uint16_t>(m_buffer[m_position + 1]) << 8);
}

uint32_t NetworkMessage::getU32() {
	checkCanRead(4);
	uint32_t value = static_cast<uint32_t>(m_buffer[m_position]) |
	                 (static_cast<uint32_t>(m_buffer[m_position + 1]) << 8) |
	                 (static_cast<uint32_t>(m_buffer[m_position + 2]) << 16) |
	                 (static_cast<uint32_t>(m_buffer[m_position + 3]) << 24);
	m_position += 4;
	return value;
}

uint64_t NetworkMessage::getU64() {
	checkCanRead(8);
	uint64_t value = static_cast<uint64_t>(m_buffer[m_position]) |
	                 (static_cast<uint64_t>(m_buffer[m_position + 1]) << 8) |
	                 (static_cast<uint64_t>(m_buffer[m_position + 2]) << 16) |
	                 (static_cast<uint64_t>(m_buffer[m_position + 3]) << 24) |
	                 (static_cast<uint64_t>(m_buffer[m_position + 4]) << 32) |
	                 (static_cast<uint64_t>(m_buffer[m_position + 5]) << 40) |
	                 (static_cast<uint64_t>(m_buffer[m_position + 6]) << 48) |
	                 (static_cast<uint64_t>(m_buffer[m_position + 7]) << 56);
	m_position += 8;
	return value;
}

int8_t NetworkMessage::getI8() {
	return static_cast<int8_t>(getU8());
}

int16_t NetworkMessage::getI16() {
	return static_cast<int16_t>(getU16());
}

int32_t NetworkMessage::getI32() {
	return static_cast<int32_t>(getU32());
}

int64_t NetworkMessage::getI64() {
	return static_cast<int64_t>(getU64());
}

bool NetworkMessage::getBool() {
	checkCanRead(1);
	return getU8() != 0;
}

constexpr double SCALING_BASE = 10.0;

double NetworkMessage::getDouble() {
	// Le o byte de precisao primeiro (quantas casas decimais)
	uint8_t precision = getU8();

	// Le o valor escalonado como uint32_t (4 bytes)
	uint32_t scaledValue = getU32();

	// Converte de volta para double fazendo o processo inverso.
	// Ambos operandos devem ser double para evitar underflow de unsigned:
	// scaledValue (uint32_t) - int32_t::max() seria promovido para uint32_t - uint32_t,
	// causando wraparound para valores negativos (scaledValue < INT32_MAX).
	double value = static_cast<double>(scaledValue) - static_cast<double>(std::numeric_limits<int32_t>::max());
	value = value / std::pow(SCALING_BASE, precision);

	return value;
}

std::string NetworkMessage::getString() {
	uint16_t len = getU16();
	checkCanRead(len);
	std::string result(reinterpret_cast<const char*>(m_buffer.data() + m_position), len);
	m_position += len;
	return result;
}

std::vector<uint8_t> NetworkMessage::getBytes(size_t n) {
	checkCanRead(n);
	std::vector<uint8_t> result(n);
	std::memcpy(result.data(), m_buffer.data() + m_position, n);
	m_position += n;
	return result;
}

void NetworkMessage::skipBytes(size_t n) {
	checkCanRead(n);
	m_position += n;
}

bool NetworkMessage::readBytes(size_t n, std::vector<uint8_t>& out) {
	if (!canRead(n))
		return false;
	out.resize(n);
	std::memcpy(out.data(), m_buffer.data() + m_position, n);
	m_position += n;
	return true;
}

ttrace::protocol::Position NetworkMessage::getPosition() {
	ttrace::protocol::Position pos;
	pos.x = getU16();
	pos.y = getU16();
	pos.z = getU8();
	return pos;
}

}  // namespace ttrace::protocol::parsers
