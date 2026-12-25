#pragma once
#include "project_references.h"

namespace ProjectContract {
inline bool validFile(const String &path, bool loading, UiLanguage language)
{
    auto file = LittleFS.open(path.c_str(), "r");
    if (!file || file.isDirectory() || file.size() > MaxBytes) return false;
    const size_t bytes = file.size();
    JsonDocument document;
    if (deserializeJson(document, file) || !valid(document, loading, bytes, language)) return false;
    file.close();
    return ready(document, path.substring(0, path.lastIndexOf("/")));
}
}
