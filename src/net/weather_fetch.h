#pragma once
// WeatherFetch - real weather from Open-Meteo (free, no API key).
// City search uses the Open-Meteo geocoding API.
// begin() once at boot, update() every frame; results land in LiveWeather::.
// Implementation lives in weather_fetch.cpp so all files share one state.
#include <Arduino.h>

namespace WeatherFetch {

struct Place {
    String name, region, zone;
    float lat = 0, lon = 0;
};

extern Place  saved;            // chosen city
extern Place  results[3];       // last search results
extern int    resultCount;
extern bool   choosing;         // result list is visible
extern bool   searched;
extern String query;            // text typed in METEO page
extern String status;           // last search status line

void   begin();
void   update();
void   search();
void   choose(int i);
void   clearCity();
bool   setEnabled(bool enabled);
void   requestRefresh();
int    intervalMin();            // update period in minutes (user setting)
void   setIntervalMin(int minutes);
String weatherLabel();          // status text for the METEO page

}  // namespace WeatherFetch
