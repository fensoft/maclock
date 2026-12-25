#include "transfer_writer.h"
#include <cassert>
int main()
{
    uint8_t data[4501]{};
    unsigned offset = 0, polls = 0;
    uint32_t t = UINT32_MAX-40;
    auto clock = [&]{ return t; };
    auto wait = [&]{ ++t; };
    auto pump = [&]{ ++polls; return true; };
    auto write = [&](const uint8_t *p, size_t n) {
        assert(n <= 1024 && p == data + offset);
        if (polls % 2) return 0;
        int sent = n > 128 ? 128 : int(n);
        offset += sent;
        return sent;
    };
    assert(transferBytes(data, sizeof(data), write, pump, clock, wait));
    assert(offset == sizeof(data) && polls > 60);
    auto blocked = [](const uint8_t *, size_t) { return 0; };
    auto start = t;
    assert(!transferBytes(data, 12, blocked, pump, clock, wait));
    assert(t - start == 12000);
    assert(!transferBytes(data, 12, blocked, []{return false;}, clock, wait));
}
