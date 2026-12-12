// Slim personality config for the Tamagotchi pig.
// WiFi / API keys live in Net (Stamp NVS), not here.
#pragma once

#include <Arduino.h>
#include <stdint.h>

constexpr int8_t RADIO_RSSI_NO_LIMIT = INT8_MIN;

enum class SkyMode : uint8_t {
    AUTO = 0,
    DAY = 1,
    NIGHT = 2
};
static const uint8_t SKY_MODE_COUNT = 3;

enum class PigSkin : uint8_t {
    CLASSIC = 0,
    BLUSH   = 1,
    HOG     = 2,
    ZOMBIE  = 3,
    RETRO   = 4,
    SHADOW  = 5,
    CANDY   = 6,
    GOLD    = 7,
    DIRTY   = 8,  // alley / dumpster pig — unlock with CITY (lv 25)
    BOAR    = 9   // forest boar — available from the start
};
static const uint8_t PIG_SKIN_COUNT = 10;

enum class SeasonMode : uint8_t {
    AUTO   = 0,
    SPRING = 1,
    SUMMER = 2,
    AUTUMN = 3,
    WINTER = 4,
    RETRO  = 5,
    NOIR   = 6,
    CITY   = 7,  // urban alley — unlock lv 25
    DESERT = 8,  // dunes / palms — unlock lv 30
    REAL   = 9   // live weather temperature
};
static const uint8_t SEASON_MODE_COUNT = 10;

enum class Season : uint8_t {
    SPRING = 0,
    SUMMER = 1,
    AUTUMN = 2,
    WINTER = 3,
    RETRO  = 4,
    NOIR   = 5,
    CITY   = 6,
    DESERT = 7
};
static const uint8_t SEASON_COUNT = 4;

struct PersonalityConfig {
    char name[32] = "Pig";
    uint8_t soundLevel = 1;
    uint8_t brightness = 80;
    uint8_t dimLevel = 20;
    uint16_t dimTimeout = 30;
    uint8_t skyMode = 0;
    uint8_t pigSkin = 0;
    uint16_t fieldWidth = 590;  // Cyclic scene width in pixels (240..1230).
    uint8_t fruitTreeCount = 1; // PIG → FLORA, 1..3.
    uint8_t decorTreeCount = 1;
    uint8_t bushCount = 1;
    bool tusksEnabled = true;
    uint8_t pigSkinAlive = 0;  // last non-zombie skin (restore on 5 hearts)
    uint8_t nightWolfBites = 0;
    bool zombieSkinUnlocked = false;
    uint8_t seasonMode = 0;
    bool animTest = false;
    bool wolfEnabled = true;
    bool propsEnabled = true;  // seasonal daily props (lv35 / P0rkP0rk)
    bool friendEnabled = true; // companion pig (lv 40+)
    bool cardsEnabled = true;  // cards table toggle
    uint8_t scrollSpeed = 9;
    // Seconds between automatic snout monologues. 2..10 (PIG menu TALK SEC).
    uint8_t talkIntervalSec = 5;
    bool fruitTreesAmbient = true;
    bool freeLife = true;  // pig walks/jumps/hides even during functions
    bool wolfEatLoot = true;  // bite at 0 hearts stashes loot; hit/Am-off returns it
    // Cardputer RGB LED (WS2812)
    bool ledEnabled = true;
    uint8_t ledBright = 40;   // 0..100
    // MP3 player (SD /0N3P0rK/music) — playback volume in percent
    uint8_t mp3Volume = 70;   // 0..100
    // ── FOLDERS: user-configurable extra SD paths ─────────────────────────
    // Each field is an absolute path the user selected in SYSTEM → FOLDERS.
    // Empty string = use the built-in default only.
    // lootExtraDir  : extra folder scanned by LOOT (eatRandomLoot / wolf)
    // hsExtraDir    : extra folder for handshake .pcap output
    // wpaExtraDir   : extra folder synced to wpa-sec service
    // pwnExtraDir   : extra folder scanned by pwncrack
    // musicExtraDir : extra folder for the MP3 player
    // irExtraDir    : extra folder for IR signal files
    char lootExtraDir[64]  = {};
    char hsExtraDir[64]    = {};
    char wpaExtraDir[64]   = {};
    char pwnExtraDir[64]   = {};
    char musicExtraDir[64] = {};
    char irExtraDir[64]    = {};
};

enum class HopSet : uint8_t { ALL = 0, PRIORITY = 1, CORE = 2 };
static const uint8_t HOP_SET_COUNT = 3;

