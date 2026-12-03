#include "clock.h"

#include "config.h"
#include "../cap/sniffer.h"
#include "../net/ap_sta.h"
#include "../modes/fmradio.h"
#include "../sync/pwncrack.h"
#include "../sync/wpasec.h"
#include "../ui/display.h"

#include <M5Cardputer.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <sys/time.h>
#include <atomic>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace Clock {
namespace {

struct Timezone {
    const char* name;
    const char* posix;
};

static const Timezone TIMEZONES[CLOCK_TIMEZONE_COUNT] = {
    {"UTC", "UTC0"},
    {"LONDON", "GMT0BST,M3.5.0/1,M10.5.0/2"},
    {"BERLIN", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"MOSCOW", "MSK-3"},
    {"NEW YORK", "EST5EDT,M3.2.0,M11.1.0"},
    {"CHICAGO", "CST6CDT,M3.2.0,M11.1.0"},
    {"DENVER", "MST7MDT,M3.2.0,M11.1.0"},
    {"LOS ANGELES", "PST8PDT,M3.2.0,M11.1.0"},
    {"DUBAI", "GST-4"},
    {"KOLKATA", "IST-5:30"},
    {"BANGKOK", "ICT-7"},
    {"SHANGHAI", "CST-8"},
    {"TOKYO", "JST-9"},
    {"SYDNEY", "AEST-10AEDT,M10.1.0,M4.1.0/3"},
    {"AUCKLAND", "NZST-12NZDT,M9.5.0,M4.1.0/3"}
};

static constexpr time_t MIN_VALID_EPOCH = 1700000000;
static constexpr uint32_t NTP_EPOCH_DELTA = 2208988800UL;
static constexpr uint16_t NTP_LOCAL_PORT = 2390;

enum SyncState : uint8_t {
    SYNC_IDLE,
    SYNC_CONNECTING,
    SYNC_QUERYING,
    SYNC_APPLY_PENDING,
    SYNC_SAVED,
    SYNC_VOLATILE,
    SYNC_NO_WIFI,
    SYNC_WIFI_FAILED,
    SYNC_NTP_FAILED,
    SYNC_BUSY,
    SYNC_TASK_FAILED,
    SYNC_SET_FAILED
};

static std::atomic<uint8_t> s_syncState{SYNC_IDLE};
static std::atomic<uint32_t> s_pendingEpoch{0};
static bool s_timeValid = false;

static bool applyTimezoneEnvironment(uint8_t index) {
    if (index >= CLOCK_TIMEZONE_COUNT) return false;
    if (setenv("TZ", TIMEZONES[index].posix, 1) != 0) return false;
    tzset();
    return true;
}

static bool isValidDateTime(const struct tm& value) {
    return value.tm_year + 1900 >= 2024 &&
           value.tm_year + 1900 <= 2099 &&
           value.tm_mon >= 0 && value.tm_mon < 12 &&
           value.tm_mday >= 1 && value.tm_mday <= 31 &&
           value.tm_hour >= 0 && value.tm_hour <= 23 &&
           value.tm_min >= 0 && value.tm_min <= 59 &&
           value.tm_sec >= 0 && value.tm_sec <= 60;
}

static bool readRtcLocal(struct tm& value) {
    if (!M5.Rtc.isEnabled() || M5.Rtc.getVoltLow()) return false;
    const auto dt = M5.Rtc.getDateTime();
    value = {};
    value.tm_year = dt.date.year - 1900;
    value.tm_mon = dt.date.month - 1;
    value.tm_mday = dt.date.date;
    value.tm_hour = dt.time.hours;
    value.tm_min = dt.time.minutes;
    value.tm_sec = dt.time.seconds;
    value.tm_isdst = -1;
    return isValidDateTime(value);
}

static bool setSystemEpoch(time_t epoch, bool writeRtc) {
    if (epoch < MIN_VALID_EPOCH) return false;
    timeval tv{};
    tv.tv_sec = epoch;
    if (settimeofday(&tv, nullptr) != 0) return false;

    struct tm local{};
    if (!localtime_r(&epoch, &local)) return false;
    if (writeRtc && M5.Rtc.isEnabled()) {
        M5.Rtc.setDateTime(&local);
    }
    s_timeValid = true;
    return true;
}

static bool parseManual(const char* text, time_t& epoch) {
    if (!text || strlen(text) != 12) return false;
    for (size_t i = 0; i < 12; ++i) {
        if (text[i] < '0' || text[i] > '9') return false;
    }

    auto digits = [text](size_t at, size_t count) -> int {
        int value = 0;
        for (size_t i = 0; i < count; ++i)
            value = value * 10 + (text[at + i] - '0');
        return value;
    };

    struct tm input{};
    input.tm_year = digits(0, 4) - 1900;
    input.tm_mon = digits(4, 2) - 1;
    input.tm_mday = digits(6, 2);
    input.tm_hour = digits(8, 2);
    input.tm_min = digits(10, 2);
    input.tm_sec = 0;
    input.tm_isdst = -1;
    if (!isValidDateTime(input)) return false;

    struct tm expected = input;
    epoch = mktime(&input);
    if (epoch < MIN_VALID_EPOCH) return false;
    struct tm normalized{};
    if (!localtime_r(&epoch, &normalized)) return false;
    return normalized.tm_year == expected.tm_year &&
           normalized.tm_mon == expected.tm_mon &&
           normalized.tm_mday == expected.tm_mday &&
           normalized.tm_hour == expected.tm_hour &&
           normalized.tm_min == expected.tm_min;
}

static bool queryNtp(time_t& epoch) {
    static const char* const servers[] = {
        "pool.ntp.org",
        "time.google.com"
    };

    WiFiUDP udp;
    if (!udp.begin(NTP_LOCAL_PORT)) return false;

    bool received = false;
    for (size_t serverIndex = 0;
         serverIndex < sizeof(servers) / sizeof(servers[0]) && !received;
         ++serverIndex) {
        IPAddress address;
        if (!WiFi.hostByName(servers[serverIndex], address) ||
            address == IPAddress()) {
            continue;
        }

        uint8_t packet[48] = {};
        packet[0] = 0x23;
        if (!udp.beginPacket(address, 123)) continue;
        if (udp.write(packet, sizeof(packet)) != sizeof(packet) ||
            !udp.endPacket()) {
            continue;
        }

        const uint32_t deadline = millis() + 5000;
        while ((int32_t)(deadline - millis()) > 0) {
            const int packetSize = udp.parsePacket();
            if (packetSize >= (int)sizeof(packet)) {
                if (udp.read(packet, sizeof(packet)) != (int)sizeof(packet))
                    break;
                const uint32_t ntpSeconds =
                    ((uint32_t)packet[40] << 24) |
                    ((uint32_t)packet[41] << 16) |
                    ((uint32_t)packet[42] << 8) |
                    (uint32_t)packet[43];
                if (ntpSeconds > NTP_EPOCH_DELTA) {
                    epoch = (time_t)(ntpSeconds - NTP_EPOCH_DELTA);
                    received = epoch >= MIN_VALID_EPOCH;
                }
                break;
            }
            vTaskDelay(pdMS_TO_TICKS(20));
        }
    }

    udp.stop();
    return received;
}

static void restoreNetwork(Net::Mode originalMode, bool changedNetwork) {
    if (!changedNetwork) return;
    Net::leaveHome();
    if (originalMode == Net::Mode::AP || originalMode == Net::Mode::APSTA) {
        if (!Net::setMode(originalMode))
            Serial.println("[CLOCK] failed to restore previous WiFi mode");
    }
}

static void syncWorker(void*) {
    const Net::Mode originalMode = Net::cfg().mode;
    const bool wasConnected = Net::staLinked();
    bool joinedForSync = false;

    if (!wasConnected) {
        joinedForSync = true;
        if (!Net::joinHome(22000)) {
            restoreNetwork(originalMode, joinedForSync);
            s_syncState.store(SYNC_WIFI_FAILED);
            vTaskDelete(nullptr);
            return;
        }
    }

    s_syncState.store(SYNC_QUERYING);
    time_t epoch = 0;
    const bool received = queryNtp(epoch);
    restoreNetwork(originalMode, joinedForSync);

    if (!received) {
        s_syncState.store(SYNC_NTP_FAILED);
        vTaskDelete(nullptr);
        return;
    }

    s_pendingEpoch.store((uint32_t)epoch);
    s_syncState.store(SYNC_APPLY_PENDING);
    vTaskDelete(nullptr);
}

}  // namespace

