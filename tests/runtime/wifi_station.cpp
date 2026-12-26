// Run the real station loop against a deterministic clock and radio. No DNS,
// HTTP or NTP requests leave this process.
#include "wifi_mode_internal.h"
#include <cassert>
#include <cstring>

namespace {
struct Done {};
WifiService wifi;
WifiService::State device;
uint32_t now = UINT32_MAX - 20000, first_attempt;
wl_status_t link = WL_DISCONNECTED;
int attempts, lookups, forecasts, syncs, dns_requests, http_requests;
bool dns, http, disabled, automatic_reconnect = true;
}

WiFiClass WiFi;
uint32_t millis() { return now; }
void delay(uint32_t ms) { now += ms; }
void String::trim() { assert(false); }
BaseType_t xSemaphoreTake(SemaphoreHandle_t, TickType_t) { return pdTRUE; }
BaseType_t xSemaphoreGive(SemaphoreHandle_t) { return pdTRUE; }
BaseType_t xTaskCreatePinnedToCore(TaskFunction_t, const char *, uint32_t,
                                   void *, UBaseType_t, TaskHandle_t *, BaseType_t)
{ return pdFAIL; }

struct WebServer::State {};
WebServer::WebServer(int port) { assert(port == 80); }
WebServer::~WebServer() = default;
void WebServer::begin() { assert(!http); http = true; }
void WebServer::handleClient() { assert(http); ++http_requests; }
void WebServer::stop() { http = false; }
bool DNSServer::start(uint16_t port, const char *, IPAddress)
{
    assert(port == 53 && !dns);
    dns = true;
    return true;
}
void DNSServer::processNextRequest() { assert(dns); ++dns_requests; }
void DNSServer::stop() { dns = false; }
IPAddress::IPAddress(uint8_t, uint8_t, uint8_t, uint8_t) {}
String IPAddress::toString() const { return "127.0.0.1"; }
wifi_mode_t WiFiClass::getMode() const { return mode_; }
bool WiFiClass::mode(wifi_mode_t m) { mode_ = m; return true; }
void WiFiClass::disconnect(bool power_off, bool erase) {
    assert(!erase);
    if (attempts == 1) assert(!power_off); // Don't destroy the netif on a retry.
    link = WL_DISCONNECTED;
}
wl_status_t WiFiClass::status() const { return link; }
void WiFiClass::setAutoReconnect(bool enabled) { automatic_reconnect = enabled; }
IPAddress WiFiClass::localIP() const { return {}; }
int32_t WiFiClass::RSSI() const { return -42; }
bool WiFiClass::softAP(const char *) { return mode_ == WIFI_AP; }
IPAddress WiFiClass::softAPIP() const { return {}; }
bool WiFiClass::softAPdisconnect(bool) { link = WL_DISCONNECTED; return true; }
void WiFiClass::begin(const char *, const char *)
{
    assert(!http && !dns && !wifi.snapshot().canUseServices());
    assert(!automatic_reconnect);
    if (attempts == 1) assert(mode_ == WIFI_STA);
    ++attempts;
    if (attempts == 1) first_attempt = now;
    if (attempts == 2) assert(now - first_attempt == 12050 + kConnectRetryMs);
    if (attempts > 1) link = WL_CONNECTED;
}

void WifiService::begin(Preferences &) { state_ = &device; }
void WifiService::State::configure_portal_routes() {}
void WifiService::State::scan_detected_networks() {}
bool WifiService::State::geocode_city(WifiSettings &)
{
    assert(snapshot.connected && !snapshot.canUseServices());
    ++lookups;
    return false;
}
bool WifiService::State::fetch_forecast(WifiSettings &)
{
    assert(snapshot.connected && !snapshot.canUseServices());
    ++forecasts;
    return false;
}
bool WifiService::State::synchronize_time(const WifiSettings &)
{
    assert(!snapshot.canUseServices());
    ++syncs;
    return false;
}

void vTaskDelay(TickType_t ticks)
{
    assert(attempts > 0); // no phantom retry delay after 25 days of uptime
    now += ticks;
    assert(now - first_attempt < 60000);
    if (ticks != 100) return;
    if (attempts == 2 && lookups)
    {
        assert(wifi.snapshot().canUseServices()); // geocoder unavailable
        device.settings.coordinates_valid = true;
        link = WL_DISCONNECTED;
    }
    else if (attempts == 3 && syncs && !http_requests)
    {
        assert(forecasts == 1 && syncs == 1);
        device.set_status("Météo indisponible");
        assert(wifi.snapshot().canUseServices());
        wifi.startPortal();
        assert(dns && http && !wifi.snapshot().canUseServices());
        wifi.processPortal();
        wifi.stopPortal();
        wifi.processPortal();
        assert(!dns && !http && dns_requests == 1 && http_requests == 1);
        assert(!wifi.snapshot().canUseServices());
    }
    else if (attempts == 4 && !disabled)
    {
        assert(wifi.snapshot().canUseServices() && forecasts == 2 && syncs == 2);
        device.settings.enabled = device.snapshot.enabled = false;
        disabled = true;
    }
    else if (disabled && !wifi.snapshot().connected)
    {
        assert(!wifi.snapshot().canUseServices() && !wifi.snapshot().services_ready);
        throw Done{};
    }
}

int main()
{
    Preferences prefs;
    wifi.begin(prefs);
    device.settings.enabled = device.snapshot.enabled = true;
    strcpy(device.settings.ssid, "fixture");
    strcpy(device.settings.city, "Paris");
    try { device.run_station(); } catch (Done &) { return 0; }
    return 1;
}
