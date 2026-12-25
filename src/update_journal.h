#pragma once
#include "update_transaction.h"
#include <Arduino.h>
#ifndef MACLOCK_UPDATE_TEST_DOUBLES
#include <Preferences.h>
#endif

namespace update_detail
{
constexpr char kStockFile[] = "/.maclock-stock-v1";
constexpr char kStagedStock[] = "/.ota/owners";

// Keep the journal layout compatible: 0 = new, 1 = replace, 2 = retire.
// Older rollback readers treat both nonzero operations as pre-existing.
constexpr uint8_t kRetire = 2;
struct AssetRecord
{
    char path[192];
    char digest[65];
    uint8_t existed;
};

bool matches_stock(const char *path, const String &expected);
String batch_path(size_t index, bool old = false);
bool set_phase(Preferences &prefs, AssetPhase phase);
bool clear_batch(Preferences &prefs);
bool begin_batch(Preferences &prefs, bool refresh, const char *target,
                 const String &payload, String &error);
bool commit_batch(Preferences &prefs);
bool required_assets_present(Preferences &prefs);
bool recover_batch(Preferences &prefs, bool pending);

} // namespace update_detail
