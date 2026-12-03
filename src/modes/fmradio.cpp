#include "fmradio.h"

#include "../audio/sfx.h"
#include "../cap/sniffer.h"
#include "../net/ap_sta.h"
#include "../storage/littlefs_ops.h"
#include "../ui/display.h"
#include "../ui/keys.h"

#include <AudioFileSourceBuffer.h>
#include <AudioFileSourceICYStream.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutput.h>
#include <M5Cardputer.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <atomic>
#include <stdio.h>
#include <string.h>

namespace FmRadioMode {
namespace {

struct Station {
    char name[32];
    char url[192];
};

static constexpr uint8_t MAX_STATIONS = 12;
static constexpr size_t PCM_BUFFER_FRAMES = 768;
static constexpr uint8_t PCM_BUFFER_COUNT = 3;
static constexpr uint8_t RADIO_CHANNEL = 0;

enum State : uint8_t {
    STOPPED,
    READY,
    CONNECTING,
    PLAYING,
    NO_WIFI,
    NO_SD,
    NO_STATIONS,
    LOW_MEMORY,
    STREAM_ERROR
};

static Station s_stations[MAX_STATIONS];
static uint8_t s_stationCount = 0;
static uint8_t s_station = 0;
static volatile uint8_t s_volume = 70;
static volatile State s_state = STOPPED;
static bool s_running = false;
static std::atomic<bool> s_workerActive{false};
static std::atomic<uint16_t> s_request{0};
static bool s_enterWas = false;
static bool s_escWas = false;
static uint8_t s_keyWas = 0;

static bool isPlayRequested() {
    return (s_request.load() & 1u) != 0;
}

static bool networkWaitAborted() {
    return !isPlayRequested();
}

static void restoreNetwork(Net::Mode originalMode, bool joinedForRadio) {
    if (!joinedForRadio) return;
    Net::leaveHome();
    if ((originalMode == Net::Mode::AP || originalMode == Net::Mode::APSTA) &&
        !Net::setMode(originalMode)) {
        Serial.println("[FM RADIO] failed to restore previous WiFi mode");
    }
}

static bool trimChar(char c) {
    return c == ' ' || c == '\t' || c == '\r';
}

static bool addStation(char* line) {
    while (trimChar(*line)) line++;
    if (!line[0] || line[0] == '#') return false;

    char* separator = strchr(line, '|');
    if (!separator) return false;
    *separator++ = '\0';
    while (trimChar(*separator)) separator++;

    size_t nameLength = strlen(line);
    while (nameLength && trimChar(line[nameLength - 1]))
        line[--nameLength] = '\0';
    size_t urlLength = strlen(separator);
    while (urlLength && trimChar(separator[urlLength - 1]))
        separator[--urlLength] = '\0';

    if (!nameLength || nameLength >= sizeof(s_stations[0].name) ||
        urlLength <= 7 || urlLength >= sizeof(s_stations[0].url) ||
        strncmp(separator, "http://", 7) != 0) {
        return false;
    }

    Station& station = s_stations[s_stationCount++];
    memcpy(station.name, line, nameLength + 1);
    memcpy(station.url, separator, urlLength + 1);
    return true;
}

static void loadStations() {
    s_stationCount = 0;
    if (!Storage::available() && !Storage::begin()) {
        s_state = NO_SD;
        return;
    }

    File file = SD.open(Storage::FILE_FM_STATIONS, "r");
    if (!file) {
        s_state = NO_STATIONS;
        Serial.printf("[FM RADIO] playlist unavailable: %s\n",
                      Storage::FILE_FM_STATIONS);
        return;
    }

    char line[256];
    size_t length = 0;
    bool overflow = false;
    uint8_t invalidRows = 0;
    while (file.available()) {
        const int value = file.read();
        if (value < 0) break;
        const char c = (char)value;
        if (c == '\n') {
            line[length] = '\0';
            char* content = line;
            while (trimChar(*content)) content++;
            if (overflow) invalidRows++;
            else if (content[0] && content[0] != '#' && !addStation(content))
                invalidRows++;
            length = 0;
            overflow = false;
            if (s_stationCount == MAX_STATIONS) break;
        } else if (!overflow) {
            if (length + 1 < sizeof(line)) line[length++] = c;
            else overflow = true;
        }
    }
    if (length && !overflow && s_stationCount < MAX_STATIONS) {
        line[length] = '\0';
        char* content = line;
        while (trimChar(*content)) content++;
        if (content[0] && content[0] != '#' && !addStation(content))
            invalidRows++;
    } else if (overflow) {
        invalidRows++;
    }
    file.close();

    s_state = s_stationCount ? READY : NO_STATIONS;
    Serial.printf("[FM RADIO] loaded %u station(s), ignored %u row(s)\n",
                  (unsigned)s_stationCount, (unsigned)invalidRows);
}

class CardputerSpeaker : public AudioOutput {
public:
    bool begin() override {
        m_buffers = (int16_t*)heap_caps_malloc(
            PCM_BUFFER_FRAMES * PCM_BUFFER_COUNT * sizeof(int16_t),
            MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
        if (!m_buffers) return false;
        m_used = 0;
        m_slot = 0;
        M5.Speaker.setVolume(255);
        return true;
    }

    bool SetRate(int rate) override {
        if (rate <= 0) return false;
        hertz = rate;
        return true;
    }

    bool ConsumeSample(int16_t sample[2]) override {
        if (!m_buffers || !sample) return false;
        int32_t mono = ((int32_t)sample[0] + sample[1]) / 2;
        mono = mono * s_volume / 100;
        m_buffers[(size_t)m_slot * PCM_BUFFER_FRAMES + m_used++] = (int16_t)mono;
        if (m_used == PCM_BUFFER_FRAMES) return flushBuffer();
        return true;
    }

    void flush() override {
        flushBuffer();
    }

    bool stop() override {
        if (m_buffers && isPlayRequested()) flushBuffer();
        M5.Speaker.stop();
        if (m_buffers) heap_caps_free(m_buffers);
        m_buffers = nullptr;
        m_used = 0;
        SFX::refreshVolume();
        return true;
    }

private:
    int16_t* m_buffers = nullptr;
    size_t m_used = 0;
    uint8_t m_slot = 0;

    bool flushBuffer() {
        if (!m_buffers || !m_used) return true;
        const uint32_t waitStart = millis();
        while (M5.Speaker.isPlaying(RADIO_CHANNEL) >= 2) {
            if (!isPlayRequested() || millis() - waitStart > 1500) return false;
            vTaskDelay(1);
        }
        M5.Speaker.playRaw(
            m_buffers + (size_t)m_slot * PCM_BUFFER_FRAMES,
            m_used, (uint32_t)hertz, false, 1, RADIO_CHANNEL, false);
        m_slot = (uint8_t)((m_slot + 1) % PCM_BUFFER_COUNT);
        m_used = 0;
        return true;
    }
};

static void clearRequest(uint16_t job) {
    uint16_t expected = job;
    s_request.compare_exchange_strong(expected, (uint16_t)(job & ~1u));
}

static bool releaseIdleWorker() {
    s_workerActive.store(false);
    if (isPlayRequested()) {
        bool expected = false;
        if (s_workerActive.compare_exchange_strong(expected, true)) return true;
    }
    vTaskDelete(nullptr);
    return false;
}

static void worker(void*) {
    const Net::Mode originalMode = Net::cfg().mode;
    const bool wasConnected = Net::staLinked();
    bool joinedForRadio = false;

    for (;;) {
        const uint16_t job = s_request.load();
        if (!(job & 1u)) {
            restoreNetwork(originalMode, joinedForRadio);
            joinedForRadio = false;
            if (s_state == PLAYING || s_state == CONNECTING) s_state = STOPPED;
            releaseIdleWorker();
            continue;
        }

        if (!s_stationCount) {
            s_state = NO_STATIONS;
            clearRequest(job);
            continue;
        }
        if (!Net::staLinked()) {
            if (!Net::hasStaCreds()) {
                s_state = NO_WIFI;
                clearRequest(job);
                continue;
            }
            if (!wasConnected) joinedForRadio = true;
            if (!Net::joinHome(22000, networkWaitAborted, false)) {
                restoreNetwork(originalMode, joinedForRadio);
                joinedForRadio = false;
                if (!isPlayRequested()) {
                    s_state = STOPPED;
                    continue;
                }
                s_state = NO_WIFI;
                clearRequest(job);
                continue;
            }
        }
        const uint8_t stationIndex = (uint8_t)((job >> 1) % s_stationCount);
        SFX::setMp3Muted(true);
        bool opened = false;
        {
            AudioFileSourceICYStream stream;
            opened = stream.open(s_stations[stationIndex].url);
            if (opened && s_request.load() == job) {
                AudioFileSourceBuffer buffer(&stream, 4096);
                CardputerSpeaker output;
                AudioGeneratorMP3 decoder;
                if (decoder.begin(&buffer, &output)) {
                    s_state = PLAYING;
                    while (s_request.load() == job && Net::staLinked() &&
                           decoder.isRunning()) {
                        if (!decoder.loop()) break;
                        vTaskDelay(1);
                    }
                    decoder.stop();
                } else {
                    s_state = LOW_MEMORY;
                    Serial.printf("[FM RADIO] decoder start failed, heap=%u largest=%u\n",
                                  (unsigned)ESP.getFreeHeap(),
                                  (unsigned)heap_caps_get_largest_free_block(
                                      MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
                    clearRequest(job);
                }
                output.stop();
                buffer.close();
            } else if (!opened && s_request.load() == job) {
                Serial.printf("[FM RADIO] stream open failed: %s, heap=%u largest=%u\n",
                              s_stations[stationIndex].url,
                              (unsigned)ESP.getFreeHeap(),
                              (unsigned)heap_caps_get_largest_free_block(
                                  MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
            }
            stream.close();
        }
        SFX::setMp3Muted(false);
        SFX::refreshVolume();

        if (s_request.load() == job) {
            s_state = STREAM_ERROR;
            clearRequest(job);
        } else if (!isPlayRequested() &&
                   (s_state == PLAYING || s_state == CONNECTING)) {
            s_state = STOPPED;
        }
    }
}

static bool requestPlayback(bool play) {
    const uint16_t job = (uint16_t)(s_station << 1) | (play ? 1u : 0u);
    s_request.store(job);
    if (!play) {
        if (s_stationCount) s_state = STOPPED;
        return true;
    }
    if (!s_stationCount) {
        s_state = NO_STATIONS;
        return false;
    }
    if (!Net::staLinked() && !Net::hasStaCreds()) {
        s_state = NO_WIFI;
        s_request.store((uint16_t)(job & ~1u));
        return false;
    }
    s_state = CONNECTING;
    bool expected = false;
    if (s_workerActive.compare_exchange_strong(expected, true)) {
        if (xTaskCreate(worker, "fm_radio", 8192, nullptr, 1, nullptr) != pdPASS) {
            s_workerActive.store(false);
            s_state = LOW_MEMORY;
            Serial.printf("[FM RADIO] worker task allocation failed, heap=%u largest=%u\n",
                          (unsigned)ESP.getFreeHeap(),
                          (unsigned)heap_caps_get_largest_free_block(
                              MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
            clearRequest(job);
            return false;
        }
    }
    return true;
}

static void changeStation(int delta) {
    if (!s_stationCount) return;
    const bool playing = isPlayRequested();
    s_station = (uint8_t)((s_station + s_stationCount + delta) % s_stationCount);
    if (playing) {
        requestPlayback(true);
    } else {
        s_request.store((uint16_t)(s_station << 1));
    }
}

}  // namespace

void start() {
    if (!s_running) {
        s_running = true;
        if (!s_workerActive.load()) loadStations();
        s_station = 0;
        s_volume = 70;
        s_keyWas = 0;
        s_enterWas = false;
        s_escWas = keyEsc();
    } else if (!isPlaying() && !s_workerActive.load()) {
        loadStations();
        if (s_station >= s_stationCount) s_station = 0;
    }
    if (Cap::isRunning()) Cap::stop();
}

void stopStream() {
    requestPlayback(false);
}

void stop() {
    stopStream();
    s_running = false;
}

bool isRunning() {
    return s_running;
}

bool isPlaying() {
    return isPlayRequested();
}

bool isBusy() {
    return isPlayRequested() || s_workerActive.load();
}

const char* statusText() {
    switch (s_state) {
        case CONNECTING: return "CONNECTING";
        case PLAYING: return "PLAY";
        case READY: return "READY";
        case STOPPED: return "STOP";
        case NO_WIFI: return "CONNECT HOME WIFI";
        case NO_SD: return "INSERT SD CARD";
        case NO_STATIONS: return "ADD STATIONS";
        case LOW_MEMORY: return "LOW MEMORY";
        case STREAM_ERROR: return "STREAM ERROR";
        default: return "STOPPED";
    }
}

void update() {
    if (!s_running) return;
    for (uint8_t i = 0; i < 5; ++i) {
        const uint8_t bit = (uint8_t)(1u << i);
        const bool down = M5Cardputer.Keyboard.isKeyPressed((char)('1' + i));
        if (down && !(s_keyWas & bit)) {
            s_keyWas |= bit;
            switch (i) {
                case 0:
                    if (s_volume >= 10) s_volume -= 10;
                    break;
                case 1:
                    changeStation(-1);
                    break;
                case 2:
                    requestPlayback(!isPlayRequested());
                    break;
                case 3:
                    changeStation(1);
                    break;
                case 4:
                    if (s_volume <= 90) s_volume += 10;
                    break;
            }
        } else if (!down) {
            s_keyWas &= (uint8_t)~bit;
        }
    }

    const bool enterDown = M5Cardputer.Keyboard.keysState().enter;
    if (enterDown && !s_enterWas) requestPlayback(!isPlayRequested());
    s_enterWas = enterDown;

    const bool esc = keyEsc();
    if (esc && !s_escWas) {
        stop();
        SFX::play(SFX::BACK_NAV);
    }
    s_escWas = esc;
}

void getStatusLine(char* buf, size_t size) {
    if (!buf || !size) return;
    if (isPlaying() && s_stationCount) {
        snprintf(buf, size, "FM %s: %s", statusText(), s_stations[s_station].name);
    } else {
        snprintf(buf, size, "FM %s", statusText());
    }
}

void drawBar(M5Canvas& canvas) {
    canvas.fillRect(0, 0, DISPLAY_W, BOTTOM_BAR_H, UiStyle::BG);
    canvas.setTextColor(UiStyle::TEXT);
    canvas.setTextSize(1);
    canvas.setTextDatum(top_left);
    char line[64];
    if (s_stationCount) {
        snprintf(line, sizeof(line), "%s %.16s  V%u%%",
                 statusText(), s_stations[s_station].name, (unsigned)s_volume);
    } else {
        snprintf(line, sizeof(line), "%s  EDIT /FmPig/stations.txt", statusText());
    }
    canvas.drawString(line, 4, 2);
}

void draw(M5Canvas& canvas) {
    canvas.fillSprite(UiStyle::BG);
    canvas.setTextWrap(false);
    canvas.setTextDatum(top_center);
    canvas.setTextSize(2);
    canvas.setTextColor(UiStyle::TITLE);
    canvas.drawString("FM RADIO", DISPLAY_W / 2, 5);
    canvas.drawFastHLine(12, 19, DISPLAY_W - 24, UiStyle::PANEL);

    canvas.setTextSize(1);
    canvas.setTextColor(UiStyle::TEXT);
    if (s_stationCount) canvas.drawString(s_stations[s_station].name, DISPLAY_W / 2, 29);
    else canvas.drawString("NO STATION LIST", DISPLAY_W / 2, 29);

    canvas.setTextColor(UiStyle::DIM);
    char stationCount[16];
    snprintf(stationCount, sizeof(stationCount), "%u / %u",
             (unsigned)(s_stationCount ? s_station + 1 : 0),
             (unsigned)s_stationCount);
    canvas.drawString(stationCount, DISPLAY_W / 2, 45);

    canvas.setTextColor(s_state == PLAYING ? UiStyle::GREEN :
                        (s_state == READY || s_state == STOPPED) ?
                            UiStyle::DIM : UiStyle::GOLD);
    canvas.drawString(statusText(), DISPLAY_W / 2, 62);

    canvas.setTextColor(UiStyle::TEXT);
    char volumeText[16];
    snprintf(volumeText, sizeof(volumeText), "VOLUME %u%%", (unsigned)s_volume);
    canvas.drawString(volumeText, DISPLAY_W / 2, 78);

    canvas.setTextColor(UiStyle::DIM);
    canvas.drawString("1-/5+ VOL  2< 4> STATION  3 PLAY/STOP",
                      DISPLAY_W / 2, 98);
    canvas.setTextDatum(top_left);
}

}  // namespace FmRadioMode