// OURS = current greedy EAPOL + broadcast kick
// PAN  = extra stack (bidir kick, EAPOL-Start, PMKID probe, optional CSA/flood)
// AUTO = OURS first, then PAN if no pair lands
//
// The enum values are the on-disk format for the radio.hsMethod byte:
//   0      -> AUTO (special, not a real method)
//   1..N   -> Methods::name(idx - 1) from cap/methods/method_registry.cpp
// Adding a new method no longer requires touching this enum — just drop a
// method_*.cpp with one CAP_METHOD_REGISTER() and the new entry shows up in
// the radio settings UI at the next index. Values written by older firmware
// (OURS=1, PAN=2) keep resolving to the same name because the first two
// registry rows are still ALL and CLIENTS in that order.
enum class HsMethod : uint8_t { AUTO = 0, OURS = 1, PAN = 2 };
// Runtime count for the UI is 1 + Cap::Methods::count(); see
// HS_METHOD_COUNT below. Use HS_METHOD_COUNT for legacy code that needs a
// constexpr upper bound (the registry isn't visible from config.h).
static const uint8_t HS_METHOD_COUNT_MAX = 8;

// pack on-disk layout (RadioConfig::pack byte) mirrors hsMethod above, but
// walks the independent Cap::Packs table (cap/packs/), not the Methods one:
//   0      -> STOCK  (factory-default knobs, hsMethod left on AUTO)
//   1..N   -> Cap::Packs::table()[idx-1] - a named knob bundle that can
//              point at any capture method by name (or none, for AUTO).
//              Dropping a pack_yourname.cpp file into src/cap/packs/ (see
//              its README.md) adds a new numbered slot here automatically,
//              same plug-and-play pattern as capture methods.
//   0xFF   -> CUSTOM (fixed sentinel, deliberately NOT N+1 - if it were
//              N+1 it would silently mean a different thing after a
//              firmware update that adds/removes a pack; a fixed byte
//              keeps a saved CUSTOM pack CUSTOM forever)
enum class RadioPack : uint8_t { STOCK = 0, CUSTOM = 0xFF };
static const uint8_t RADIO_PACK_CUSTOM = 0xFF;
// Sanity-clamp bound for NVS load, same role as HS_METHOD_COUNT_MAX above
// (the Packs registry isn't visible from config.h either).
static const uint8_t RADIO_PACK_COUNT_MAX = 8;

