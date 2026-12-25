#pragma once

#include <Preferences.h>
#include <cstring>

// Arduino returns zero both for a failed string write and a successful
// empty value. For clears, verify the key rather than guessing.
inline bool savePreferenceText(Preferences &preferences, const char *key, const char *value)
{
    const char *text = value ? value : "";
    const size_t written = preferences.putString(key, text);
    return *text ? written == strlen(text)
                 : preferences.getString(key, "?").length() == 0;
}