bool begin() {
    ClockConfig& config = Config::clock();
    if (config.timezone >= CLOCK_TIMEZONE_COUNT) config.timezone = 3;
    if (!applyTimezoneEnvironment(config.timezone)) return false;

    struct tm rtcTime{};
    if (readRtcLocal(rtcTime)) {
        rtcTime.tm_isdst = -1;
        time_t epoch = mktime(&rtcTime);
        s_timeValid = epoch >= MIN_VALID_EPOCH && setSystemEpoch(epoch, false);
    } else {
        const time_t systemEpoch = time(nullptr);
        s_timeValid = systemEpoch >= MIN_VALID_EPOCH;
    }
    return true;
}

bool isLiveMode() {
    return Config::clock().live;
}

bool getLocalTime(struct tm& value) {
    if (!s_timeValid) return false;
    const time_t now = time(nullptr);
    return now >= MIN_VALID_EPOCH && localtime_r(&now, &value) != nullptr;
}

bool hasRtc() {
    return M5.Rtc.isEnabled() && !M5.Rtc.getVoltLow();
}

uint8_t timezoneCount() {
    return CLOCK_TIMEZONE_COUNT;
}

const char* timezoneName(uint8_t index) {
    if (index >= CLOCK_TIMEZONE_COUNT) return "UTC";
    return TIMEZONES[index].name;
}

