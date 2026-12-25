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
