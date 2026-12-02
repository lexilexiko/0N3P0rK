#include "live_weather.h"

#include "weather.h"
#include "../cap/sniffer.h"
#include "../net/ap_sta.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace LiveWeather {

static Preferences s_prefs;
static bool s_ready = false;
static bool s_enabled = false;
static bool s_hasSnapshot = false;
static char s_city[33] = "";
static char s_summary[20] = "NO DATA";
static Weather::Phase s_phase = Weather::Phase::CLEAR;
static bool s_snow = false;

static void setMessage(char* message, size_t messageSize, const char* value) {
    if (!message || messageSize == 0) return;
    snprintf(message, messageSize, "%s", value);
}

static bool isNumber(JsonVariantConst value) {
    return value.is<int>() || value.is<double>();
}

bool begin() {
    if (s_ready) return true;
    if (!s_prefs.begin("liveweather", false)) {
        Serial.println("[WEATHER] NVS open failed");
        return false;
    }
    s_prefs.getString("city", s_city, sizeof(s_city));
    s_enabled = s_prefs.getBool("enabled", false);
    s_ready = true;
    return true;
}

bool enabled() {
    return s_enabled;
}

bool setEnabled(bool value) {
    if (!s_ready) return false;
    if (s_prefs.putBool("enabled", value) == 0) return false;
    s_enabled = value;
    if (!s_enabled) {
        Weather::clearLiveCondition();
    } else if (s_hasSnapshot) {
        Weather::setLiveCondition(s_phase, s_snow);
    }
    return true;
}

const char* city() {
    return s_city;
}

bool setCity(const char* value) {
    if (!s_ready || !value) return false;
    const size_t length = strlen(value);
    if (length >= sizeof(s_city)) return false;
    for (size_t i = 0; i < length; i++) {
        if ((unsigned char)value[i] < 32 || (unsigned char)value[i] >= 127) return false;
    }
    if (length == 0) {
        if (s_city[0] && !s_prefs.remove("city")) return false;
    } else if (s_prefs.putString("city", value) == 0) {
        return false;
    }
    memcpy(s_city, value, length + 1);
    s_hasSnapshot = false;
    snprintf(s_summary, sizeof(s_summary), "%s", "NO DATA");
    Weather::clearLiveCondition();
    return true;
}

const char* summary() {
    return s_summary;
}

static void appendEncodedCity(String& url) {
    static const char HEX[] = "0123456789ABCDEF";
    for (const unsigned char* p = (const unsigned char*)s_city; *p; ++p) {
        const unsigned char c = *p;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.') {
            url += (char)c;
        } else if (c == ' ') {
            url += "%20";
        } else {
            url += '%';
            url += HEX[c >> 4];
            url += HEX[c & 0x0F];
        }
    }
}

static bool getJson(const String& url, JsonDocument& document, const char* label,
                    char* message, size_t messageSize) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setTimeout(10000);
    if (!http.begin(client, url)) {
        Serial.printf("[WEATHER] %s request init failed\n", label);
        setMessage(message, messageSize, "HTTP ERROR");
        return false;
    }

    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
        Serial.printf("[WEATHER] %s HTTP status=%d\n", label, code);
        http.end();
        setMessage(message, messageSize, "HTTP ERROR");
        return false;
    }

    DeserializationError error = deserializeJson(document, http.getStream());
    http.end();
    if (error) {
        Serial.printf("[WEATHER] %s JSON parse failed: %s\n", label, error.c_str());
        setMessage(message, messageSize, "BAD DATA");
        return false;
    }
    return true;
}

static bool geocode(double& latitude, double& longitude,
                    char* message, size_t messageSize) {
    String url = "https://geocoding-api.open-meteo.com/v1/search?count=1&language=en&format=json&name=";
    appendEncodedCity(url);

    JsonDocument document;
    if (!getJson(url, document, "geocode", message, messageSize)) return false;
    JsonArrayConst results = document["results"].as<JsonArrayConst>();
    if (results.isNull() || results.size() == 0) {
        Serial.printf("[WEATHER] city not found: %s\n", s_city);
        setMessage(message, messageSize, "CITY NOT FOUND");
        return false;
    }

    JsonObjectConst result = results[0].as<JsonObjectConst>();
    JsonVariantConst latValue = result["latitude"];
    JsonVariantConst lonValue = result["longitude"];
    if (!isNumber(latValue) || !isNumber(lonValue)) {
        Serial.println("[WEATHER] geocoding response missing coordinates");
        setMessage(message, messageSize, "BAD LOCATION");
        return false;
    }

    latitude = latValue.as<double>();
    longitude = lonValue.as<double>();
    if (!isfinite(latitude) || !isfinite(longitude) ||
        latitude < -90.0 || latitude > 90.0 ||
        longitude < -180.0 || longitude > 180.0) {
        Serial.println("[WEATHER] geocoding response has invalid coordinates");
        setMessage(message, messageSize, "BAD LOCATION");
        return false;
    }
    return true;
}

