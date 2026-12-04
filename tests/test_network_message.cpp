#include "protocol/parsers/NetworkMessage.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using Catch::Matchers::WithinAbs;
using ttrace::protocol::parsers::NetworkMessage;

namespace {

constexpr uint16_t PROTOCOL_VERSION = 1524;

void appendU32(std::vector<uint8_t>& buffer, uint32_t value) {
	buffer.push_back(static_cast<uint8_t>(value & 0xFF));
	buffer.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
	buffer.push_back(static_cast<uint8_t>((value >> 16) & 0xFF));
	buffer.push_back(static_cast<uint8_t>((value >> 24) & 0xFF));
}

} // namespace

TEST_CASE("NetworkMessage le inteiros sem sinal em little-endian", "[network_message]") {
	const std::vector<uint8_t> buffer = {
		0xAB,
		0x34, 0x12,
		0x78, 0x56, 0x34, 0x12,
		0xEF, 0xCD, 0xAB, 0x89, 0x67, 0x45, 0x23, 0x01,
	};
	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	CHECK(msg.getProtocolVersion() == PROTOCOL_VERSION);
	CHECK(msg.getLength() == buffer.size());
	CHECK(msg.remaining() == buffer.size());

	CHECK(msg.getU8() == 0xAB);
	CHECK(msg.getBufferPosition() == 1);
	CHECK(msg.getU16() == 0x1234);
	CHECK(msg.getBufferPosition() == 3);
	CHECK(msg.getU32() == 0x12345678u);
	CHECK(msg.getBufferPosition() == 7);
	CHECK(msg.getU64() == 0x0123456789ABCDEFull);
	CHECK(msg.getBufferPosition() == 15);
	CHECK(msg.remaining() == 0);
}

TEST_CASE("NetworkMessage le inteiros com sinal", "[network_message]") {
	const std::vector<uint8_t> buffer = {
		0xFF,
		0xFE, 0xFF,
		0xFD, 0xFF, 0xFF, 0xFF,
		0xFC, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
		0x7F,
	};
	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	CHECK(msg.getI8() == -1);
	CHECK(msg.getI16() == -2);
	CHECK(msg.getI32() == -3);
	CHECK(msg.getI64() == -4);
	CHECK(msg.getI8() == 127);
}

TEST_CASE("NetworkMessage le booleanos", "[network_message]") {
	const std::vector<uint8_t> buffer = {0x00, 0x01, 0x02};
	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	CHECK_FALSE(msg.getBool());
	CHECK(msg.getBool());
	CHECK(msg.getBool());
}

TEST_CASE("NetworkMessage le strings prefixadas por tamanho", "[network_message]") {
	const std::vector<uint8_t> buffer = {
		0x05, 0x00, 'T', 'i', 'b', 'i', 'a',
		0x00, 0x00,
		0x02, 0x00, 'O', 'T',
	};
	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	CHECK(msg.getString() == "Tibia");
	CHECK(msg.getString().empty());
	CHECK(msg.getString() == "OT");
	CHECK(msg.remaining() == 0);
}

TEST_CASE("NetworkMessage rejeita string maior que o buffer", "[network_message]") {
	// Tamanho declarado 10, mas so ha 3 bytes de conteudo
	const std::vector<uint8_t> buffer = {0x0A, 0x00, 'a', 'b', 'c'};
	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	CHECK_THROWS_AS(msg.getString(), std::runtime_error);
}

TEST_CASE("NetworkMessage le double no formato do protocolo", "[network_message]") {
	// Formato: 1 byte de precisao + u32 com (valor * 10^precisao) + INT32_MAX
	const uint32_t base = static_cast<uint32_t>(std::numeric_limits<int32_t>::max());

	std::vector<uint8_t> buffer;
	buffer.push_back(2);
	appendU32(buffer, base + 12345u); // 123.45
	buffer.push_back(1);
	appendU32(buffer, base - 505u); // -50.5
	buffer.push_back(3);
	appendU32(buffer, base); // 0.0

	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	CHECK_THAT(msg.getDouble(), WithinAbs(123.45, 1e-9));
	CHECK_THAT(msg.getDouble(), WithinAbs(-50.5, 1e-9));
	CHECK_THAT(msg.getDouble(), WithinAbs(0.0, 1e-9));
	CHECK(msg.remaining() == 0);
}

TEST_CASE("NetworkMessage le posicao do mapa", "[network_message]") {
	// x = 32369 (0x7E71), y = 32241 (0x7DF1), z = 7
	const std::vector<uint8_t> buffer = {0x71, 0x7E, 0xF1, 0x7D, 0x07};
	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	const auto pos = msg.getPosition();

	CHECK(pos.x == 32369);
	CHECK(pos.y == 32241);
	CHECK(pos.z == 7);
	CHECK(pos == ttrace::protocol::Position(32369, 32241, 7));
	CHECK(msg.remaining() == 0);
}

