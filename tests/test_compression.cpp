#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <zlib.h>

#include "crypto/Compression.hpp"

using ttrace::crypto::CompressionMode;
using ttrace::crypto::CompressionStream;

namespace {

std::vector<uint8_t> toBytes(std::string_view text) {
	return std::vector<uint8_t>(text.begin(), text.end());
}

// Simula o servidor em modo Stream (CipSoft 15.x): um unico deflate continuo,
// com Z_SYNC_FLUSH por pacote e sem os 4 bytes finais (00 00 FF FF).
class StreamServer {
public:
	StreamServer() {
		ok_ = deflateInit2(&stream_, Z_DEFAULT_COMPRESSION, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY) == Z_OK;
	}

	~StreamServer() {
		if (ok_) {
			deflateEnd(&stream_);
		}
	}

	StreamServer(const StreamServer&) = delete;
	StreamServer& operator=(const StreamServer&) = delete;

	bool ok() const { return ok_; }

	std::vector<uint8_t> packet(const std::vector<uint8_t>& payload) {
		std::vector<uint8_t> out(deflateBound(&stream_, static_cast<uLong>(payload.size())) + 16);

		stream_.next_in = const_cast<Bytef*>(payload.data());
		stream_.avail_in = static_cast<uInt>(payload.size());
		stream_.next_out = out.data();
		stream_.avail_out = static_cast<uInt>(out.size());

		const int ret = deflate(&stream_, Z_SYNC_FLUSH);
		if (ret != Z_OK || stream_.avail_in != 0) {
			return {};
		}

		out.resize(out.size() - stream_.avail_out);
		if (out.size() < 4) {
			return {};
		}
		out.resize(out.size() - 4);  // remove o marcador 00 00 FF FF
		return out;
	}

private:
	z_stream stream_{};
	bool ok_ = false;
};

}  // namespace

TEST_CASE("CompressionStream so funciona depois de initialize", "[compression]") {
	CompressionStream stream;
	const std::vector<uint8_t> input = toBytes("abc");
	std::vector<uint8_t> output;

	CHECK_FALSE(stream.isInitialized());
	CHECK_FALSE(stream.compress(input.data(), input.size(), output));
	CHECK_FALSE(stream.decompress(input.data(), input.size(), output, CompressionMode::PerPacket));

	REQUIRE(stream.initialize());
	CHECK(stream.isInitialized());

	stream.finalize();
	CHECK_FALSE(stream.isInitialized());
}

TEST_CASE("CompressionStream comprime e descomprime em modo PerPacket", "[compression]") {
	CompressionStream stream;
	REQUIRE(stream.initialize());

	const std::vector<uint8_t> original = toBytes("Tibia Tibia Tibia Tibia Tibia - pacote de teste do TibiaTrace");
	std::vector<uint8_t> compressed;
	std::vector<uint8_t> restored;

	REQUIRE(stream.compress(original.data(), original.size(), compressed));
	REQUIRE_FALSE(compressed.empty());
	CHECK(compressed != original);

	REQUIRE(stream.decompress(compressed.data(), compressed.size(), restored, CompressionMode::PerPacket));
	CHECK(restored == original);
}

TEST_CASE("CompressionStream trata pacotes PerPacket de forma independente", "[compression]") {
	CompressionStream stream;
	REQUIRE(stream.initialize());

	for (const std::string_view text : {"primeiro pacote", "segundo pacote, um pouco maior", "terceiro"}) {
		const std::vector<uint8_t> original = toBytes(text);
		std::vector<uint8_t> compressed;
		std::vector<uint8_t> restored;

		REQUIRE(stream.compress(original.data(), original.size(), compressed));
		REQUIRE(stream.decompress(compressed.data(), compressed.size(), restored, CompressionMode::PerPacket));
		CHECK(restored == original);
	}
}

TEST_CASE("CompressionStream lida com dados maiores que o buffer interno", "[compression]") {
	CompressionStream stream;
	REQUIRE(stream.initialize());

	// 300 KB: maior que o chunk interno de 64 KB, tanto comprimindo quanto descomprimindo
	std::vector<uint8_t> original(300 * 1024);
	uint32_t state = 12345;
	for (size_t i = 0; i < original.size(); ++i) {
		state = state * 1103515245u + 12345u;
		original[i] = static_cast<uint8_t>((state >> 16) & 0x0F);
	}

	std::vector<uint8_t> compressed;
	std::vector<uint8_t> restored;

	REQUIRE(stream.compress(original.data(), original.size(), compressed));
	CHECK(compressed.size() < original.size());

	REQUIRE(stream.decompress(compressed.data(), compressed.size(), restored, CompressionMode::PerPacket));
	CHECK(restored == original);
}

