#pragma once
// Live weather data received from Open-Meteo (or other provider).
// Set by WeatherFetch::update(), read by Weather::update() to bias the scene.
namespace LiveWeather {
    extern bool enabled;      // true = real weather active, false = game cycle
    extern bool valid;        // true = at least one successful fetch
    extern bool southern;     // lat < 0 → southern hemisphere (flip seasons)
    extern int  code;         // WMO weather code (0=clear, 1-3=cloudy, 51+=rain, 71+=snow, 95+=storm)
    extern float temperature; // degrees C
}
