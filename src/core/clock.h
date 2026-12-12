#pragma once

#include <stddef.h>
#include <stdint.h>
#include <time.h>

namespace Clock {

enum class ManualSetResult : uint8_t {
    OK,
    BUSY,
    INVALID_INPUT,
    APPLY_FAILED,
    SAVE_FAILED
};

bool begin();
bool isLiveMode();
bool getLocalTime(struct tm& value);
bool getEpoch(time_t& value);
bool hasRtc();

ManualSetResult setManual(const char* compactDateTime);
bool startSync();
bool cancelSync();
void update();
bool isSyncing();
const char* syncLabel();
void formatCurrent(char* out, size_t size);

}  // namespace Clock
