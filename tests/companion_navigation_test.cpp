#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "companion_navigation.h"

using namespace companion_navigation;

int main()
{
    const char *order[] = {"home", "timer", "home", "retired", "rss"};
    const char *favorites[] = {"rss", "home"};
    uint8_t ring[count];
    uint32_t usable = keyMask("timer") | keyMask("pomodoro");
    // Neither favorite has data: fall back to all, including omitted apps.
    assert(orderedIndexes(ring, order, favorites, false, usable) == 2);
    assert(!strcmp(keys[ring[0]], "timer") && !strcmp(keys[ring[1]], "pomodoro"));
    usable |= keyMask("rss");
    assert(orderedIndexes(ring, order, favorites, false, usable) == 1);
    assert(!strcmp(keys[ring[0]], "rss"));
    usable |= keyMask("home");
    assert(orderedIndexes(ring, order, favorites, false, usable) == 2);
    assert(!strcmp(keys[ring[0]], "home") && !strcmp(keys[ring[1]], "rss"));
    assert(orderedIndexes(ring, order, favorites, true, usable) == 4);
    assert(!strcmp(keys[ring[0]], "home") && !strcmp(keys[ring[1]], "timer"));
    assert(!strcmp(keys[ring[2]], "rss") && !strcmp(keys[ring[3]], "pomodoro"));
    assert(!keyMask("retired") && !keyMask(nullptr));

    WeatherHistory log;
    log.sample(0, true, 10, 800);
    log.sample(2 * log.step, true, 11, 800);
    assert(!hasCurve(log)); // The renderer never draws through a missing slot.
    log.sample(3 * log.step, true, 12, 801);
    assert(hasCurve(log));
    log.sample((3 + log.capacity) * log.step, true, 10, 800);
    assert(!hasCurve(log));

    MqttDashboard board;
    board.count = 2;
    assert(board.tiles[0].assign("Office", 1, ""));
    assert(board.tiles[1].assign("Lamp", 6, "lamp/set"));
    MqttVariables variables;
    strcpy(variables.topics[0], "Office");
    strcpy(variables.topics[5], "Lamp");
    const DashboardTile *tiles[MqttDashboard::capacity];
    assert(usableTiles(board, variables, tiles) == 0);
    variables.update("Lamp", "OFF", 3);
    assert(usableTiles(board, variables, tiles) == 1 && tiles[0] == &board.tiles[1]);
    variables.update("Office", "0", 1);
    assert(usableTiles(board, variables, tiles) == 2 && tiles[0] == &board.tiles[0]);
    variables.update("Office", "", 0);
    variables.update("Lamp", "  ", 2);
    assert(usableTiles(board, variables, tiles) == 0);
}
