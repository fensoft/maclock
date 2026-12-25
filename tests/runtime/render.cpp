#include <cassert>
#include "face_render.h"

int main()
{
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
}
