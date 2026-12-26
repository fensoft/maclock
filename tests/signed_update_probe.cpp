// Feed release artifacts to the firmware parser with a host SHA-256 adapter.
#include <sodium.h>
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>

struct SHA256Builder
{
    crypto_hash_sha256_state state;
    void begin() { crypto_hash_sha256_init(&state); }
    void add(const uint8_t *p, size_t n) { crypto_hash_sha256_update(&state, p, n); }
    void calculate() {}
    void getBytes(uint8_t *out) { crypto_hash_sha256_final(&state, out); }
};
#include "signed_uf2.h"

using Bytes = std::vector<uint8_t>;
Bytes read_file(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    assert(input);
    return Bytes(std::istreambuf_iterator<char>(input), {});
}

int main(int argc, char **argv)
{
    assert(argc == 4);
    auto manifest = read_file(argv[1]);
    auto uf2 = read_file(argv[2]);
    auto firmware = read_file(argv[3]);
    auto valid_manifest = [&] {
        return update_signature::manifest(
            reinterpret_cast<const char *>(manifest.data()), manifest.size());
    };
    assert(valid_manifest());
    for (size_t i : {size_t(0), size_t(24), manifest.size() - 2})
    {
        manifest[i] ^= 1;
        assert(!valid_manifest());
        manifest[i] ^= 1;
    }

    auto valid_image = [&] {
        SignedUf2 stream;
        stream.begin();
        Bytes output;
        for (size_t i = 0; i < uf2.size(); i += 377)
        {
            if (!stream.append(uf2.data() + i, std::min<size_t>(377, uf2.size() - i),
                               0x300000, [&](const uint8_t *data, size_t length) {
                                   output.insert(output.end(), data, data + length);
                                   return true;
                               })) return false;
        }
        if (!stream.finish()) return false;
        assert(output == firmware);
        return true;
    };
    assert(valid_image());
    for (size_t i : {0, 4, 8, 12, 16, 20, 24, 28, 32, 300, 508, 512 + 20})
    {
        uf2[i] ^= 1;
        assert(!valid_image());
        uf2[i] ^= 1;
    }
    uf2[uf2.size() - 480] ^= 1;
    assert(!valid_image());
    uf2[uf2.size() - 480] ^= 1;
    uf2.push_back(0);
    assert(!valid_image());
    uf2.resize(uf2.size() - 513);
    assert(!valid_image());
}
