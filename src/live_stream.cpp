#include "live_stream.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <cstdio>
#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#include <wincrypt.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#ifdef MACLOCK_LOCAL
#include <netinet/in.h>
#include <sys/socket.h>
#include <CommonCrypto/CommonDigest.h>
#else
#include <Arduino.h>
#include <lwip/sockets.h>
#include <mbedtls/sha1.h>
#endif
#endif
#include "maclock_app.h"
#include "maclock_hal.h"

namespace
{
#ifdef _WIN32
using Socket = SOCKET;
using SocketLength = int;
bool wouldBlock() { return WSAGetLastError() == WSAEWOULDBLOCK; }
bool makeAsync(Socket fd) { u_long yes = 1; return ioctlsocket(fd, FIONBIO, &yes) == 0; }
#else
using Socket = int;
using SocketLength = socklen_t;
bool wouldBlock() { return errno == EAGAIN || errno == EWOULDBLOCK; }
bool makeAsync(Socket fd)
{
#ifdef SO_NOSIGPIPE
    int yes = 1;
    setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof(yes));
#endif
    return fcntl(fd, F_SETFL, O_NONBLOCK) == 0;
}
#endif
void release(intptr_t &fd)
{
    if (fd == -1) return;
#ifdef _WIN32
    closesocket(Socket(fd));
#else
    close(Socket(fd));
#endif
    fd = -1;
}

