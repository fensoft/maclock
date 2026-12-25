#include "touch.h"
#include "weather_service.h"
#include <EEPROM.h>
#include <cassert>

uint32_t micros() { return 0; }
TwoWire Wire;
EEPROMClass EEPROM;
HardwareSerial Serial;
void HardwareSerial::print(const char *) {}
void HardwareSerial::println(const char *) {}
int HardwareSerial::printf(const char *, ...) { return 0; }
void pinMode(int, int) {}
void digitalWrite(int, int) {}
void delay(uint32_t) {}
long map(long v, long lo, long hi, long a, long b)
{
    return a + (v - lo) * (b - a) / (hi - lo);
}

static uint8_t reg, status = 1, bytes = 4, pos, nack, statusBytes = 1;
static uint8_t point[4];
bool TwoWire::begin(int, int) { return true; }
void TwoWire::beginTransmission(uint8_t) {}
size_t TwoWire::write(uint8_t v) { reg = v; return 1; }
uint8_t TwoWire::endTransmission(bool) { return nack; }
size_t TwoWire::requestFrom(uint8_t, uint8_t)
{
    pos = 0;
    return reg == FT6336_TD_STATUS ? statusBytes : bytes;
}
int TwoWire::read() { return reg == FT6336_TD_STATUS ? status : point[pos++]; }

static uint8_t storage[32];
static bool writable = true;
bool EEPROMClass::begin(size_t) { return true; }
bool EEPROMClass::commit() { return writable; }
void EEPROMClass::readBlock(int, void *v, size_t n) const { memcpy(v, storage, n); }
void EEPROMClass::writeBlock(int, const void *v, size_t n) { memcpy(storage, v, n); }

static int bmp;
static float value;
TwoWire &I2cBus::wire() { return Wire; }
bool Adafruit_BMP5xx::begin(uint8_t a, TwoWire *) { return a == bmp; }
bool Adafruit_BMP5xx::performReading() { pressure = value; return true; }
void Adafruit_BMP5xx::setTemperatureOversampling(int) {}
void Adafruit_BMP5xx::setPressureOversampling(int) {}
void Adafruit_BMP5xx::setIIRFilterCoeff(int) {}
void Adafruit_BMP5xx::setOutputDataRate(int) {}
void Adafruit_BMP5xx::setPowerMode(int) {}
void Adafruit_BMP5xx::enablePressure(bool) {}
bool Adafruit_HTU21DF::begin(TwoWire *) { return true; }
float Adafruit_HTU21DF::readTemperature() { return 20; }
float Adafruit_HTU21DF::readHumidity() { return value; }

int main()
{
    touch_set_available(false);
    touch_init(304, 224, ROTATION_NORMAL);
    assert(!touch_touched());
    touch_set_available(true);
    touch_eeprom_begin();
    assert(touch_restore_calibration({true, 0, 200, 0, 200}));
    writable = false;
    assert(!touch_restore_calibration({true, 10, 220, 10, 220}));
    assert(touch_calibration().max_x == 200);
    assert(!touch_restore_calibration({}));
    assert(touch_calibration().max_y == 200);
    writable = true;
    assert(!touch_restore_calibration({true, 10, 11, 10, 220}));
    nack = 1;
    assert(!touch_touched());
    nack = 0;
    statusBytes = 0;
    assert(!touch_touched());
    statusBytes = 1;
    for (bytes = 0; bytes < 4; ++bytes)
        assert(!touch_touched() && !touch_consume_press_edge());
    for (int corner = 0; corner < 4; ++corner)
    {
        point[1] = corner & 1 ? 200 : 0;
        point[3] = corner & 2 ? 200 : 0;
        status = 1;
        assert(touch_touched() && touch_consume_press_edge());
        assert(touch_last_x == (corner & 1 ? 303 : 0));
        assert(touch_last_y == (corner & 2 ? 223 : 0));
        nack = 1;
        assert(touch_touched() && !touch_consume_press_edge());
        nack = status = 0;
        assert(!touch_touched());
    }
    I2cBus bus;
    WeatherService sensor(bus);
    for (int address : {0x47, 0x50, 0x40})
    {
        bmp = address;
        sensor.begin();
        assert(sensor.address() == address);
        value = NAN;
        assert(!sensor.read().valid);
        value = INFINITY;
        assert(!sensor.read().valid);
        value = address == 0x40 ? 65 : 1000;
        assert(sensor.read().valid);
    }
}
