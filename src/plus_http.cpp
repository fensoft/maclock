#include "plus_http.h"
#include <HTTPClient.h>
#include <freertos/task.h>
#ifdef MACLOCK_LOCAL
#include <curl/curl.h>
#else
#include "verified_network_client.h"
#include <esp_heap_caps.h>
#endif

bool PlusHttp::start(const String &target, const char *body, FeedReader parser,
                     uint32_t now, int offsetMinutes)
{
    if (!complete() || !validUrl(target.c_str())) return false;
    url = target;
    if (url != target) return false;
    payload = body;
    reader = parser;
    epoch = now;
    offset = offsetMinutes;
    done.store(false, std::memory_order_release);
    if (xTaskCreatePinnedToCore(run, "PlusHTTP", 12288, this, 1, nullptr, 0) == pdPASS)
        return true;
    url.clear();
    done.store(true, std::memory_order_release);
    return false;
}

void PlusHttp::run(void *context)
{
    auto &request = *static_cast<PlusHttp *>(context);
    request.length = 0;
    request.started = millis();
    if (request.reader)
    {
#ifdef MACLOCK_LOCAL
        request.buffer = static_cast<char *>(malloc(limit + 1));
#else
        request.buffer = static_cast<char *>(heap_caps_malloc(limit + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
#endif
    }
    request.result = request.reader && !request.buffer ? -1 : request.perform();
    if (request.reader && request.result == 200)
    {
        request.buffer[request.length] = 0;
        if (!request.reader(request.buffer, request.epoch, request.offset, request.output))
            request.result = -2;
    }
    free(request.buffer);
    request.buffer = nullptr;
    request.url.clear();
    request.done.store(true, std::memory_order_release);
    vTaskDelete(nullptr);
}

size_t PlusHttp::append(const uint8_t *bytes, size_t count)
{
    if (!reader) return count;
    if (count > limit - length || millis() - started > 12000 || memchr(bytes, 0, count)) return 0;
    memcpy(buffer + length, bytes, count);
    length += count;
    return count;
}

#ifdef MACLOCK_LOCAL
namespace
{
size_t receive(char *bytes, size_t size, size_t count, void *target)
{
    return static_cast<PlusHttp *>(target)->append(reinterpret_cast<uint8_t *>(bytes), size * count);
}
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
    curl_easy_setopt(client, CURLOPT_WRITEFUNCTION, receive);
    curl_easy_setopt(client, CURLOPT_WRITEDATA, this);
    curl_slist *headers = nullptr;
    if (payload)
    {
        headers = curl_slist_append(nullptr, "Content-Type: application/json");
        curl_easy_setopt(client, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(client, CURLOPT_POSTFIELDS, payload);
    }
    long status = -1;
    if (curl_easy_perform(client) == CURLE_OK)
        curl_easy_getinfo(client, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(client);
    return static_cast<int>(status);
}
#else
namespace
{
class FeedStream final : public Stream
{
    PlusHttp &request;
public:
    explicit FeedStream(PlusHttp &target) : request(target) {}
    int available() override { return 0; }
    int read() override { return -1; }
    int peek() override { return -1; }
    void flush() {}
    size_t write(uint8_t byte) override { return request.append(&byte, 1); }
    size_t write(const uint8_t *bytes, size_t count) override { return request.append(bytes, count); }
};
}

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
    if (payload) http.addHeader("Content-Type", "application/json");
    int status = payload ? http.POST(String(payload)) : http.GET();
    if (reader && status == 200)
    {
        FeedStream sink(*this);
        if (http.getSize() > static_cast<int>(limit) || http.writeToStream(&sink) < 0)
            status = -1;
    }
    http.end();
    return status > 0 ? status : -1;
}
#endif
