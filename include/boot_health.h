#pragma once

// Touch, weather and network are optional. A non-pending USB boot can
// provision missing assets; a candidate image must be usable offline.
inline bool bootReady(bool mounted, bool display, bool input, bool audio,
                      bool pending, bool assets)
{
    return mounted && display && input && audio && (!pending || assets);
}
