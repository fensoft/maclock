// The real HTTP callbacks and LVGL decoder, backed by an isolated fallible volume.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <fstream>
#include <map>
#include <string>
#include <lvgl.h>
#include "../src/control_panel_loading.cpp"

namespace
{
std::map<std::string, std::string> files;
bool short_write = false, fail_rename = false;
size_t bytes_attempted = 0;
HTTPUpload request;
bool succeeded;
String json;
constexpr char target[] = "/loading/a/icon.png";
constexpr char project[] = "/loading/a/loading.json";
}

uint32_t micros() { return 0; }
uint32_t millis() { return 0; }
struct fs::File::State { std::string path; size_t position = 0; };
fs::File::File() = default;
fs::File::File(std::shared_ptr<State> state) : state_(state) {}
fs::File::operator bool() const { return bool(state_); }
bool fs::File::isDirectory() const { return false; }
const char *fs::File::name() const { return state_->path.c_str(); }
fs::File fs::File::openNextFile() { return {}; }
void fs::File::close() { state_.reset(); }
size_t fs::File::position() const { return state_->position; }
size_t fs::File::size() const { return files.at(name()).size(); }
bool fs::File::seek(uint32_t offset, SeekMode mode)
{
    size_t base = mode == SeekEnd ? size() : mode == SeekCur ? position() : 0;
    state_->position = base + offset;
    return position() <= size();
}
size_t fs::File::read(uint8_t *buffer, size_t count)
{
    count = files.at(name()).copy(reinterpret_cast<char *>(buffer), count, position());
    state_->position += count;
    return count;
}
size_t fs::File::write(const uint8_t *buffer, size_t count)
{
    bytes_attempted += count;
    if (short_write && count) --count;
    files.at(name()).append(reinterpret_cast<const char *>(buffer), count);
    return count;
}
LittleFSFS LittleFS;
bool LittleFSFS::mkdir(const char *) { return true; }
bool LittleFSFS::rmdir(const char *) { return true; }
bool LittleFSFS::exists(const char *path) const { return files.count(path); }
bool LittleFSFS::remove(const char *path) { return files.erase(path); }
bool LittleFSFS::rename(const char *from, const char *to)
{
    if (fail_rename || !exists(from)) return false;
    files[to] = files.at(from);
    return remove(from);
}
File LittleFSFS::open(const char *path, const char *mode)
{
    if (*mode == 'w') files[path].clear();
    if (!exists(path)) return {};
    return File(std::make_shared<File::State>(File::State{path}));
}

struct WebServer::State {};
WebServer::WebServer(int) {}
WebServer::~WebServer() = default;
HTTPUpload &WebServer::upload() { return request; }
bool WebServer::hasArg(const char *) const { return true; }
String WebServer::arg(const char *key) const { return !strcmp(key, "json") ? json : String("a"); }
void WebServer::sendHeader(const String &, const String &, bool) {}
void WebServer::setContentLength(size_t) {}
void WebServer::send(int, const char *, const char *) {}
void WebServer::sendContent(const char *, size_t) {}
void WebServer::on(const char *, HTTPMethod, std::function<void()>) {}
void WebServer::on(const char *, HTTPMethod, std::function<void()>, std::function<void()>) {}
ControlPanelService *responder = nullptr;
void send_result(ControlPanelService &panel, bool ok, const char *, int)
{
    responder = &panel;
    succeeded = ok;
}
void send_json(ControlPanelService &, JsonDocument &, int) {}
ControlPanelService service;
ControlPanelService::State &ControlPanelService::state()
{
    static State first, second;
    return this == &service ? first : second;
}

