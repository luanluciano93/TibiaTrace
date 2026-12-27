#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <utility>

#include "crypto/Rsa.hpp"
#include "utils/Constants.hpp"

using ttrace::crypto::RsaContext;
using namespace ttrace::utils::constants;

namespace {

using Block = std::array<uint8_t, RSA_BLOCK_SIZE>;

// Bloco de 128 bytes como o do login: primeiro byte zero (valor menor que o modulo)
Block makeBlock() {
	Block block{};
	for (size_t i = 1; i < block.size(); ++i) {
		block[i] = static_cast<uint8_t>((i * 7 + 3) & 0xFF);
	}
	return block;
}

// Usa o modulo publico do OpenTibia como "servidor oficial": ele e o par dos
// primos CRYSTAL_RSA_P/Q, entao o que encryptForOfficialServer criptografa
// precisa ser recuperado por decryptClientBlock.
bool initWithOpenTibiaKeys(RsaContext& rsa) {
	return rsa.initialize(CRYSTAL_RSA_P, CRYSTAL_RSA_Q, OPENTIBIA_RSA_PUBLIC_KEY_MODULUS_HEX,
	                      TIBIA_RSA_PUBLIC_KEY_EXPONENT);
}

}  // namespace

TEST_CASE("RsaContext nao inicializado recusa operacoes", "[rsa]") {
	RsaContext rsa;
	const Block input = makeBlock();
	Block output{};

	CHECK_FALSE(rsa.isInitialized());
	CHECK(rsa.decryptClientBlock(input.data(), output.data()) == -1);
	CHECK(rsa.encryptForOfficialServer(input.data(), output.data()) == -1);
}

TEST_CASE("RsaContext inicializa com as chaves do projeto", "[rsa]") {
	SECTION("primos do Crystal Server + modulo do OpenTibia") {
		RsaContext rsa;
		REQUIRE(initWithOpenTibiaKeys(rsa));
		CHECK(rsa.isInitialized());
	}

	SECTION("primos do Crystal Server + modulo da CipSoft") {
		RsaContext rsa;
		REQUIRE(rsa.initialize(CRYSTAL_RSA_P, CRYSTAL_RSA_Q, CIPSOFT_RSA_PUBLIC_KEY_MODULUS_HEX,
		                       TIBIA_RSA_PUBLIC_KEY_EXPONENT));
		CHECK(rsa.isInitialized());
	}
}

TEST_CASE("RsaContext rejeita primos invalidos", "[rsa]") {
	RsaContext rsa;

	CHECK_FALSE(rsa.initialize("nao-e-numero", CRYSTAL_RSA_Q, OPENTIBIA_RSA_PUBLIC_KEY_MODULUS_HEX));
	CHECK_FALSE(rsa.isInitialized());
}

TEST_CASE("RsaContext descriptografa o bloco que criptografou", "[rsa]") {
	RsaContext rsa;
	REQUIRE(initWithOpenTibiaKeys(rsa));

	const Block original = makeBlock();
	Block encrypted{};
	Block decrypted{};

	REQUIRE(rsa.encryptForOfficialServer(original.data(), encrypted.data()) == static_cast<int>(RSA_BLOCK_SIZE));
	CHECK(encrypted != original);

	REQUIRE(rsa.decryptClientBlock(encrypted.data(), decrypted.data()) == static_cast<int>(RSA_BLOCK_SIZE));
	CHECK(decrypted == original);
}

TEST_CASE("RsaContext sem padding e deterministico", "[rsa]") {
	RsaContext rsa;
	REQUIRE(initWithOpenTibiaKeys(rsa));

	const Block original = makeBlock();
	Block first{};
	Block second{};

	REQUIRE(rsa.encryptForOfficialServer(original.data(), first.data()) == static_cast<int>(RSA_BLOCK_SIZE));
	REQUIRE(rsa.encryptForOfficialServer(original.data(), second.data()) == static_cast<int>(RSA_BLOCK_SIZE));
	CHECK(first == second);
}

TEST_CASE("RsaContext recusa ponteiros nulos", "[rsa]") {
	RsaContext rsa;
	REQUIRE(initWithOpenTibiaKeys(rsa));

	const Block input = makeBlock();
	Block output{};

	CHECK(rsa.decryptClientBlock(nullptr, output.data()) == -1);
	CHECK(rsa.decryptClientBlock(input.data(), nullptr) == -1);
	CHECK(rsa.encryptForOfficialServer(nullptr, output.data()) == -1);
	CHECK(rsa.encryptForOfficialServer(input.data(), nullptr) == -1);
}

TEST_CASE("RsaContext pode ser movido", "[rsa]") {
	RsaContext source;
	REQUIRE(initWithOpenTibiaKeys(source));

	RsaContext moved(std::move(source));
	REQUIRE(moved.isInitialized());

	const Block original = makeBlock();
	Block encrypted{};
	Block decrypted{};

	REQUIRE(moved.encryptForOfficialServer(original.data(), encrypted.data()) == static_cast<int>(RSA_BLOCK_SIZE));
	REQUIRE(moved.decryptClientBlock(encrypted.data(), decrypted.data()) == static_cast<int>(RSA_BLOCK_SIZE));
	CHECK(decrypted == original);
}
