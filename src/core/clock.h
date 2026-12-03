#pragma once

#include <stddef.h>
#include <stdint.h>
#include <time.h>

namespace Clock {

bool begin();
bool isLiveMode();
bool getLocalTime(struct tm& value);
bool hasRtc();

uint8_t timezoneCount();
const char* timezoneName(uint8_t index);
bool setTimezone(uint8_t index);
bool setManual(const char* compactDateTime);
bool startSync();
void update();
bool isSyncing();
const char* syncLabel();
void formatCurrent(char* out, size_t size);

}  // namespace Clock
