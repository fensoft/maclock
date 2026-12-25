#pragma once

#include <Preferences.h>
#include <cstring>

// Never cache assumed successful writes: a failed save must be retried.
// Use a fallback different from the requested value, including zero/false.
class ChangedPreferences
{
public:
    explicit ChangedPreferences(Preferences &store) : store_(store) {}
    size_t putBool(const char *key, bool value)
    {
        return store_.getBool(key, !value) == value ? 1 : store_.putBool(key, value);
    }
    size_t putUChar(const char *key, uint8_t value)
    {
        return store_.getUChar(key, value ^ 1) == value ? 1 : store_.putUChar(key, value);
    }
    size_t putUShort(const char *key, uint16_t value)
    {
        return store_.getUShort(key, value ^ 1) == value ? 2 : store_.putUShort(key, value);
    }
    size_t putInt(const char *key, int32_t value)
    {
        return store_.getInt(key, value ^ 1) == value ? 4 : store_.putInt(key, value);
    }
    size_t putDouble(const char *key, double value)
    {
        const double current = store_.getDouble(key, value == 0 ? 1 : 0);
        return !memcmp(&current, &value, sizeof(value)) ? sizeof(value) : store_.putDouble(key, value);
    }
    size_t putString(const char *key, const String &value)
    {
        return putString(key, value.c_str());
    }
    size_t putString(const char *key, const char *text)
    {
        if (store_.getString(key, *text ? "" : "?") == text)
            return strlen(text);
        return store_.putString(key, text);
    }
private:
    Preferences &store_;
};

inline bool savePreferenceText(Preferences &preferences, const char *key, const char *value)
{
    const char *text = value ? value : "";
    const size_t written = ChangedPreferences(preferences).putString(key, text);
    // Arduino returns zero for both an empty string and a failed write.
    return *text ? written == strlen(text)
                 : preferences.getString(key, "?").length() == 0;
}
