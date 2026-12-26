#include "retry_delay.h"
#include "wifi_mode_internal.h"
#include "runtime_metrics.h"
#include <WiFi.h>

void WifiService::State::disconnect_wifi(bool power_off)
{
    if (WiFi.getMode() != WIFI_MODE_NULL)
    {
        WiFi.disconnect(false, false);
        if (power_off) WiFi.mode(WIFI_OFF);
    }
    lock_state();
    this->snapshot.connected = false;
    this->snapshot.services_ready = false;
    copy_text(this->snapshot.ip_address, "");
    this->snapshot.rssi = 0;
    unlock_state();
}

void WifiService::State::cache_station_details(bool connected)
{
    char ip_address[16] = "";
    int32_t rssi = 0;
    if (connected)
    {
        copy_text(ip_address, WiFi.localIP().toString());
        rssi = WiFi.RSSI();
    }

    lock_state();
    this->snapshot.connected = connected;
    copy_text(this->snapshot.ip_address, ip_address);
    this->snapshot.rssi = rssi;
    unlock_state();
}

void WifiService::State::responsive_delay(uint32_t duration_ms)
{
    const uint32_t started = millis();
    while (millis() - started < duration_ms &&
           !this->handoff.requested() && !this->portal_active)
    {
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void WifiService::State::begin_station_connection(const WifiSettings &settings)
{
    set_status("Connecting to Wi-Fi...");
    if (!WiFi.mode(WIFI_STA))
    {
        set_status("Wi-Fi station initialization failed");
#ifndef MACLOCK_LOCAL
        Serial.printf("[WiFi] station init failed; internal free=%u\n",
                      unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
#endif
        return;
    }
    // This worker owns retries. Arduino's disconnected-event callback
    // must not race us to reconfigure a station that is being stopped.
    WiFi.setAutoReconnect(false);
    WiFi.begin(settings.ssid, settings.password);
}

void WifiService::State::run_station()
{
    RetryDelay connection_retry(kConnectRetryMs, kConnectRetryMs);
    uint32_t connection_deadline = 0;
    bool connection_pending = false;
    bool station_was_connected = false;
    RetryDelay weather_retry(kConnectRetryMs, 15 * 60 * 1000);
    RetryDelay ntp_retry(kConnectRetryMs, 15 * 60 * 1000);
    char city[49] = {}, country[3] = {};

    for (;;)
    {
        runtime_metrics::sampleStack(runtime_metrics::Task::Wifi);
        if (this->handoff.requested())
        {
            disconnect_wifi();
            while (this->handoff.acknowledge())
                vTaskDelay(pdMS_TO_TICKS(20));
            connection_retry.reset();
            connection_pending = false;
            station_was_connected = false;
            continue;
        }

        WifiBackupSettings restored;
        lock_state();
        const bool apply_restore = this->restore_pending &&
            static_cast<int32_t>(millis() - this->restore_due_ms) >= 0;
        if (apply_restore)
        {
            restored = this->pending_restore;
            this->restore_pending = false;
        }
        unlock_state();
        if (apply_restore)
        {
            apply_backup_settings(restored);
            disconnect_wifi();
            connection_retry.reset();
            connection_pending = false;
            station_was_connected = false;
        }

        WifiSettings settings = settings_snapshot();
        if (!settings.enabled || !settings.ssid[0] || !settings.city[0])
        {
            disconnect_wifi();
            connection_retry.reset();
            connection_pending = false;
            station_was_connected = false;
            set_status(settings.enabled ? "Setup is required" : "Wi-Fi is disabled");
            responsive_delay(500);
            continue;
        }

        if (WiFi.status() != WL_CONNECTED)
        {
            const uint32_t now = millis();
            if (station_was_connected)
            {
                lock_state();
                this->snapshot.connected = false;
                this->snapshot.services_ready = false;
                unlock_state();
            }
            station_was_connected = false;
            if (connection_pending)
            {
                if (static_cast<int32_t>(
                        now - connection_deadline) < 0)
                {
                    vTaskDelay(pdMS_TO_TICKS(100));
                    continue;
                }
                connection_pending = false;
#ifndef MACLOCK_LOCAL
                Serial.printf("[WiFi] association timeout; status=%d internal free=%u\n",
                              int(WiFi.status()), unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
#endif
                // Keep the netif alive across association timeouts. Its
                // event callbacks can still be draining on the other core.
                disconnect_wifi(false);
                set_status("Offline - retrying soon");
                connection_retry.failed(now);
                continue;
            }
            if (!connection_retry.ready(now))
            {
                vTaskDelay(pdMS_TO_TICKS(250));
                continue;
            }
            begin_station_connection(settings);
            connection_pending = true;
            connection_deadline = now + 12000;
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        connection_pending = false;
        connection_retry.reset();
        if (!station_was_connected || strcmp(city, settings.city) ||
            strcmp(country, settings.country))
        {
            weather_retry.reset();
            ntp_retry.reset();
            copy_text(city, settings.city);
            copy_text(country, settings.country);
            station_was_connected = true;
            this->last_forecast_ms = 0;
            this->last_ntp_ms = 0;
        }
        // Only the Wi-Fi worker talks to the Arduino Wi-Fi driver. Calls
        // such as localIP() and RSSI() can wait on the driver while the
        // station is associating, so cache their values for the UI thread.
        cache_station_details(true);

        if (!settings.coordinates_valid && !weather_retry.ready(millis()))
        {
            responsive_delay(1000);
            continue;
        }
        if (!settings.coordinates_valid && !geocode_city(settings))
        {
            weather_retry.failed(millis());
            // The first outbound attempt has released its resources. A
            // location outage must not keep the local control panel offline.
            lock_state();
            this->snapshot.services_ready = !this->handoff.requested() && !this->portal_active;
            unlock_state();
            responsive_delay(1000);
            continue;
        }
        if (this->handoff.requested() || this->portal_active)
            continue;

        const uint32_t now = millis();
        bool forecast_updated = false;
        if (weather_retry.ready(now) && (!this->last_forecast_ms ||
            now - this->last_forecast_ms >= kForecastRefreshMs))
        {
            forecast_updated = fetch_forecast(settings);
            if (forecast_updated)
            {
                weather_retry.reset();
                ntp_retry.reset();
            }
            else
            {
                weather_retry.failed(millis());
                set_status("Forecast unavailable - using sensor");
            }
            settings = settings_snapshot();
        }
        if (this->handoff.requested() || this->portal_active)
            continue;

        bool time_synchronized = !ntp_retry.retrying();
        if (ntp_retry.ready(now) && (ntp_retry.retrying() || !this->last_ntp_ms ||
            now - this->last_ntp_ms >= kNtpRefreshMs || forecast_updated))
        {
            time_synchronized = synchronize_time(settings);
            if (time_synchronized)
                ntp_retry.reset();
            else
            {
                ntp_retry.failed(millis());
                set_status("Online - NTP unavailable");
            }
        }

        lock_state();
        this->snapshot.connected = true;
        this->snapshot.services_ready = !this->handoff.requested() && !this->portal_active;
        if (time_synchronized && forecast_updated)
            copy_text(this->snapshot.status, "Online - forecast updated");
        else if (time_synchronized && this->snapshot.forecast_valid)
            copy_text(this->snapshot.status, "Online - cached forecast");
        else if (time_synchronized)
            copy_text(this->snapshot.status, "Online - using local sensor");
        unlock_state();
        responsive_delay(1000);
    }
}

void WifiService::startTask()
{
    if (state_->task)
        return;
    const BaseType_t created = xTaskCreatePinnedToCore(
        [](void *context) { static_cast<State *>(context)->run_station(); },
        "wifi_task", 10240, state_, 1, &state_->task, 0);
    if (created != pdPASS)
    {
        state_->task = nullptr;
        state_->set_status("Wi-Fi worker could not start");
    }
}
