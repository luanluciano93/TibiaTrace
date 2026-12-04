#include "crypto/Xtea.hpp"

#include "utils/Common.hpp"

using namespace ttrace::crypto;

void ttrace::crypto::XteaKey::setXteaKeys(const uint8_t* data) {
	for (size_t i = 0; i < 4; ++i) {
		key[i] = ttrace::utils::common::readU32LittleEndian(data + (i * 4));
	}
}

void ttrace::crypto::xteaEncrypt(uint8_t* data, size_t len, const XteaKey& keyMaterial) {
	if (len % 8) {
		throw std::runtime_error("XTEA encrypt: length must be multiple of 8");
	}

	const uint32_t* keyWords = keyMaterial.key;

	for (size_t i = 0; i < len; i += 8) {
		uint32_t v0 = ttrace::utils::common::readU32LittleEndian(data + i + 0);
		uint32_t v1 = ttrace::utils::common::readU32LittleEndian(data + i + 4);
		uint32_t sum = 0;
		constexpr uint32_t delta = 0x9E3779B9u;
		for (int r = 0; r < 32; ++r) {
			v0 += (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + keyWords[sum & 3]);
			sum += delta;
			v1 += (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + keyWords[(sum >> 11) & 3]);
		}
		ttrace::utils::common::writeU32LittleEndian(data + i + 0, v0);
		ttrace::utils::common::writeU32LittleEndian(data + i + 4, v1);
	}
}

void ttrace::crypto::xteaDecrypt(uint8_t* data, size_t len, const XteaKey& keyMaterial) {
	if (len % 8) {
		throw std::runtime_error("XTEA decrypt: length must be multiple of 8");
	}

	const uint32_t* keyWords = keyMaterial.key;

	for (size_t i = 0; i < len; i += 8) {
		uint32_t v0 = ttrace::utils::common::readU32LittleEndian(data + i + 0);
		uint32_t v1 = ttrace::utils::common::readU32LittleEndian(data + i + 4);
		constexpr uint32_t delta = 0x9E3779B9u;
		constexpr uint32_t initialSum = 0xC6EF3720u;  // delta * 32 mod 2^32
		uint32_t sum = initialSum;
		for (int r = 0; r < 32; ++r) {
			v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + keyWords[(sum >> 11) & 3]);
			sum -= delta;
			v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + keyWords[sum & 3]);
		}
		ttrace::utils::common::writeU32LittleEndian(data + i + 0, v0);
		ttrace::utils::common::writeU32LittleEndian(data + i + 4, v1);
	}
}
