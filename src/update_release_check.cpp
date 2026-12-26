#include "update_operations.h"
#include "maclock_version.h"
#include <freertos/task.h>

namespace update_detail
{
static constexpr char kLatestReleaseUrl[] =
    "https://api.github.com/repos/fensoft/maclock/releases/latest";
static constexpr char kManifestName[] =
    "maclock-lolin-s3-update.json";

String normalized_version(const char *version)
{
    if (!version)
        return {};
    return (*version == 'v' || *version == 'V')
               ? String(version + 1)
               : String(version);
}

bool begin_http(
    HTTPClient &http, NetworkClient &client,
    const String &url, bool follow_redirects)
{
    http.useHTTP10(true);
    http.setConnectTimeout(15000);
    http.setTimeout(kNetworkTimeoutMs);
    http.setUserAgent(
        String("Maclock/") + MACLOCK_VERSION +
        " (+https://github.com/fensoft/maclock)");
#ifndef MACLOCK_LOCAL
    http.setFollowRedirects(
        follow_redirects
            ? HTTPC_STRICT_FOLLOW_REDIRECTS
            : HTTPC_DISABLE_FOLLOW_REDIRECTS);
#else
    (void)follow_redirects;
#endif
    return http.begin(client, url);
}

#ifndef MACLOCK_LOCAL
bool is_http_redirect(int response)
{
    return response == HTTP_CODE_MOVED_PERMANENTLY ||
           response == HTTP_CODE_FOUND ||
           response == HTTP_CODE_SEE_OTHER ||
           response == HTTP_CODE_TEMPORARY_REDIRECT ||
           response == HTTP_CODE_PERMANENT_REDIRECT;
}

String resolve_redirect_url(
    const String &current_url, const String &location)
{
    if (location.startsWith("https://") ||
        location.startsWith("http://"))
    {
        return location;
    }
    if (!location.startsWith("/"))
        return String();
    const int scheme_end = current_url.indexOf("://");
    if (scheme_end < 0)
        return String();
    const int path_start =
        current_url.indexOf('/', scheme_end + 3);
    if (path_start < 0)
        return current_url + location;
    return current_url.substring(0, path_start) + location;
}

void set_http_connection_error(
    String &error, const char *prefix, int response,
    VerifiedNetworkClient &client)
{
    error = String(prefix) + ": " +
            HTTPClient::errorToString(response);
    char tls_error[160] = {};
    client.lastError(tls_error, sizeof(tls_error));
    if (tls_error[0] && strcmp(tls_error, "UNKNOWN ERROR CODE") != 0)
        error += String(" (") + tls_error + ")";
}

bool resolve_download_url(
    const String &source_url, String &download_url,
    String &error)
{
    String current_url = source_url;
    for (uint8_t redirect = 0; redirect < 5; ++redirect)
    {
        VerifiedNetworkClient client;
        client.useSystemCertificateBundle();
        client.setHandshakeTimeout(30);
        HTTPClient http;
        if (!begin_http(http, client, current_url, false))
        {
            error = "Could not open the release download";
            return false;
        }
        const int response = http.sendRequest("HEAD");
        if (is_http_redirect(response))
        {
            const String next_url = resolve_redirect_url(
                current_url, http.getLocation());
            http.end();
            client.stop();
            if (!next_url.length())
            {
                error = "The release returned an invalid redirect";
                return false;
            }
            current_url = next_url;
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        if (response != HTTP_CODE_OK)
        {
            if (response < 0)
            {
                set_http_connection_error(
                    error, "Release download connection failed",
                    response, client);
            }
            else
            {
                error = String("Release download returned HTTP ") +
                        String(response);
            }
            http.end();
            return false;
        }
        http.end();
        client.stop();
        download_url = current_url;
        return true;
    }
    error = "The release download redirected too many times";
    return false;
}
#endif

bool fetch_text(
    const String &url, String &payload, String &error)
{
#ifdef MACLOCK_LOCAL
    NetworkClient client;
    HTTPClient http;
    if (!begin_http(http, client, url, false))
    {
        error = "Could not open the update server";
        return false;
    }
    const int response = http.GET();
    if (response != HTTP_CODE_OK)
    {
        error = String("Update server returned HTTP ") +
                String(response);
        http.end();
        return false;
    }
    payload = http.getString();
    http.end();
    if (!payload.length() || payload.length() > 1024U * 1024U)
    {
        error = "Update metadata is empty or too large";
        return false;
    }
    return true;
#else
    String current_url = url;
    for (uint8_t redirect = 0; redirect < 5; ++redirect)
    {
        VerifiedNetworkClient client;
        client.useSystemCertificateBundle();
        client.setHandshakeTimeout(30);
        HTTPClient http;
        if (!begin_http(http, client, current_url, false))
        {
            error = "Could not open the update server";
            return false;
        }
        const int response = http.GET();
        if (is_http_redirect(response))
        {
            const String next_url = resolve_redirect_url(
                current_url, http.getLocation());
            http.end();
            client.stop();
            if (!next_url.length())
            {
                error = "The update server returned an invalid redirect";
                return false;
            }
            current_url = next_url;
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        if (response != HTTP_CODE_OK)
        {
            if (response == 404)
            {
                error = "No published Maclock release was found";
            }
            else if (response < 0)
            {
                set_http_connection_error(
                    error, "Update connection failed",
                    response, client);
            }
            else
            {
                error = String("Update server returned HTTP ") +
                        String(response);
            }
            http.end();
            return false;
        }
        payload = http.getString();
        http.end();
        if (!payload.length() || payload.length() > 1024U * 1024U)
        {
            error = "Update metadata is empty or too large";
            return false;
        }
        return true;
    }
    error = "The update server redirected too many times";
    return false;
#endif
}

bool fetch_latest_release(
    UpdateService::State &state, String &payload,
    bool &not_modified, String &etag, String &error)
{
#ifdef MACLOCK_LOCAL
    NetworkClient client;
#else
    VerifiedNetworkClient client;
    client.useSystemCertificateBundle();
    client.setHandshakeTimeout(30);
#endif
    HTTPClient http;
    if (!begin_http(http, client, kLatestReleaseUrl))
    {
        error = "Could not open the update server";
        return false;
    }
    const char *headers[] = {"ETag"};
    http.collectHeaders(headers, 1);
    if (state.release_etag.length() &&
        state.manifest_url.length())
    {
        http.addHeader("If-None-Match", state.release_etag);
    }
    const int response = http.GET();
    if (response == HTTP_CODE_NOT_MODIFIED)
    {
        not_modified = true;
        http.end();
        return true;
    }
    if (response != HTTP_CODE_OK)
    {
        if (response == 404)
        {
            error = "No published Maclock release was found";
        }
        else if (response < 0)
        {
            error = String("Update connection failed: ") +
                    HTTPClient::errorToString(response);
#ifndef MACLOCK_LOCAL
            char tls_error[160] = {};
            client.lastError(tls_error, sizeof(tls_error));
            if (tls_error[0])
                error += String(" (") + tls_error + ")";
#endif
        }
        else
        {
            error =
                String("Update server returned HTTP ") +
                String(response);
        }
        http.end();
        return false;
    }
    etag = http.header("ETag");
    payload = http.getString();
    http.end();
    if (!payload.length() || payload.length() > 1024U * 1024U)
    {
        error = "Update metadata is empty or too large";
        return false;
    }
    return true;
}

bool perform_check(UpdateService::State &state)
{
    set_stage(state, UpdateStage::Checking, "Checking GitHub releases");
    String payload;
    String error;
    String etag;
    bool not_modified = false;
    if (!fetch_latest_release(
            state, payload, not_modified, etag, error))
    {
        if (strncmp(
                error.c_str(), "No published", 12) == 0)
        {
            portENTER_CRITICAL(&state.mux);
            state.snapshot.stage = UpdateStage::UpToDate;
            state.snapshot.busy = false;
            state.snapshot.update_available = false;
            state.snapshot.prompt_pending = false;
            copy_text(
                state.snapshot.message,
                sizeof(state.snapshot.message), error);
            portEXIT_CRITICAL(&state.mux);
            return true;
        }
        set_error(state, error);
        return false;
    }
    if (not_modified)
    {
        portENTER_CRITICAL(&state.mux);
        state.snapshot.stage =
            state.snapshot.update_available
                ? UpdateStage::Available
                : UpdateStage::UpToDate;
        state.snapshot.busy = false;
        copy_text(
            state.snapshot.message,
            sizeof(state.snapshot.message),
            state.snapshot.update_available
                ? "A new Maclock release is available"
                : "Maclock is up to date");
        portEXIT_CRITICAL(&state.mux);
        return true;
    }

    // A changed response supersedes the old offer, even when it lacks
    // the required UF2. Only cache a validator for an accepted release.
    state.release_etag.clear();
    state.manifest_url.clear();
    state.firmware_url.clear();
    state.assets_url.clear();
    state.firmware_format = FirmwareFormat::Missing;
    portENTER_CRITICAL(&state.mux);
    state.snapshot.update_available = false;
    state.snapshot.prompt_pending = false;
    state.snapshot.latest_version[0] = '\0';
    state.snapshot.release_url[0] = '\0';
    state.snapshot.release_notes[0] = '\0';
    portEXIT_CRITICAL(&state.mux);

    JsonDocument document;
    const DeserializationError json_error =
        deserializeJson(document, payload);
    if (json_error)
    {
        set_error(state, "GitHub returned invalid release metadata");
        return false;
    }
    if (document["draft"] | false ||
        document["prerelease"] | false)
    {
        set_error(state, "The latest GitHub release is not stable");
        return false;
    }

    const String version =
        normalized_version(document["tag_name"] | "");
    if (!parse_version(version.c_str()).valid)
    {
        set_error(state, "The release tag is not a semantic version");
        return false;
    }

    char current_version[sizeof(state.snapshot.current_version)] = {};
    portENTER_CRITICAL(&state.mux);
    copy_text(current_version, sizeof(current_version), state.snapshot.current_version);
    portEXIT_CRITICAL(&state.mux);
    const int comparison = compare_versions(current_version, version.c_str());
    // Older releases may predate signed updates. Never offer their firmware
    // or assets, even for an explicit refresh. Equal releases can still repair
    // assets, so they must pass the usual package checks below.
    if (comparison > 0)
    {
        portENTER_CRITICAL(&state.mux);
        copy_text(state.snapshot.latest_version, sizeof(state.snapshot.latest_version), version);
        portEXIT_CRITICAL(&state.mux);
        set_stage(state, UpdateStage::UpToDate, "Maclock is up to date");
        return true;
    }

    String manifest_url;
    String firmware_url;
    String uf2_url;
    String assets_url;
    for (JsonObjectConst asset :
         document["assets"].as<JsonArrayConst>())
    {
        const char *name = asset["name"] | "";
        const String url = asset["browser_download_url"] | "";
        if (strcmp(name, kManifestName) == 0)
            manifest_url = url;
        else if (strcmp(name, kUf2Name) == 0)
            uf2_url = url;
        else if (strcmp(name, kFirmwareName) == 0)
            firmware_url = url;
        else if (strcmp(name, kAssetsName) == 0)
            assets_url = url;
    }
    const auto format = select_firmware(
        current_version, uf2_url.length(), firmware_url.length());
    if (!manifest_url.length() || format == FirmwareFormat::Missing ||
        !assets_url.length())
    {
        set_error(state, "The release is missing update assets");
        return false;
    }

    const bool available = comparison < 0;
    // Release URLs belong exclusively to the admitted worker.
    state.manifest_url = manifest_url;
    state.firmware_format = format;
    state.firmware_url = format == FirmwareFormat::SignedUf2 ? uf2_url : firmware_url;
    state.assets_url = assets_url;
    state.release_etag = etag;
    if (etag.length() && state.preferences)
        state.preferences->putString("otaEtag", etag);
    portENTER_CRITICAL(&state.mux);
    copy_text(
        state.snapshot.latest_version,
        sizeof(state.snapshot.latest_version), version);
    copy_text(
        state.snapshot.release_url,
        sizeof(state.snapshot.release_url),
        document["html_url"] | "");
    copy_text(
        state.snapshot.release_notes,
        sizeof(state.snapshot.release_notes),
        document["body"] | "");
    state.snapshot.update_available = available;
    // Only the loop scheduler may raise a prompt. A dismissal can race
    // this response, and the worker has not released admission yet.
    state.snapshot.prompt_pending = false;
    state.snapshot.stage = available
                               ? UpdateStage::Available
                               : UpdateStage::UpToDate;
    state.snapshot.busy = false;
    state.snapshot.progress = 0;
    copy_text(
        state.snapshot.message,
        sizeof(state.snapshot.message),
        available ? "A new Maclock release is available"
                  : "Maclock is up to date");
    portEXIT_CRITICAL(&state.mux);
    return true;
}

} // namespace update_detail
