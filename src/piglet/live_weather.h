#pragma once

#include <Arduino.h>

namespace LiveWeather {

bool begin();
void tick();
bool enabled();
bool setEnabled(bool value);
uint16_t refreshIntervalMinutes();
bool setRefreshIntervalMinutes(uint16_t minutes);
const char* city();
bool setCity(const char* value);
const char* summary();
bool refreshNow(char* message, size_t messageSize);

}  // namespace LiveWeather