// Knobs for LIGHT / AGGRO / EVILPIG — same code, different tune.
struct RadioConfig {
    uint16_t hopMs = 300;      // 50..2000 channel dwell
    uint16_t lockMs = 8000;    // stay on channel after EAPOL (0 = never)
    bool lockOnHs = true;
    bool deauth = true;        // AGGRO / EVILPIG kicks
    bool randomMac = false;
    int8_t minRssi = -85;      // skip weaker APs for kick
    uint8_t hopSet = 0;        // HopSet: ALL / PRI / 1-6-11
    uint8_t hsMethod = 0;      // HsMethod AUTO / OURS / PAN
    uint8_t fallbackSec = 25;  // AUTO: seconds before trying the other method
    uint8_t kickBurst = 2;     // deauth/disassoc rounds per AP
    bool bidirKick = true;     // also spoof client -> AP
    bool eapolTx = true;       // EAPOL-Start / Logoff (works on PMF)
    bool pmkidProbe = true;    // Open-System auth + assoc for PMKID
    bool csaHerd = false;      // spoofed CSA beacon
    bool authFlood = false;    // random-MAC auth flood if no clients
    uint8_t deauthReason = 7;
    uint16_t pauseMs = 1200;   // listen after M1, don't kick
    bool fatPcap = true;       // radiotap with ch / rate / rssi
    uint16_t hsFileBytes = 2048; // maximum handshake PCAP size: 1024/2048/4096/8192 bytes
    uint8_t ringSlots = 12;      // capture ring slots: 4/8/12/16/24/32
    uint8_t pendingSlots = 4;    // concurrent pending handshake captures: 4..16
    uint8_t pendingTimeoutSec = 60; // 0=never expire, otherwise 30..120 seconds idle
    bool autoSkipCompleted = false; // persistently skip networks after successful capture
    uint8_t pack = 0;          // RadioPack last applied
    // Porkchop-style knobs. All default off / safe so existing installs
    // keep their old behavior unless a user opts in.
    uint8_t jitterMs = 0;      // 0..20: random ms between deauth/disassoc (anti-WIDS)
    uint8_t cooldownMs = 0;    // 0..30s: per-AP cooldown after kick (PORKCHOP method)
    int16_t scoreThr = 0;      // -100..200: min score to attack in PORKCHOP method (0 = score all)
    uint16_t dwellMinMs = 120; // 0=OFF, otherwise 50..600 minimum channel dwell
    // How much of the 4-way handshake to insist on before giving up on a
    // target and moving to the next one. M1+M2 is already enough to crack
    // (see Hc22000::hasPair()) - this only controls how patient the lock-
    // on-BSSID logic is about waiting for more before releasing.
    //   0 = PAIR (M1+M2, fastest - default/legacy behavior)
    //   1 = +M3  (also wait for the AP's M3 retransmit)
    //   2 = FULL (wait for the complete M1..M4 exchange)
    uint8_t hsDepth = 0;
    // ----- FOCUS / Porkchop extras (separate RADIO knobs) ----------------
    // DATA ACT: when 1, sniffer counts non-EAPOL data frames per BSSID and
    // FOCUS uses that for the activity term instead of beacon-only bumps.
    // 0 = legacy beacon activity (default, cheaper).
    uint8_t dataAct = 0;
    // STRICT LOCK: when true (default), FOCUS ignores score while a
    // lock-on-BSSID is active and only kicks the locked target. When false,
    // scoring may drift to a higher-scoring neighbor on the same channel.
    bool strictLock = true;
    // DEPTH HOLD: extra seconds to keep the lock after M1+M2 are already
    // on file when hsDepth > 0, so M3/M4 still have a chance to land even
    // if no further EAPOL refreshes the normal lockMs deadline.
    // 0 = off (release on normal lockMs / hasHandshake only).
    uint8_t depthHoldSec = 0;
    // PWR / BURST radio knobs for injected frames (deauth/disassoc kicks).
    // txPowerDb is applied once per capture session (WSLBypasser::setTxPowerDb)
    // via esp_wifi_set_max_tx_power(); lower = quieter/stealthier, higher =
    // better reach. burstPattern shapes how kickBurst rounds are spaced in
    // WSLBypasser::sendBidirectionalKick and in the raw broadcast kick pairs
    // of ALL/CLIENTS/FOCUS. 0=STRAIGHT 1=RANDOM(default) 2=CLUSTER 3=PULSE.
    int8_t   txPowerDb = 20;      // 1..20 dBm injected-frame power (default max)
    uint8_t  burstPattern = 1;    // 0=STRAIGHT 1=RANDOM(default=legacy) 2=CLUSTER 3=PULSE
};

struct BleConfig {
    uint16_t burstMs = 200;    // 50..500 between bursts
    uint16_t advMs = 100;      // 50..200 per advertisement
};

// UART baud the GPS mode listens at. The M5Stack Unit GPS v1.1 (AT6668) uses
// 115200 by default; 9600 remains available for older or custom receivers.
static constexpr uint32_t GPS_BAUD_TAB[] = {9600u, 19200u, 38400u, 57600u, 115200u};
static constexpr uint8_t GPS_BAUD_N = 5;

enum class GpsSource : uint8_t {
    GROVE = 0,
    ADV_CAP = 1,
    CUSTOM = 2
};
static constexpr uint8_t GPS_SOURCE_N = 3;
static constexpr uint8_t GPS_MAP_STYLE_N = 4;
static constexpr const char* GPS_MAP_STYLE_DIRS[GPS_MAP_STYLE_N] = {
    "dark", "osm", "voyager", "topo"
};
static constexpr const char* GPS_MAP_STYLE_NAMES[GPS_MAP_STYLE_N] = {
    "DARK", "OSM", "VOYAGER", "TOPO"
};

struct GpsConfig {
    bool enabled = false;
    GpsSource source = GpsSource::GROVE;
    bool powerSave = false;
    uint8_t trackIntervalSec = 1;
    int8_t timezoneOffset = 0;
    uint8_t groveIdx = 4;
    uint8_t advIdx = 4;
    uint8_t groveRx = 1;
    uint8_t groveTx = 2;
    uint8_t advRx = 15;
    uint8_t advTx = 13;
    uint8_t mapStyle = 0;
};

struct ClockConfig {
    int16_t timezoneOffsetMinutes = 0;
    bool live = true;
    uint32_t savedEpoch = 0;
};