TEST_CASE("NetworkMessage peek nao avanca a posicao", "[network_message]") {
	const std::vector<uint8_t> buffer = {0x34, 0x12, 0x56};
	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	CHECK(msg.peekU8() == 0x34);
	CHECK(msg.peekU16() == 0x1234);
	CHECK(msg.getBufferPosition() == 0);

	msg.skipBytes(2);
	CHECK(msg.peekU8() == 0x56);
	CHECK(msg.peekU16() == 0); // so resta 1 byte

	msg.skipBytes(1);
	CHECK(msg.peekU8() == 0); // fim do buffer
}

TEST_CASE("NetworkMessage le blocos de bytes", "[network_message]") {
	const std::vector<uint8_t> buffer = {1, 2, 3, 4, 5, 6};
	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	const std::vector<uint8_t> firstTwo = {1, 2};
	const std::vector<uint8_t> nextThree = {3, 4, 5};

	CHECK(msg.getBytes(2) == firstTwo);

	std::vector<uint8_t> out;
	REQUIRE(msg.readBytes(3, out));
	CHECK(out == nextThree);

	// Sem bytes suficientes: retorna false e nao consome nada
	CHECK_FALSE(msg.readBytes(2, out));
	CHECK(msg.remaining() == 1);

	CHECK_THROWS_AS(msg.getBytes(2), std::runtime_error);
	CHECK(msg.getU8() == 6);
}

TEST_CASE("NetworkMessage lanca excecao ao ler alem do buffer", "[network_message]") {
	const std::vector<uint8_t> buffer = {0x01, 0x02, 0x03};
	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	CHECK_THROWS_AS(msg.getU32(), std::runtime_error);
	CHECK_THROWS_AS(msg.getU64(), std::runtime_error);
	CHECK_THROWS_AS(msg.skipBytes(4), std::runtime_error);

	// Leituras que falharam nao avancam a posicao
	CHECK(msg.getBufferPosition() == 0);
	CHECK(msg.getU16() == 0x0201);
	CHECK(msg.getU8() == 0x03);
	CHECK_THROWS_AS(msg.getU8(), std::runtime_error);
	CHECK_THROWS_AS(msg.getBool(), std::runtime_error);
}

TEST_CASE("NetworkMessage seek limita a posicao ao tamanho do buffer", "[network_message]") {
	const std::vector<uint8_t> buffer = {0x10, 0x20, 0x30, 0x40};
	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	msg.seek(2);
	CHECK(msg.getBufferPosition() == 2);
	CHECK(msg.canRead(2));
	CHECK_FALSE(msg.canRead(3));
	CHECK(msg.getRemainingBuffer().size() == 2);
	CHECK(msg.getU8() == 0x30);

	msg.seek(100);
	CHECK(msg.getBufferPosition() == buffer.size());
	CHECK(msg.remaining() == 0);

	msg.seek(0);
	CHECK(msg.getU8() == 0x10);
}

TEST_CASE("NetworkMessage guarda opcode e nome do opcode", "[network_message]") {
	const std::vector<uint8_t> buffer = {0x17};
	NetworkMessage msg(PROTOCOL_VERSION, buffer);

	CHECK(msg.getOpcode() == 0);
	CHECK(msg.getOpcodeName() == "UNKNOWN");

	msg.setOpcode(0x17);
	msg.setOpcodeName("SERVER_LOGIN_SUCCESS");

	CHECK(msg.getOpcode() == 0x17);
	CHECK(msg.getOpcodeName() == "SERVER_LOGIN_SUCCESS");
}

TEST_CASE("NetworkMessage expoe a mensagem completa e o offset do pacote", "[network_message]") {
	const std::vector<uint8_t> full = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE};
	const std::vector<uint8_t> packet = {0xCC, 0xDD};

	SECTION("sem mensagem completa, usa o proprio buffer") {
		NetworkMessage msg(PROTOCOL_VERSION, packet);

		CHECK(msg.getCurrentPacketOffset() == 0);
		CHECK(msg.getFullMessageLength() == packet.size());
		CHECK(msg.getFullMessageData() == packet.data());
	}

	SECTION("com mensagem completa e offset") {
		NetworkMessage msg(PROTOCOL_VERSION, packet, 2, full);

		CHECK(msg.getCurrentPacketOffset() == 2);
		CHECK(msg.getFullMessageLength() == full.size());
		CHECK(msg.getFullMessageData() == full.data());
		CHECK(msg.getBufferData() == packet.data());
	}
}
