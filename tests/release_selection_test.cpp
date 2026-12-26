// Feed the real GitHub release checker deterministic HTTP responses.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../src/update_operations.h"

static String metadata, etag, conditional;
HTTPClient::HTTPClient() = default;
HTTPClient::~HTTPClient() = default;
void HTTPClient::setConnectTimeout(int) {}
void HTTPClient::setTimeout(int) {}
void HTTPClient::setUserAgent(const String &) {}
void HTTPClient::useHTTP10(bool) {}
void HTTPClient::collectHeaders(const char **, size_t) {}
bool HTTPClient::begin(NetworkClient &, const String &) { conditional.clear(); return true; }
void HTTPClient::addHeader(const String &, const String &value) { conditional = value; }
String HTTPClient::header(const String &) const { return etag; }
int HTTPClient::GET() { return conditional == etag ? 304 : 200; }
String HTTPClient::getString() const { return metadata; }
void HTTPClient::end() {}
String HTTPClient::errorToString(int) { return ""; }
size_t Preferences::putString(const char *, const String &) { return 0; }

int main()
{
    using namespace update_detail;
    UpdateService::State state;
    strcpy(state.snapshot.current_version, "2.0.0");
    const String raw = R"({"tag_name":"v2.1.0","assets":[
        {"name":"maclock-lolin-s3-update.json","browser_download_url":"manifest"},
        {"name":"maclock-lolin-s3-firmware.bin","browser_download_url":"legacy"},
        {"name":"maclock-lolin-s3-assets.zip","browser_download_url":"assets"})";
    metadata = raw + R"(,{"name":"maclock-lolin-s3-firmware.uf2","browser_download_url":"signed"}]})";
    etag = "complete";
    assert(perform_check(state) && state.firmware_url == "signed");
    assert(perform_check(state) && conditional == "complete");

    // A locally installed build can be ahead of the published 1.x release.
    // Its missing UF2 isn't an update error or a reason to offer a downgrade.
    metadata = R"({"tag_name":"v1.8.2","assets":[
        {"name":"maclock-lolin-s3-update.json","browser_download_url":"old-manifest"},
        {"name":"maclock-lolin-s3-firmware.bin","browser_download_url":"old-bin"},
        {"name":"maclock-lolin-s3-assets.zip","browser_download_url":"old-assets"}]})";
    etag = "older";
    assert(perform_check(state));
    assert(state.snapshot.stage == UpdateStage::UpToDate && !state.snapshot.busy);
    assert(!state.snapshot.update_available && !state.snapshot.prompt_pending);
    assert(!strcmp(state.snapshot.latest_version, "1.8.2"));
    assert(!state.firmware_url.length() && !state.manifest_url.length() && !state.assets_url.length());
    assert(state.firmware_format == FirmwareFormat::Missing);

    // Same-version repair is not an excuse to accept an unsigned package.
    metadata = R"({"tag_name":"v2.0.0","assets":[
        {"name":"maclock-lolin-s3-update.json","browser_download_url":"manifest"},
        {"name":"maclock-lolin-s3-firmware.bin","browser_download_url":"legacy"},
        {"name":"maclock-lolin-s3-assets.zip","browser_download_url":"assets"}]})";
    etag = "unsigned-repair";
    assert(!perform_check(state) && state.firmware_format == FirmwareFormat::Missing);

    // A newer response missing UF2 must not validate the previous URLs via 304.
    etag = "complete-again";
    metadata = raw + R"(,{"name":"maclock-lolin-s3-firmware.uf2","browser_download_url":"signed"}]})";
    assert(perform_check(state) && state.snapshot.update_available);
    metadata = raw + "]}";
    etag = "only-bin";
    assert(!perform_check(state));
    assert(!perform_check(state));
    assert(!state.snapshot.update_available);

    strcpy(state.snapshot.current_version, "1.8.1");
    assert(perform_check(state) && state.firmware_url == "legacy");
    assert(state.firmware_format == FirmwareFormat::Bin);
}
