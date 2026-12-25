#include "wifi_mode_internal.h"

bool normalize_country_code(String &country)
{
    country.trim();
    country.toUpperCase();
    if (!country.length())
        return true;
    return country.length() == 2 &&
           country[0] >= 'A' && country[0] <= 'Z' &&
           country[1] >= 'A' && country[1] <= 'Z';
}

void WifiService::State::set_status(const char *status)
{
    lock_state();
    copy_text(this->snapshot.status, status);
    unlock_state();
}

WifiSettings WifiService::State::settings_snapshot()
{
    lock_state();
    const WifiSettings settings = this->settings;
    unlock_state();
    return settings;
}

void WifiService::State::apply_backup_settings(
    const WifiBackupSettings &backup)
{
    lock_state();
    this->settings.enabled = backup.enabled;
    this->settings.coordinates_valid =
        backup.coordinates_valid;
    copy_text(this->settings.ssid, backup.ssid);
    copy_text(this->settings.city, backup.city);
    copy_text(this->settings.country, backup.country);
    this->settings.latitude = backup.latitude;
    this->settings.longitude = backup.longitude;
    this->settings.utc_offset_seconds =
        backup.utc_offset_seconds;

    this->snapshot.enabled = backup.enabled;
    this->snapshot.configured =
        backup.ssid[0] != '\0' &&
        backup.city[0] != '\0';
    this->snapshot.connected = false;
    this->snapshot.services_ready = false;
    this->snapshot.forecast_valid = false;
    this->time_sync_pending = false;
    copy_text(this->snapshot.ssid, backup.ssid);
    copy_text(this->snapshot.city, backup.city);
    copy_text(this->snapshot.country, backup.country);
    copy_text(this->snapshot.location, backup.location);
    copy_text(this->snapshot.timezone, backup.timezone);
    copy_text(
        this->snapshot.status,
        backup.enabled
            ? (this->snapshot.configured
                   ? "Restored settings - reconnecting"
                   : "Setup is required")
            : "Wi-Fi is disabled");
    unlock_state();
    this->last_forecast_ms = 0;
    this->last_ntp_ms = 0;
}
