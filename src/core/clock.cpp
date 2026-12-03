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
#include <WiFiClient.h>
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

static constexpr time_t MIN_VALID_EPOCH = 1700000000;
static constexpr uint32_t NTP_EPOCH_DELTA = 2208988800UL;
static constexpr uint16_t NTP_LOCAL_PORT = 2390;
static constexpr int16_t MIN_UTC_OFFSET_MINUTES = -12 * 60;
static constexpr int16_t MAX_UTC_OFFSET_MINUTES = 14 * 60;

enum SyncState : uint8_t {
    SYNC_IDLE,
    SYNC_CONNECTING,
    SYNC_LOCATION_QUERYING,
    SYNC_QUERYING,
    SYNC_APPLY_PENDING,
    SYNC_SAVED,
    SYNC_VOLATILE,
    SYNC_NO_WIFI,
    SYNC_WIFI_FAILED,
    SYNC_LOCATION_FAILED,
    SYNC_NTP_FAILED,
    SYNC_BUSY,
    SYNC_TASK_FAILED,
    SYNC_SET_FAILED
};

static std::atomic<uint8_t> s_syncState{SYNC_IDLE};
static std::atomic<uint32_t> s_pendingEpoch{0};
static std::atomic<int16_t> s_pendingOffsetMinutes{0};
static bool s_timeValid = false;

