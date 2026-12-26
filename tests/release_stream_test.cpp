#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <algorithm>
#include <fstream>
#include <vector>
#include <strings.h>
#include <CommonCrypto/CommonDigest.h>
#include <zlib.h>
#include <Arduino.h>
#include <ArduinoJson.h>
#include "maclock_version.h"

bool String::equalsIgnoreCase(const String &other) const
{
    return strcasecmp(c_str(), other.c_str()) == 0;
}

#include "../src/update_format.h"
using namespace update_detail;
#include "../src/update_stream.h"

using Bytes = std::vector<uint8_t>;
String sha(const Bytes &bytes)
{
    uint8_t digest[32];
    CC_SHA256(bytes.data(), bytes.size(), digest);
    char hex[65] = {};
    for (size_t i = 0; i < 32; ++i)
        snprintf(hex + 2 * i, 3, "%02x", digest[i]);
    return hex;
}

struct FixtureReader
{
    const Bytes &data;
    size_t position = 0;
    size_t remaining() const { return data.size() - position; }
    bool discard(size_t size)
    {
        if (size > remaining()) return false;
        position += size;
        return true;
    }
    bool readExact(uint8_t *dst, size_t size)
    {
        if (size > remaining()) return false;
        memcpy(dst, data.data() + position, size);
        return discard(size);
    }
    String finish() { return sha(data); }
};

bool accept(JsonDocument manifest, const Bytes &bytes)
{
    String error;
    ManifestIndex index;
    if (!validate_manifest(manifest, "1.2.3", error, index)) return false;
    assert(index.size() == 2);
    index.front().action = AssetAction::Add;
    FixtureReader reader{bytes};
    std::vector<Bytes> flash;
    return verify_asset_stream(reader, manifest["assets"], index, error,
        [&](const String &path, const ManifestEntry &entry, uint16_t method, uint32_t compressed, uint32_t size)
        {
            assert(writesAsset(entry.action) == (path == "/a.txt"));
            JsonObjectConst file = entry.file;
            Bytes input(compressed), output(size);
            if (!reader.readExact(input.data(), compressed)) return false;
            if (method == 8)
            {
                z_stream z{};
                z.next_in = input.data();
                z.avail_in = compressed;
                z.next_out = output.data();
                z.avail_out = size;
                if (inflateInit2(&z, -MAX_WBITS) != Z_OK) return false;
                const bool valid = inflate(&z, Z_FINISH) == Z_STREAM_END &&
                    !z.avail_in && !z.avail_out;
                inflateEnd(&z);
                if (!valid) return false;
            }
            else output = input;
            flash.push_back(output);
            return equals_digest(sha(output), file["sha256"] | "");
        }) && flash.size() == 2;
}

int main(int argc, char **argv)
{
    assert(argc == 3);
    std::ifstream json(argv[1]), zip(argv[2], std::ios::binary);
    JsonDocument original;
    assert(!deserializeJson(original, json));
    Bytes bytes((std::istreambuf_iterator<char>(zip)), {});
    assert(accept(original, bytes));
    // Schema-v1 clients must still understand the new release metadata.
    JsonDocument with_signature = original;
    with_signature["signature"] = std::string(128, 'a');
    assert(accept(with_signature, bytes));
    JsonDocument reversed = original;
    auto files = reversed["assets"]["files"].as<JsonArray>();
    files[0].set(original["assets"]["files"][1]);
    files[1].set(original["assets"]["files"][0]);
    assert(accept(reversed, bytes));
    auto reject = [&](auto mutate)
    {
        JsonDocument copy = original;
        mutate(copy);
        assert(!accept(copy, bytes));
    };
    reject([](auto &m) { m["schema"] = 2; });
    reject([](auto &m) { m["board"] = "other"; });
    reject([](auto &m) { m["version"] = "2.0.0"; });
    reject([](auto &m) { m["firmware"]["size"] = 0x300001; });
    reject([](auto &m) { m["assets"]["files"][0]["method"] = 7; });
    reject([](auto &m) { m["assets"]["files"][0]["path"] = "/disk9.dsk"; });
    reject([](auto &m) { m["assets"]["files"][0]["path"] = "/../escape"; });
    reject([](auto &m) { m["assets"]["files"][0]["path"] = "/b.txt"; });
    reject([](auto &m) { m["assets"]["files"][0]["sha256"] = m["assets"]["sha256"]; });
    reject([](auto &m) { m["assets"]["sha256"] = m["firmware"]["sha256"]; });
    bytes.pop_back();
    original["assets"]["size"] = bytes.size();
    original["assets"]["sha256"] = std::string(sha(bytes).c_str());
    assert(!accept(original, bytes));
}
