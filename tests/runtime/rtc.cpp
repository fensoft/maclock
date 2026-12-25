#include "clock_offset.h"
#include "rtc_service.h"
#include <cassert>
#include <ctime>

static uint32_t ticks, reads;
static bool present, ds1307, halted, fail_readback, reject_write;
static uint8_t control;
static DateTime hardware(2024, 2, 29, 23, 59, 59);
HardwareSerial Serial;
TwoWire Wire;
void HardwareSerial::println(const char *) {}
const char *tr(const char *text) { return text; }
void delay(uint32_t n) { ticks += n; }
uint32_t micros() { return ticks * 1000; }
uint32_t millis() { return ticks; }
bool I2cBus::present(uint8_t) { return ::present; }
TwoWire &I2cBus::wire() { return Wire; }
bool I2cBus::readRegister(uint8_t, uint8_t, uint8_t &v)
{
    v = ds1307 ? control : 0;
    return !fail_readback || !control;
}
bool I2cBus::writeRegister(uint8_t, uint8_t, uint8_t v)
{
    control = v;
    return true;
}
bool RTC_DS1307::begin(TwoWire *) { return true; }
bool RTC_DS3231::begin(TwoWire *) { return true; }
bool RTC_DS1307::isrunning() const { return !halted; }
bool RTC_DS3231::lostPower() const { return halted; }
DateTime RTC_DS1307::now() const { ++reads; return hardware; }
DateTime RTC_DS3231::now() const { ++reads; return hardware; }
void RTC_DS1307::adjust(const DateTime &d) { if (!reject_write) hardware = d; }
void RTC_DS3231::adjust(const DateTime &d) { if (!reject_write) hardware = d; }

DateTime::DateTime(uint16_t y, uint8_t m, uint8_t d, uint8_t h, uint8_t min, uint8_t s)
    : year_(y), month_(m), day_(d), hour_(h), minute_(min), second_(s) {}
DateTime::DateTime(uint32_t epoch)
{
    time_t t = epoch;
    tm d = *gmtime(&t);
    *this = DateTime(d.tm_year + 1900, d.tm_mon + 1, d.tm_mday, d.tm_hour, d.tm_min, d.tm_sec);
}
uint32_t DateTime::unixtime() const
{
    tm t{};
    t.tm_year = year_ - 1900;
    t.tm_mon = month_ - 1;
    t.tm_mday = day_;
    t.tm_hour = hour_;
    t.tm_min = minute_;
    t.tm_sec = second_;
    return timegm(&t);
}
bool DateTime::isValid() const { return DateTime(unixtime()).day() == day_; }

int main()
{
    assert(!clock_offset_fresh(12, 0, 100));
    assert(clock_offset_fresh(12, UINT32_MAX - 20, 100));
    assert(!clock_offset_fresh(80, UINT32_MAX - 20, 100));
    I2cBus bus;
    RtcService clock(bus);
    assert(!clock.begin() && clock.now().year() == 2000 && !clock.valid());
    ticks = UINT32_MAX - 45;
    assert(clock.adjust(hardware) == RtcService::Source::Software);
    ticks += 1000;
    assert(clock.now().month() == 3 && clock.now().day() == 1 && clock.ageSeconds() == 1);
    present = fail_readback = true;
    assert(!clock.begin() && !control && !clock.valid());
    fail_readback = false;
    for (bool variant : {false, true})
    {
        ds1307 = variant;
        halted = true;
        assert(clock.begin());
        assert(clock.now().year() == 2000 && !clock.valid());
        halted = false;
        ticks = UINT32_MAX - 100;
        assert(clock.now().year() == 2024 && clock.valid());
        const uint32_t before = reads;
        for (int frame = 0; frame < 10; ++frame)
        {
            clock.now();
            ticks += 20;
        }
        assert(reads == before);
        clock.now();
        assert(reads == before + 1);
        const DateTime spring(2024, 3, 31, 3, 0);
        const DateTime autumn(2024, 10, 27, 2, 0);
        for (auto d : {spring, autumn, DateTime(autumn.unixtime() - 3600)})
        {
            assert(clock.adjust(d) == RtcService::Source::Hardware);
            assert(clock.now().unixtime() == d.unixtime());
        }
        reject_write = true;
        assert(clock.adjust(spring) == RtcService::Source::Software);
        assert(clock.now().unixtime() == spring.unixtime());
        reject_write = false;
    }
}