static bool applyTimezoneOffset(int16_t offsetMinutes) {
    if (offsetMinutes < MIN_UTC_OFFSET_MINUTES ||
        offsetMinutes > MAX_UTC_OFFSET_MINUTES) return false;
    const int absoluteMinutes = offsetMinutes < 0
        ? -(int)offsetMinutes : (int)offsetMinutes;
    char posixTimezone[20];
    snprintf(posixTimezone, sizeof(posixTimezone), "UTC%c%d:%02d",
             offsetMinutes >= 0 ? '-' : '+',
             absoluteMinutes / 60, absoluteMinutes % 60);
    if (setenv("TZ", posixTimezone, 1) != 0) return false;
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
    if (!text || strlen(text) != 4) return false;
    for (size_t i = 0; i < 4; ++i) {
        if (text[i] < '0' || text[i] > '9') return false;
    }

    const int hour = (text[0] - '0') * 10 + text[1] - '0';
    const int minute = (text[2] - '0') * 10 + text[3] - '0';
    if (hour > 23 || minute > 59) return false;

    struct tm input{};
    if (!getLocalTime(input) && !readRtcLocal(input)) {
        static const char* const MONTHS = "JanFebMarAprMayJunJulAugSepOctNovDec";
        char monthName[4] = {__DATE__[0], __DATE__[1], __DATE__[2], '\0'};
        const char* month = strstr(MONTHS, monthName);
        if (!month) return false;
        input.tm_year = atoi(__DATE__ + 7) - 1900;
        input.tm_mon = (int)(month - MONTHS) / 3;
        input.tm_mday = atoi(__DATE__ + 4);
    }
    input.tm_hour = hour;
    input.tm_min = minute;
    input.tm_sec = 0;
    input.tm_isdst = -1;
    if (!isValidDateTime(input)) return false;

    epoch = mktime(&input);
    if (epoch < MIN_VALID_EPOCH) return false;
    struct tm normalized{};
    if (!localtime_r(&epoch, &normalized)) return false;
    return normalized.tm_hour == hour && normalized.tm_min == minute;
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

static bool readHttpLine(WiFiClient& client, char* out, size_t capacity) {
    if (!out || capacity < 2) return false;
    size_t length = 0;
    const uint32_t deadline = millis() + 5000;
    while ((int32_t)(deadline - millis()) > 0) {
        while (client.available()) {
            const int c = client.read();
            if (c < 0) break;
            if (c == '\n') {
                out[length] = '\0';
                return true;
            }
            if (c != '\r' && length + 1 < capacity)
                out[length++] = (char)c;
        }
        if (!client.connected() && !client.available()) break;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    out[length] = '\0';
    return false;
}

static bool queryIpTimezoneOffset(int16_t& offsetMinutes) {
    static const char* const host = "ip-api.com";
    IPAddress address;
    if (!WiFi.hostByName(host, address) || address == IPAddress())
        return false;

    WiFiClient client;
    client.setTimeout(5000);
    if (!client.connect(address, 80)) return false;
    client.print(
        "GET /line/?fields=status,offset HTTP/1.1\r\n"
        "Host: ip-api.com\r\n"
        "Connection: close\r\n"
        "User-Agent: 0N3P0rK\r\n\r\n");

    char line[96];
    bool ok = readHttpLine(client, line, sizeof(line)) &&
              strncmp(line, "HTTP/1.", 7) == 0 &&
              strstr(line, " 200 ") != nullptr;
    uint8_t headerLines = 0;
    while (ok && headerLines < 24) {
        if (!readHttpLine(client, line, sizeof(line))) {
            ok = false;
            break;
        }
        ++headerLines;
        if (line[0] == '\0') break;
    }
    if (!ok || line[0] != '\0') {
        client.stop();
        return false;
    }

    char status[24];
    char offsetText[24];
    if (!readHttpLine(client, status, sizeof(status)) ||
        strcmp(status, "success") != 0 ||
        !readHttpLine(client, offsetText, sizeof(offsetText))) {
        client.stop();
        return false;
    }
    client.stop();

    char* end = nullptr;
    const long offsetSeconds = strtol(offsetText, &end, 10);
    if (!end || *end != '\0' || offsetSeconds % 60 != 0)
        return false;
    const long minutes = offsetSeconds / 60;
    if (minutes < MIN_UTC_OFFSET_MINUTES ||
        minutes > MAX_UTC_OFFSET_MINUTES) return false;
    offsetMinutes = (int16_t)minutes;
    return true;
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

    s_syncState.store(SYNC_LOCATION_QUERYING);
    int16_t offsetMinutes = 0;
    if (!queryIpTimezoneOffset(offsetMinutes)) {
        restoreNetwork(originalMode, joinedForSync);
        s_syncState.store(SYNC_LOCATION_FAILED);
        vTaskDelete(nullptr);
        return;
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
    s_pendingOffsetMinutes.store(offsetMinutes);
    s_syncState.store(SYNC_APPLY_PENDING);
    vTaskDelete(nullptr);
}

}  // namespace

bool begin() {
    ClockConfig& config = Config::clock();
    if (config.timezoneOffsetMinutes < MIN_UTC_OFFSET_MINUTES ||
        config.timezoneOffsetMinutes > MAX_UTC_OFFSET_MINUTES)
        config.timezoneOffsetMinutes = 0;
    if (!applyTimezoneOffset(config.timezoneOffsetMinutes)) return false;

    struct tm rtcTime{};
    if (readRtcLocal(rtcTime)) {
        rtcTime.tm_isdst = -1;
        time_t epoch = mktime(&rtcTime);
        s_timeValid = epoch >= MIN_VALID_EPOCH && setSystemEpoch(epoch, false);
    } else {
        const uint32_t savedEpoch = config.savedEpoch;
        if (savedEpoch >= (uint32_t)MIN_VALID_EPOCH) {
            s_timeValid = setSystemEpoch((time_t)savedEpoch, false);
        } else {
            const time_t systemEpoch = time(nullptr);
            s_timeValid = systemEpoch >= MIN_VALID_EPOCH;
        }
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

ManualSetResult setManual(const char* compactDateTime) {
    if (isSyncing()) return ManualSetResult::BUSY;
    time_t epoch = 0;
    if (!parseManual(compactDateTime, epoch))
        return ManualSetResult::INVALID_INPUT;
    if (!setSystemEpoch(epoch, true)) return ManualSetResult::APPLY_FAILED;
    Config::clock().savedEpoch = (uint32_t)epoch;
    if (!Config::saveClock()) {
        Serial.println("[CLOCK] failed to persist manually set time");
        return ManualSetResult::SAVE_FAILED;
    }
    return ManualSetResult::OK;
}

bool startSync() {
    const uint8_t state = s_syncState.load();
    if (state == SYNC_CONNECTING || state == SYNC_LOCATION_QUERYING ||
        state == SYNC_QUERYING ||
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
    if (xTaskCreate(syncWorker, "clock_ntp", 6144, nullptr, 1, nullptr) != pdPASS) {
        s_syncState.store(SYNC_TASK_FAILED);
        return false;
    }
    return true;
}

void update() {
    if (s_syncState.load() != SYNC_APPLY_PENDING) return;

    const time_t epoch = (time_t)s_pendingEpoch.load();
    const int16_t offsetMinutes = s_pendingOffsetMinutes.load();
    const int16_t previousOffsetMinutes = Config::clock().timezoneOffsetMinutes;
    if (!applyTimezoneOffset(offsetMinutes)) {
        s_syncState.store(SYNC_SET_FAILED);
        Display::showToast("TIME ZONE FAILED", 1400);
        return;
    }
    if (!setSystemEpoch(epoch, true)) {
        applyTimezoneOffset(previousOffsetMinutes);
        s_syncState.store(SYNC_SET_FAILED);
        Display::showToast("TIME SET FAILED", 1200);
        return;
    }
    Config::clock().timezoneOffsetMinutes = offsetMinutes;
    Config::clock().savedEpoch = (uint32_t)epoch;
    if (!Config::saveClock()) {
        s_syncState.store(SYNC_SET_FAILED);
        Display::showToast("TIME SAVE FAILED", 1200);
        Serial.println("[CLOCK] failed to persist synchronized time");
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
    return state == SYNC_CONNECTING || state == SYNC_LOCATION_QUERYING ||
           state == SYNC_QUERYING ||
           state == SYNC_APPLY_PENDING;
}

const char* syncLabel() {
    switch (s_syncState.load()) {
        case SYNC_CONNECTING: return "CONNECTING";
        case SYNC_LOCATION_QUERYING: return "LOCATION";
        case SYNC_QUERYING: return "NTP SYNC";
        case SYNC_APPLY_PENDING: return "SAVING";
        case SYNC_SAVED: return "SYNCED";
        case SYNC_VOLATILE: return "NO RTC";
        case SYNC_NO_WIFI: return "SET WIFI";
        case SYNC_WIFI_FAILED: return "WIFI FAIL";
        case SYNC_LOCATION_FAILED: return "LOCATION FAIL";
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
