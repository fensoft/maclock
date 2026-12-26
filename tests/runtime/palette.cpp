#include "palette.h"
#include <cassert>
int main()
{
    assert(paletteId("custom") == -1);
    for (int i = 0; i < 65536; ++i)
    {
        assert(palettePixel(0, i) == i);
        assert(palettePixel(1, palettePixel(1, i)) == i);
    }
    assert(palettePixel(2, 0xffff) == 0 && palettePixel(2, 0) != 0);
    assert(palettePixel(3, 0xffff) == 0 && palettePixel(3, 0) != 0);
    assert(palettePixel(4, 0) == 0 && palettePixel(4, 0xffff) > 0xf000);
}
