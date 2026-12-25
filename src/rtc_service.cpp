#include "runtime_metrics.h"
#include "rtc_service.h"

#include <Arduino.h>

#include "localization.h"

namespace
{
constexpr uint8_t kRtcAddress = 0x68;
constexpr uint8_t kDs3231ControlRegister = 0x0E;
constexpr uint8_t kDs3231ConvertTemperature = 0x20;
}

bool RtcService::probeDs1307(bool &is_ds1307)
{
    uint8_t original = 0;
    if (!bus_.readRegister(
            kRtcAddress, kDs3231ControlRegister, original))
        return false;
    if (!bus_.writeRegister(
            kRtcAddress,
            kDs3231ControlRegister,
            original | kDs3231ConvertTemperature))
    {
        return false;
    }
    delay(250);

    uint8_t after = 0;
    if (!bus_.readRegister(
            kRtcAddress, kDs3231ControlRegister, after))
    {
        bus_.writeRegister(kRtcAddress, kDs3231ControlRegister, original);
        return false;
    }

    is_ds1307 =
        (after & kDs3231ConvertTemperature) != 0;
    return bus_.writeRegister(
        kRtcAddress, kDs3231ControlRegister,
        is_ds1307
            ? original
            : (original & ~kDs3231ConvertTemperature));
}

bool RtcService::begin()
{
    type_ = Type::None;
    source_ = Source::Unsynchronized;
    if (!bus_.present(kRtcAddress))
    {
        Serial.println("No RTC detected at 0x68");
        return false;
    }

    bool is_ds1307 = false;
    if (!probeDs1307(is_ds1307))
        return false;
    if (is_ds1307 && ds1307_.begin(&bus_.wire()))
    {
        type_ = Type::Ds1307;
        Serial.println("DS1307 detected at 0x68");
        return true;
    }

    if (!is_ds1307 && ds3231_.begin(&bus_.wire()))
    {
        type_ = Type::Ds3231;
        Serial.println("DS3231 detected at 0x68");
        return true;
    }

    Serial.println("RTC at 0x68 is unsupported");
    return false;
}

uint32_t RtcService::ageSeconds() const
{
    if (!valid())
        return UINT32_MAX;
    return software_age_ + (millis() - base_ms_) / 1000;
}

DateTime RtcService::now()
{
    const uint32_t tick = millis();
    // A valid sample is shared by the hands, alarms and night schedule.
    // begin() and adjust() clear source_ before probing or verifying a write.
    if (source_ == Source::Hardware && tick - base_ms_ < 200)
        return cached_sample_;
    if (source_ == Source::Software)
    {
        // Accumulate whole seconds and retain the fraction across millis wrap.
        const uint32_t elapsed = (tick - base_ms_) / 1000;
        base_ms_ += elapsed * 1000;
        software_age_ += elapsed;
        software_epoch_ += elapsed;
        return DateTime(software_epoch_);
    }
    runtime_metrics::Scope profile(runtime_metrics::Metric::I2c);
    source_ = Source::Unsynchronized;
    if ((type_ == Type::Ds1307 && ds1307_.isrunning()) ||
        (type_ == Type::Ds3231 && !ds3231_.lostPower()))
    {
        const DateTime sample = type_ == Type::Ds1307 ? ds1307_.now() : ds3231_.now();
        if (sample.isValid())
        {
            if (sample.year() < 2024)
                return sample; // Editable, but never schedule against an unset RTC.
            cached_sample_ = sample;
            source_ = Source::Hardware;
            base_ms_ = tick;
            software_age_ = 0;
            return sample;
        }
    }
    return DateTime(2000, 1, 1, 0, 0, 0);
}

RtcService::Source RtcService::adjust(const DateTime &date_time)
{
    if (!date_time.isValid())
        return Source::Unsynchronized;
    source_ = Source::Unsynchronized;
    if (type_ == Type::Ds1307)
        ds1307_.adjust(date_time);
    else if (type_ == Type::Ds3231)
        ds3231_.adjust(date_time);
    if (date_time.year() < 2024)
        return source_;
    const DateTime readback = now();
    if (valid() && readback.unixtime() - date_time.unixtime() <= 1)
        return source_;

    software_epoch_ = date_time.unixtime();
    software_age_ = 0;
    base_ms_ = millis();
    source_ = Source::Software;
    return source_;
}

bool RtcService::formatHealth(char *text, size_t text_size)
{
    if (!text || text_size == 0)
        return false;
    if (source_ == Source::Software)
    {
        snprintf(text, text_size, tr("Software clock: %lus"), (unsigned long)ageSeconds());
        return false;
    }
    if (type_ == Type::None)
    {
        snprintf(text, text_size, "%s", tr("RTC: not detected"));
        return false;
    }
    if (type_ == Type::Ds1307 && !ds1307_.isrunning())
    {
        snprintf(text, text_size, "%s",
                 tr("RTC: DS1307 stopped - check battery"));
        return false;
    }
    if (type_ == Type::Ds3231 && ds3231_.lostPower())
    {
        snprintf(text, text_size, "%s",
                 tr("RTC: DS3231 lost power - check battery"));
        return false;
    }

    const DateTime current = now();
    if (!current.isValid())
    {
        snprintf(text, text_size, "%s", tr("RTC: invalid date"));
        return false;
    }
    if (current.year() < 2024)
    {
        snprintf(text, text_size, tr("RTC: date not set (%04d)"),
                 current.year());
        return false;
    }
    snprintf(text, text_size, tr("RTC: %s OK"), name());
    return true;
}

RtcService::Type RtcService::type() const
{
    return type_;
}

bool RtcService::available() const
{
    return type_ != Type::None;
}

const char *RtcService::name() const
{
    switch (type_)
    {
    case Type::Ds1307:
        return "DS1307";
    case Type::Ds3231:
        return "DS3231";
    default:
        return "none";
    }
}
