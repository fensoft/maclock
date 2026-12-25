#include "runtime_metrics.h"
#include "weather_service.h"

#include <Arduino.h>
#include <string.h>

// Under -ffast-math the compiler can fold isnan/isfinite to constants.
static bool finite_reading(float value)
{
    uint32_t bits;
    static_assert(sizeof(bits) == sizeof(value), "Expected binary32");
    memcpy(&bits, &value, sizeof(bits));
    const volatile uint32_t raw = bits;
    return (raw & 0x7f800000u) != 0x7f800000u;
}

void WeatherService::begin()
{
    phase_ = Conversion::Idle;
    started_ = false;
    sample_ = {};
    type_ = WeatherSensorType::None;
    address_ = 0;
    static constexpr uint8_t bmp_addresses[] = {
        BMP5XX_ALTERNATIVE_ADDRESS, 0x50};
    for (const uint8_t candidate : bmp_addresses)
    {
        if (bmp_.begin(candidate, &bus_.wire()))
        {
            type_ = WeatherSensorType::Bmp5xx;
            address_ = candidate;
            bmp_.setTemperatureOversampling(
                BMP5XX_OVERSAMPLING_16X);
            bmp_.setPressureOversampling(
                BMP5XX_OVERSAMPLING_16X);
            bmp_.setIIRFilterCoeff(
                BMP5XX_IIR_FILTER_COEFF_127);
            bmp_.setOutputDataRate(BMP5XX_ODR_120_HZ);
            bmp_.setPowerMode(BMP5XX_POWERMODE_NORMAL);
            bmp_.enablePressure(true);
            Serial.printf(
                "BMP5xx detected at 0x%02X\n", candidate);
            return;
        }
    }

    if (htu2x_.begin(&bus_.wire()))
    {
        type_ = WeatherSensorType::Htu2x;
        address_ = HTU21DF_I2CADDR;
        Serial.println("HTU2x detected at 0x40");
        return;
    }
    Serial.println("No weather sensor detected");
}

#ifndef MACLOCK_LOCAL
namespace
{
// HTU21D no-hold commands release the shared bus during conversion.
bool requestConversion(TwoWire &wire, uint8_t command)
{
    wire.beginTransmission(HTU21DF_I2CADDR);
    const bool sent = wire.write(command) == 1;
    return wire.endTransmission() == 0 && sent;
}

bool readConversion(TwoWire &wire, bool humidity, uint16_t &raw)
{
    if (wire.requestFrom(uint8_t(HTU21DF_I2CADDR), uint8_t(3)) != 3)
        return false;
    uint8_t crc = 0;
    raw = 0;
    for (unsigned i = 0; i < 2; ++i)
    {
        const int byte = wire.read();
        if (byte < 0) return false;
        raw = (raw << 8) | byte;
        crc ^= byte;
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc << 1) ^ ((crc & 0x80) ? 0x31 : 0);
    }
    const bool valid = wire.read() == crc && bool(raw & 2) == humidity;
    raw &= 0xfffc;
    return valid;
}
}
#endif

void WeatherService::poll(uint32_t now)
{
    if (type_ == WeatherSensorType::None) return;
    if (phase_ == Conversion::Idle)
    {
        if (started_ && now - started_ms_ < 1000) return;
        started_ = true;
        started_ms_ = now;
    }
    else if (now - phase_ms_ < 55)
        return;

    runtime_metrics::Scope profile(runtime_metrics::Metric::I2c);
    WeatherReading reading;
    if (type_ == WeatherSensorType::Bmp5xx)
    {
        // BMP runs continuously; performReading only fetches the last pair.
        if (bmp_.performReading() && finite_reading(bmp_.temperature) &&
            finite_reading(bmp_.pressure))
        {
            reading.valid = true;
            reading.temperature = bmp_.temperature;
            reading.gauge_value = bmp_.pressure;
            reading.gauge_min = 980.0f;
            reading.gauge_max = 1040.0f;
            reading.condition = bmp_.pressure < 1000.0f ? WeatherCondition::Rainy :
                bmp_.pressure < 1020.0f ? WeatherCondition::Cloudy : WeatherCondition::Sunny;
        }
        sample_ = reading;
        return;
    }

#ifdef MACLOCK_LOCAL
    temperature_ = htu2x_.readTemperature();
    const float humidity = htu2x_.readHumidity();
#else
    auto &wire = bus_.wire();
    const auto previous = phase_;
    phase_ = Conversion::Idle;
    phase_ms_ = now;
    if (previous == Conversion::Idle)
    {
        if (requestConversion(wire, 0xF3)) phase_ = Conversion::Temperature;
        else sample_ = {};
        return;
    }
    uint16_t raw;
    if (!readConversion(wire, previous == Conversion::Humidity, raw))
    {
        sample_ = {};
        return;
    }
    if (previous == Conversion::Temperature)
    {
        temperature_ = raw * (175.72f / 65536.0f) - 46.85f;
        if (requestConversion(wire, 0xF5)) phase_ = Conversion::Humidity;
        else sample_ = {};
        return;
    }
    const float humidity = raw * (125.0f / 65536.0f) - 6.0f;
#endif
    if (finite_reading(temperature_) && finite_reading(humidity))
    {
        reading.valid = true;
        reading.temperature = temperature_;
        reading.gauge_value = humidity;
        reading.gauge_max = 100.0f;
        reading.condition = humidity >= 70.0f ? WeatherCondition::Rainy :
            humidity >= 40.0f ? WeatherCondition::Cloudy : WeatherCondition::Sunny;
    }
    sample_ = reading;
}

WeatherSensorType WeatherService::type() const
{
    return type_;
}

uint8_t WeatherService::address() const
{
    return address_;
}
