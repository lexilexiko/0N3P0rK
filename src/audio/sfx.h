/**
 * SFX - Non-blocking Sound Effects Module for Porkchop
 *
 * ==[ CHEF'S AUDIO ]== central beeps, no delay(), callback-safe enqueue.
 * 
 * CRITICAL: All sounds are non-blocking. Call SFX::update() from main loop.
 * Safe to call SFX::play() from anywhere including WiFi promiscuous callbacks.
 */

#ifndef SFX_H
#define SFX_H

#include <stddef.h>
#include <stdint.h>

namespace SFX {

// ==[ EVENTS ]== safe to call from anywhere
enum Event {
    NONE = 0,
    
    // === OINK MODE ===
    DEAUTH,             // deauth sent - low kick drum
    HANDSHAKE,          // complete handshake - victory arpeggio + morse GG
    PMKID,              // PMKID captured - quick double-tap
    NETWORK_NEW,        // new network found - soft tick
    
    // === SPECTRUM MODE ===
    CLIENT_FOUND,       // new client detected - high pip
    SIGNAL_LOST,        // signal lost - descending tones
    CHANNEL_LOCK,       // channel locked for monitoring
    REVEAL_START,       // client reveal mode started
    
    // === GAMIFICATION ===
    ACHIEVEMENT,        // achievement unlocked - fanfare
    LEVEL_UP,           // level up - ascending celebration
    JACKPOT_XP,         // 5x XP jackpot - rising arp
    ULTRA_STREAK,       // 20 capture streak - epic fanfare
    CHALLENGE_COMPLETE, // daily challenge done - rising tones
    CHALLENGE_SWEEP,    // all 3 challenges done - victory fanfare
    
    // === BLE SYNC ===
    CALL_RING,          // incoming call from Sirloin
    SYNC_COMPLETE,      // sync finished successfully
    
    // === SYSTEM ===
    ERROR,              // error buzz
    CLICK,              // UI click
    MENU_CLICK,         // menu navigation click
    TERMINAL_TICK,      // short terminal tick (boot variation)
    BOOT,               // device boot sequence
    PIGSYNC_BOOT,       // extended boot sequence for PIGSYNC
    
    // === SPECIAL ===
    SIREN,              // police siren effect (replaces flashSiren audio)
    YOU_DIED,           // Dark Souls style death sound

    // === UI FEEDBACK ===
    MODE_ENTER,         // mode transition in - quick ascending pair
    MODE_EXIT,          // mode transition out - quick descending pair
    CONFIRM,            // positive confirmation (settings saved)
    TYPING_KEY,         // ultra-short keystroke tick
    BACK_NAV,           // back/escape navigation

    // === PIG VOCALIZATIONS ===
    OINK_HAPPY,         // nasal descending ~300-150Hz
    OINK_GRUNT,         // low guttural burst ~120-100Hz
    OINK_SQUEAL,        // high ascending ~800-1200Hz
    OINK_CURIOUS,       // questioning upward ~400-600Hz

    // === AMBIENT SCANNING ===
    SONAR_PING,         // minimal single blip
    RADAR_SWEEP,        // subtle rising sweep
    SCAN_TICK,          // quiet periodic tick

    // === AMBIENT BIRDS ===
    BIRD_HIT,           // wave zaps bird - short electric zap
    BIRD_IMPACT,        // bird hits ground - low thud + crackle

    // === SCENE FX ===
    THUNDER,            // storm crack - low boom + sizzle
    WOLF,               // visitor growl / howl stub
    WOLF_HIT,           // pig smacks wolf — short yelp
    JUMP,               // pig hop - short rising boing
    ATTACK_HOP,         // pounce / stomp attack
    RAIN_TICK,          // quiet ambient drip (rain) — keep very soft
    IR_FIRE,            // IR blaster charge / laser zap (play before mute TX)
    DIG                 // soft earthy scrape when the pig digs
};

// Initialize audio system (call once at startup)
void init();

// Queue a sound event (callback-safe, ring buffer)
// Safe to call from WiFi promiscuous callback, BLE callback, anywhere
void play(Event event);

// Pump audio from main loop - MUST be called regularly (~every 10-50ms)
// Returns true if still playing
bool update();

// Is anything currently playing?
bool isPlaying();

// Stop current playback and clear queue
void stop();

// Hard mute reasons (OR'd). play() silent while any reason is set.
// IR bitbang and G0 screen-off stack without clobbering each other.
static constexpr uint8_t MUTE_IR         = 1u << 0;
static constexpr uint8_t MUTE_SCREEN_OFF = 1u << 1;
static constexpr uint8_t MUTE_MP3        = 1u << 2;
static constexpr uint8_t MUTE_UPLOAD     = 1u << 3;

// setMuted(true/false) toggles MUTE_IR (legacy IR paths)
void setMuted(bool muted);
// G0 brightness-0: silence everything until screen wakes
void setScreenOffMuted(bool muted);
// MP3 player is streaming music: no beeps over the song
void setMp3Muted(bool muted);
// wpa-sec/pwncrack/OHC batch upload: unlike the other mute reasons this
// also forces M5.Speaker's volume to 0 (not just stop()+block play()) —
// that's specifically what frees the speaker driver's own RAM, and a
// TLS-arena batch upload is exactly when every KB back matters. Restores
// the normal personality volume curve when turned off.
void setUploadMuted(bool muted);
// Any reason active?
bool isMuted();
// Current mute bit mask (debug / diagnostics)
uint8_t muteMask();

// Direct tone access (for special cases)
void tone(uint16_t freq, uint16_t duration);

// Re-apply the personality volume curve after another subsystem changed the
// M5.Speaker master volume (the MP3 player drives it for playback).
void refreshVolume();

// Restart the speaker driver and report the heap released by the previous
// driver instance, if it could be measured.
bool restartSpeaker();
size_t speakerHeapEstimate();

}  // namespace SFX

#endif  // SFX_H
