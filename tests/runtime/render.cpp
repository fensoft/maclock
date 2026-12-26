#include <cassert>
#include "face_render.h"
#include "project_png.h"

int main()
{
    face_render::TapTarget targets[] = {
        {"timer", -2, 0, 20, 30}, {"agenda", 10, 10, 10, 10}, {"world", 303, 223, 4, 4}};
    auto action = [&](int x, int y) {
        return face_render::tapActionAt(x, y, 3, [&](size_t i) { return targets[i]; });
    };
    assert(!strcmp(action(0, 0), "timer"));
    assert(!strcmp(action(10, 10), "agenda"));
    assert(!strcmp(action(19, 19), "agenda"));
    assert(!action(20, 19) && !action(19, 20));
    targets[1].action = nullptr; // A hidden layer must not intercept the layer beneath it.
    assert(!strcmp(action(10, 10), "timer"));
    assert(!strcmp(action(303, 223), "world"));
    assert(!action(-1, 0) && !action(304, 223) && !action(303, 224));

    int probes = 0;
    auto exists = [&](const char *name) {
        ++probes;
        return !strcmp(name, "/new.png");
    };
    assert(!face_render::changedImage("S:/old.png", "S:/old.png", exists));
    assert(probes == 0);
    assert(!face_render::changedImage("S:/old.png", "S:/missing.png", exists));
    assert(face_render::changedImage("S:/old.png", "S:/new.png", exists));
    assert(probes == 2);
    char path[25];
    assert(face_render::imagePath(path, "x", "y.png"));
    assert(!strcmp(path, "S:/clockface/x/y.png"));
    assert(!face_render::imagePath(path, "x", "too-long-name.png"));
    assert(face_render::frameMs(false, true) == 100);
    assert(face_render::frameMs(true, false) == 100);
    assert(face_render::frameMs(true, true) == 20);
    int rotation = -1;
    assert(face_render::changed(rotation, 0));
    assert(!face_render::changed(rotation, 0));
    assert(face_render::changed(rotation, 1));
    assert(!face_render::holdPhoto(15, 23, 55));
    assert(face_render::holdPhoto(16, 0xfffffff0u, 32));
    assert(!face_render::holdPhoto(16, 32, 32));
    char source[] = "A{hour}:{minute}{unknown}";
    assert(face_render::compile(source));
    assert(source[0] == 'A' && source[1] == '{' && source[3] == ':');
    assert(source[2] == static_cast<char>(face_render::Key::Hour));
    assert(source[5] == static_cast<char>(face_render::Key::Minute));
    assert(source[6] == 0);
    uint8_t ihdr[] = {137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 73, 72, 68, 82,
                      0, 0, 0, 32, 0, 0, 0, 32};
    assert(ProjectContract::matchesAtlas(ihdr, 16, 16, 2, 3));
    assert(!ProjectContract::matchesAtlas(ihdr, 16, 16, 2, 2));
    assert(!ProjectContract::matchesAtlas(ihdr, 17, 16, 2, 4));
    assert(!ProjectContract::matchesAtlas(ihdr, 16, 16, 0, 4));
    ihdr[16] = 1; // Do not truncate malicious 32-bit dimensions to uint16_t.
    assert(!ProjectContract::matchesAtlas(ihdr, 16, 16, 2, 4));
    ihdr[16] = 0;
    ihdr[12] = 'X';
    assert(!ProjectContract::matchesAtlas(ihdr, 16, 16, 2, 4));
    const uint16_t delays[] = {100, 200, 300};
    assert(face_render::spriteFrame(99, delays, 3) == 0);
    assert(face_render::spriteFrame(100, delays, 3) == 1);
    assert(face_render::spriteFrame(300, delays, 3) == 2);
    assert(face_render::spriteFrame(600, delays, 3) == 0);
    using face_render::motionOffset;
    assert(motionOffset(0, 1000, 20, false) == 0);
    assert(motionOffset(250, 1000, 20, false) == 10);
    assert(motionOffset(250, 1000, -20, true) == -15);
    assert(motionOffset(500, 1000, 20, true) == 20);
    assert(motionOffset(750, 1000, 20, false) == 10);
    assert(motionOffset(1000, 1000, 20, true) == 0);
    char countdown[] = "{timer_remaining}";
    assert(face_render::compile(countdown));
    assert(countdown[0] == '{' && countdown[1] == static_cast<char>(face_render::Key::TimerRemaining));
    assert(!countdown[2]);
    char broken[] = "{minute";
    assert(!face_render::compile(broken));
    auto condition = face_render::condition("!wifi_available and timer_active != false");
    assert(condition.matches(face_render::Timer));
    assert(!condition.matches(face_render::Timer | face_render::Wifi));
    assert(!face_render::condition("!unknown").matches(0));
    face_render::Variant variants[2] = {};
    assert(face_render::select(variants, 2, 3) == &variants[1]);
    assert(!face_render::select(nullptr, 0, 3));
    assert(face_render::cacheBytes(0) == 0);
    assert(face_render::cacheBytes(2u << 20) == 0);
    assert(face_render::cacheBytes(8u << 20) == (1u << 20));
    struct Panel {
        int starts = 0, waits = 0, ends = 0;
        bool swap = false;
        void startWrite() { ++starts; }
        void setAddrWindow(int x, int y, int w, int h) { assert(x == 2 && y == 19 && w == 4 && h == 5); }
        bool getSwapBytes() { return swap; }
        void setSwapBytes(bool value) { swap = value; }
        void pushPixelsDMA(uint16_t *, unsigned n) { assert(swap && n == 20); }
        void dmaWait() { ++waits; }
        void endWrite() { ++ends; }
    } panel;
    face_render::DmaTransfer transfer;
    uint16_t pixels[20]{};
    transfer.start(panel, 2, 3, 4, 5, pixels);
    assert(!panel.swap && panel.waits == 0);
    transfer.finish(panel);
    transfer.finish(panel);
    assert(panel.starts == 1 && panel.waits == 1 && panel.ends == 1);
    assert(face_render::pauseClock(0, true, false));
    assert(!face_render::pauseClock(-1, true, false));
    assert(!face_render::pauseClock(0, true, true));
    assert(!face_render::pauseClock(0, false, false));
}
