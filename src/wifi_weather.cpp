#include "checked_preferences.h"
#include "wifi_mode_internal.h"
#include "clock_offset.h"
#include "localization.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include "weather_transport.h"
#ifdef MACLOCK_LOCAL
#include <NetworkClient.h>
using WeatherClient = NetworkClient; // curl verifies TLS on the host
#else
#include "verified_network_client.h"
using WeatherClient = VerifiedNetworkClient;
#endif
#include <WiFi.h>
#include <time.h>

static String url_encode(const char *text)
{
    static const char hex[] = "0123456789ABCDEF";
    String encoded;
    encoded.reserve(strlen(text) * 2);
    for (const uint8_t c : String(text))
    {
        if ((c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~')
        {
            encoded += (char)c;
        }
        else
        {
            encoded += '%';
            encoded += hex[c >> 4];
            encoded += hex[c & 0x0F];
        }
    }
    return encoded;
}

static const char *language_code()
{
    switch (localization_get_language())
    {
    case UI_LANGUAGE_FRENCH:
        return "fr";
    case UI_LANGUAGE_SPANISH:
        return "es";
    case UI_LANGUAGE_GERMAN:
        return "de";
    case UI_LANGUAGE_ITALIAN:
        return "it";
    default:
        return "en";
    }
}

static bool begin_http(HTTPClient &http, WeatherClient &client,
                       const String &url)
{
#ifndef MACLOCK_LOCAL
    // Bootstrap UTC independently of the forecast. Only an authenticated
    // forecast may later supply the offset used to adjust the local clock.
    if (!weather::clockReady(time(nullptr)))
    {
        configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");
        struct tm utc = {};
        if (!getLocalTime(&utc, 6000) || !weather::clockReady(time(nullptr)))
            return false;
    }
    client.useSystemCertificateBundle();
    client.setHandshakeTimeout(12);
#endif
    http.useHTTP10(true);
    http.setConnectTimeout(kHttpTimeoutMs);
    http.setTimeout(kHttpTimeoutMs);
    return http.begin(client, url);
}

bool WifiService::State::geocode_city(WifiSettings &settings)
{
    set_status("Finding configured city...");
    Serial.printf("[Wi-Fi] Looking up city: %s\n", settings.city);
    String url =
        String(weather::geocoding) +
        url_encode(settings.city) +
        F("&count=1&language=") +
        language_code() +
        F("&format=json");
    if (settings.country[0])
    {
        url += F("&countryCode=");
        url += settings.country;
    }

    WeatherClient client;
    HTTPClient http;
    if (!begin_http(http, client, url))
    {
        set_status("City lookup connection failed");
        Serial.println("[Wi-Fi] Could not start city lookup");
        return false;
    }

    const int response = http.GET();
    if (response != HTTP_CODE_OK)
    {
        set_status(
            response < 0
                ? "City service connection failed"
                : "City service error");
        Serial.printf(
            "[Wi-Fi] City lookup failed: %d (%s)\n",
            response,
            HTTPClient::errorToString(response).c_str());
        http.end();
        return false;
    }
    const String payload = http.getString();
    http.end();
    if (!payload.length())
    {
        set_status("City service returned no data");
        Serial.println("[Wi-Fi] City lookup response was empty");
        return false;
    }

    JsonDocument filter;
    filter["results"][0]["name"] = true;
    filter["results"][0]["country_code"] = true;
    filter["results"][0]["latitude"] = true;
    filter["results"][0]["longitude"] = true;
    filter["results"][0]["timezone"] = true;

    JsonDocument document;
    const DeserializationError error =
        deserializeJson(document, payload,
                        DeserializationOption::Filter(filter));
    if (error)
    {
        set_status("City response could not be read");
        Serial.printf("[Wi-Fi] City JSON error: %s (%u bytes)\n",
                      error.c_str(), (unsigned)payload.length());
        return false;
    }
    if (document["results"][0].isNull())
    {
        set_status("City not found - check spelling");
        Serial.printf("[Wi-Fi] No result for city: %s\n",
                      settings.city);
        return false;
    }

    JsonObject result = document["results"][0];
    settings.latitude = result["latitude"] | 0.0;
    settings.longitude = result["longitude"] | 0.0;
    settings.coordinates_valid = true;

    const char *name = result["name"] | settings.city;
    const char *country = result["country_code"] | "";
    const char *timezone = result["timezone"] | "";
    if (*country)
        copy_text(settings.country, country);
    char location[49];
    if (*country)
        snprintf(location, sizeof(location), "%s, %s", name, country);
    else
        copy_text(location, name);

    lock_state();
    this->settings = settings;
    copy_text(this->snapshot.country, settings.country);
    copy_text(this->snapshot.location, location);
    copy_text(this->snapshot.timezone, timezone);
    unlock_state();

    if (this->preferences)
    {
        ChangedPreferences(*this->preferences).putBool("wifi_coord", true);
        ChangedPreferences(*this->preferences).putDouble("wifi_lat", settings.latitude);
        ChangedPreferences(*this->preferences).putDouble("wifi_lon", settings.longitude);
        ChangedPreferences(*this->preferences).putString("wifi_loc", location);
        ChangedPreferences(*this->preferences).putString(
            "wifi_country", settings.country);
        ChangedPreferences(*this->preferences).putString("wifi_tz", timezone);
    }
    Serial.printf(
        "[Wi-Fi] City found: %s (%.5f, %.5f), %s\n",
        location, settings.latitude, settings.longitude, timezone);
    return true;
}

bool WifiService::State::fetch_forecast(WifiSettings &settings)
{
    set_status("Updating online forecast...");
    char url[512];
    snprintf(
        url, sizeof(url),
        "%s"
        "?latitude=%.6f&longitude=%.6f"
        "&current=temperature_2m,weather_code"
        "&daily=weather_code,temperature_2m_max,temperature_2m_min,"
        "precipitation_probability_max"
        "&forecast_days=1&timezone=auto",
        weather::forecast, settings.latitude, settings.longitude);

    WeatherClient client;
    HTTPClient http;
    if (!begin_http(http, client, url))
    {
        Serial.println("[Wi-Fi] Could not start forecast request");
        return false;
    }

    const int response = http.GET();
    if (response != HTTP_CODE_OK)
    {
        Serial.printf("[Wi-Fi] Forecast HTTP status: %d\n", response);
        http.end();
        return false;
    }
    const String payload = http.getString();
    http.end();
    if (!payload.length())
    {
        Serial.println("[Wi-Fi] Forecast response was empty");
        return false;
    }

    JsonDocument filter;
    filter["utc_offset_seconds"] = true;
    filter["timezone"] = true;
    filter["timezone_abbreviation"] = true;
    filter["current"]["temperature_2m"] = true;
    filter["current"]["weather_code"] = true;
    filter["daily"]["temperature_2m_min"][0] = true;
    filter["daily"]["temperature_2m_max"][0] = true;
    filter["daily"]["precipitation_probability_max"][0] = true;

    JsonDocument document;
    const DeserializationError error =
        deserializeJson(document, payload,
                        DeserializationOption::Filter(filter));
    if (error || document["current"].isNull() ||
        document["daily"].isNull())
    {
        Serial.printf("[Wi-Fi] Forecast JSON error: %s (%u bytes)\n",
                      error.c_str(), (unsigned)payload.length());
        return false;
    }

    if (!document["utc_offset_seconds"].is<int32_t>())
        return false;
    settings.utc_offset_seconds = document["utc_offset_seconds"].as<int32_t>();
    if (settings.utc_offset_seconds < -12 * 3600 ||
        settings.utc_offset_seconds > 14 * 3600)
        return false;
    const char *timezone = document["timezone"] | "";

    lock_state();
    this->settings.utc_offset_seconds = settings.utc_offset_seconds;
    this->snapshot.current_temperature =
        document["current"]["temperature_2m"] | 0.0f;
    this->snapshot.weather_code =
        document["current"]["weather_code"] | 0;
    this->snapshot.minimum_temperature =
        document["daily"]["temperature_2m_min"][0] | 0.0f;
    this->snapshot.maximum_temperature =
        document["daily"]["temperature_2m_max"][0] | 0.0f;
    this->snapshot.precipitation_probability =
        document["daily"]["precipitation_probability_max"][0] | 0;
    this->snapshot.forecast_valid = true;
    this->snapshot.forecast_age_seconds = 0;
    if (*timezone)
        copy_text(this->snapshot.timezone, timezone);
    unlock_state();

    if (this->preferences)
    {
        ChangedPreferences(*this->preferences).putInt(
            "wifi_offset", settings.utc_offset_seconds);
        if (*timezone)
            ChangedPreferences(*this->preferences).putString("wifi_tz", timezone);
    }
    this->last_forecast_ms = millis();
    return true;
}

bool WifiService::State::synchronize_time(const WifiSettings &settings)
{
    // A persisted offset may belong to another city or the previous DST period.
    if (!clock_offset_fresh(millis(), this->last_forecast_ms, kForecastRefreshMs))
        return false;
    set_status("Synchronizing clock...");
    configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");

    struct tm utc_time = {};
    if (!getLocalTime(&utc_time, 6000))
        return false;

    const time_t utc_epoch = time(nullptr);
    if (utc_epoch < 1704067200)
        return false;

    lock_state();
    if (!this->snapshot.forecast_valid ||
        settings.utc_offset_seconds != this->settings.utc_offset_seconds)
    {
        unlock_state();
        return false;
    }
    this->time_sync_ms = millis();
    this->pending_local_epoch =
        (uint32_t)(utc_epoch + settings.utc_offset_seconds);
    this->time_sync_pending = true;
    unlock_state();
    this->last_ntp_ms = millis();
    return true;
}
