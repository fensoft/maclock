#include "plus_http.h"
#include <HTTPClient.h>
#include <freertos/task.h>
#ifdef MACLOCK_LOCAL
#include <curl/curl.h>
#else
#include "verified_network_client.h"
#endif

bool PlusHttp::start(const String &target, const char *body)
{
    if (!complete() || !validUrl(target.c_str())) return false;
    url = target;
    if (url != target) return false;
    payload = body;
    done.store(false, std::memory_order_release);
    if (xTaskCreatePinnedToCore(run, "PlusHTTP", 12288, this, 1, nullptr, 0) == pdPASS)
        return true;
    done.store(true, std::memory_order_release);
    return false;
}

void PlusHttp::run(void *context)
{
    auto &request = *static_cast<PlusHttp *>(context);
    request.result = request.perform();
    request.url.clear();
    request.done.store(true, std::memory_order_release);
    vTaskDelete(nullptr);
}

#ifdef MACLOCK_LOCAL
namespace
{
size_t discard(char *, size_t size, size_t count, void *) { return size * count; }
}

int PlusHttp::perform()
{
    HTTPClient compatibility; // uses the simulator's once-only curl initialization
    CURL *client = curl_easy_init();
    if (!client) return -1;
    curl_easy_setopt(client, CURLOPT_URL, url.c_str());
    curl_easy_setopt(client, CURLOPT_NOPROXY, "127.0.0.1");
    curl_easy_setopt(client, CURLOPT_CONNECTTIMEOUT_MS, 2500L);
    curl_easy_setopt(client, CURLOPT_TIMEOUT_MS, 8000L);
    curl_easy_setopt(client, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(client, CURLOPT_WRITEFUNCTION, discard);
    auto *headers = curl_slist_append(nullptr, "Content-Type: application/json");
    curl_easy_setopt(client, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(client, CURLOPT_POSTFIELDS, payload);
    long status = -1;
    if (curl_easy_perform(client) == CURLE_OK)
        curl_easy_getinfo(client, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(client);
    return static_cast<int>(status);
}
#else
int PlusHttp::perform()
{
    NetworkClient plain;
    VerifiedNetworkClient tls;
    tls.useSystemCertificateBundle();
    tls.setHandshakeTimeout(5);
    NetworkClient &client = url.startsWith("https://") ?
        static_cast<NetworkClient &>(tls) : plain;
    HTTPClient http;
    http.useHTTP10(true);
    http.setConnectTimeout(2500);
    http.setTimeout(4000);
    http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    if (!http.begin(client, url)) return -1;
    http.addHeader("Content-Type", "application/json");
    const int status = http.POST(String(payload));
    http.end();
    return status > 0 ? status : -1;
}
#endif