TEST_CASE("CompressionStream recusa o modo Unknown", "[compression]") {
	CompressionStream stream;
	REQUIRE(stream.initialize());

	const std::vector<uint8_t> original = toBytes("dados");
	std::vector<uint8_t> compressed;
	std::vector<uint8_t> restored;
	REQUIRE(stream.compress(original.data(), original.size(), compressed));

	CHECK_FALSE(stream.decompress(compressed.data(), compressed.size(), restored, CompressionMode::Unknown));
}

TEST_CASE("CompressionStream falha com dados invalidos e continua utilizavel", "[compression]") {
	CompressionStream stream;
	REQUIRE(stream.initialize());

	// 0x07 = bloco final com BTYPE=11, que e um tipo de bloco deflate invalido
	const std::vector<uint8_t> invalid = {0x07, 0x00, 0x00, 0x00};
	std::vector<uint8_t> output;
	CHECK_FALSE(stream.decompress(invalid.data(), invalid.size(), output, CompressionMode::PerPacket));

	const std::vector<uint8_t> original = toBytes("depois do erro");
	std::vector<uint8_t> compressed;
	std::vector<uint8_t> restored;
	REQUIRE(stream.compress(original.data(), original.size(), compressed));
	REQUIRE(stream.decompress(compressed.data(), compressed.size(), restored, CompressionMode::PerPacket));
	CHECK(restored == original);
}

TEST_CASE("CompressionStream descomprime pacotes consecutivos em modo Stream", "[compression]") {
	StreamServer server;
	REQUIRE(server.ok());

	CompressionStream stream;
	REQUIRE(stream.initialize());

	// O segundo e o terceiro pacotes repetem o conteudo do primeiro: o deflate
	// continuo gera referencias para a janela dos pacotes anteriores.
	const std::vector<std::vector<uint8_t>> packets = {
	    toBytes("SERVER_TEXT_MESSAGE: Your last visit in Tibia"),
	    toBytes("SERVER_TEXT_MESSAGE: Your last visit in Tibia (de novo)"),
	    toBytes("Your last visit in Tibia - SERVER_TEXT_MESSAGE"),
	};

	for (const auto& original : packets) {
		const std::vector<uint8_t> compressed = server.packet(original);
		REQUIRE_FALSE(compressed.empty());

		std::vector<uint8_t> restored;
		REQUIRE(stream.decompress(compressed.data(), compressed.size(), restored, CompressionMode::Stream));
		CHECK(restored == original);
	}
}

TEST_CASE("CompressionStream em PerPacket rejeita pacote do modo Stream", "[compression]") {
	// Garante a auto-deteccao: um pacote Stream nao termina o deflate, entao
	// o modo PerPacket precisa falhar para o chamador tentar o modo Stream.
	StreamServer server;
	REQUIRE(server.ok());

	CompressionStream stream;
	REQUIRE(stream.initialize());

	const std::vector<uint8_t> original = toBytes("pacote enviado em modo Stream pelo servidor");
	const std::vector<uint8_t> compressed = server.packet(original);
	REQUIRE_FALSE(compressed.empty());

	std::vector<uint8_t> restored;
	CHECK_FALSE(stream.decompress(compressed.data(), compressed.size(), restored, CompressionMode::PerPacket));

	// Depois da falha, o mesmo pacote e lido corretamente em modo Stream
	REQUIRE(stream.decompress(compressed.data(), compressed.size(), restored, CompressionMode::Stream));
	CHECK(restored == original);
}

TEST_CASE("CompressionStream pode ser movido", "[compression]") {
	CompressionStream source;
	REQUIRE(source.initialize());

	CompressionStream moved(std::move(source));
	CHECK(moved.isInitialized());

	const std::vector<uint8_t> original = toBytes("movido");
	std::vector<uint8_t> compressed;
	std::vector<uint8_t> restored;
	REQUIRE(moved.compress(original.data(), original.size(), compressed));
	REQUIRE(moved.decompress(compressed.data(), compressed.size(), restored, CompressionMode::PerPacket));
	CHECK(restored == original);

	CompressionStream assigned;
	assigned = std::move(moved);
	CHECK(assigned.isInitialized());
}
