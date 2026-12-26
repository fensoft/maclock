#pragma once
#include <cstdint>
#include <cstdio>

namespace update_detail
{
struct SemanticVersion
{
    uint32_t major = 0;
    uint32_t minor = 0;
    uint32_t patch = 0;
    bool valid = false;
};

inline SemanticVersion parse_version(const char *text)
{
    SemanticVersion result;
    if (!text)
        return result;
    if (*text == 'v' || *text == 'V')
        ++text;
    unsigned long major = 0;
    unsigned long minor = 0;
    unsigned long patch = 0;
    char tail = '\0';
    const int parsed = sscanf(
        text, "%lu.%lu.%lu%c",
        &major, &minor, &patch, &tail);
    result.valid = parsed == 3;
    if (result.valid)
    {
        result.major = static_cast<uint32_t>(major);
        result.minor = static_cast<uint32_t>(minor);
        result.patch = static_cast<uint32_t>(patch);
    }
    return result;
}

inline int compare_versions(const char *left, const char *right)
{
    const SemanticVersion a = parse_version(left);
    const SemanticVersion b = parse_version(right);
    if (!a.valid || !b.valid)
        return 0;
    if (a.major != b.major)
        return a.major < b.major ? -1 : 1;
    if (a.minor != b.minor)
        return a.minor < b.minor ? -1 : 1;
    if (a.patch != b.patch)
        return a.patch < b.patch ? -1 : 1;
    return 0;
}

// Only the installed firmware sets the admission policy. Unknown versions
// fail closed, and a bad UF2 is never retried as a BIN.
enum class FirmwareFormat { Missing, Bin, SignedUf2 };

inline bool allows_legacy_bin(const char *installed)
{
    const auto v = parse_version(installed);
    return v.valid && v.major < 2;
}

inline FirmwareFormat select_firmware(const char *installed, bool uf2, bool bin)
{
    if (uf2) return FirmwareFormat::SignedUf2;
    if (bin && allows_legacy_bin(installed)) return FirmwareFormat::Bin;
    return FirmwareFormat::Missing;
}
} // namespace update_detail
