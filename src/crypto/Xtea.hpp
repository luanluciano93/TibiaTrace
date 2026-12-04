#pragma once
#include <cstdint>
#include <cstddef>

namespace ttrace::crypto {

struct XteaKey {
    uint32_t key[4]{};
    void setXteaKeys(const uint8_t* data);
};

void xteaEncrypt(uint8_t* data, size_t len, const XteaKey& keyMaterial);
void xteaDecrypt(uint8_t* data, size_t len, const XteaKey& keyMaterial);

} // namespace ttrace::crypto
