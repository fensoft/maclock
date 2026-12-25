#include "checked_preferences.h"
#include "wifi_mode_internal.h"
#include "localization.h"
#include <WiFi.h>

static String html_escape(const char *text)
{
    String escaped;
    escaped.reserve(strlen(text) + 16);
    while (*text)
    {
        switch (*text)
        {
        case '&':
            escaped += F("&amp;");
            break;
        case '<':
            escaped += F("&lt;");
            break;
        case '>':
            escaped += F("&gt;");
            break;
        case '"':
            escaped += F("&quot;");
            break;
        default:
            escaped += *text;
            break;
        }
        ++text;
    }
    return escaped;
}

void WifiService::State::scan_detected_networks()
{
    this->detected_network_count = 0;
    this->network_scan_succeeded = false;
    WiFi.scanDelete();

    const int16_t result =
        WiFi.scanNetworks(false, false);
    if (result < 0)
    {
        Serial.printf("[Wi-Fi] Network scan failed: %d\n", result);
        WiFi.scanDelete();
        return;
    }
    this->network_scan_succeeded = true;

    for (int16_t i = 0; i < result; ++i)
    {
        const String ssid = WiFi.SSID(i);
        if (!ssid.length() || ssid == kSetupSsid)
            continue;

        const int32_t rssi = WiFi.RSSI(i);
        const bool secured =
            WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
        size_t destination = this->detected_network_count;
        for (size_t j = 0; j < this->detected_network_count; ++j)
        {
            if (ssid == this->detected_networks[j].ssid)
            {
                destination = j;
                break;
            }
        }

        if (destination < this->detected_network_count)
        {
            if (rssi <= this->detected_networks[destination].rssi)
                continue;
        }
        else if (this->detected_network_count <
                 kMaxDetectedNetworks)
        {
            destination = this->detected_network_count++;
        }
        else
        {
            destination = 0;
            for (size_t j = 1; j < this->detected_network_count; ++j)
            {
                if (this->detected_networks[j].rssi <
                    this->detected_networks[destination].rssi)
                {
                    destination = j;
                }
            }
            if (rssi <= this->detected_networks[destination].rssi)
                continue;
        }

        copy_text(
            this->detected_networks[destination].ssid, ssid);
        this->detected_networks[destination].rssi = rssi;
        this->detected_networks[destination].secured = secured;
    }
    WiFi.scanDelete();

    for (size_t i = 1; i < this->detected_network_count; ++i)
    {
        const DetectedNetwork network =
            this->detected_networks[i];
        size_t j = i;
        while (j > 0 &&
               this->detected_networks[j - 1].rssi <
                   network.rssi)
        {
            this->detected_networks[j] =
                this->detected_networks[j - 1];
            --j;
        }
        this->detected_networks[j] = network;
    }
    Serial.printf(
        "[Wi-Fi] Found %u visible network%s\n",
        (unsigned)this->detected_network_count,
        this->detected_network_count == 1 ? "" : "s");
}