static bool getCurrent(double latitude, double longitude, int& code, float& temperature,
                       char* message, size_t messageSize) {
    String url = "https://api.open-meteo.com/v1/forecast?current=temperature_2m%2Cweather_code&timezone=auto&latitude=";
    url += String(latitude, 5);
    url += "&longitude=";
    url += String(longitude, 5);

    JsonDocument document;
    if (!getJson(url, document, "current", message, messageSize)) return false;
    JsonObjectConst current = document["current"].as<JsonObjectConst>();
    JsonVariantConst codeValue = current["weather_code"];
    JsonVariantConst temperatureValue = current["temperature_2m"];
    if (current.isNull() || !codeValue.is<int>() || !isNumber(temperatureValue)) {
        Serial.println("[WEATHER] current response missing fields");
        setMessage(message, messageSize, "BAD WEATHER");
        return false;
    }

    code = codeValue.as<int>();
    temperature = temperatureValue.as<float>();
    if (code < 0 || code > 99 || !isfinite(temperature) ||
        temperature < -100.0f || temperature > 70.0f) {
        Serial.println("[WEATHER] current response has invalid temperature");
        setMessage(message, messageSize, "BAD WEATHER");
        return false;
    }
    return true;
}

static bool restoreNetwork() {
    if (Net::cfg().mode == Net::Mode::APSTA) {
        return Net::setMode(Net::Mode::APSTA);
    }
    return Net::restoreApRadio();
}

bool refreshNow(char* message, size_t messageSize) {
    if (!s_ready) {
        setMessage(message, messageSize, "WEATHER UNAVAILABLE");
        return false;
    }
    if (!s_city[0]) {
        setMessage(message, messageSize, "SET CITY FIRST");
        return false;
    }
    if (Cap::isRunning()) {
        setMessage(message, messageSize, "STOP CAP FIRST");
        return false;
    }
    if (!Net::hasStaCreds()) {
        setMessage(message, messageSize, "SET HOME WIFI");
        return false;
    }

    const uint32_t freeHeap = ESP.getFreeHeap();
    const uint32_t largestBlock = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
    if (freeHeap < 22000 || largestBlock < 14000) {
        Serial.printf("[WEATHER] low heap largest=%u free=%u\n",
                      (unsigned)largestBlock, (unsigned)freeHeap);
        setMessage(message, messageSize, "LOW HEAP");
        return false;
    }

    const bool manageConnection = !Net::staLinked();
    if (manageConnection && !Net::joinHome(22000)) {
        Net::leaveHome();
        if (!restoreNetwork()) Serial.println("[WEATHER] failed to restore configured WiFi mode");
        setMessage(message, messageSize, "WIFI CONNECT FAIL");
        return false;
    }

    double latitude = 0.0;
    double longitude = 0.0;
    bool ok = geocode(latitude, longitude, message, messageSize);
    int code = 0;
    float temperature = 0.0f;
    if (ok) ok = getCurrent(latitude, longitude, code, temperature, message, messageSize);

    if (manageConnection) {
        Net::leaveHome();
        if (!restoreNetwork()) Serial.println("[WEATHER] failed to restore configured WiFi mode");
    }
    if (!ok) return false;

    const char* condition = nullptr;
    bool snow = false;
    Weather::Phase phase = Weather::Phase::CLEAR;
    if (code == 0) {
        condition = "CLEAR";
    } else if (code <= 3 || code == 45 || code == 48) {
        condition = "CLOUD";
        phase = Weather::Phase::CLOUDY;
    } else if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
        condition = "RAIN";
        phase = Weather::Phase::RAIN;
    } else if ((code >= 71 && code <= 77) || code == 85 || code == 86) {
        condition = "SNOW";
        phase = Weather::Phase::RAIN;
        snow = true;
    } else if (code >= 95 && code <= 99) {
        condition = "STORM";
        phase = Weather::Phase::STORM;
    } else {
        Serial.printf("[WEATHER] unsupported WMO code=%d\n", code);
        setMessage(message, messageSize, "UNKNOWN WEATHER");
        return false;
    }

    snprintf(s_summary, sizeof(s_summary), "%s %dC",
             condition, (int)lroundf(temperature));
    s_phase = phase;
    s_snow = snow;
    s_hasSnapshot = true;
    if (s_enabled) Weather::setLiveCondition(s_phase, s_snow);
    setMessage(message, messageSize, "WEATHER UPDATED");
    Serial.printf("[WEATHER] city=%s code=%d temp=%.1f condition=%s\n",
                  s_city, code, temperature, condition);
    return true;
}

}  // namespace LiveWeather