bool setTimezone(uint8_t index) {
    if (index >= CLOCK_TIMEZONE_COUNT ||
        s_syncState.load() == SYNC_CONNECTING ||
        s_syncState.load() == SYNC_QUERYING ||
        s_syncState.load() == SYNC_APPLY_PENDING) {
        return false;
    }
    const uint8_t previousTimezone = Config::clock().timezone;
    const time_t epoch = time(nullptr);
    if (!applyTimezoneEnvironment(index)) return false;

    Config::clock().timezone = index;
    if (!Config::saveClock()) {
        Config::clock().timezone = previousTimezone;
        if (!applyTimezoneEnvironment(previousTimezone))
            Serial.println("[CLOCK] failed to restore previous timezone");
        return false;
    }

    struct tm local{};
    if (epoch >= MIN_VALID_EPOCH && localtime_r(&epoch, &local) &&
        M5.Rtc.isEnabled()) {
        M5.Rtc.setDateTime(&local);
    }
    return true;
}

bool setManual(const char* compactDateTime) {
    if (isSyncing()) return false;
    time_t epoch = 0;
    if (!parseManual(compactDateTime, epoch)) return false;
    return setSystemEpoch(epoch, true);
}

bool startSync() {
    const uint8_t state = s_syncState.load();
    if (state == SYNC_CONNECTING || state == SYNC_QUERYING ||
        state == SYNC_APPLY_PENDING) {
        return false;
    }
    if (Cap::isRunning() || FmRadioMode::isBusy() ||
        WPASec::isBusy() || Pwncrack::isBusy()) {
        s_syncState.store(SYNC_BUSY);
        return false;
    }
    if (!Net::staLinked() && !Net::hasStaCreds()) {
        s_syncState.store(SYNC_NO_WIFI);
        return false;
    }

    s_syncState.store(SYNC_CONNECTING);
    if (xTaskCreate(syncWorker, "clock_ntp", 4096, nullptr, 1, nullptr) != pdPASS) {
        s_syncState.store(SYNC_TASK_FAILED);
        return false;
    }
    return true;
}

void update() {
    if (s_syncState.load() != SYNC_APPLY_PENDING) return;

    const time_t epoch = (time_t)s_pendingEpoch.load();
    if (!setSystemEpoch(epoch, true)) {
        s_syncState.store(SYNC_SET_FAILED);
        Display::showToast("TIME SET FAILED", 1200);
        return;
    }

    if (hasRtc()) {
        s_syncState.store(SYNC_SAVED);
        Display::showToast("TIME SYNCED", 1000);
    } else {
        s_syncState.store(SYNC_VOLATILE);
        Display::showToast("NO RTC BACKUP", 1400);
    }
}

bool isSyncing() {
    const uint8_t state = s_syncState.load();
    return state == SYNC_CONNECTING || state == SYNC_QUERYING ||
           state == SYNC_APPLY_PENDING;
}

const char* syncLabel() {
    switch (s_syncState.load()) {
        case SYNC_CONNECTING: return "CONNECTING";
        case SYNC_QUERYING: return "CHECKING";
        case SYNC_APPLY_PENDING: return "SAVING";
        case SYNC_SAVED: return "SYNCED";
        case SYNC_VOLATILE: return "NO RTC";
        case SYNC_NO_WIFI: return "SET WIFI";
        case SYNC_WIFI_FAILED: return "WIFI FAIL";
        case SYNC_NTP_FAILED: return "NTP FAIL";
        case SYNC_BUSY: return "STOP RADIO";
        case SYNC_TASK_FAILED: return "NO MEMORY";
        case SYNC_SET_FAILED: return "SET FAIL";
        case SYNC_IDLE:
        default: return "PRESS ENTER";
    }
}

void formatCurrent(char* out, size_t size) {
    if (!out || !size) return;
    struct tm local{};
    if (!getLocalTime(local)) {
        snprintf(out, size, "NOT SET");
        return;
    }
    snprintf(out, size, "%02d:%02d", local.tm_hour, local.tm_min);
}

}  // namespace Clock
