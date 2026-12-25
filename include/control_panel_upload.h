#pragma once

#include <LittleFS.h>
#include <WebServer.h>

// The HTTP server runs on the loop task. A file is published only by finish(),
// after both the multipart END and the final request callback have arrived.
class ControlPanelUpload
{
public:
    enum class Type { Png, Jpeg, Json, Disk, Rom, Mp3 };

    static constexpr size_t maxSoundBytes = 6U * 1024U * 1024U;
    void begin(const String &target, Type type);
    void receive(const HTTPUpload &upload);
    bool write(const uint8_t *bytes, size_t count);
    void end(size_t expected);
    const char *finish(); // null on success, static error text otherwise
    void reset();
    void fail(const char *error); // static error text only
    static bool saveJson(const String &target, const String &json);

private:
    void append(const uint8_t *bytes, size_t count);
    const char *commit();

    File file_;
    String target_;
    String temporary_;
    const char *error_ = nullptr;
    Type type_ = Type::Json;
    size_t written_ = 0;
    bool ended_ = false;
};
