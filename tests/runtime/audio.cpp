#include <cassert>
#include "audio_mailbox.h"

int main()
{
    AudioMailbox queue;
    assert(queue.play("/old", 30, true));
    auto previous = queue.take();
    assert(previous.play && previous.preload && queue.running());
    assert(queue.play("/replacement", 10, false));
    queue.setVolume(45);
    queue.complete(previous.generation);
    assert(queue.running() && !queue.takeFinished());
    auto next = queue.take();
    assert(next.play && !next.preload && next.volume == 45);
    assert(!strcmp(next.path, "/replacement"));
    queue.stop();
    queue.complete(next.generation);
    assert(!queue.running() && !queue.takeFinished());
    assert(!queue.take().play);
    assert(queue.play("/last", 99, false));
    queue.complete(queue.take().generation);
    assert(!queue.running() && queue.takeFinished() && !queue.takeFinished());
    char too_long[300];
    memset(too_long, 'x', sizeof(too_long));
    assert(!queue.play(too_long, 1, false));
}

#include <cstdlib>
#include "sound_cache.h"

static bool check_cache()
{
    struct File
    {
        size_t length;
        explicit operator bool() const { return true; }
        size_t size() const { return length; }
        size_t read(uint8_t *out, size_t count)
        {
            memset(out, 42, count);
            return count == 99 ? 0 : count;
        }
    };
    SoundCache cache;
    int opens = 0;
    cache.preload([&](const char *) {
        ++opens;
        return File{opens == 1 ? 100U : (opens == 2 ? 99U : 200000U)};
    }, malloc);
    assert(opens == 3);
    auto sound = cache.find("/startup.mp3");
    assert(sound && sound->size == 100 && sound->data[99] == 42);
    assert(!cache.find("/downloaded/startup.mp3"));
    assert(!cache.find("/quack.mp3") && !cache.find("/floppy.mp3"));
    return true;
}
static const bool cache_checked = check_cache();
