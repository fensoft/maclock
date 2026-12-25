#include "wifi_mode_internal.h"
#include "checked_preferences.h"
#include "maclock_hal.h"
#include <time.h>
#ifdef MACLOCK_LOCAL
#include "host_compat.h"
#endif

static bool has_saved_wifi_settings(
    Preferences &preferences)
{
    static constexpr const char *keys[] = {
        "wifi_on", "wifi_ssid", "wifi_pass", "wifi_city",
        "wifi_country",
        "wifi_coord", "wifi_lat", "wifi_lon", "wifi_loc",
        "wifi_tz", "wifi_offset"};
    for (const char *key : keys)
    {
        if (preferences.isKey(key))
            return true;
    }
    return false;
}

static int32_t local_utc_offset_seconds()
{
    const time_t now = time(nullptr);
    struct tm local_time = {};
    struct tm utc_time = {};
    if (now == static_cast<time_t>(-1) ||
#ifdef MACLOCK_LOCAL
        !maclock_localtime(now, local_time) ||
        !maclock_gmtime(now, utc_time))
#else
        !localtime_r(&now, &local_time) ||
        !gmtime_r(&now, &utc_time))
#endif
    {
        return 0;
    }

    // Ask mktime to interpret both values using the host's current
    // daylight-saving state, then compare the resulting epochs.
    utc_time.tm_isdst = local_time.tm_isdst;
    const time_t local_epoch = mktime(&local_time);
    const time_t utc_as_local_epoch = mktime(&utc_time);
    if (local_epoch == static_cast<time_t>(-1) ||
        utc_as_local_epoch == static_cast<time_t>(-1))
    {
        return 0;
    }
    return static_cast<int32_t>(
        difftime(local_epoch, utc_as_local_epoch));
}

static void seed_local_wifi_defaults(
    Preferences &preferences)
{
    if (!maclock_hal_installed() ||
        !maclock_hal().isLocal() ||
        has_saved_wifi_settings(preferences))
    {
        return;
    }

    preferences.putBool("wifi_on", true);
    preferences.putString(
        "wifi_ssid",
        maclock_hal().network().simulatedSsid());
    preferences.putString("wifi_pass", "");
    preferences.putString("wifi_city", kLocalDefaultCity);
    preferences.putString(
        "wifi_country", kLocalDefaultCountry);
    preferences.putBool("wifi_coord", true);
    preferences.putDouble(
        "wifi_lat", kLocalDefaultLatitude);
    preferences.putDouble(
        "wifi_lon", kLocalDefaultLongitude);
    preferences.putString(
        "wifi_loc", kLocalDefaultLocation);
    preferences.putString(
        "wifi_tz", kLocalDefaultTimezone);
    preferences.putInt(
        "wifi_offset", local_utc_offset_seconds());
    Serial.println(
        "[Wi-Fi] Seeded fresh simulator Wi-Fi defaults");
}

void WifiService::begin(Preferences &preferences)
{
    if (!state_)
        state_ = new State();
    state_->preferences = &preferences;
    if (!state_->lock)
        state_->lock = xSemaphoreCreateMutex();

    seed_local_wifi_defaults(preferences);

    WifiSettings settings = {};
    settings.enabled = preferences.getBool("wifi_on", false);
    settings.coordinates_valid =
        preferences.getBool("wifi_coord", false);
    copy_text(settings.ssid,
              preferences.getString("wifi_ssid", ""));
    copy_text(settings.password,
              preferences.getString("wifi_pass", ""));
    copy_text(settings.city,
              preferences.getString("wifi_city", ""));
    String country =
        preferences.getString("wifi_country", "");
    if (!country.length())
    {
        const String location =
            preferences.getString("wifi_loc", "");
        const int separator = location.lastIndexOf(", ");
        if (separator >= 0 &&
            location.length() - separator == 4)
        {
            country = location.substring(separator + 2);
        }
    }
    normalize_country_code(country);
    copy_text(settings.country, country);
    settings.latitude = preferences.isKey("wifi_lat")
                            ? preferences.getDouble("wifi_lat", 0.0)
                            : 0.0;
    settings.longitude = preferences.isKey("wifi_lon")
                             ? preferences.getDouble("wifi_lon", 0.0)
                             : 0.0;
    settings.utc_offset_seconds =
        preferences.getInt("wifi_offset", 0);

    state_->lock_state();
    state_->settings = settings;
    state_->snapshot.enabled = settings.enabled;
    state_->snapshot.configured =
        settings.ssid[0] != '\0' && settings.city[0] != '\0';
    copy_text(state_->snapshot.ssid, settings.ssid);
    copy_text(state_->snapshot.city, settings.city);
    copy_text(state_->snapshot.country, settings.country);
    copy_text(
        state_->snapshot.location,
        preferences.isKey("wifi_loc")
            ? preferences.getString("wifi_loc", "")
            : String());
    copy_text(
        state_->snapshot.timezone,
        preferences.isKey("wifi_tz")
            ? preferences.getString("wifi_tz", "")
            : String());
    copy_text(
        state_->snapshot.status,
        settings.enabled
            ? (state_->snapshot.configured
                   ? "Waiting to connect"
                   : "Setup is required")
            : "Wi-Fi is disabled");
    state_->unlock_state();
}

