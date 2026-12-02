#include "internet_radio.h"

#include "../audio/sfx.h"
#include "../cap/sniffer.h"
#include "../core/config.h"
#include "../net/ap_sta.h"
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

namespace InternetRadioMode {
namespace {

struct Station {
    const char* name;
    const char* url;
};

static constexpr Station STATIONS[] = {
    {"EUROPA PLUS", "http://ep128.hostingradio.ru:8030/ep128"},
    {"DOROZHNOE", "http://dorognoe.hostingradio.ru:8000/radio"},
    {"RETRO FM", "http://retroserver.streamr.ru:8043/retro128"},
    {"AUTORADIO", "http://ic7.101.ru:8000/a100"},
    {"ENERGY", "http://ic7.101.ru:8000/a99"},
    {"RADIO DACHA", "http://listen.vdfm.ru:8000/dacha"}
};
static constexpr uint8_t STATION_COUNT = sizeof(STATIONS) / sizeof(STATIONS[0]);
static constexpr uint8_t RADIO_CHANNEL = 0;
static constexpr size_t PCM_BUFFER_FRAMES = 768;
static constexpr uint8_t PCM_BUFFER_COUNT = 3;
static constexpr uint32_t MIN_FREE_HEAP = 65000;
static constexpr uint32_t MIN_LARGEST_BLOCK = 45000;

enum State : uint8_t {
    STOPPED,
    CONNECTING,
    PLAYING,
    NO_WIFI,
    LOW_MEMORY,
    STREAM_ERROR
};

static volatile bool s_running = false;
static TaskHandle_t s_workerHandle = nullptr;
static uint8_t s_station = 0;
static volatile uint8_t s_volume = 70;
static volatile State s_state = STOPPED;
static std::atomic<uint16_t> s_request{0};
static bool s_leftWas = false;
static bool s_rightWas = false;
static bool s_volumeDownWas = false;
static bool s_volumeUpWas = false;
static bool s_spaceWas = false;
static bool s_enterWas = false;
static bool s_escWas = false;

static bool keyPressed(char key, bool& wasDown) {
    const bool down = M5Cardputer.Keyboard.isKeyPressed(key);
    const bool edge = down && !wasDown;
    wasDown = down;
    return edge;
}

static bool isPlayRequested() {
    return (s_request.load() & 1u) != 0;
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

static void worker(void*) {
    for (;;) {
        const uint16_t job = s_request.load();
        if (!(job & 1u)) {
            if (!s_running) {
                if (s_state == PLAYING || s_state == CONNECTING) s_state = STOPPED;
                s_workerHandle = nullptr;
                vTaskDelete(nullptr);
            }
            vTaskDelay(pdMS_TO_TICKS(25));
            continue;
        }

        s_state = CONNECTING;
        if (!Net::staLinked()) {
            s_state = NO_WIFI;
            clearRequest(job);
            continue;
        }
        if (ESP.getFreeHeap() < MIN_FREE_HEAP ||
            heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) < MIN_LARGEST_BLOCK) {
            s_state = LOW_MEMORY;
            clearRequest(job);
            continue;
        }

        SFX::setMp3Muted(true);
        {
            AudioFileSourceICYStream stream;
            bool opened = stream.open(STATIONS[(job >> 1) % STATION_COUNT].url);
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
                    clearRequest(job);
                }
                output.stop();
                buffer.close();
            }
            stream.close();
        }
        SFX::setMp3Muted(false);
        SFX::refreshVolume();

        if (s_request.load() == job) {
            s_state = STREAM_ERROR;
            clearRequest(job);
        } else if (!isPlayRequested()) {
            if (s_state == PLAYING || s_state == CONNECTING) s_state = STOPPED;
        }
        if (!isPlayRequested() && !s_running) {
            s_workerHandle = nullptr;
            vTaskDelete(nullptr);
        }
    }
}

static void requestPlayback(bool play) {
    const uint16_t job = (uint16_t)(s_station << 1) | (play ? 1u : 0u);
    s_request.store(job);
    s_state = play ? CONNECTING : STOPPED;
    if (play && !s_workerHandle) {
        if (xTaskCreate(worker, "internet_radio", 8192, nullptr, 1,
                        &s_workerHandle) != pdPASS) {
            s_workerHandle = nullptr;
            s_state = LOW_MEMORY;
            clearRequest(job);
        }
    }
}