static void init_decoder()
{
    lv_init();
    static lv_fs_drv_t drv;
    lv_fs_drv_init(&drv);
    drv.letter = 'S';
    drv.open_cb = [](lv_fs_drv_t *, const char *path, lv_fs_mode_t) -> void * {
        auto file = LittleFS.open(path);
        return file ? new File(file) : nullptr;
    };
    drv.read_cb = [](lv_fs_drv_t *, void *f, void *b, uint32_t n, uint32_t *read) {
        *read = static_cast<File *>(f)->read(static_cast<uint8_t *>(b), n);
        return LV_FS_RES_OK;
    };
    drv.seek_cb = [](lv_fs_drv_t *, void *f, uint32_t n, lv_fs_whence_t origin) {
        static_cast<File *>(f)->seek(n, static_cast<fs::SeekMode>(origin));
        return LV_FS_RES_OK;
    };
    drv.tell_cb = [](lv_fs_drv_t *, void *f, uint32_t *position) {
        *position = static_cast<File *>(f)->position();
        return LV_FS_RES_OK;
    };
    drv.close_cb = [](lv_fs_drv_t *, void *f) {
        delete static_cast<File *>(f);
        return LV_FS_RES_OK;
    };
    lv_fs_drv_register(&drv);
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    std::ifstream input(argv[1], std::ios::binary);
    std::string png((std::istreambuf_iterator<char>(input)), {});
    assert(png.size() > 32);
    init_decoder();
    auto start = [](const char *name = "icon.png") {
        request = {};
        request.status = UPLOAD_FILE_START;
        request.filename = name;
        receive_loading_asset_upload(service);
    };
    auto write = [](std::string bytes) {
        request.status = UPLOAD_FILE_WRITE;
        request.currentSize = bytes.size();
        request.buf = reinterpret_cast<uint8_t *>(bytes.data());
        receive_loading_asset_upload(service);
        request.totalSize += bytes.size();
    };
    auto finish = [&](bool ok, HTTPUploadStatus status = UPLOAD_FILE_END) {
        request.status = status;
        receive_loading_asset_upload(service);
        succeeded = !ok;
        finish_loading_asset_upload(service);
        assert(succeeded == ok);
        assert(files.size() == 1 && files.at(target) == png);
        finish_loading_asset_upload(service);
        assert(!succeeded);
    };
    ControlPanelService other;
    auto first = panel_handler<finish_loading_asset_upload>(service);
    auto second = panel_handler<finish_loading_asset_upload>(other);
    start();
    write(png);
    second();
    assert(!succeeded && responder == &other);
    request.status = UPLOAD_FILE_END;
    receive_loading_asset_upload(service);
    first();
    assert(succeeded && responder == &service);
    start();
    write(png.substr(0, 9));
    write(png.substr(9));
    finish(true);
    start("oops.gif");
    finish(false);
    for (size_t n : {size_t(0), size_t(7), png.size()})
    {
        start();
        write(png.substr(0, n));
        finish(false, UPLOAD_FILE_ABORTED);
    }
    start();
    write("not an image");
    finish(false);
    start();
    write(png.substr(0, 28));
    finish(false);
    start();
    auto huge = png;
    huge[16] = 1; // 32-bit width must not be truncated to LVGL's 16-bit field.
    write(huge);
    finish(false);
    start();
    write(std::string(1024 * 1024, 'x'));
    const auto attempted = bytes_attempted;
    write("x");
    assert(bytes_attempted == attempted);
    finish(false);
    start();
    short_write = true;
    write(png);
    finish(false);
    short_write = false;
    start();
    write(png);
    fail_rename = true;
    finish(false);
    fail_rename = false;
    start();
    write("partial");
    start();
    write(png);
    finish(true);

    files[project] = "original";
    json = R"({"format":"maclock-loading-screen","version":1,"width":304,"height":224,"objects":[]})";
    short_write = true;
    save_loading_project(service);
    assert(!succeeded && files.at(project) == "original" && files.size() == 2);
    short_write = false;
    save_loading_project(service);
    assert(succeeded && files.at(project) == json.c_str() && files.size() == 2);
    const auto committed = files.at(project);
    json = R"({"format":"maclock-loading-screen","version":1,"width":304,"height":224,"objects":[{"type":"image","x":0,"y":0,"width":1,"height":1,"template":"missing.png"}]})";
    save_loading_project(service);
    assert(!succeeded && files.at(project) == committed);
    // Streamed sound imports use the same staged writer without HTTPUpload.
    const uint8_t sample[] = {'I', 'D', '3', 0, 0};
    ControlPanelUpload sound;
    const char *path = "/downloaded/test.mp3";
    sound.begin(path, ControlPanelUpload::Type::Mp3);
    assert(sound.write(sample, sizeof(sample)));
    sound.end(sizeof(sample) + 1);
    assert(sound.finish() && !files.count(path));
    sound.begin(path, ControlPanelUpload::Type::Mp3);
    assert(sound.write(sample, sizeof(sample)));
    sound.end(sizeof(sample));
    files[path] = "created during transfer";
    assert(sound.finish() && files.at(path) == "created during transfer");
    files.erase(path);
    sound.begin(path, ControlPanelUpload::Type::Mp3);
    short_write = true;
    assert(!sound.write(sample, sizeof(sample)));
    short_write = false;
    sound.end(sizeof(sample));
    assert(sound.finish() && files.size() == 2);

    // One grey 8x8 MCU: a unit quantizer, one zero DC and one end-of-block code.
    std::string jpeg("\xff\xd8\xff\xdb\0\x43\0", 7);
    jpeg.append(64, '\1');
    jpeg.append("\xff\xc0\0\x0b\x08\0\x08\0\x08\1\1\x11\0", 13);
    jpeg.append("\xff\xc4\0\x26", 4);
    for (char table : {'\0', '\x10'})
    {
        jpeg += table;
        jpeg += '\1';
        jpeg.append(16, '\0');
    }
    jpeg.append("\xff\xda\0\x08\1\1\0\0\x3f\0\x3f\xff\xd9", 13);
    auto photo = [](std::string bytes) {
        ControlPanelUpload upload;
        upload.begin("/screensaver/a.jpg", ControlPanelUpload::Type::Jpeg);
        HTTPUpload part{};
        part.status = UPLOAD_FILE_WRITE;
        part.buf = reinterpret_cast<uint8_t *>(bytes.data());
        part.currentSize = bytes.size();
        upload.receive(part);
        part.status = UPLOAD_FILE_END;
        part.totalSize = bytes.size();
        upload.receive(part);
        return upload.finish() == nullptr;
    };
    assert(photo(jpeg));
    assert(!photo(png));
    assert(!photo(jpeg.substr(0, jpeg.size() - 2)));
    assert(files.at("/screensaver/a.jpg") == jpeg && files.size() == 3);
    lv_deinit();
}