void WifiService::setEnabled(bool enabled)
{
    state_->lock_state();
    state_->settings.enabled = enabled;
    state_->snapshot.enabled = enabled;
    if (!enabled)
        state_->snapshot.services_ready = false;
    copy_text(state_->snapshot.status,
              enabled
                  ? (state_->snapshot.configured
                         ? "Waiting to connect"
                         : "Setup is required")
                  : "Wi-Fi is disabled");
    state_->unlock_state();
    if (state_->preferences)
        ChangedPreferences(*state_->preferences).putBool("wifi_on", enabled);
}

bool WifiService::setLocation(
    const char *city, const char *country)
{
    String next_city = city ? city : "";
    String next_country = country ? country : "";
    next_city.trim();
    if (!next_city.length() ||
        next_city.length() >= sizeof(state_->settings.city) ||
        !normalize_country_code(next_country))
    {
        return false;
    }

    char pending_location[49];
    if (next_country.length())
    {
        snprintf(
            pending_location, sizeof(pending_location),
            "%s, %s", next_city.c_str(),
            next_country.c_str());
    }
    else
    {
        copy_text(pending_location, next_city);
    }

    state_->lock_state();
    state_->settings.coordinates_valid = false;
    copy_text(state_->settings.city, next_city);
    copy_text(state_->settings.country, next_country);
    copy_text(state_->snapshot.city, next_city);
    copy_text(state_->snapshot.country, next_country);
    copy_text(state_->snapshot.location, pending_location);
    copy_text(state_->snapshot.timezone, "");
    copy_text(state_->snapshot.status, "Location update pending");
    state_->snapshot.configured =
        state_->settings.ssid[0] != '\0' &&
        state_->settings.city[0] != '\0';
    state_->snapshot.forecast_valid = false;
    state_->time_sync_pending = false;
    state_->unlock_state();

    state_->last_forecast_ms = 0;
    state_->last_ntp_ms = 0;
    if (state_->preferences)
    {
        ChangedPreferences(*state_->preferences).putString("wifi_city", next_city);
        ChangedPreferences(*state_->preferences).putString(
            "wifi_country", next_country);
        ChangedPreferences(*state_->preferences).putBool("wifi_coord", false);
        ChangedPreferences(*state_->preferences).putString(
            "wifi_loc", pending_location);
        ChangedPreferences(*state_->preferences).putString("wifi_tz", "");
    }
    return true;
}

WifiBackupSettings WifiService::backupSettings()
{
    WifiBackupSettings backup;
    state_->lock_state();
    backup.enabled = state_->settings.enabled;
    backup.coordinates_valid =
        state_->settings.coordinates_valid;
    copy_text(backup.ssid, state_->settings.ssid);
    copy_text(backup.city, state_->settings.city);
    copy_text(backup.country, state_->settings.country);
    backup.latitude = state_->settings.latitude;
    backup.longitude = state_->settings.longitude;
    backup.utc_offset_seconds =
        state_->settings.utc_offset_seconds;
    copy_text(backup.location, state_->snapshot.location);
    copy_text(backup.timezone, state_->snapshot.timezone);
    state_->unlock_state();
    return backup;
}

bool WifiService::restoreSettings(
    const WifiBackupSettings &settings,
    bool &network_changed)
{
    String country = settings.country;
    if (strlen(settings.ssid) > 32 ||
        strlen(settings.city) > 48 ||
        strlen(settings.location) > 48 ||
        strlen(settings.timezone) > 40 ||
        !normalize_country_code(country) ||
        settings.latitude < -90.0 ||
        settings.latitude > 90.0 ||
        settings.longitude < -180.0 ||
        settings.longitude > 180.0)
    {
        return false;
    }

    const WifiSettings current = state_->settings_snapshot();
    network_changed =
        current.enabled != settings.enabled ||
        strcmp(current.ssid, settings.ssid) != 0;

    if (!state_->preferences ||
        ChangedPreferences(*state_->preferences).putBool("wifi_on", settings.enabled) != 1 ||
        !savePreferenceText(*state_->preferences, "wifi_ssid", settings.ssid) ||
        !savePreferenceText(*state_->preferences, "wifi_city", settings.city) ||
        !savePreferenceText(*state_->preferences, "wifi_country", country.c_str()) ||
        ChangedPreferences(*state_->preferences).putBool("wifi_coord", settings.coordinates_valid) != 1 ||
        ChangedPreferences(*state_->preferences).putDouble("wifi_lat", settings.latitude) != sizeof(double) ||
        ChangedPreferences(*state_->preferences).putDouble("wifi_lon", settings.longitude) != sizeof(double) ||
        !savePreferenceText(*state_->preferences, "wifi_loc", settings.location) ||
        !savePreferenceText(*state_->preferences, "wifi_tz", settings.timezone) ||
        ChangedPreferences(*state_->preferences).putInt("wifi_offset", settings.utc_offset_seconds) != sizeof(int32_t))
        return false;

    WifiBackupSettings normalized = settings;
    copy_text(normalized.country, country);
    state_->lock_state();
    state_->restore_pending = false;
    if (network_changed)
    {
        state_->pending_restore = normalized;
        state_->restore_due_ms = millis() + 2000;
        state_->restore_pending = true;
    }
    state_->unlock_state();
    if (!network_changed)
    {
        state_->apply_backup_settings(normalized);
    }
    return true;
}