// RFC 6455 handshake, not authentication.
std::string acceptKey(const std::string &key)
{
    if (key.size() != 24 || key.substr(22) != "==" ||
        key.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+/") != 22)
        return {};
    auto bytes = key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    unsigned char hash[21] = {};
#ifdef _WIN32
    HCRYPTPROV provider = 0;
    HCRYPTHASH digest = 0;
    DWORD length = 20;
    if (!CryptAcquireContextA(&provider, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
        return {};
    bool ok = CryptCreateHash(provider, CALG_SHA1, 0, 0, &digest) &&
        CryptHashData(digest, reinterpret_cast<const BYTE *>(bytes.data()), DWORD(bytes.size()), 0) &&
        CryptGetHashParam(digest, HP_HASHVAL, hash, &length, 0);
    if (digest) CryptDestroyHash(digest);
    CryptReleaseContext(provider, 0);
    if (!ok) return {};
#elif defined(MACLOCK_LOCAL)
    CC_SHA1(bytes.data(), CC_LONG(bytes.size()), hash);
#else
    if (mbedtls_sha1(reinterpret_cast<const unsigned char *>(bytes.data()), bytes.size(), hash))
        return {};
#endif
    constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    for (unsigned i = 0; i < 20; i += 3)
    {
        unsigned bits = (hash[i] << 16) | (hash[i+1] << 8) | hash[i+2];
        for (int shift = 18; shift >= 0; shift -= 6) out += alphabet[(bits >> shift) & 63];
    }
    out.back() = '=';
    return out;
}

std::string header(const std::string &raw, const std::string &lower, const std::string &field)
{
    const std::string token = "\r\n" + field + ":";
    size_t index = lower.find(token);
    if (index == std::string::npos || lower.find(token, index+1) != std::string::npos) return {};
    size_t begin = raw.find_first_not_of(" \t", index + token.size());
    if (begin == std::string::npos) return {};
    return raw.substr(begin, raw.find("\r\n", begin) - begin);
}

bool upgrade(const std::string &raw, std::string &response, uint16_t port)
{
    if (raw.find("GET /live HTTP/1.1\r\n") != 0) return false;
    auto lower = raw;
    for (char &c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
    auto field = [&](const char *key) { return header(lower, lower, key); };
    if (field("upgrade") != "websocket" || field("connection").find("upgrade") == std::string::npos ||
        field("sec-websocket-version") != "13") return false;
    const auto host = field("host");
    const auto colon = host.rfind(':');
    if (!colon || colon == std::string::npos || host.substr(colon+1) != std::to_string(port)) return false;
    const auto httpPort = maclock_hal().network().remapServerPort(80);
    const auto origin = "http://" + host.substr(0, colon) +
        (httpPort == 80 ? "" : ":" + std::to_string(httpPort));
    if (field("origin") != origin) return false;
    const auto key = acceptKey(header(raw, lower, "sec-websocket-key"));
    if (key.empty()) return false;
    response = "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
               "Connection: Upgrade\r\nSec-WebSocket-Accept: " + key + "\r\n\r\n";
    return true;
}
}

void LiveStream::drop()
{
    release(client);
    upgraded = false;
    closing = false;
    input.clear();
    output.clear();
}

void LiveStream::stop()
{
    drop();
    release(listener);
    port = 0;
}

uint16_t LiveStream::open(uint32_t now)
{
    activity = now;
    if (listener != -1) return port;
    const Socket fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    listener = static_cast<intptr_t>(fd);
    if (listener == -1) return 0;
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(maclock_hal().isLocal() ? INADDR_LOOPBACK : INADDR_ANY);
    SocketLength size = sizeof(local);
    if (!makeAsync(fd) || bind(fd, reinterpret_cast<sockaddr *>(&local), size) ||
        getsockname(fd, reinterpret_cast<sockaddr *>(&local), &size) || listen(fd, 1))
    {
        stop();
        return 0;
    }
    port = ntohs(local.sin_port);
    return port;
}

void LiveStream::tick(MaclockApp &app, uint32_t now)
{
    if (listener == -1) return;
    if (!app.controlPanel().running()) { stop(); return; }
    if (client == -1)
    {
        if (now - activity > 30000) { stop(); return; }
        client = static_cast<intptr_t>(accept(Socket(listener), nullptr, nullptr));
        if (client == -1) return;
        if (!makeAsync(Socket(client))) { drop(); return; }
        activity = progress = now;
        last = now - 1000;
    }
    if ((!upgraded || !output.empty()) && now - progress > 4000) { drop(); return; }
    if (output.empty())
    {
        if (closing) { drop(); return; }
        char buffer[512];
        const int n = recv(Socket(client), buffer, sizeof(buffer), 0);
        if (!n || (n < 0 && !wouldBlock())) { drop(); return; }
        if (n > 0) input.append(buffer, size_t(n));
        if (input.size() > 2048) { drop(); return; }
        if (!upgraded)
        {
            if (input.find("\r\n\r\n") == std::string::npos) return;
            if (!upgrade(input, output, port)) { drop(); return; }
            input.clear();
            upgraded = true;
        }
        else if (input.size() >= 2)
        {
            unsigned opcode = uint8_t(input[0]), size = uint8_t(input[1]) & 127;
            if (!(input[1] & 128) || size > 125 || (opcode != 136 && opcode != 137 && opcode != 138))
            { drop(); return; }
            if (input.size() < size + 6) return;
            if (opcode != 138)
            {
                closing = opcode == 136;
                output += char(closing ? 136 : 138);
                output += char(size);
                for (unsigned i = 0; i < size; ++i) output += char(input[i+6] ^ input[2+i%4]);
            }
            input.erase(0, size+6);
        }
        else if (now - last >= 1000)
        {
            last = now;
            char text[200];
            const auto time = app.rtc().now();
            snprintf(text, sizeof(text),
                "{\"uptime\":%u,\"time\":\"%02d:%02d:%02d\",\"valid\":%s,\"timer\":%u,\"floppy\":%s,\"rssi\":%d}",
                unsigned(now), time.hour(), time.minute(), time.second(),
                app.rtc().valid() ? "true" : "false", unsigned(app.timer().soonestRemaining(now)),
                digitalRead(GPIO_FLOPPY) == LOW ? "true" : "false", int(app.wifi().snapshot().rssi));
            const auto length = strlen(text);
            output += char(129);
            if (length >= 126) { output += char(126); output += char(0); }
            output += char(length);
            output += text;
        }
    }
    if (!output.empty())
    {
        const int sent = send(Socket(client), output.data(), int(output.size()), 0);
        if (sent > 0) { output.erase(0, size_t(sent)); progress = activity = now; }
        else if (!sent || !wouldBlock()) drop();
    }
}
