#pragma once
#include <Arduino.h>
#include <atomic>

// Exactly one request at a time. Only the worker touches request fields
// between start() and the acquire of complete(). Never give it service state.
class PlusHttp
{
public:
    static bool validUrl(const char *text)
    {
        if (!text || strlen(text) > 384 || strpbrk(text, "#\\@")) return false;
        for (const char *p = text; *p; ++p)
            if (*p <= 32 || *p > 126) return false;
        const char *host = !strncmp(text, "https://", 8) ? text + 8 :
                           !strncmp(text, "http://", 7) ? text + 7 : nullptr;
        if (!host) return false;
        const char *p = host;
        while (isalnum(static_cast<unsigned char>(*p)) || *p == '-' || *p == '.') ++p;
        if (p == host) return false;
        if (*p == ':')
        {
            unsigned port = 0;
            ++p;
            while (*p >= '0' && *p <= '9')
            {
                port = port * 10 + (*p++ - '0');
                if (port > 65535) return false;
            }
            if (!port) return false;
        }
        return !*p || *p == '/';
    }

    bool start(const String &url, const char *payload);
    bool complete() const { return done.load(std::memory_order_acquire); }
    int status() const { return result; }

private:
    String url;
    const char *payload = nullptr; // literal only
    std::atomic<bool> done{true};
    int result = 0;
    int perform();
    static void run(void *context);
};
