#include "weather_fetch.h"
#include "../core/live_weather.h"
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <string.h>
#include "ap_sta.h"
#include "../core/app.h"
#include "../modes/fmradio.h"
#include "../cap/sniffer.h"
#include "../modes/mp3player.h"

// Defined in scene_support.cpp: free / restore the top and bottom bar sprites
// around TLS so the SSL handshake has enough contiguous heap.
void releaseSceneForNetwork();
void restoreSceneAfterNetwork();

namespace WeatherFetch {

Place  saved;
Place  results[3];
int    resultCount = 0;
bool   choosing    = false;
bool   searched    = false;
String query;
String status      = "ENTER CITY NAME";

static String   weatherStatus = "CHOOSE CITY IN METEO";
static String   weatherCity;
static bool     lastFetchOK   = false;
static uint32_t s_failWaitMs  = 60000;  // wait before retrying after a failure
static uint32_t lastAttempt   = 0;
static uint32_t lastSuccess   = 0;
static int      s_intervalMin = 15;   // user setting, saved in NVS

static const char* skyLabel(int c) {
    if (c >= 95) return "STORM";
    if ((c >= 71 && c <= 77) || c == 85 || c == 86) return "SNOW";
    if (c >= 51) return "RAIN";
    if (c >= 45) return "FOG";
    if (c >= 1)  return "CLOUDY";
    return "CLEAR";
}

String weatherLabel() {
    if (!LiveWeather::enabled) return "METEO OFF";
    if (!LiveWeather::valid)   return weatherStatus;
    return saved.name.substring(0, 12) + " " +
           String((int)LiveWeather::temperature) + "C " +
           skyLabel(LiveWeather::code);
}

// The radio is normally OFF (Task Manager / Loot turn it off to save RAM), so
// bring the saved home WiFi up on demand, exactly like Loot sync does.
// Returns true when online; 'joined' tells the caller it must switch it off.
static bool netUp(bool& joined, uint32_t timeoutMs, String& why) {
    joined = false;
    if (WiFi.status() == WL_CONNECTED) return true;
    if (!Net::hasStaCreds()) { why = "NO HOME WIFI - USE CONNECT"; return false; }
    if (WiFi.getMode() & WIFI_AP) { why = "WIFI AP ACTIVE"; return false; }  // don't tear down an AP
    if (!Net::joinHome(timeoutMs, nullptr, false)) {
        Net::leaveHome();
        why = "WIFI JOIN FAILED";
        return false;
    }
    joined = true;
    return true;
}

// Scope guard: scene RAM released for TLS is restored and, if we switched the
// radio on ourselves, it is switched off again - on every exit path.
struct NetSession {
    bool joined = false;
    NetSession()  { releaseSceneForNetwork(); }
    ~NetSession() { if (joined) Net::leaveHome(); restoreSceneAfterNetwork(); }
};

// One blocking request to Open-Meteo. Returns true on success.
static bool doFetch(float lat, float lon, int& code, float& temp,
                    LiveWeather::SolarDay solarDays[LiveWeather::SOLAR_DAY_COUNT],
                    bool& solarValid, String& err) {
    WiFiClientSecure client;
    client.setInsecure();
    client.setHandshakeTimeout(8);
    HTTPClient http;
    http.setConnectTimeout(6000);
    http.setTimeout(8000);
    http.useHTTP10(true);

    String url = "https://api.open-meteo.com/v1/forecast?latitude=" +
                 String(lat, 4) + "&longitude=" + String(lon, 4) +
                 "&current=temperature_2m,weather_code"
                 "&daily=sunrise,sunset&timezone=auto&timeformat=unixtime"
                 "&past_days=1&forecast_days=2";
    if (!http.begin(client, url)) { err = "WEATHER CONNECT FAILED"; return false; }

    int resp = http.GET();
    if (resp != 200) {
        err = resp < 0 ? String("TLS: ") + HTTPClient::errorToString(resp)
                       : String("HTTP ") + resp;
        http.end();
        return false;
    }

    JsonDocument filter;
    filter["current"]["temperature_2m"] = true;
    filter["current"]["weather_code"]   = true;
    filter["daily"]["sunrise"][0]       = true;
    filter["daily"]["sunset"][0]        = true;
    JsonDocument doc;
    DeserializationError e =
        deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
    http.end();
    if (e) { err = "JSON PARSE ERROR"; return false; }

    JsonVariant cur = doc["current"];
    if (cur["weather_code"].isNull() || cur["temperature_2m"].isNull()) {
        err = "INVALID REPLY";
        return false;
    }
    code = cur["weather_code"].as<int>();
    temp = cur["temperature_2m"].as<float>();
    solarValid = false;
    JsonArrayConst sunrise = doc["daily"]["sunrise"].as<JsonArrayConst>();
    JsonArrayConst sunset = doc["daily"]["sunset"].as<JsonArrayConst>();
    if (sunrise.size() >= LiveWeather::SOLAR_DAY_COUNT &&
        sunset.size() >= LiveWeather::SOLAR_DAY_COUNT) {
        bool complete = true;
        for (uint8_t i = 0; i < LiveWeather::SOLAR_DAY_COUNT; ++i) {
            if (sunrise[i].isNull() || sunset[i].isNull()) {
                complete = false;
                break;
            }
            solarDays[i].sunrise = sunrise[i].as<int64_t>();
            solarDays[i].sunset = sunset[i].as<int64_t>();
            if (solarDays[i].sunrise <= 0 ||
                solarDays[i].sunset <= solarDays[i].sunrise) {
                complete = false;
                break;
            }
        }
        solarValid = complete;
    }
    return true;
}

void search() {
    resultCount = 0;
    choosing    = false;
    searched    = true;
    if (query.length() < 2) { status = "ENTER 2+ LETTERS"; return; }

    String encoded;
    const char* hex = "0123456789ABCDEF";
    for (size_t i = 0; i < query.length(); i++) {
        uint8_t ch = (uint8_t)query[i];
        if (isalnum(ch)) encoded += (char)ch;
        else { encoded += '%'; encoded += hex[ch >> 4]; encoded += hex[ch & 15]; }
    }

    NetSession session;
    if (!netUp(session.joined, 15000, status)) return;

    WiFiClientSecure client;
    client.setInsecure();
    client.setHandshakeTimeout(12);
    HTTPClient http;
    http.setConnectTimeout(10000);
    http.setTimeout(12000);
    http.useHTTP10(true);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    String url = "https://geocoding-api.open-meteo.com/v1/search?count=3&language=en&name=" + encoded;
    if (!http.begin(client, url)) { status = "SEARCH UNAVAILABLE"; return; }

    int code = http.GET();
    if (code != 200) {
        http.end();
        status = code < 0 ? String("TLS: ") + HTTPClient::errorToString(code)
                          : String("SERVER ERROR ") + code;
        return;
    }

    JsonDocument filter;
    for (const char* key : {"name", "country_code", "admin1", "timezone", "latitude", "longitude"})
        filter["results"][0][key] = true;

    JsonDocument doc;
    DeserializationError err =
        deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
    http.end();
    if (err) { status = "INVALID REPLY"; return; }

    for (JsonObject v : doc["results"].as<JsonArray>()) {
        if (resultCount == 3) break;
        Place& r = results[resultCount++];
        r.name   = v["name"].as<String>();
        r.region = v["country_code"].as<String>() + " " + v["admin1"].as<String>();
        r.zone   = v["timezone"].as<String>();
        r.lat    = v["latitude"].as<float>();
        r.lon    = v["longitude"].as<float>();
    }
    choosing = resultCount > 0;
    status   = resultCount ? "PRESS 1/2/3 TO PICK" : "NO CITIES FOUND";
}

void choose(int i) {
    if (i < 0 || i >= resultCount) return;
    saved = results[i];
    Preferences p;
    p.begin("pig-place", false);
    p.putString("name",   saved.name);
    p.putString("region", saved.region);
    p.putString("zone",   saved.zone);
    p.putFloat ("lat",    saved.lat);
    p.putFloat ("lon",    saved.lon);
    p.end();
    choosing = false;
    status   = "SAVED: " + saved.name;
    setEnabled(true);
}

void clearCity() {
    saved = Place{};
    Preferences p;
    p.begin("pig-place", false);
    p.remove("name");
    p.remove("region");
    p.remove("zone");
    p.remove("lat");
    p.remove("lon");
    p.remove("enabled");
    p.end();
    LiveWeather::enabled = false;
    LiveWeather::valid   = false;
    LiveWeather::solarValid = false;
    weatherCity   = "";
    weatherStatus = "CHOOSE CITY IN METEO";
}

bool setEnabled(bool enabled) {
    if (enabled && saved.name.isEmpty()) return false;
    LiveWeather::enabled = enabled;
    LiveWeather::valid = false;
    LiveWeather::solarValid = false;
    if (enabled) {
        lastAttempt = 0;
        weatherStatus = "REFRESH REQUESTED";
    } else {
        weatherStatus = "METEO OFF";
    }

    Preferences p;
    p.begin("pig-place", false);
    p.putBool("enabled", enabled);
    p.end();
    return true;
}

int intervalMin() { return s_intervalMin; }

void setIntervalMin(int minutes) {
    if (minutes < 1) minutes = 1;
    if (minutes > 180) minutes = 180;
    s_intervalMin = minutes;
    Preferences p;
    p.begin("pig-place", false);
    p.putUShort("mins", (uint16_t)minutes);
    p.end();
}

void requestRefresh() {
    lastAttempt   = 0;
    weatherStatus = "REFRESH REQUESTED";
}

void begin() {
    Preferences p;
    p.begin("pig-place", true);
    saved.name   = p.getString("name",   "");
    saved.region = p.getString("region", "");
    saved.zone   = p.getString("zone",   "");
    saved.lat    = p.getFloat ("lat",    0);
    saved.lon    = p.getFloat ("lon",    0);
    s_intervalMin = p.getUShort("mins", 15);
    const bool enabled = p.getBool("enabled", saved.name.length() > 0);
    p.end();
    if (s_intervalMin < 1 || s_intervalMin > 180) s_intervalMin = 15;
    LiveWeather::enabled  = enabled && saved.name.length() > 0;
    LiveWeather::southern = saved.lat < 0;
}

// Called every frame. Does one short blocking fetch when WiFi is up and the
// interval (user setting after success, 1 min after failure) has passed.
// A blocking HTTPS request (up to ~10 s) must not stall capture or music.
static bool canFetchNow() {
    if (Cap::isRunning() || Mp3PlayerMode::isRunning() || FmRadioMode::isBusy())
        return false;
    switch (App::mode()) {
        case AppMode::FARM:
        case AppMode::MENU:
        case AppMode::WIFI:
        case AppMode::PIG:
        case AppMode::TUNE:
            return true;
        default:
            return false;
    }
}

void update() {
    if (!LiveWeather::enabled || saved.name.isEmpty()) return;

    // Drop stale data (e.g. WiFi lost for a long time) so the farm does not
    // keep showing an old temperature and weather.
    if (LiveWeather::valid) {
        uint32_t maxAge = (uint32_t)s_intervalMin * 3u * 60000u;
        if (maxAge < 1800000u) maxAge = 1800000u;  // at least 30 min
        if (millis() - lastSuccess > maxAge) {
            LiveWeather::valid = false;
            LiveWeather::solarValid = false;
            weatherStatus = "DATA TOO OLD";
        }
    }
    if (!canFetchNow()) return;

    LiveWeather::southern = (saved.lat < 0);
    if (weatherCity != saved.name) {
        weatherCity        = saved.name;
        LiveWeather::valid = false;
        LiveWeather::solarValid = false;
        lastAttempt        = 0;
    }

    uint32_t now = millis();
    uint32_t interval = lastFetchOK ? (uint32_t)s_intervalMin * 60000u : s_failWaitMs;
    if (lastAttempt && (now - lastAttempt) < interval) return;
    lastAttempt   = now;
    weatherStatus = "UPDATING...";

    int code = 0;
    float temp = 0;
    LiveWeather::SolarDay solarDays[LiveWeather::SOLAR_DAY_COUNT] = {};
    bool solarValid = false;
    String err;
    bool online = false;
    {
        NetSession session;
        online = netUp(session.joined, 12000, err);
        lastFetchOK = online &&
                      doFetch(saved.lat, saved.lon, code, temp,
                              solarDays, solarValid, err);
    }   // radio off and scene restored here
    // No WiFi at all: don't keep blocking every minute, try again in 5 min
    s_failWaitMs = online ? 60000u : 300000u;

    if (lastFetchOK) {
        LiveWeather::code        = code;
        LiveWeather::temperature = temp;
        memcpy(LiveWeather::solarDays, solarDays, sizeof(solarDays));
        LiveWeather::solarValid   = solarValid;
        LiveWeather::valid       = true;
        lastSuccess              = millis();
        weatherStatus            = "UPDATED";
    } else {
        weatherStatus = err;
    }
}

}  // namespace WeatherFetch
