#pragma once

#include <ArduinoJson.h>
#include <cstring>
#include "localization.h"

namespace ProjectContract {
constexpr size_t FaceTextCapacity = 192;
constexpr size_t LoadingTextCapacity = 160;

// Null output performs the same bound checks as rendering, including UTF-8
// byte counts. Never truncate a translated string or a translation key.
inline bool localize(const char *source, JsonObjectConst translations,
                     UiLanguage language, bool loading, char *out, size_t capacity)
{
    static constexpr const char *codes[] = {"en", "fr", "es", "de", "it"};
    static_assert(sizeof(codes) / sizeof(*codes) == UI_LANGUAGE_COUNT);
    if (!source || !capacity || language >= UI_LANGUAGE_COUNT) return false;
    size_t written = 0;
    while (*source)
    {
        const char *part = source;
        size_t length = 1;
        if (!strncmp(source, "{tr.", 4))
        {
            const char *end = strchr(source + 4, '}');
            if (!end || end == source + 4 || end - (source + 4) >= 48) return false;
            char key[48] = {};
            memcpy(key, source + 4, end - (source + 4));
            const JsonObjectConst entry = translations[key];
            part = entry[codes[language]] | entry["en"] | "";
            if (loading && !part[0]) part = entry["en"] | "";
            length = strlen(part);
            source = end + 1;
        }
        else ++source;
        if (length >= capacity - written) return false;
        if (out) memcpy(out + written, part, length);
        written += length;
    }
    if (out) out[written] = 0;
    return true;
}

// New publications must work in every language. For an installed project,
// only the requested translation (including its fallback) needs to fit.
constexpr UiLanguage AllLanguages = UI_LANGUAGE_COUNT;

inline bool textFits(const char *source, JsonObjectConst translations, bool loading,
                     UiLanguage language)
{
    const size_t capacity = loading ? LoadingTextCapacity : FaceTextCapacity;
    if (!strstr(source, "{tr.")) return strlen(source) < capacity;
    if (language != AllLanguages)
        return localize(source, translations, language, loading, nullptr, capacity);
    for (unsigned i = 0; i < UI_LANGUAGE_COUNT; ++i)
        if (!localize(source, translations, static_cast<UiLanguage>(i), loading, nullptr, capacity))
            return false;
    return true;
}
} // namespace ProjectContract
