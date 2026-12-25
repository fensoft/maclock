#pragma once
#include <LittleFS.h>
#include "project_contract.h"

namespace ProjectContract {
inline bool validFile(const String &path, bool loading)
{
    auto file = LittleFS.open(path.c_str(), "r");
    if (!file || file.isDirectory() || file.size() > MaxBytes) return false;
    const size_t bytes = file.size();
    JsonDocument document;
    return !deserializeJson(document, file) && valid(document, loading, bytes);
}
}
