#include "brightness.h"
#include <cassert>

int main()
{
    assert(display_pwm(4, false, false, false, true, 0) == 16);
    assert(display_pwm(4, false, true, true, true, 30000) == 135);
    assert(display_pwm(4, false, false, false, true, 60001) == 255);
    assert(display_pwm(4, true, true, false, false, 0) == 255);
    assert(display_pwm(4, false, true, false, false, 0) == 0);
    assert(display_pwm(4, false, false, true, false, 0) == brightness_to_pwm(1));
    assert(display_pwm(4, false, false, false, false, 0) == brightness_to_pwm(4));
}
