#include "touch.h"
#include <EEPROM.h>

int touch_last_x = 0;
int touch_last_y = 0;

static unsigned short int width = 0;
static unsigned short int height = 0;
static unsigned short int rotation = 0;
static unsigned short int min_x = 0;
static unsigned short int max_x = 0;
static unsigned short int min_y = 0;
static unsigned short int max_y = 0;
static uint8_t missed_samples = 0;
static bool last_touched = false;
static bool press_edge = false;
static bool available = true;

static FT6336 ts = FT6336(
    I2C_SDA,
    I2C_SCL,
    TOUCH_FT6336_INT,
    TOUCH_FT6336_RST,
    max(TOUCH_MAP_X1, TOUCH_MAP_X2),
    max(TOUCH_MAP_Y1, TOUCH_MAP_Y2));

// Version 2 stores bounds extrapolated to the physical screen edges.
static const uint32_t kCalibMagic = 0x544F5532; // 'TOU2'

struct TouchCalibData
{
    uint32_t magic;
    uint16_t minx;
    uint16_t maxx;
    uint16_t miny;
    uint16_t maxy;
};

static void touch_reset_calibration()
{
    switch (rotation)
    {
    case ROTATION_NORMAL:
    case ROTATION_INVERTED:
        min_x = TOUCH_MAP_X1;
        max_x = TOUCH_MAP_X2;
        min_y = TOUCH_MAP_Y1;
        max_y = TOUCH_MAP_Y2;
        break;
    case ROTATION_LEFT:
    case ROTATION_RIGHT:
        min_x = TOUCH_MAP_Y1;
        max_x = TOUCH_MAP_Y2;
        min_y = TOUCH_MAP_X1;
        max_y = TOUCH_MAP_X2;
        break;
    default:
        break;
    }
}

void touch_init(unsigned short int w, unsigned short int h, unsigned char r)
{
    width = w;
    height = h;
    rotation = r;
    touch_reset_calibration();
    if (available)
    {
        ts.begin();
        ts.setRotation(r);
    }
}

void touch_set_available(bool value)
{
    available = value;
    missed_samples = 0;
    last_touched = false;
    press_edge = false;
}

bool touch_available(void)
{
    return available;
}

bool touch_touched(void)
{
    if (!available)
        return false;
    if (!ts.read())
    {
        // Bridge transient bus failures without generating another press.
        if (missed_samples < 2)
        {
            ++missed_samples;
            return last_touched;
        }
        last_touched = false;
        return false;
    }
    missed_samples = 0;
    if (ts.isTouched)
    {
        if (!last_touched)
            press_edge = true;
        last_touched = true;
        touch_last_x = constrain(
            map(ts.points[0].x, min_x, max_x, 0, width - 1),
            0, width - 1);
        touch_last_y = constrain(
            map(ts.points[0].y, min_y, max_y, 0, height - 1),
            0, height - 1);
        return true;
    }
    else
    {
        last_touched = false;
        return false;
    }
}

bool touch_consume_press_edge(void)
{
    const bool pressed = press_edge;
    press_edge = false;
    return pressed;
}

bool touch_read_raw(uint16_t &x, uint16_t &y, bool *complete)
{
    const bool success = available && ts.read();
    if (complete)
        *complete = success;
    if (!success)
        return false;
    if (ts.isTouched)
    {
        x = ts.points[0].x;
        y = ts.points[0].y;
        return true;
    }
    return false;
}

static void touch_set_calibration(uint16_t minx, uint16_t maxx, uint16_t miny, uint16_t maxy)
{
    min_x = minx;
    max_x = maxx;
    min_y = miny;
    max_y = maxy;
}

static bool eeprom_ready = false;

void touch_eeprom_begin()
{
    eeprom_ready = EEPROM.begin(sizeof(TouchCalibData));
}

static bool valid_bounds(const TouchCalibData &data)
{
    // Reject collapsed axes before extrapolating a tap across the screen.
    return data.magic == kCalibMagic &&
           data.maxx - data.minx >= 16 && data.maxy - data.miny >= 16;
}

bool touch_load_calibration()
{
    const auto data = touch_calibration();
    if (!data.valid)
        return false;
    touch_set_calibration(data.min_x, data.max_x, data.min_y, data.max_y);
    return true;
}

TouchCalibration touch_calibration()
{
    TouchCalibration calibration;
    if (!eeprom_ready)
        return calibration;
    TouchCalibData data = {};
    EEPROM.get(0, data);
    calibration.valid = valid_bounds(data);
    if (calibration.valid)
    {
        calibration.min_x = data.minx;
        calibration.max_x = data.maxx;
        calibration.min_y = data.miny;
        calibration.max_y = data.maxy;
    }
    return calibration;
}

bool touch_restore_calibration(
    const TouchCalibration &calibration)
{
    if (!eeprom_ready)
        return false;
    TouchCalibData data = {};
    if (calibration.valid)
    {
        data = {kCalibMagic, calibration.min_x, calibration.max_x,
                calibration.min_y, calibration.max_y};
        if (!valid_bounds(data))
            return false;
    }
    TouchCalibData previous = {};
    EEPROM.get(0, previous);
    EEPROM.put(0, data);
    if (!EEPROM.commit())
    {
        // EEPROM.put mutates the RAM mirror even if flash rejects the write.
        EEPROM.put(0, previous);
        return false;
    }
    if (calibration.valid)
        touch_set_calibration(data.minx, data.maxx, data.miny, data.maxy);
    else
        touch_reset_calibration();
    return true;
}
