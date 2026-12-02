#pragma once

#include <Arduino.h>

namespace LiveWeather {

bool begin();
bool enabled();
bool setEnabled(bool value);
const char* city();
bool setCity(const char* value);
const char* summary();
bool refreshNow(char* message, size_t messageSize);

}  // namespace LiveWeather