static void changeStation(int delta) {
    s_station = (uint8_t)((s_station + STATION_COUNT + delta) % STATION_COUNT);
    requestPlayback(isPlayRequested());
}

}  // namespace

void start() {
    s_running = true;
    s_station = 0;
    s_volume = 70;
    s_leftWas = s_rightWas = false;
    s_volumeDownWas = s_volumeUpWas = false;
    s_spaceWas = s_enterWas = false;
    s_escWas = keyEsc();
    requestPlayback(false);
    if (Cap::isRunning()) Cap::stop();
    if (!s_workerHandle) {
        if (xTaskCreate(worker, "internet_radio", 8192, nullptr, 1,
                        &s_workerHandle) != pdPASS) {
            s_workerHandle = nullptr;
            s_state = LOW_MEMORY;
        }
    }
}

void stopStream() {
    requestPlayback(false);
}

void stop() {
    if (!s_running) return;
    stopStream();
    s_running = false;
}

bool isRunning() {
    return s_running;
}

bool isPlaying() {
    return isPlayRequested();
}

const char* statusText() {
    switch (s_state) {
        case CONNECTING: return "CONNECTING";
        case PLAYING: return "PLAYING";
        case NO_WIFI: return "CONNECT HOME WIFI";
        case LOW_MEMORY: return "LOW MEMORY";
        case STREAM_ERROR: return "STREAM LOST - RETRY";
        case STOPPED:
        default: return "STOPPED";
    }
}

void update() {
    if (!s_running) return;
    if (keyPressed('[', s_leftWas)) changeStation(-1);
    if (keyPressed(']', s_rightWas)) changeStation(1);
    if (keyPressed('-', s_volumeDownWas)) {
        if (s_volume >= 10) s_volume -= 10;
    }
    if (keyPressed('=', s_volumeUpWas)) {
        if (s_volume <= 90) s_volume += 10;
    }

    const bool spaceDown = M5Cardputer.Keyboard.isKeyPressed(' ');
    const bool enterDown = M5Cardputer.Keyboard.keysState().enter;
    if ((spaceDown && !s_spaceWas) || (enterDown && !s_enterWas))
        requestPlayback(!isPlayRequested());
    s_spaceWas = spaceDown;
    s_enterWas = enterDown;

    const bool esc = keyEsc();
    if (esc && !s_escWas) stop();
    s_escWas = esc;
}

void draw(M5Canvas& canvas) {
    canvas.fillSprite(UiStyle::BG);
    canvas.setTextSize(1);
    canvas.setTextWrap(false);
    canvas.setTextDatum(top_center);
    canvas.setTextColor(UiStyle::TITLE);
    canvas.drawString("INTERNET RADIO", DISPLAY_W / 2, 5);
    canvas.drawFastHLine(12, 19, DISPLAY_W - 24, UiStyle::PANEL);

    canvas.setTextSize(2);
    canvas.setTextColor(UiStyle::TEXT);
    canvas.drawString(STATIONS[s_station].name, DISPLAY_W / 2, 27);
    canvas.setTextSize(1);
    canvas.setTextColor(UiStyle::DIM);
    char stationCount[16];
    snprintf(stationCount, sizeof(stationCount), "%u / %u",
             (unsigned)(s_station + 1), (unsigned)STATION_COUNT);
    canvas.drawString(stationCount, DISPLAY_W / 2, 52);

    canvas.setTextColor(s_state == PLAYING ? UiStyle::GREEN :
                        s_state == STOPPED ? UiStyle::DIM : UiStyle::GOLD);
    canvas.drawString(statusText(), DISPLAY_W / 2, 68);
    canvas.setTextColor(UiStyle::TEXT);
    char volumeText[16];
    snprintf(volumeText, sizeof(volumeText), "VOLUME %u%%", (unsigned)s_volume);
    canvas.drawString(volumeText, DISPLAY_W / 2, 84);
    canvas.setTextColor(UiStyle::DIM);
    canvas.drawString("[ ] STATION   SPACE PLAY/STOP   - / = VOLUME",
                      DISPLAY_W / 2, 98);
    canvas.setTextDatum(top_left);
}

}  // namespace InternetRadioMode