void WifiService::State::send_setup_page()
{
    const WifiSettings settings = settings_snapshot();
    String page;
    page.reserve(5000);
    page += F(
        "<!doctype html><html><head><meta charset=utf-8>"
        "<meta name=viewport "
        "content='width=device-width,initial-scale=1'>"
        "<title>Maclock Wi-Fi</title><style>"
        "body{font:18px sans-serif;max-width:32rem;margin:2rem auto;"
        "padding:0 1rem;background:#eee;color:#111}"
        "form{background:#fff;border:2px solid #111;padding:1rem}"
        "label{display:block;margin:1rem 0 .3rem}"
        "input,button{box-sizing:border-box;width:100%;font:inherit;"
        "padding:.7rem;border:2px solid #111;border-radius:6px}"
        "button{margin-top:1.2rem;background:#111;color:#fff}"
        ".networks{display:grid;gap:.5rem;margin:.5rem 0 1rem}"
        ".network{display:flex;justify-content:space-between;"
        "align-items:center;margin:0;background:#fff;color:#111;"
        "text-align:left}"
        ".network span:first-child{overflow:hidden;text-overflow:ellipsis;"
        "white-space:nowrap}"
        ".network.selected{background:#111;color:#fff}"
        ".network .meta{font-size:.75em;white-space:nowrap;"
        "margin-left:1rem}"
        "small{display:block;margin-top:.4rem}</style></head><body>"
        "<h1>Maclock Wi-Fi</h1><form method=post action=/save>"
        "<label>");
    page += html_escape(tr("Detected networks"));
    page += F("</label><div class=networks>");
    if (this->detected_network_count)
    {
        for (size_t i = 0; i < this->detected_network_count; ++i)
        {
            const DetectedNetwork &network =
                this->detected_networks[i];
            page += F("<button type=button class='network");
            if (strcmp(network.ssid, settings.ssid) == 0)
                page += F(" selected");
            page += F("' data-ssid=\"");
            page += html_escape(network.ssid);
            page += F("\" data-secured=");
            page += network.secured ? F("1") : F("0");
            page += F(" onclick='pickNetwork(this)'><span>");
            page += html_escape(network.ssid);
            page += F("</span><span class=meta>");
            page += network.rssi;
            page += F(" dBm &middot; ");
            page += html_escape(
                tr(network.secured ? "Secured" : "Open network"));
            page += F("</span></button>");
        }
    }
    else
    {
        page += F("<small>");
        page += html_escape(
            tr(this->network_scan_succeeded
                   ? "No networks found. Enter a name below."
                   : "Network scan failed. Enter a name below."));
        page += F("</small>");
    }
    page += F("</div><label>");
    page += html_escape(tr("Wi-Fi name"));
    page += F(
        "</label><input id=ssid name=ssid maxlength=32 required value=\"");
    page += html_escape(settings.ssid);
    page += F(
        "\"><label>");
    page += html_escape(tr("Password"));
    page += F(
        "</label><input id=pass name=pass type=password "
        "maxlength=64 value=\"\"><small>");
    page += html_escape(
        tr("Leave empty to keep the saved password, or for a new open network."));
    page += F("</small><label>");
    page += html_escape(tr("City"));
    page += F(
        "</label><input id=city name=city maxlength=48 required value=\"");
    page += html_escape(settings.city);
    page += F(
        "\"><label>");
    page += html_escape(tr("Country code"));
    page += F(
        "</label><input id=country name=country maxlength=2 "
        "pattern='[A-Za-z]{2}' value=\"");
    page += html_escape(settings.country);
    page += F(
        "\"><small>");
    page += html_escape(
        tr("Used for timezone, DST, and weather."));
    page += F("</small><button type=submit>");
    page += html_escape(tr("Save and enable Wi-Fi"));
    page += F(
        "</button>"
        "</form><script>"
        "function pickNetwork(button){"
        "document.getElementById('ssid').value=button.dataset.ssid;"
        "document.querySelectorAll('.network').forEach("
        "item=>item.classList.remove('selected'));"
        "button.classList.add('selected');"
        "document.getElementById("
        "button.dataset.secured==='1'?'pass':'city').focus();"
        "}"
        "</script></body></html>");
    this->web_server.send(200, "text/html", page);
}