// Meshtastic region presets (matches Meshtastic firmware RegionCode).
// Stored as uint8_t in NVS.
enum MeshRegion : uint8_t {
    MESH_REGION_EU_868  =  0,  // 869.525 MHz — default
    MESH_REGION_US      =  1,  // 906.875 MHz
    MESH_REGION_ANZ     =  2,  // 916.000 MHz
    MESH_REGION_EU_433  =  3,  // 433.875 MHz
    MESH_REGION_JP      =  4,  // 923.875 MHz
    MESH_REGION_KR      =  5,  // 921.900 MHz
    MESH_REGION_TW      =  6,  // 923.875 MHz
    MESH_REGION_RU      =  7,  // 868.900 MHz
    MESH_REGION_IN      =  8,  // 865.062 MHz
    MESH_REGION_NZ_865  =  9,  // 865.062 MHz
    MESH_REGION_TH      = 10,  // 923.875 MHz
    MESH_REGION_UA_433  = 11,  // 433.175 MHz
    MESH_REGION_UA_868  = 12,  // 868.000 MHz
    MESH_REGION_MY_433  = 13,  // 433.000 MHz
    MESH_REGION_MY_919  = 14,  // 919.875 MHz
    MESH_REGION_SG_923  = 15,  // 923.200 MHz
    MESH_REGION_LORA_24 = 16,  // 2.4GHz — not on SX1262
    MESH_REGION_UNSET   = 17,
};
static const uint8_t MESH_REGION_COUNT = 17; // excludes UNSET

// Meshtastic-compatible LoRa mesh radio config (SX1262 direct, no UART).
// SX1262 on CAP LoRa-1262: NSS=G5, IRQ=G4, RST=G3, BUSY=G6.
struct MeshConfig {
    bool     enabled          = false;
    uint8_t  region           = MESH_REGION_EU_868;
    bool     freqOverride     = false;   // if true, use freqKHz instead of region preset
    uint32_t freqKHz          = 869525u; // override frequency in kHz
    char     channel[20]      = "LongFast";
    // PSK as base64 (Meshtastic default = "AQ==").
    // "AQ==" expands to key: d4f1bb3a202907590bc ffabcf4e6901
    char     psk[45]          = "AQ==";
    // Our node short name broadcast to peers (max 4 chars + null)
    char     shortName[5]     = "PIG";
    // Same knobs plai exposes under LoRa config. modem 0 = LongFast.
    // freqSlot 0 = hash the channel name (Meshtastic "auto").
    uint8_t  modem            = 0;
    int8_t   txPower          = 22;
    uint8_t  hopLimit         = 3;
    uint8_t  freqSlot         = 0;
    bool     rxBoost          = false;
    // Chat and DM Font0 scale multipliers.
    uint8_t  chatSize         = 2;
    uint8_t  emojiSize        = 2;
    bool     emojiFromSd      = false;
};

static const uint8_t HOTKEY_COUNT = 22;
// 0-9 old binds; 10-15 empty; 16 = TASKS; 17 = SNAP; 18 = DESK;
// 19 = GPS; 20 = MESH; 21 = FM RADIO (unbound by default).
struct HotkeyConfig {
    char key[HOTKEY_COUNT] = {
        'a', 'l', 'p', 'e', 'b', 'i', 's', 'h', 'r', 'f',
        0, 0, 0, 0, 0, 0, 't', 0, 0, 0, 0, 0
    };
};
static const uint8_t HOTKEY_RADIO = 8;

struct XferConfig {
    char ssid[33] = "0N3P0rK";
    char pass[65] = "0N3-P0rK";
};

class Config {
public:
    static bool init();
    static bool save();
    static bool saveClock();
    static void applyRadioPack(uint8_t pack);
    static void resetRadio();
    // Mark the current radio config as hand-tuned: PACK in the UI flips to
    // CUSTOM, future applyRadioPack() calls from presets stop auto-overwriting
    // the user's knobs. Called by the settings UI whenever any radio knob
    // (other than PACK / HS METHOD) is edited.
    static void markRadioCustom();

    static PersonalityConfig& personality() { return personalityConfig; }
    static RadioConfig& radio() { return radioConfig; }
    static BleConfig& ble() { return bleConfig; }
    static GpsConfig& gps() { return gpsConfig; }
    static ClockConfig& clock() { return clockConfig; }
    static MeshConfig& mesh() { return meshConfig; }
    static HotkeyConfig& hotkeys() { return hotkeyConfig; }
    static XferConfig& xfer() { return xferConfig; }
    static void setPersonality(const PersonalityConfig& cfg);

    static bool isZombieSkinUnlocked();
    static bool registerNightWolfBite();
    static void becomeZombie();
    static void cureZombie();
    static bool isSDAvailable();

private:
    static PersonalityConfig personalityConfig;
    static RadioConfig radioConfig;
    static BleConfig bleConfig;
    static GpsConfig gpsConfig;
    static ClockConfig clockConfig;
    static MeshConfig meshConfig;
    static HotkeyConfig hotkeyConfig;
    static XferConfig xferConfig;
    static bool initialized;
};
