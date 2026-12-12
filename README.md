## ❄️🎄 Merry Christmas & Happy Holidays! 🎄❄️

To everyone who supports 0N3P0rK and everyone who helped bring it to life:
thank you for the ideas, testing, feedback, and contributions. Wishing you a
happy upcoming Christmas!

A special Christmas greeting to my friend [@0ct0sec](https://github.com/0ct0sec),
and thanks for the support and inspiration.

---

# 0N3P0rK — Project guide

**Current version: 1.4.6**
Firmware for **M5Cardputer** / **Cardputer ADV** (ESP32-S3).

**Idea in one line:** a living pig on a small farm (Tamagotchi-style), and a Wi‑Fi / radio lab in the same barn.

> Think Tamagotchi first. The radio is in the barn.

This guide covers the current device features, setup, and everyday use.
For the chronological list of changes, see the
[version history](README_HISTORY.md).
Secret menu codes are **not** listed here (keep them private).

> **Release note:** version **1.4.6** adds live-weather season control,
> real sunrise/sunset transitions, a persistent METEO on/off switch, improved
> Wi-Fi time sync, and working custom SD folders for captures, music, and IR.
> Live clock HUD now shows only the time.

---

## Table of contents

1. [Hardware](#hardware)
2. [Flash & build](#flash--build)
3. [First minutes](#first-minutes)
4. [Basic controls](#basic-controls)
5. [Farm & pig](#farm--pig)
6. [Seasons & unlock roadmap](#seasons--unlock-roadmap)
7. [Radio & tools](#radio--tools)
8. [BadUSB and BadBLE](#badusb-and-badble)
9. [DESK](#desk)
10. [GPS / location tracker](#gps--location-tracker)
11. [Meshtastic](#meshtastic)
12. [System settings](#system-settings)
13. [XFER file transfer](#xfer-file-transfer)
14. [FILES — SD File Manager](#files--sd-file-manager)
15. [Music (MP3 player)](#music-mp3-player)
16. [FM Radio](#fm-radio)
17. [InspectorPig](#inspectorpig-inspect)
18. [PigPass](#pigpass)
19. [SD layout](#sd-layout)
20. [Web site](#web-site)
21. [Version history](#version-history)
22. [Legal & credits](#legal--credits)

---

## Hardware

| | |
| --- | --- |
| Boards | **M5Cardputer** (original) and **M5Cardputer ADV** |
| MCU | ESP32-S3 (StampS3), 240 MHz |
| Flash | 8 MB — large app partition; internal LittleFS **512 KB** (not used for user loot) |
| Display | 240 × 135 ST7789 — top bar + farm field + bottom bar |
| Keyboard | Original: 74HC138 matrix · ADV: TCA8418 |
| USB | CDC serial — pick COM yourself (VID `303A`) |
| GPS / LoRa | Grove NMEA on the original Cardputer; GPS UART and optional SX1262 Meshtastic radio on the ADV LoRa cap |
| SD | SPI: CS **12**, MOSI **14**, MISO **39**, SCK **40** |

Same firmware `.bin` for original and ADV.  
After changing partition tables from older builds: **erase flash once**, then flash.

All handshakes, wordlists, talk files, and the file manager live on **SD** (not internal flash).

---

## Flash & build

### Ready binary

```text
esptool.py --chip esp32s3 --port COMx write_flash 0x0 0N3P0rK_v1.4.6_*_Full.bin
```

Or **M5Launcher** with a `*Launcher*.bin`.

### Web installer

[lexilexiko.github.io/0N3P0rK](https://lexilexiko.github.io/0N3P0rK/) — Chrome / Edge / Opera (Web Serial).  
Lists `.bin` under `docs/firmware/` (Direct/Full vs Launcher labels).

### From source (PlatformIO)

```text
pio run
pio run -t upload --upload-port COMx
```

- Platform: `espressif32@6.12.0`  
- Artifact: `.pio/build/m5cardputer/firmware.bin`  
- Version injected from `platformio.ini` → `custom_version`

### Updating from an older build

1. Back up the SD card, especially `/0N3P0rK/handshakes/`, `Passworld/`, and any
   sync credentials.
2. Flash the new `firmware.bin`.
3. If the partition table changed since the previous installation, erase flash
   once before flashing.
4. Insert the SD card and reboot.
5. Open **SET → STATUS** and confirm that the displayed firmware version is
   `1.4.6`.

Existing SD captures are not removed by a firmware update. NVS settings are
loaded with compatibility defaults when an older configuration does not contain
newer fields.

---

## First minutes

1. Insert a **FAT32** microSD before boot (loot / talk / wordlists).
2. Device boots to the **farm** with the pig.
3. Open **SETTINGS** from the menu.
4. Use **RADIO** for capture, **LOOT** for captures and service sync, and
   **FILES** to browse and manage SD files.
5. Play on the farm: walk, jump, seasons, wolf, XP — features unlock as the level grows.

## Basic controls

The exact key labels are shown in the bottom hint bar and may be changed under
**SET → KEYS**.

| Control | Typical action |
| --- | --- |
| `^` / `v` | Move the selection up / down |
| `ENT` | Open, confirm, or start the selected item |
| `ESC` | Go back or close the current page |
| `SPACE` | Farm attack-hop; in Spectrum, perform the current action |
| `Z` | Skip the current radio target for this capture session |
| `G` / `0` | Dim or suspend the farm presentation while supported radio work continues |

### Main menu flow

1. Open **ATTACK** from the main menu.
2. Choose **LIGHT** for passive capture, **AGGRO** for active capture on
   authorized networks, or **STOP** to stop the radio.
3. Use **SET → RADIO** to configure hopping, locking, deauthentication,
   handshake method, capture format, and targeting behavior.
4. Use **LOOT** to inspect files and synchronize captures with WPASec,
   Pwncrack, or OnlineHashCrack.
5. Use **SET → STATUS** to check board, SD, Wi-Fi, heap, and firmware state.

Only test networks and devices that you own or are explicitly authorized to
assess. Active radio features must not be used against third-party networks.

---

## Farm & pig

### Scene (how the picture is built)

Z-order (back → front), modular files under `src/piglet/`:

| Module | Role |
| --- | --- |
| **sky** | Day/night gradient, moon, stars |
| **weather** | Clouds, rain, snow precip |
| **seasonal_fx** | Leaves, snow/sand banks, sandstorm, lightning FX |
| **ground** | Grass / pavement / sand dunes + treadmill scroll |
| **trees** | Trees, bushes, CITY stall/trash/lamp, DESERT palms/cactus |
| **props** | Seasonal daily objects (hive, snowman, fox, fire, …) |
| **avatar** | Player pig + movement |
| **friend_pig** | Companion pig (lv 40+) |
| **cards_table** | Playable card-duel table (lv 45+) |
| **wolf** | Animated visitor; can target player or friend |
| **mood** | Stats, speech bubbles, monologues |
| **credits** | Level-50 thank-you roll |

### Controls (farm, typical)

- `,` / `/`: walk; `;`: jump; `SPACE`: attack-hop; `.`: sit / dig
- Tap `.` once to sit. After the sit animation finishes, release and hold `.` again to dig.
  Digging rocks the head and tail, throws season-themed ground debris, and plays
  a scrape. Release to stop digging; the pig stays seated. The sit key is ignored
  during jumps and attack-hops.
- **ANIM TEST** (SCENE): cycle demos with `-` / `=` on the farm  
- **G0**: screen/sound off while some radio work can continue (as designed for capture)

### Wolf visits

The wolf now enters with short walking steps and pauses before deciding what
to do. Some night visits are peaceful: the wolf curls up, closes its eyes, and
rests before leaving. Other visits pause briefly, then continue into the usual
chase behavior.

Digging debris follows the farm season: soil and grass in spring/summer, soil and
leaves in autumn, snow in winter, sand in the desert, and scene-tinted soil in
RETRO / NOIR / CITY. Ants appear outside winter and RETRO.

### Personality / SCENE menu (highlights)

- Name, skin, season, sky mode, scroll speed, and a cyclic field width from
  **240 to 1230 px**. The field keeps scrolling across its boundary; its width
  sets the loop length.
- **SEASON → REAL** uses the enabled METEO city's temperature and weather
  conditions. Other seasons use the original in-game weather and season cycle.
- **PIG → TREES → FLORA** — set fruit trees, decorative trees, and bushes
  independently from **1 to 3** each.
- Trees and bushes are distributed across the configured field, regrow after
  being broken, and collapse for regrowth after about **60 seconds**.
- **PIG → TREES**, **EFFECTS**, and **OTHER** group the scene settings; the
  pig, season, and sky controls remain near the top of PIG.
- **LIFE** — pig keeps living while tools run  
- Layer toggles (grass, trees, weather, mood, wolf…)  
- **TALK SEC** — monologue interval  
- **PROPS** / **FRIEND** on/off (when unlocked)  
- **UNDERGROUND** on/off for the animated ant-farm footer
- **CODE** — private unlock strings (not documented publicly)

### Living underground

The bottom bar can show a scrolling underground scene with ants that wander
through branching tunnels. Tunnels appear, age, and are dug again. Thick,
forked tree and bush roots follow the plants as they grow, collapse, and scroll;
small grass roots remain in every season. Seasonal soil colors match the scene.
City props such as lamps, stalls, and trash cans have no roots. Toggle the whole
scene under **PIG → UNDERGROUND**.

### Card duel

At level **45**, jump onto the farm card table to start a playable duel. Choose
two cards from the five-card hand; the rival chooses its own pair. Attack,
defense, healing, and occasional combo cards resolve in two exchanges. Win two
rounds to win the match.

The duel shows current/max HP, round and match score, card strength, and a
mirrored combat summary for both sides. The previous turn's damage and healing
remain visible while choosing the next hand. Cards animate with fire, shield,
or healing-drop effects; attacks, defenses, and heals have distinct impact
animations and sound cues.

| Key shown in the duel hint | Action |
| --- | --- |
| `1`–`5` | Select or unselect a card; choose two |
| `ENT` | Play the selected cards, continue after a round, or confirm the result |
| `ESC` | Leave the duel |

The on-screen hint changes with the duel phase, for example
`1-5 PICK 2 CARDS`, `1-5 CARD ENT PLAY`, and `ENT NEXT`; press `ESC` to leave.

### XP

- Soft early ramp; from mid-levels a **flat** cost so late levels stay reachable  
- **Max level 50**
- The farm bottom bar shows progress toward the next level and the XP needed.
- When eligible, each XP award has a **1-in-100** chance to start a temporary
  boost. A **30-, 60-, or 90-minute cooldown** follows each boost. Boosts last
  **30 seconds to 5 minutes**; shorter boosts can reach **×100**, while a
  5-minute boost is capped at **×10**. A toast and jackpot sound announce it,
  and the farm bar shows its multiplier and timer.

---

## Seasons & unlock roadmap

### Seasons

| Season | Feel |
| --- | --- |
| Spring / Summer / Autumn / Winter | Classic farm + FX |
| **RETRO** | Old-film mono look |
| **NOIR** | Night alley mood |
| **CITY** (lv 25) | Urban ground, stall, trash, lamp, dirty skin option |
| **DESERT** (lv 30) | Sand dunes, palms, cactus, sandstorm, coyote palette, no rain, bright sky |

The **SEASON** setting also has **AUTO** and **REAL** modes. AUTO keeps the
game's cycling seasons; selecting a season locks that game season. REAL is
available when METEO is enabled and a city is selected: temperature maps to
seasons as `≤0°C` winter, `>0–10°C` spring, `>10–20°C` autumn, and `>20°C`
summer.
In REAL, current weather conditions drive the farm weather, and the sky fades
through twilight around the selected city's actual sunrise and sunset.

### Level roadmap

| Level | Unlocks |
| ---: | --- |
| Early | Skins, gold apples, core farm |
| 15 / 18 | RETRO / NOIR |
| **25** | **CITY** |
| **30** | **DESERT** |
| **35** | Seasonal **props** system |
| **40** | **Friend** pig |
| **45** | **Playable card duel** |
| **50** | **Credits** (~10 s, cannot skip) |

### Seasonal props (once per **game-day** ≈ 360 s)

Spawn **off-screen** ahead of walk; toast only when visible.

| Season | Object |
| --- | --- |
| Summer | Hive + bees (chase when near) |
| Winter | Snowman (jump to break) |
| Autumn | Sleeping fox + Zzz (leaves when you leave) |
| Spring | Campfire after storm lightning (burns ~½ game-day) |
| City | Box + stray cat |
| Desert | Sand skull |

**ANIM TEST** can force prop demos without spending the daily slot.

---

## Radio & tools

### Handshake capture (Cap)

- Main goal: catch handshakes (PCAP / hashcat **22000** material)  
- Methods + packs (including dedicated tuning paths for PCAP vs 22000)  
- Modes such as aggressive / pinned targeting  
- Skip network (e.g. **Z**) — ignore for the current session  
- Bottom bar status while capturing  
- Loot on **SD** under the project tree  

Capture workflow:

1. Insert the SD card before starting the radio.
2. Select **ATTACK → LIGHT** or **ATTACK → AGGRO**.
3. Leave the device running while it scans and records valid handshake
   exchanges.
4. Press **STOP** before opening **LOOT**. The capture buffers are flushed and
   released before file synchronization.
5. Open **LOOT** and select the WPASec, Pwncrack, or OHC tab.
6. Use the upload action for captured files. Use the result/download action
   only after the remote service is reachable (WPASec / Pwncrack only — see
   the OnlineHashCrack note below).

The capture path writes classic PCAP files and prepares Hashcat 22000 material
when enough valid handshake data is available. Incomplete, oversized, or
invalid files are rejected instead of being presented as successful captures.
When a PCAP for a BSSID already exists with a complete global header, a new
capture is refused rather than appended to that file. This protects existing
captures from repeated handshakes; it checks the header only and does not
repair or validate all packet records in an older file.

### Checking a capture before upload (LOOT → `i` / `I`)

The handshake inspector is wired straight into **LOOT**, so the capture already
in front of you can be vetted without leaving the list:

| Key | Action |
| --- | --- |
| `i` | Check the highlighted capture → `/0N3P0rK/inspector/<capture>.txt` |
| `I` | Check **every** capture in `/0N3P0rK/handshakes/` → `/0N3P0rK/inspector/report.txt` |

Both keys work from the list and from the open card (`ENT`), and both answer
with a toast: `GOOD 92/100 SAVED`, or `12 FILES  OK 9` for the whole folder.

The run is **headless**: no mode switch, no list, no report screen — the
inspector's view buffers are never allocated for it. Press `i` before `U` / `S`
and the upload only ever carries a capture that really holds a handshake.

### OnlineHashCrack (OHC tab)

The third **LOOT** tab uploads captures to the public OnlineHashCrack WPA API.

| | |
| --- | --- |
| Endpoint | `POST https://api.onlinehashcrack.com` (multipart) |
| Credential | the email of an existing OnlineHashCrack account — **no API key** |
| Fields | `email`, then `file` (`.cap` / `.pcap` / `.pcapng`, up to 200 MB) |
| Setup | drop the address in `/0N3P0rK/ohc/email.txt` |

`GET` / `POST` notes:

- The tab lists the same `.pcap` captures as **WPASEC**, but points at a
  different service, so a capture can be sent to both.
- Switch tabs with `<` (back) and `>` (forward); the order is
  WPASEC → PWNCRACK → OHC.
- `S` uploads every capture that was not sent yet, `U` uploads the selected
  one. `D`, `R`, `T` and the paging keys work exactly as in the other tabs.
- Rows show `[--]` for local and `[..]` for already sent. This tab never shows
  `[OK]`: see the limitation below.
- WPA captures (hashcat mode 22000) do **not** count against the account's
  monthly task quota.

**Results cannot be downloaded.** OnlineHashCrack deletes the uploaded capture
immediately after extracting the PMKID/EAPOL hash and publishes the outcome in
the web dashboard (`https://onlinehashcrack.com/tasks`) and by email. There is
no potfile endpoint, unlike WPASec and Pwncrack — so `Q` / *pull results* only
raises a notice on this tab. Check the dashboard for cracked passwords.

Uploads are acknowledged from the JSON batch summary, which distinguishes three
outcomes: accepted, `already_sent` (kept from re-sending), and `no_hash_found`
(the capture held no usable handshake — it stays listed as local).

Set the address once. An empty file disables the tab.

#### If only some captures arrive

- `S` sends **every** unsent capture. `U` sends **only the highlighted row** — a
  single upload is the normal outcome of pressing `U`.
- When a batch stops early or part of it is rejected, the sync screen shows
  `up<n>/<total> !<reason>` instead of a plain `OK`. The serial console prints
  one line per capture with the server's own `acc` / `skip` / `rej` counters and
  the rejection message.
- Captures answered with `no_hash_found` contain no usable PMKID/EAPOL. They
  stay listed as local and are retried on the next run, because a re-capture of
  the same BSSID overwrites the file with a better handshake.
- The upload loop compacts the heap between captures. TLS needs one large
  contiguous block, and the heap left behind by the previous session is what
  used to cut a batch short after the first file.
- Only `.cap` / `.pcap` / `.pcapng` are accepted. `.22000` files are deliberately
  **not** sent: the public endpoint answers HTTP 400 for them, and the capture
  already carries the same handshake for the server to extract. Use a capture,
  not a hash line.
- Before contacting the service, each file's container is verified locally. A
  file that is not PCAP/PCAPNG is refused as `not a capture (xxxxxxxx)`, and one
  that holds only the 24-byte global header with no packet as
  `no packets (Nub)`. OnlineHashCrack reports both as *unsupported file type*,
  so this check turns the remote error into a readable local reason and saves the
  TLS session.
- A failed or partial transport is retried once immediately, and a file that
  still cannot be sent is skipped **without** ending the batch. Only three
  consecutive heap failures stop a run, and the remaining captures stay unmarked
  so the next run picks them up.
- Every run writes a report to **`/0N3P0rK/ohc/last.log`** — open it from
  **FILEMGR** on the device or pull it over **XFER**. One line per capture:

  ```text
  # 0N3P0rK OHC build=1.3.5
  # queued=12 email=you@example.com
  # name|bytes|magic|status|acc|skip|rej|detail
  488F5A623215.pcap|1240|D4C3B2A1|ok|1|0|0|-
  80E3704C21A7.pcap|24|D4C3B2A1|bad|0|0|0|no packets (24b)
  4C1F3D0A9B77.pcap|?|?|heap|0|0|0|low heap 11/19K
  # done up=1 already=0 no=1 fail=1 reason=-
  ```

  `status` is `ok`, `already`, `nohash`, `bad`, `heap` or `fail`; `bytes` and
  `magic` prove whether the file on the card is a real capture. This file is the
  fastest way to diagnose a run without a serial console.

Sending raw `.22000` hash lines is only possible through the authenticated
OnlineHashCrack API v2 (`POST https://api.onlinehashcrack.com/v2` with an
`sk_`-prefixed key, `action: add_tasks`, `algo_mode: 22000`), which needs a
verified account. Note that v2 caps each hash string at 512 characters, so full
EAPOL pair lines do not fit — only PMKID lines do. This firmware therefore keeps
to the keyless capture endpoint.

### Radio configuration

The **SET → RADIO** page contains the stable radio controls:

- channel hop set and timing: **HOP MS** sets the normal interval, while
  **MIN DWELL** can be `OFF` or `50–600 ms` and acts as a lower bound;
- lock timing and lock-on-handshake behavior;
- handshake method and fallback selection;
- deauthentication and EAPOL/PMKID options;
- RSSI filtering and kick burst count;
- PCAP format and maximum capture size;
- **RING** queue capacity and **PENDING** concurrent handshake capacity.
  **PENDING** can be set from `4` to `16` in steps of `2`; larger values let
  the sniffer track more unfinished BSSID/client handshakes at once, at the
  cost of roughly 2.2 KB of RAM per slot;
- **AUTO SKIP** controls whether a network is added to the persistent skip
  list after its selected handshake depth is successfully written to PCAP
  and confirmed in `.22000`. The persistent list holds up to 64 networks;
  session-only skips have a separate 16-network limit.
- handshake depth and target hold behavior. **HS DEPTH** is user-controlled:
  `M1–M2` is the default; select `+M3` or `FULL` yourself when needed.

Radio **PACK** presets do not force deeper handshake capture: their configured
depth remains `M1–M2`. The **SOFT** pack performs passive capture without
transmission actions; the sniffer still listens and saves captured data.
**FOCUS** no longer double-counts successfully transmitted broadcast frames in
its displayed frame total.

For contributors, the [capture-method guide](src/cap/methods/README.md) and
[radio-pack guide](src/cap/packs/README.md) explain how to add methods and
presets, how RADIO → EDIT knobs map to a method, and how frame accounting works.

The **PACK** selector applies a tested group of radio values. Editing
individual values marks the profile as custom. **RADIO → RESET** restores the
stock radio profile without deleting files from the SD card.

During capture, press `Q` to open the persistent network skip list. It shows
enabled saved ignores and networks detected in the current capture session;
older saved entries that are not currently ignored are hidden. Use `;` / `.`
to move, `ENT` to enable or disable skipping, and `ESC` to return; capture
reception pauses while the list is open and resumes in the same session.
Pressing `Z` skips the focused network immediately and saves it as enabled.
The list is stored in `/0N3P0rK/radio_skip.csv` (up to 64 networks); when the
SD card is unavailable, `Z` only skips for the current capture session and
shows that the persistent save did not succeed.

### Spectrum

Open **ATTACK → SPECTRUM** to view nearby 2.4 GHz activity, detected access
points, clients, channels, authentication type, and PMF information. Press
`ENT` on a network to lock its view. The signal display uses seasonal colors,
a more visible noise trace, and a dotted selected-network profile; the signal
history uses horizontal density steps. Spectrum can suspend the farm scene to
reduce CPU work while it is active.

## BadUSB and BadBLE

The **CONNECT → BADUSB** tool provides authorized HID automation over either
USB HID or BLE HID. Use it only with computers and phones that you own or are
explicitly authorized to test.

### Tabs and controls

| Key | Action |
| --- | --- |
| `1` | Scripts tab |
| `2` | Live typing tab |
| `3` | Preset panel |
| `U` | Select USB HID |
| `B` | Select BLE HID |
| `P` | Toggle PC / phone preset profile |
| `C` | Connect or advertise the selected HID transport |
| `R` | Rescan `/0N3P0rK/badusb/` for scripts |
| `^` / `v` | Move selection up / down |
| `ENT` | Run a script, arm Live typing, or execute a preset |
| `FN` + `ESC` | Disarm Live typing |
| `ESC` | Exit BadUSB |

The screen shows the selected transport, profile, connection status, and a
small status indicator. USB mode waits for a mounted USB HID host. BLE mode
advertises as `0N3P0rK` and may display a pairing PIN.

### Script files

Scripts are plain UTF-8 text files stored in:

```text
/0N3P0rK/badusb/
```

Only `.txt` files are listed. The parser supports comments, text, delays,
default delays, repeated actions, modifier combinations, and common special
keys:

```text
REM Open Notepad on a Windows test machine
DEFAULT_DELAY 80
GUI R
DELAY 400
STRING notepad
ENTER
STRING Hello from 0N3P0rK
```

Supported timing commands include `DELAY`, `DEFAULT_DELAY` (also
`DEFAULTDELAY`), and `REPEAT`. Keep scripts short and test them on a
non-production device first. Leaving the BadUSB screen or pressing its exit
key stops the HID session and releases pressed keys.

## DESK

**CONNECT → DESK** shows your own PC's monitor on the Cardputer. The pig and
that PC must already share the home Wi-Fi saved under **CONNECT → WIFI**. Use
it to watch the computer from another room.

The PC needs Python 3 on PATH. **CONNECT**, **INSTALL**, and **DELETE** also
need the USB cable plugged into that PC. Leave the PC keyboard alone while the
Cardputer is typing. Before each command the device sends Win+Space once, which
selects the next Windows input language. With Russian and English installed,
that switches Russian to English.

### Menu

| Item | Action |
| --- | --- |
| **CONNECT** | Runs `on3desk.py` that is already on the PC |
| **INSTALL** | Writes the script, then installs `mss`, `opencv-python`, and `numpy`, and starts it |
| **DELETE** | Stops only processes whose command line matches `on3desk.py`, then removes the file |
| **WIFI** | With USB, opens a CMD window. Press `1` on the pig to start the install. Without USB, the screen shows the CMD lines to type |
| **INFO** | Five pages: menu, picture, pan, start, and the SD file |

### Controls

The bottom bar names the keys for the current screen.

| Key | Action |
| --- | --- |
| `^` / `v` | Move in the menu. On the picture, pan up / down (`;` / `.`) |
| `<` / `>` | On the picture, pan left / right (`,` / `/`) |
| `ENT` | Open the selected item |
| `ESC` | Back one step. On the DESK list, leave DESK. On the live picture, `ESC` does nothing |
| `FN` + `ESC` | Leave DESK from any screen |
| `BKSP` | Hide the window onto the farm, or show it again. The session keeps running |
| `=` / `+` | Zoom in |
| `-` | Zoom out |
| `SPACE` | Full screen |
| `P` | Pause the picture |

While the window is hidden, `ESC` leaves to the menu, the same way as the
other tools. `BKSP` and `ESC` also work during the home Wi-Fi join and the USB
wait.

### Picture and file

Frames arrive as JPEG over UDP port **1234**. The live view is only the
monitor picture; PC audio is not streamed.

At boot the device writes `/0N3P0rK/on3desk.py` on the SD card. After DESK
joins the home network, that file is rewritten with the Cardputer's address.
The PC console is minimized so it does not cover the desktop.

DESK takes heap for the picture buffer, the served script, and the UDP socket
only while a session needs them. Leaving the session, **STOP** on the DESK row
in **TASKS**, or **STOP ALL** returns that memory. The row shows `HEAP nK`
while those buffers are held.

## GPS / location tracker

**GPS** is a small live position screen that reads NMEA sentences from a GPS
module and plots the current fix, local trail, and world position on the
farm-sized display. It can also keep tracking in the background when its screen
is closed.

### Hardware and connection

- Original **M5Cardputer**: Grove GPS on the dedicated GPS port (UART2; default
  RX GPIO **1**, TX GPIO **2**)
- **Cardputer ADV**: GPS UART on the LoRa cap (default RX GPIO **15**, TX GPIO
  **13**). Meshtastic radio use is separate; simultaneous GPS and LoRa operation
  has not been verified on hardware.
- Protocol: standard NMEA `GGA` / `RMC` sentences over UART
- The M5Stack **Unit GPS v1.1 (AT6668)** uses **115200 baud** by default on
  Grove; the ADV GPS UART preset also uses **115200 baud**. Older GPS units may
  use **9600 baud**. Supported rates are **9600**, **19200**, **38400**,
  **57600**, and **115200**.

### GPS settings and background tracking

Open **SETTINGS → GPS** for the GPS controls:

| Setting | Action |
| --- | --- |
| **GPS** | Start/stop tracking; the setting is saved and enabled GPS resumes after reboot |
| **GPS SRC** | Select Grove, ADV LoRa cap, or custom pins |
| **PWR SAVE** | Pause the GPS UART when the GPS view is closed and radio capture is idle |
| **TRACK INT** | Set the minimum seconds between trail points |
| **BAUD** | Select the receiver's UART speed |
| **RX PIN** / **TX PIN** | Change UART GPIOs; RX and TX must be distinct; editing either switches to custom |
| **TZ OFFSET** | Set the local time offset from UTC |
| **MAP STYLE** | Select the matching offline tile folder: DARK, OSM, VOYAGER, or TOPO |
| **GPS VIEW** | Open the live GPS display |

The source presets configure Grove at UART2 / GPIO 1/2 / 115200 baud, or ADV cap
at UART1 / GPIO 15/13 / 115200 baud. **CUSTOM** keeps the selected board's
separate pin and baud settings. Changing source, baud, or pins while GPS is
running reopens the UART immediately. **PWR SAVE** is off by default; when on,
the GPS UART pauses outside the live GPS view and radio capture, then resumes
when needed. The receiver itself remains powered. Use **TASKS → GPS → ENT** to
check status or force-stop the service. Leaving the live view with `ESC` returns
to the menu but does not stop tracking.

If using an older receiver (for example, the original M5Stack Unit GPS with
AT6558), select **GPS SRC → CUSTOM** and set its documented baud rate (commonly
9600). The AT6668 preset is intended for Unit GPS v1.1.

### What the mode shows

The GPS screen has four views:

- **FIX**: current status, baud, satellite count, latitude, longitude, altitude,
  speed, and heading
- **WORLD**: movable, zoomable flat world map with a detailed land mask,
  shaded continents, grid lines, and the current GPS position
- **TRAIL**: local path around the last known position, with zoom width control
- **MAP**: street map centered on GPS, the last track point, or an available
  tile when there is no GPS fix; the position marker appears once GPS data exists

Use **1–4** to switch between GPS, WORLD, TRAIL, and MAP. On **WORLD**, use
**W/A/S/D** (or `;` / `,` / `.` / `/`) to pan and **-** / **=** to zoom from
level 1 (whole world) to level 4. On **MAP**, the same keys pan independently
of the live GPS position and zoom the offline tiles (zoom 2–18). The MAP image
fills the display area between the top and bottom bars; controls and periodic
map-provider attribution appear in the bottom bar, not over the map.

The **MAP** view reads offline raster tiles from the SD card at
`/0N3P0rK/maps/tiles/<style>/<zoom>/<x>/<y>.jpg` or `.png` (256×256 pixels;
zoom 2–18). Select the matching folder in **SETTINGS → GPS → MAP STYLE**
(`DARK`, `OSM`, `VOYAGER`, or `TOPO`).
`scripts/download_gps_map.py` is a standalone computer script; copy it to the
SD card yourself if you want to keep it there. It uses Python's standard
library; no extra packages are required. When launched from the SD card's
`/0N3P0rK/maps/` folder, it saves tiles there. Otherwise, on Windows it offers
a choice of detected removable drives or a local folder. You can also select a
destination explicitly with `--output E:\`. The resulting tiles are always
placed under `<destination>\0N3P0rK\maps\tiles\`. Choose a tile provider that
explicitly permits the requested downloads and offline use, and pass its
required attribution:

```powershell
python X:\0N3P0rK\maps\download_gps_map.py --lat <latitude> --lon <longitude> `
  --radius-km 5 --min-zoom 16 --max-zoom 16 `
  --folder dark `
  --url-template "<permitted-provider-url>/{z}/{x}/{y}.png" `
  --attribution "<required attribution>" --output X:\
```

For files already arranged as
`dark/3/0/7.jpg`, copy the `dark` folder into
`/0N3P0rK/maps/tiles/` and set **MAP STYLE → DARK**. It resumes existing tiles, limits the
download size, and accepts PNG or JPEG responses. The attribution is saved in
`maps/ATTRIBUTION.txt` and displayed on the map. Do not bulk-download from a
tile service unless its usage policy allows it. Map tiles are not bundled with
the firmware; without matching tiles the view reports `NO OFFLINE MAP TILES`.
When the SD card is mounted, the firmware creates `/0N3P0rK/maps/tiles/` and
the `dark`, `osm`, `voyager`, and `topo` style folders for your tiles.

On **TRAIL**, `-` / `=` change the trail width. GPS speed is ground speed from
the receiver, not satellite speed; values below 2.5 km/h are shown as
stationary to suppress GPS drift while standing still. `ESC` leaves the view;
tracking continues until disabled in **SETTINGS → GPS** or stopped from
**TASKS**.

### Fix and trail behavior

- A valid fix requires a good `GGA`/`RMC` sentence and a usable latitude/
  longitude pair.
- The mode keeps a small rolling trail and writes tracked points to
  `/0N3P0rK/gps/track.csv` on the SD card when storage is available.
- A new point is only recorded when it moves far enough from the previous one,
  and the configured **TRACK INT** has elapsed, so the track stays clean
  instead of filling with jitter.
- The FIX view displays receiver time adjusted by **TZ OFFSET**.
- When there is no fix yet, the screen reports `NO DATA`, `SEARCH`, or `STALE`
  depending on whether the receiver is only cold-starting or dragging old data.

This is a “quiet” utility tool: it captures position data without turning on the
radio stack. Its UART buffer and trail memory are freed when tracking is stopped.

## Meshtastic

**MESH** talks to Meshtastic nodes from a **Cardputer ADV with the CAP
LoRa-1262 (SX1262)**. The original Cardputer has no LoRa cap, so the radio
stays off and mesh memory stays free until **SET → MESH** is turned on.
Packet buffers and the radio driver are allocated only while mesh is enabled.
**TASKS** or the MESH toggle stops the radio and returns that memory. Leaving
the mesh screen with `ESC` does not stop it.

**SET → MESH** is the mesh setup page. It uses the same large rows, title, and
font as RADIO and the other settings pages. **OPEN** there, or
**CONNECT → MESH**, opens the mesh screen. The other node must use the same
region, modem preset, channel name, and PSK. The default is one channel:
**LongFast**, **EU868**, the Meshtastic default PSK, and short name **PIG**.
An empty channel becomes LongFast, an empty name becomes PIG, and an empty PSK
becomes the default. Frequency is chosen from the region unless a value from
137 to 960 MHz is set. These settings are also copied to `/0N3P0rK/PigMesh/cfg.bin`,
so a flash that clears NVS brings the same channel back.

| Tab | What it shows |
| --- | --- |
| **CHAT** | The channel. Turns yellow when a channel message is waiting |
| **PEOPLE** | Nodes this radio has heard. A waiting direct message turns the tab yellow, draws an envelope, and marks that row `SMS` |
| **RADIO** | This node. The `you` line ends with `KEY` or `NO KEY` |
| **SET** | The same knobs as **SET → MESH**, including separate chat-font and emoji sizes |

A direct message to this pig stays in that person's chat. It is not copied
into the channel. Other people's direct messages are ignored. Opening the
channel or that person's chat clears its unread mark. A short ring plays when
a message arrives while mesh is running in the background, including on the
farm. The ring stays quiet when that conversation is already on screen.

| Bar | Key | Action |
| --- | --- | --- |
| `</>` | `,` / `/` | Previous / next tab, on the strip and inside a page |
| `^/v` | `;` / `.` | Move up / down |
| `-` / `=` | `-` / `=` (or Shift+`,` / Shift+`.`) | Decrease / increase the selected SET value |
| `ENT` | Enter | Open the tab. Inside CHAT or a person's chat, write. Enter again sends |
| `ESC` | Esc | Back one level. From the tab strip, return to the menu. The radio keeps running |
| `BKSP` | Backspace | Delete one letter while writing. On PEOPLE, delete the selected person. Otherwise minimize |
| `FN` | Fn | Cycle **EN / RU / UA** for this session |

The writer keeps a large key map on the bottom. Small letters are shown until
Shift or Caps Lock is held, then the capitals. Typed text stays above the map.
Frequency and PSK editors stay ASCII. The bottom bar is prefixed with
**EN**, **RU**, or **UA**.

**CHAT FONT** and **EMOJI SIZE** are independent numeric scales from **1x**
through **10x**. The chat-font setting scales message text; the emoji setting
scales emoji images and glyphs. Emoji-only messages use a fixed-height card;
emoji scales up to the space available there. Inline emoji stay within the
text line height. Larger chat text still uses taller rows. The screen scrolls. The log
itself holds 32 channel lines, 16 direct messages per person, and 16 people.
When a list is full, the oldest entry drops. On PEOPLE, Backspace deletes
someone else and that person's direct-message file. You cannot delete yourself.

**EMOJI** selects **BUILTIN** pixel glyphs or **SD PNG** images. SD images go
in `/0N3P0rK/PigMesh/emoji/` and use uppercase code-point filenames such as
`u1F600.png`. In SD mode, a missing image is shown as `?` instead of silently
using a built-in glyph.

Direct messages use the other node's public key. Channel chat stays on the
channel PSK. This pig sends its own public key in NodeInfo, answers a NodeInfo
request addressed to it, and repeats that announcement after start. When
**RADIO** shows `KEY`, the other node can store the key and a direct message
can be sent. `NO KEY` means this pig has no key yet, so the other node will
refuse the direct message. A yellow `switch off  short range` line means the
antenna-switch supply did not answer. LoRa can still be up.

Heard nodes, settings, the channel conversation, direct messages, and the key
are saved under `/0N3P0rK/PigMesh`. The channel log is its own file for that channel,
region, and modem, so switching channel does not wipe the previous one. An
older `/0N3P0rK/PigMesh/chat.bin` is still read when those same settings match.

This is one Meshtastic channel on the firmware's region and modem presets.
The people list contains nodes this radio has heard. It is not a full
Meshtastic router.

## System settings

### Clock

Open **SET → SYSTEM → CLOCK** for time settings:

- **SET TIME** accepts local time as `HHMM` and keeps the current date.
- **SYNC WIFI** starts a one-shot sync each time selected. Every completed
  attempt rechecks the public-IP time zone before querying NTP; another press
  while the current attempt is still running is ignored. Wi-Fi is turned off
  when the sync finishes or when leaving the CLOCK page. Leaving during a sync
  cancels it.
- The sync detects the local UTC offset from the internet connection's public
  IP address; no city or time-zone setting is needed. IP-based location may be
  approximate, for example when using a VPN. If location succeeds but NTP
  does not, the offset is still saved and the current clock epoch is preserved;
  the displayed local time then follows the new offset.
- **CLOCK** switches between **LIVE** time and the **GAME** clock. In LIVE
  mode and with sky mode set to AUTO, the farm day/night scene follows local
  time; the HUD shows only `HH:MM`. GAME keeps the existing accelerated farm
  cycle.
- Time sync retries multiple NTP servers if a response is missed. If the
  network cannot provide a time, the CLOCK row shows a sync failure status.

The clock uses the device RTC when available. If RTC backup is unavailable, the
last manually set or synchronized time is restored from NVS after reboot; time
spent powered off cannot be counted without a battery-backed RTC.
Before the first successful Wi-Fi sync, local time uses UTC.
While the farm is visible, the bottom bar shows badges only for active
services: Wi-Fi, GPS, Bluetooth, MESH, MP3, FM Radio, and capture.

### METEO

Open **SET → SYSTEM → METEO** to search for and save a city. **METEO ON/OFF**
controls live weather requests and the farm's live temperature display; turning
it off preserves the selected city, while **CLEAR** removes it. METEO can stay
on to show the temperature even when SEASON is AUTO or manually selected, but
real weather effects and real sunrise/sunset transitions are used only with
**PIG → SEASON → REAL**. If REAL is selected while METEO is off, the farm falls
back to its in-game weather cycle.

### Extra SD folders

Open **SET → SYSTEM → FOLDERS** to configure an additional SD-card path for
each listed feature. Select a row and press `ENT` to browse the SD card.
Choose **SELECT THIS FOLDER** to save the folder shown at the top, or
**CLEAR CUSTOM PATH** to restore the default. Use `ENT` on a listed folder to
open it, `BKSP` to go up one level, and `ESC` to cancel. The selected path is
saved in device settings.

| Setting | Intended use |
| --- | --- |
| **CAPTURES** | Additional capture directory used by LOOT and capture sync/check workflows |
| **MUSIC** | Additional directory scanned by the MP3 player |
| **IR** | Additional directory for loading and using IR signal files |

All folder choices currently shown in the picker are connected to their
workflows. CAPTURES is shared by the capture-related tools; MUSIC and IR use
their own selected directories. Each default SD path continues to work when no
custom folder is selected.

### LED indicator

The Cardputer status LED is a built-in WS2812 RGB LED on GPIO 21. LED behavior
is controlled under **SET → SYSTEM**:

- **LED** enables or disables the indicator.
- **LED BRIGHT** sets brightness from 0 to 100 percent.

The LED is intentionally quiet to save battery:

| Device state | LED behavior |
| --- | --- |
| Normal farm / menu | Soft ambient color based on the selected season |
| Light capture | Off except for a short green blink when a handshake file is written |
| Aggressive or pinned capture | Off except for three green blinks when a handshake file is written |
| Other utility screens | Off |
| Disabled in `SET → SYSTEM` | Always off |

When GPS is running on the farm scene, its seasonal radio antenna grows in the
background behind the pig. Signal waves are green with a valid fix and yellow
while searching. Three airborne stomps break it; while GPS remains enabled,
it grows back after a short pause. The seasonal LED color is unchanged.

Brightness changes are applied immediately and are saved in the device
configuration. The LED is a status hint only; the display and serial log
remain the authoritative source for errors and connection details.

## XFER file transfer

**XFER** is the device's local Wi-Fi file manager. It creates a temporary
access point and serves a browser-based "0N3P0rK Commander" for managing the
SD card without removing it from the Cardputer.

### Starting XFER

1. Open **CONNECT → XFER**.
2. Connect a phone or computer to the Wi-Fi network shown on the Cardputer.
3. Open `http://192.168.4.1` in a browser.
4. Browse directories, download files, upload files, or delete files.
5. Press `ESC` on the Cardputer to stop XFER and turn off its access point.

The default network credentials are:

```text
SSID: 0N3P0rK
Password: 0N3-P0rK
Address: http://192.168.4.1
```

If the credentials were changed in the device configuration, always use the
SSID and password displayed on the XFER screen. The screen also shows the
number of connected stations and browser requests.

### File operations and safety

The web interface provides:

- directory browsing from the SD root;
- file downloads;
- multiple-file uploads into the current directory;
- file and empty-directory deletion;
- refresh and parent-directory navigation.

XFER is local to its temporary access point. It does not connect the device to
the home network or provide Internet access. The path handler rejects
`..` traversal and refuses deletion of the SD root, but the interface still
has write and delete access to SD files. Use a private test network and keep
important captures backed up before deleting or replacing them.

Starting XFER stops an active capture session and suspends the farm scene to
free radio and memory resources. Stop XFER before starting another Wi-Fi mode.

## FILES — SD File Manager

Open **FILES** from the main menu to browse and manage the microSD card. This
manager works with SD storage; it does not expose internal flash as a user
file system. Directories are navigable, the listing is sorted and scrollable,
and low memory is reported if only a partial listing can be built.

### Browse and manage

| Key | Action |
| --- | --- |
| `^` / `v` | Select the previous / next entry |
| `ENT` | Open a directory or file |
| `BKSP` / `ESC` | Go to the parent directory; exit at the SD root |
| `N` | Create a text file (opens it in the editor) |
| `M` | Create a folder |
| `R` | Rename the selected entry |
| `C` | Copy the selected file or directory |
| `V` | Mark the selected file or directory to move |
| `P` | Paste the clipboard into the current directory |
| `X` | Delete the selected entry after confirmation |
| `T` | Refresh the directory listing |

Pasting over an existing destination requires confirmation. Deleting a
directory removes its contents recursively, so check the selected path before
confirming.

### Preview and edit

- Text and configuration formats can be previewed, edited, and saved.
- JPEG, PNG, and BMP images open in the image preview.
- Other file types show file information; press `E` to try opening them as text.
- In text preview, `^` / `v` scroll and `E` enters the editor.
- In the editor, `ESC` saves changed text and returns to the list; Backspace
  deletes the character before the cursor. Cursor and line movement use
  `<`, `>`, `^`, and `v`.
- Create, rename, delete, and overwrite actions report failures and ask before
  destructive replacements.

Working buffers and directory entries are allocated while FILES is open and
released on exit. The text-edit buffer is allocated only for text preview or
editing.

### Other modes

| Mode | Role |
| --- | --- |
| **Spectrum** | Channel / air view; scene can suspend to save CPU |
| **PigPass** | Offline PSK try from captures + wordlist |
| **EvilPig** | Portal-style lab tool |
| **BLE / IR / USB SD** | Extra toys as implemented |
| **LOOT** | Browse captures and synchronize with supported services |

---

## Music (MP3 player)

**MP3** turns the Cardputer into an SD music player. Open it from the root
menu (**MP3**) and the farm is replaced by the cassette scene: track name,
position, spinning reels and a VU meter. The bottom bar becomes the transport.

### Keys

| Key | Action |
| --- | --- |
| `1` | Volume down 5% |
| `2` | Previous track |
| `3` | Play / Stop (Stop remembers the position) |
| `4` | Next track |
| `5` | Volume up 5% |
| `R` | Rescan the music folder |
| `ESC` | Exit MP3 |

When a track ends the player starts the next one and wraps around at the end
of the list. The volume is stored in the device configuration.

### Minimized over the farm

Backspace hides the scene and gives the farm back to you — the song keeps
playing (it also survives the G0 screen-off). The bottom bar then shows the
transport state (`MIN PLAY 03/12 01:23`), and `1`..`5` still steer volume and
tracks while you watch the pig. Backspace again brings the player back, `ESC` stops the music and returns to
the menu. Digits that you bound as farm
hotkeys in **SET → KEYS** keep their hotkey role instead.

### Files

```text
/0N3P0rK/music/*.mp3
```

If **SET → SYSTEM → FOLDERS → MUSIC** is set, the player also scans the chosen
folder. Both folders are scanned at their top level only, with up to 32 tracks
total and a case-insensitive `.mp3` extension. Press `R` to rescan both.

### How the sound is made

M5Unified already owns the I2S bus and the ES8311 codec on both Cardputer
boards, so the player does **not** open its own I2S. The Helix MP3 decoder
(`libhelix` / PlatformIO dependency `codec-helix`) decodes each frame to PCM,
the player downmixes to mono and streams it into `M5.Speaker.playRaw()` using
three rotating buffers. Beeps are muted while a song plays, and the capture
engine is stopped on entry so the decoder has room in the internal heap.

If memory is too tight the scene shows `LOW MEM` instead of playing — stop
other services (capture, XFER, portal) and press `3` again.

---

## FM Radio

FM Radio plays internet radio streams; the Cardputer does not have an analog FM
tuner. Open **FM RADIO** beside MP3 in the root menu, or use the configurable
FM RADIO hotkey (**SET → KEYS**, unbound by default). Opening the screen only
reads the playlist. The
device connects with saved home Wi-Fi only after pressing `ENTER`; the decoder
task and audio buffers are also started then. Stopping playback turns Wi-Fi
fully off, even if it was already connected before starting the radio.

### Playlist

On the SD card, edit:

```text
/0N3P0rK/FmPig/stations.txt
```

The device creates this folder and a commented example file on first boot with
an SD card. Add one HTTP MP3 stream per line, in `NAME|URL` format:

```text
My Station|http://radio.example:8000/stream
```

Lines beginning with `#` and blank lines are ignored. Up to 12 stations are
loaded; HTTPS and physical FM frequencies are not supported by this stream
player. Reopen **FM RADIO** after editing the playlist to reload it.

### Controls and background playback

| Key | Action |
| --- | --- |
| `1` / `5` | Volume down / up |
| `2` / `4` | Previous / next station |
| `3` or `ENTER` | Play / Stop |
| `Backspace` | Minimize; audio keeps playing |
| `ESC` | Stop and exit |

While minimized, `ESC` opens the menu without stopping playback; select
**TASKS** and stop **FM RADIO** there. The configured FM RADIO hotkey restores
the radio screen.
Leaving for MP3 stops FM playback so both players do not compete for the
speaker. In **TASKS**, **STOP ALL** is the first row; **SPEAKER** stops MP3/FM
playback, restarts the audio driver, and displays its approximate released
heap. New/default configurations use `T` in the root menu to open **TASKS**.
Existing saved bindings stay unchanged; assign `T` under **SET → KEYS** if
**TASKS** is currently unbound.

---

## InspectorPig (INSPECT)

Offline capture and handshake inspector. Reads the files in
`/0N3P0rK/handshakes/` and dissects them the way Wireshark would: container,
radiotap headers, 802.11 frame classes, EAPOL message numbers (M1..M4),
replay counter alignment, and RSN parameters (WPA/WPA2, CCMP/TKIP, PSK/SAE).

Use it before syncing to WPASec, Pwncrack, or OnlineHashCrack to verify that a
capture really holds a complete, crackable handshake instead of an empty
container or an unmatched frame pair.

### Also reachable from LOOT

The same dissection is available without opening this mode: in **LOOT**, `i`
checks the highlighted capture and `I` checks the whole folder, both headless
and with the same report output (see *Checking a capture before upload* above).
The screen below is the interactive version of it.

### Memory

The file list (~7 KB) and the report screen (~3.3 KB) are taken from the heap
when the mode opens and are released when it is left. Between visits — and for
every LOOT check — the module holds no RAM at all, and while it is open it
never grows beyond those two buffers.

### Controls

| Key | Action |
| --- | --- |
| `^` / `v` | Move selection up / down |
| `<` / `>` | Switch tabs |
| `ENT` | Inspect the selected capture (opens the detailed report) |
| `A` | Inspect **all** captures in `/0N3P0rK/handshakes/` |
| `R` | Rescan the handshakes folder |
| `ESC` | Return to list (from report) or exit to main menu |

### Reports on SD

Every inspection is saved to `/0N3P0rK/inspector/`:

- Single-file run: `/0N3P0rK/inspector/<capture_name>.txt` (full field dissection)
- All-captures run: `/0N3P0rK/inspector/report.txt` (summary table plus per-file details)

Open them on the device with **FILES** (FileMgr) or pull them over **XFER**.

### Verdicts

- **GOOD** (score 85–100): complete PMKID or full EAPOL pair with matching
  replay counters and valid RSN data.
- **USABLE** (score 60–84): valid material, but missing secondary fields
  (e.g. no beacon seen so ESSID is unknown, or slight header anomaly).
- **PARTIAL** (score 30–59): incomplete exchange (e.g. M1 without M2, or M2
  without M1). Not crackable yet.
- **BROKEN** (score 0–29): empty container, truncated packets, or non-capture
  data.

---

## PigPass

- Tabs: **PCAP** and **22000**  
- Larger file lists for wordlists / captures  
- While open: farm **scene suspended** (like Spectrum minimize idea); resume when closed / minimized as designed  
- Results / checkpoints on SD under `pigpass/`

---

## SD layout (typical)

```text
/0N3P0rK/
  handshakes/     captures
  wpa-sec/        key.txt, results.txt, uploaded.txt
  pwncrack/       key.txt, results.txt, uploaded.txt
  ohc/            email.txt, uploaded.txt (OnlineHashCrack)
  inspector/      handshake check reports (one .txt per capture + report.txt)
  pigpass/        crack state / results
  Passworld/      wordlists
  talk/           optional monologue lines
  music/          MP3 player tracks (SD music)
  FmPig/          FM Radio internet stream playlist (stations.txt)
  evilpig/        portal-related files
  wolf/           wolf loot stash (if used)
  PigMesh/        mesh key, nodes, chats, and settings
    cfg.bin       mesh settings, restored after a flash clears NVS
    pki.bin       this node's public and private key
    nodes.bin     nodes this radio has heard
    cHHRRMM.bin   channel log: hash, region, and modem, two hex digits each
    chat.bin      older channel log, read when the same stamp still matches
    dm/           one direct-message file per node
  …
```

Exact `/0N3P0rK` folder names follow `src/core/sd_layout.h`.

---

## Web site (`docs/`)

Public pages (English):

- **Information** — what it is, requirements, links  
- **Installation** — web flasher (no internal “how the repo is laid out” noise for visitors)  
- **Gallery** — images from `docs/gallery/` (png/jpg/gif/webp), discovered via folder listing or GitHub API  
- **Donate** — placeholder  

Put screenshots in **`docs/gallery/`** on the **default branch**, then refresh Pages.

---

## Version history

For the chronological release notes from the early builds through 1.4.6, see
[README_HISTORY.md](README_HISTORY.md).

---

## Legal & credits

For **education and authorized testing** only. You are responsible for how you use radio features.

License: see `LICENSE`.  
Not affiliated with M5Stack.

**Thanks** to everyone who tested builds, to the Cardputer community, and to
[@0ct0sec](https://github.com/0ct0sec) for handshake-path inspiration.

**0N3P0rK** — oink responsibly.
