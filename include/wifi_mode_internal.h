#pragma once

#include "wifi_mode.h"
#include "worker_handoff.h"

#include <DNSServer.h>
#include <WebServer.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static constexpr char kSetupSsid[] = "Maclock Setup";
static constexpr uint32_t kConnectRetryMs = 30000;
static constexpr uint32_t kForecastRefreshMs = 30UL * 60UL * 1000UL;
static constexpr uint32_t kNtpRefreshMs = 6UL * 60UL * 60UL * 1000UL;
static constexpr uint32_t kForecastStaleSeconds = 6UL * 60UL * 60UL;
static constexpr uint16_t kHttpTimeoutMs = 12000;
static constexpr size_t kMaxDetectedNetworks = 12;
static constexpr char kLocalDefaultCity[] = "Paris";
static constexpr char kLocalDefaultCountry[] = "FR";
static constexpr char kLocalDefaultLocation[] = "Paris, FR";
static constexpr char kLocalDefaultTimezone[] = "Europe/Paris";
static constexpr double kLocalDefaultLatitude = 48.856613;
static constexpr double kLocalDefaultLongitude = 2.352222;

struct WifiSettings
{
    bool enabled;
    bool coordinates_valid;
    char ssid[33];
    char password[65];
    char city[49];
    char country[3];
    double latitude;
    double longitude;
    int32_t utc_offset_seconds;
};

struct DetectedNetwork
{
    char ssid[33];
    int32_t rssi;
    bool secured;
};

struct WifiService::State
{
    Preferences *preferences = nullptr;
    SemaphoreHandle_t lock = nullptr;
    TaskHandle_t task = nullptr;
    WifiSettings settings = {};
    WifiModeSnapshot snapshot = {};
    DNSServer dns_server;
    WebServer web_server{80};
    WorkerHandoff handoff;
    std::atomic<bool> portal_active{false};
    bool portal_routes_ready = false;
    bool portal_server_active = false;
    bool time_sync_pending = false;
    uint32_t time_sync_ms = 0;
    uint32_t pending_local_epoch = 0;
    uint32_t last_forecast_ms = 0;
    uint32_t last_ntp_ms = 0;
    DetectedNetwork detected_networks[kMaxDetectedNetworks] = {};
    size_t detected_network_count = 0;
    bool network_scan_succeeded = false;
    WifiBackupSettings pending_restore = {};
    bool restore_pending = false;
    uint32_t restore_due_ms = 0;

    void lock_state() { if (lock) xSemaphoreTake(lock, portMAX_DELAY); }
    void unlock_state() { if (lock) xSemaphoreGive(lock); }
    void set_status(const char *text);
    WifiSettings settings_snapshot();
    void apply_backup_settings(const WifiBackupSettings &backup);

    // Exclusively owned by the station worker.
    void run_station();
    void begin_station_connection(const WifiSettings &settings);
    void disconnect_wifi();
    void cache_station_details(bool connected);
    void responsive_delay(uint32_t duration_ms);
    bool geocode_city(WifiSettings &settings);
    bool fetch_forecast(WifiSettings &settings);
    bool synchronize_time(const WifiSettings &settings);

    // Only the loop uses these, after the station worker acknowledges pause.
    void scan_detected_networks();
    void send_setup_page();
    void save_setup();
    void configure_portal_routes();
};

template <size_t N>
inline void copy_text(char (&destination)[N], const String &source)
{
    source.substring(0, N - 1).toCharArray(destination, N);
}

template <size_t N>
inline void copy_text(char (&destination)[N], const char *source)
{
    strlcpy(destination, source ? source : "", N);
}

bool normalize_country_code(String &country);
