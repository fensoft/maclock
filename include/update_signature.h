#pragma once

#include <cstring>
#include <cstdint>
#include "update_public_key.h"
#ifdef ARDUINO_ARCH_ESP32
#include <SHA2Builder.h>
#endif

#if __has_include(<sodium/crypto_sign_ed25519.h>)
#include <sodium/core.h>
#include <sodium/crypto_sign_ed25519.h>
#else
// The pioarduino SDK can ship the linked libsodium archive without its headers.
extern "C" int sodium_init(void);
extern "C" int crypto_sign_ed25519_verify_detached(
    const unsigned char *, const unsigned char *, unsigned long long, const unsigned char *);
#endif

namespace update_signature
{
inline bool decode(const char *hex, uint8_t *out, size_t count)
{
    for (size_t i = 0; i < count * 2; ++i)
    {
        const char c = hex[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
        const uint8_t value = c <= '9' ? c - '0' : c - 'a' + 10;
        if (i % 2) out[i / 2] |= value;
        else out[i / 2] = value << 4;
    }
    return true;
}

template<size_t N>
bool verify(const char (&domain)[N], SHA256Builder &hash, const uint8_t *signature)
{
    static_assert(sizeof(kUpdatePublicKey) == 65);
    uint8_t key[32], message[N - 1 + 32];
    if (!decode(kUpdatePublicKey, key, sizeof key) || sodium_init() < 0) return false;
    memcpy(message, domain, N - 1);
    hash.calculate();
    hash.getBytes(message + N - 1);
    return crypto_sign_ed25519_verify_detached(signature, message, sizeof message, key) == 0;
}

// Authenticate the original JSON bytes, not a parser-dependent serialization.
// Signing inserts one fixed-width field immediately after the opening brace.
inline bool manifest(const char *data, size_t length)
{
    constexpr char prefix[] = "{\"signature\":\"";
    constexpr size_t start = sizeof(prefix) - 1;
    constexpr size_t body = start + 128 + 2;
    uint8_t signature[64];
    if (length <= body || memcmp(data, prefix, start) ||
        memcmp(data + body - 2, "\",", 2) ||
        !decode(data + start, signature, sizeof signature)) return false;
    SHA256Builder hash;
    hash.begin();
    hash.add(reinterpret_cast<const uint8_t *>(data), 1);
    hash.add(reinterpret_cast<const uint8_t *>(data + body), length - body);
    return verify("Maclock-manifest-v1:", hash, signature);
}
} // namespace update_signature

inline bool verify_uf2(SHA256Builder &hash, const uint8_t *signature)
{
    return update_signature::verify("Maclock-uf2-v1:", hash, signature);
}
