#include "live_weather.h"
namespace LiveWeather {
    bool  enabled     = false;
    bool  valid       = false;
    bool  southern    = false;
    int   code        = 0;
    float temperature = 20.0f;
    bool  solarValid  = false;
    SolarDay solarDays[SOLAR_DAY_COUNT] = {};
}
