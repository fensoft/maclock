#include "wifi_mode.h"
#include <cassert>
#include <cstring>

int main()
{
    WifiModeSnapshot state{};
    state.enabled = state.connected = true;
    strcpy(state.status, "Online");
    assert(!state.canUseServices());
    state.services_ready = true;
    strcpy(state.status, "Météo indisponible");
    assert(state.canUseServices());
    state.portal_active = true;
    assert(!state.canUseServices());
    state.portal_active = false;
    state.enabled = false;
    assert(!state.canUseServices());
    state.enabled = true;
    state.connected = false;
    assert(!state.canUseServices());
}
