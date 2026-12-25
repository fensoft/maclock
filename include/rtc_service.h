#pragma once

#include <RTClib.h>

#include "i2c_bus.h"

class RtcService
{
public:
    enum class Type : uint8_t
    {
        None,
        Ds1307,
        Ds3231
    };

    explicit RtcService(I2cBus &bus) : bus_(bus) {}

    bool begin();
    DateTime now();
    enum class Source : uint8_t { Unsynchronized, Hardware, Software };
    Source source() const { return source_; }
    bool valid() const { return source_ != Source::Unsynchronized; }
    uint32_t ageSeconds() const;
    Source adjust(const DateTime &date_time);
    bool formatHealth(char *text, size_t text_size);

    Type type() const;
    bool available() const;
    const char *name() const;

private:
    bool probeDs1307(bool &is_ds1307);
    Source source_ = Source::Unsynchronized;
    DateTime cached_sample_{2000, 1, 1};
    uint32_t base_ms_ = 0;
    uint32_t software_epoch_ = 0;
    uint32_t software_age_ = 0;

    I2cBus &bus_;
    RTC_DS1307 ds1307_;
    RTC_DS3231 ds3231_;
    Type type_ = Type::None;
};
