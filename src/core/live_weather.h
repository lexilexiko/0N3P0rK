#pragma once
#include <stdint.h>

// Live weather data received from Open-Meteo (or other provider).
// Set by WeatherFetch::update(), read by Weather::update() to bias the scene.
namespace LiveWeather {
    static const uint8_t SOLAR_DAY_COUNT = 3;
    struct SolarDay {
        int64_t sunrise;
        int64_t sunset;
    };

    extern bool enabled;      // true = real weather active, false = game cycle
    extern bool valid;        // true = at least one successful fetch
    extern bool southern;     // lat < 0 → southern hemisphere (flip seasons)
    extern int  code;         // WMO weather code (0=clear, 1-3=cloudy, 51+=rain, 71+=snow, 95+=storm)
    extern float temperature; // degrees C
    extern bool solarValid;
    extern SolarDay solarDays[SOLAR_DAY_COUNT]; // yesterday, today, tomorrow (UTC epochs)
}