void WifiService::State::save_setup()
{
    String ssid = this->web_server.arg("ssid");
    String password = this->web_server.arg("pass");
    String city = this->web_server.arg("city");
    String country = this->web_server.arg("country");
    ssid.trim();
    city.trim();
    if (!normalize_country_code(country))
    {
        this->web_server.send(
            400, "text/plain",
            tr("Country code must contain two letters."));
        return;
    }
    if (!ssid.length() || !city.length())
    {
        this->web_server.send(400, "text/plain",
                          tr("Wi-Fi name and city are required."));
        return;
    }

    lock_state();
    const bool keep_password =
        !password.length() && ssid == this->settings.ssid;
    char saved_password[65];
    copy_text(saved_password, this->settings.password);
    this->settings.enabled = true;
    this->settings.coordinates_valid = false;
    copy_text(this->settings.ssid, ssid);
    if (keep_password)
        copy_text(this->settings.password, saved_password);
    else
        copy_text(this->settings.password, password);
    copy_text(this->settings.city, city);
    copy_text(this->settings.country, country);
    this->snapshot.enabled = true;
    this->snapshot.configured = true;
    copy_text(this->snapshot.ssid, ssid);
    copy_text(this->snapshot.city, city);
    copy_text(this->snapshot.country, country);
    copy_text(this->snapshot.location, "");
    copy_text(this->snapshot.timezone, "");
    copy_text(this->snapshot.status, "Saved - exit setup to connect");
    this->snapshot.forecast_valid = false;
    this->time_sync_pending = false;
    unlock_state();

    if (this->preferences)
    {
        ChangedPreferences(*this->preferences).putBool("wifi_on", true);
        ChangedPreferences(*this->preferences).putString("wifi_ssid", ssid);
        if (!keep_password)
            ChangedPreferences(*this->preferences).putString("wifi_pass", password);
        ChangedPreferences(*this->preferences).putString("wifi_city", city);
        ChangedPreferences(*this->preferences).putString("wifi_country", country);
        ChangedPreferences(*this->preferences).putBool("wifi_coord", false);
    }

    String page;
    page.reserve(256);
    page += F(
        "<!doctype html><meta charset=utf-8>"
        "<meta name=viewport "
        "content='width=device-width,initial-scale=1'>"
        "<h1>");
    page += html_escape(tr("Saved"));
    page += F("</h1><p>");
    page += html_escape(
        tr("Return to Maclock and press Back."));
    page += F("</p>");
    this->web_server.send(200, "text/html", page);
}

void WifiService::State::configure_portal_routes()
{
    if (this->portal_routes_ready)
        return;
    this->web_server.on("/", HTTP_GET, [this] { send_setup_page(); });
    this->web_server.on("/save", HTTP_POST, [this] { save_setup(); });
    this->web_server.on("/generate_204", HTTP_ANY, [this] { send_setup_page(); });
    this->web_server.on("/gen_204", HTTP_ANY, [this] { send_setup_page(); });
    this->web_server.on("/hotspot-detect.html", HTTP_ANY, [this] { send_setup_page(); });
    this->web_server.on(
        "/library/test/success.html",
        HTTP_ANY, [this] { send_setup_page(); });
    this->web_server.onNotFound([this] { send_setup_page(); });
    this->portal_routes_ready = true;
}

void WifiService::startPortal()
{
    if (state_->portal_active)
        return;

    if (!pause())
    {
        state_->set_status("Wi-Fi busy - try again");
        return;
    }
    state_->configure_portal_routes();
    WiFi.mode(WIFI_STA);
    delay(50);
    state_->scan_detected_networks();
    WiFi.mode(WIFI_AP);
    const bool access_point_started = WiFi.softAP(kSetupSsid);
    delay(100);
    if (access_point_started)
    {
        state_->dns_server.start(53, "*", WiFi.softAPIP());
        state_->web_server.begin();
        state_->portal_server_active = true;
    }
    state_->portal_active = true;

    state_->lock_state();
    state_->snapshot.portal_active = true;
    state_->snapshot.connected = false;
    state_->snapshot.services_ready = false;
    copy_text(state_->snapshot.status,
              access_point_started
                  ? "Connect to Maclock Setup"
                  : "Could not start setup network");
    state_->unlock_state();
}

void WifiService::processPortal()
{
    if (!state_->portal_active)
        return;
    if (!state_->portal_server_active)
        return;
    state_->dns_server.processNextRequest();
    state_->web_server.handleClient();
}

void WifiService::stopPortal()
{
    if (!state_->portal_active)
        return;
    if (state_->portal_server_active)
    {
        state_->dns_server.stop();
        state_->web_server.stop();
        state_->portal_server_active = false;
    }
    WiFi.softAPdisconnect(true);
    state_->portal_active = false;

    state_->lock_state();
    state_->snapshot.portal_active = false;
    state_->unlock_state();
    resume();
}
