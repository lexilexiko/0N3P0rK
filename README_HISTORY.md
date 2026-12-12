# 0N3P0rK - Version history

[Back to the project guide](README.md)

Chronological release notes. Historical version labels are retained as recorded.

### 1.4.6

- Added **SEASON → REAL**, a separate live-weather mode; **AUTO** and manually
  selected seasons retain the in-game weather and season cycle.
- REAL selects winter at or below 0°C, spring above 0°C through 10°C, autumn
  above 10°C through 20°C, and summer above 20°C. Live weather conditions
  drive farm effects only in REAL mode.
- Added real sunrise and sunset data for the selected METEO city, with a
  gradual twilight transition in the farm sky.
- Added persistent **METEO ON/OFF** controls. Turning METEO off stops
  background weather requests and hides the live temperature without deleting
  the saved city; **CLEAR** removes the city.
- The farm can display the live temperature whenever METEO is enabled, even
  when the season uses the in-game cycle.
- The live clock HUD now displays only `HH:MM`; time sync retries multiple NTP
  servers and reports when no time source responds.
- Wired every folder choice currently exposed in **SET → SYSTEM → FOLDERS**:
  **CAPTURES** is shared by capture/LOOT/sync workflows, while **MUSIC** and
  **IR** use their selected directories.

### 1.4.5

- Release highlights: internet FM Radio, clock settings, an SD folder picker,
  new wolf visit animations, and MP3 scanning both default and selected music
  folders.
- Added **FM Radio** beside MP3, with playback started only on `ENTER` and
  minimized background playback.
- Added `/0N3P0rK/FmPig/stations.txt` for a bounded list of HTTP MP3 streams;
  the file is created automatically, and the **TASKS** manager can stop radio.
- FM Radio joins saved home Wi-Fi only during playback and turns Wi-Fi fully
  off when playback stops or the radio screen exits.
- Added an FM Radio hotkey binding in settings; it is unbound by default.
- Added **SET → SYSTEM → CLOCK** for manual time entry, repeatable one-shot
  Wi-Fi sync, and LIVE / GAME clock selection. Every completed sync checks the
  current public-IP location for a fresh UTC offset before querying NTP.
- Manual clock entry now takes only `HHMM`; the last set or synced time is
  restored from NVS if RTC backup is unavailable, with distinct errors for
  invalid input, clock application, and storage failures.
- Clock synchronization now shuts Wi-Fi down after success or failure.
- Leaving the CLOCK settings page shuts Wi-Fi down; an in-progress sync is
  cancelled. A detected IP time zone is saved even if NTP is unavailable.
- The farm bottom bar shows compact badges for currently active services.
- **TASKS** now puts **STOP ALL** first and includes a **SPEAKER** reset row,
  showing the approximate heap released by the audio driver.
- New/default configurations assign `T` to **TASKS**; existing saved hotkeys
  remain unchanged.
- Added **SET → SYSTEM → FOLDERS** with saved extra SD-path settings for LOOT,
  handshake captures, WPASec, Pwncrack, MP3, and IR. The paths are saved, but
  at release time only MUSIC was connected. The remaining visible folder
  workflows were wired in 1.4.6. The MP3 player scans its default and selected
  music folders.
- Added an SD directory picker for choosing or clearing each configured path
  without typing it manually.
- Added wolf visit animations: cautious stepping with pauses, a brief freeze
  before chasing, and occasional peaceful sleep visits.

## Version history

Approximate product line from early Methodik / handshake-first builds to current.  
Patch numbers may match tags you used in git; the **story** is what matters.

### Early line (pre–1.2 / Methodik roots)

- Pig farm UI on Cardputer  
- Wi‑Fi sniffer focused on **handshake** catch  
- Loot on storage, basic menus  
- Influence / parallel ideas from the wider Cardputer & handshake scene (including **Oct0sec / M5PORKCHOP**-class projects as reference for “catch HS first”)

### 1.2.x radio focus

- Handshake-first radio kept and tightened  
- Methods / packs for different capture styles  
- Hashcat **22000** path alongside classic PCAP  
- Focus on **not deleting good captures**, less junk files  
- Skip-network behavior, status bar clarity  

### ~1.2.5–1.2.6

- Stability passes on sniffer write path  
- Settings / radio menu polish  
- Pack & method pairs aimed at PCAP vs 22000  

### 1.2.7

- **SD-only** user storage (internal flash not a loot FS)  
- LittleFS partition shrunk (~512 KB)  
- Pig monologues refresh  
- Web installer site: discover `.bin` by extension, tabs Information / Installation / Gallery / Donate  
- Mood / scene quality-of-life  

### 1.2.8

- **Scene modularization:** `sky`, `ground`, trees, FX  
- **CITY** & **DESERT** seasons  
- **Seasonal props** + game-day / off-screen rules  
- **Friend pig**, **cards table** stub, **lv50 credits**  
- PigPass tabs + scene suspend  
- Cleaner public site + automatic gallery loading   

### 1.3.0

#### Capture and stability

- Reworked the continuous capture lifecycle so capture memory is allocated
  when the radio starts and released when it stops.
- Added bounded capture queues and deferred SD writes to reduce callback
  pressure, watchdog resets, and screen corruption during radio operation.
- Preserved the existing Light, Aggressive, and Pinned capture entry points.
- Added safer frame, PMF, RSN, and handshake bounds checking.
- Improved handshake assembly so M1/M2 and optional M3/M4 depth handling do not
  create malformed output.
- Kept capture files small and compatible with the WPASec upload limits.

#### Loot and synchronization

- Repaired WPASec multipart uploads, including the expected `webfile` field.
- Streamed uploads with read validation and short-file checks.
- Reworked the Loot entry path to stop the capture pipeline and reclaim heap
  before synchronization.
- Fixed Pwncrack result downloads to use the HTTPS endpoint directly instead of
  depending on a redirect from HTTP.
- Added clearer failure stages for connection, HTTP, empty-result, and HTML
  responses.
- Kept WPASec and Pwncrack files under the SD project directory so they remain
  available offline.

#### Radio and user interface

- Added clearer RADIO method and pack handling while keeping saved method
  numbering compatible with previous builds.
- Added radio reset behavior that restores the stock profile without touching
  SD captures.
- Improved status bars, target locking, session skip behavior, and capture
  lifecycle feedback.
- Added runtime heap cleanup for offline 22000 conversion and synchronization.
- Documented the BadUSB / BadBLE Scripts, Live, and Panel workflows, including
  USB/BLE transport selection and SD script storage.
- Documented the configurable WS2812 status LED, seasonal ambient indication,
  and green handshake-capture flashes.
- Documented the local XFER access point and browser-based SD file manager,
  including its default address, credentials, upload/download actions, and
  safe shutdown behavior.

#### Compatibility and build

- Updated the firmware version to `1.3.0`.
- Verified the PlatformIO build for the M5Stack StampS3 target.
- Kept the same firmware target for the original M5Cardputer and Cardputer
  ADV hardware.


### 1.3.2
---Soon__

### 1.3.4

- Added the **MP3 player**: SD music scene, cassette + VU meter, five-key
  transport in the bottom bar (`1-` `2<<` `3 PLAY/STOP` `4>>` `5+`), position
  and resume, auto-advance through the playlist.
- New root menu entry **MP3** and the SD folder `/0N3P0rK/music/`.
- Uses the Helix MP3 decoder (`codec-helix`) and streams PCM into the existing
  M5Unified speaker path — no second I2S driver and no codec re-initialization.
- SFX beeps are muted while music plays; playback volume is stored in the
  device configuration (`mp3vol`).
- Backspace minimizes the player over the live farm scene: the song keeps
  playing, the bottom bar shows `MIN PLAY 03/12 01:23`, and `1`..`5` keep
  working from the farm.
- Starting the player stops an active capture session to free heap for the
  decoder.

### 1.3.5 (beta)

#### OnlineHashCrack

- New **OHC** tab in **LOOT**, next to WPASec and Pwncrack. It uploads the same
  `.pcap` captures to the public OnlineHashCrack WPA API
  (`POST https://api.onlinehashcrack.com`).
- No API key: the credential is the email of an existing OnlineHashCrack
  account, read from `/0N3P0rK/ohc/email.txt`. Requests are sent as
  `email` + `file`, and the JSON batch summary is parsed for
  `accepted` / `skipped` / `rejected`.
- Tabs are switched with `,` and `/` and now cycle through three services.
  `S`, `U`, `D`, `R`, `T` and paging behave as before.
- `no_hash_found` captures stay listed as local; `already_sent` ones are marked
  and never re-uploaded, so repeated runs stay cheap.
- WPA captures (hashcat mode 22000) are exempt from the account's monthly task
  quota.
- Added `Net::setOhcEmail()`, the `ohcmail` NVS key, and the `/0N3P0rK/ohc/`
  directory with `email.txt` and `uploaded.txt`.

#### Memory recovery

- `WPASec::freeCacheMemory()` and `Pwncrack::freeCacheMemory()` now release the
  cache capacity instead of only clearing it, without `shrink_to_fit` (a failed
  realloc aborts the firmware).
- **LOOT** releases both caches, the WPASec/Pwncrack uploaded lists, the new OHC
  cache, and compacts the heap when the view is closed.
- **BLE** drains the advertiser, waits for Bluedroid to release its buffers, and
  compacts the heap on exit.
- **Capture** compacts the heap after the capture buffers are deleted, and the
  release log now reports the largest free block instead of only the total.

---

### 1.3.5f

#### Handshake check in LOOT

- New in **LOOT**: `i` vets the highlighted capture and `I` checks every capture
  in `/0N3P0rK/handshakes/`. Both write a report to `/0N3P0rK/inspector/` and
  answer with a verdict toast (`GOOD 92/100 SAVED`, `12 FILES  OK 9`). Both work
  from the list and from the open card.
- The check is **headless**: no mode switch, no file list, no report screen. The
  INSPECT view keeps working exactly as before, it is just no longer required to
  get an answer.
- Meant to be pressed before `U` / `S`, so an upload only carries a capture that
  really holds a handshake.

#### Memory

- **InspectorPig** no longer keeps its file list (`MAX_ENTRIES * sizeof(Entry)`,
  ≈ 7 KB) and report buffer (`MAX_LINES * LINE_LEN`, ≈ 3.3 KB) in `.bss`: both
  move to the heap on entry and are returned in `stop()`, so the module costs
  nothing between visits. A failed allocation exits with a `LOW MEM` notice
  instead of a half-built view.
- **OHC** takes its 2 KB reply-scrape buffer from the heap per upload instead of
  parking it in `.bss` as a function-local static; it is released on every exit
  path.
- `InspectorPig::checkAll()` walks the folder in two passes — names first, then
  analysis — over a short-lived heap list, so no capture is opened while the
  directory handle is still held.

### 1.3.6 (previous)

#### File Manager

- Reworked the SD File Manager with directory navigation, file details,
  text preview/editing, and JPEG/BMP/PNG image preview.
- Added create-file, create-folder, rename, copy, move, paste, and confirmed
  delete operations. Backspace/ESC now navigate back; Backspace removes a
  character while editing or entering a name.
- File Manager working memory is allocated only while the mode is open.
  The text buffer is allocated only for text preview/editing and released
  when the manager is closed.

- Reduced File Manager's static RAM footprint by moving its working buffers
  and directory entries out of `.bss` and onto the heap for the duration of use.
  The PlatformIO static RAM report is about 11 KB lower than the preceding
  build; the main display canvas remains permanently allocated.

#### Interface polish

- Consolidated keyboard guidance in the bottom hint bar and improved the
  displayed navigation symbols and Escape/Backspace labels.
- Kept Loot's existing sync presentation while retaining the updated key
  labels.

### 1.3.6f (FixFIxFIx)

#### Farm and grass

- Stabilized grass blade shape and layer assignment while the field scrolls,
  removing visual flicker without changing wind or grass physics.
- Made back- and foreground grass draw independently; the back layer remains
  full even when the foreground layer is toggled off.

#### Spectrum

- Refined the spectrum view with a clearer signal trace, more visible noise,
  and a selected-network profile using an animated dotted fill.
- Added season-based signal and selection colors.
- Reworked the signal-history waterfall to use clean horizontal density steps
  and subdued seasonal colors instead of a white, diagonal-looking pattern.

#### Living bottom bar

- Replaced stationary seasonal specks with a scrolling underground ant-farm
  layer: branching tunnels dug by independently wandering ants, which gradually
  crumble before the ants open new paths.
- Thick, forked roots match each tree's bark palette and follow its growth,
  collapse, and world-scroll animations; small roots also grow under grass.
- City scenes keep the ant tunnels and grass roots, but omit roots under city props.
- The **PIG → UNDERGROUND** toggle controls the layer.
- Kept the seasonal soil palette and status text readable above the animation.

#### Card duel

- Redesigned the duel hand and played-card layout: cards stay in aligned,
  separate player/rival lanes, and slide outward during actions so the effects
  remain visible.
- Replaced the tiny card glyphs with animated fire, shield-aura, and healing-drop
  effects; card power values remain prominent on both basic and combo cards.
- Added mirrored combat summaries for both sides, showing attack, defense, healing,
  damage, and healing totals. The previous turn's totals remain visible while
  choosing the next hand.
- Extended the action timing and added stronger, distinct effects for double
  attacks, defenses, and heals, with sound cues synchronized to each exchange.
- Compact HP bars now show current/max health beside the centered match score and
  round number.

#### Radio capture fixes

- Added **MIN DWELL** to the RADIO menu with `OFF` and `50–600 ms` options.
  When enabled, it is a lower bound on the channel-hop interval alongside
  **HOP MS**.
- Kept **HS DEPTH** under the user's control. Pack presets remain at `M1–M2`;
  collecting `+M3` or the full `M1–M4` exchange requires selecting that depth
  manually in RADIO.
- Corrected the FOCUS frame counter so broadcast management frames sent through
  the sniffer callback are not counted twice.
- Clarified **SOFT** as passive capture: it disables kick, EAPOL TX, PMKID
  probing, CSA and auth-flood actions while capture and file saving continue.
- Updated the Russian contributor guides for [capture methods](src/cap/methods/README.md)
  and [radio packs](src/cap/packs/README.md), including their registration
  examples, RADIO settings and behavior notes.

### 1.3.7 (Beta)

#### Radio capture and PCAP safety

- Added a **PENDING** RADIO setting for `4–16` simultaneous unfinished
  BSSID/client handshake captures, in steps of `2`.
- Added **AUTO SKIP** on/off control. When enabled, a network is added to the
  persistent skip list after a successful capture at the selected handshake
  depth and confirmation in `.22000`.
- Added the in-capture `Q` skip-list menu for viewing saved and session
  networks, toggling persistent entries, and returning to capture. The saved
  list supports up to 64 networks; the session-only list holds up to 16.
- Prevented new captures from appending to an existing PCAP for the same
  BSSID when that file has a complete global header. Existing files are kept
  unchanged; this guard does not determine whether every packet in an old file
  is valid or repair files already damaged.
- Unified EAPOL message classification and replay-counter extraction around
  the validated EAPOL-Key offset, and reject mismatched M1/M2 replay counters
  before writing the pair.
- Fixed the M2-before-M1 case so a tentative M2 with a different replay
  counter is discarded when the first M1 arrives.
- Protected beacon-table access with short critical sections and snapshots
  passed to capture methods; corrected EAPOL queue-drop accounting.
- Updated the RADIO guide and capture controls, including the one-line Q-menu
  navigation hint.

### 1.3.8

#### Farm world and flora

- Added a configurable, looping farm field width from **240 to 1230 px**.
  Scrolling wraps around the field instead of stopping at its boundary.
- Added **PIG → TREES → FLORA** controls for independently setting fruit trees,
  decorative trees, and bushes from **1 to 3** each.
- Spread new trees and bushes around the configured field with randomized
  spacing across flora types, rather than growing in same-type rows.
- Trees and bushes now collapse for regrowth after about **60 seconds** when
  left alone; regrowth selects a new location, including after changing field
  width.
- Kept world-space trees, fallen produce, and seasonal effects aligned as the
  camera loops around the field.

#### Seasonal and jump effects

- Replaced the autumn tumbleweed with interactive piles of fallen leaves that
  build up, scatter when the pig moves or jumps through them, and remain
  temporarily. Increased pile height for better visibility.
- Added rare seasonal meteor-shower visuals with season-specific meteors,
  impact debris, and screen shake. Meteor paths are anchored to the looping
  field rather than the pig's screen position.
- Added a short screen shake on jump landing that builds during consecutive
  jumps in place, plus playful dialogue for repeated jump streaks.
- Limited jump-impact shaking to the specific tree or bush being hit.

#### PIG menu

- Organized scene settings into **TREES**, **EFFECTS**, and **OTHER** pages,
  with pig, season, and sky controls kept near the top.
- Fixed Back navigation from FLORA so it returns to the TREES page and then to
  the parent PIG menu.

### 1.4.0

#### Stability and memory

- Promoted the firmware to the stable **1.4.0** release.
- Focused this release on improved stability.
- Updated the observed free-heap estimate to approximately **126 KB**. Actual
  free heap varies with active features and runtime state.

#### Capture buffers: smaller slots, real RING / PENDING control

- The capture ring and the pending-handshake table stored every frame in a
  1100-byte buffer, but **only EAPOL-Key frames ever reach them** — beacons
  live in the separate beacon table. A real handshake EAPOL-Key frame is
  ~143–300 bytes, so the ring slot is now `EAPOL_FRAME_MAX` (512 B) instead
  of 1100 B. A ring slot shrank from 1124 B to 536 B and a pending slot from
  ~4.5 KB to ~2.2 KB, with no change to what is captured or written.
- Fixed the **PENDING** knob: it had a getter but no setter, so changing it in
  the RADIO menu updated the drawn number and then discarded it on save. The
  concurrent-handshake capacity could not be raised at all.
- Fixed the **RING** knob: the menu offers `4–32` in steps of one, but the
  sniffer accepted only `{4, 8, 12, 16, 24, 28}` and silently reset every
  other value to 12. The whole range is now honoured, which the smaller slot
  size makes affordable.
- The PCAP file scanner now skips frames above the EAPOL slot size instead of
  copying them into a buffer that no longer fits. Such frames cannot be
  EAPOL-Key frames, and EAPOL is all the scanner looks for.

### 1.4.1

#### DESK — own-PC second screen

- Added **CONNECT → DESK**. The Cardputer joins the saved home Wi-Fi, starts
  `on3desk.py` on your own PC, and shows that monitor as a live JPEG.
- **CONNECT** runs a script already on the PC. **INSTALL** writes it and
  installs `mss`, `opencv-python`, and `numpy`. **DELETE** stops only
  processes whose command line matches `on3desk.py` and removes the file.
- **WIFI** opens a visible CMD window when USB is connected. Press `1` on the
  pig to start the install. Without the cable, the screen shows the CMD lines
  to type. The hidden PowerShell launcher is not used.
- Every HID path sends Win+Space once before Win+R, selecting the next Windows
  input language. With Russian and English installed, that switches to English.
- The PC console is minimized. The live view draws only the picture.
- Menu and process screens use the same key names as the other tools: `^` /
  `v`, `ENT`, `ESC`, and `BKSP`. Plain `ESC` does not leave the live picture.
  `FN` + `ESC` leaves from every screen.
- Backspace hides the DESK window onto the farm and shows it again. The
  session keeps running. `ESC` during the Wi-Fi join or the USB wait returns
  to the DESK list. `ESC` while the window is hidden leaves to the menu.
- At boot the device writes `/0N3P0rK/on3desk.py`. After a join, that file is
  rewritten with the Cardputer's IP. Frames use UDP port 1234.
- **TASKS** lists DESK. The row shows `HEAP nK` while the picture buffer, the
  served script, or the UDP socket is allocated. **STOP** and **STOP ALL**
  release that heap.

#### GPS tracking mode

- Added a dedicated **GPS** task that reads NMEA sentences from a Grove GPS on
  the original Cardputer or the GPS UART on the ADV LoRa cap.
- The screen shows live latitude/longitude, altitude, speed, heading, a world
  projection, and a local trail view with page switching between fix, world, and
  trail.
- Added an offline **MAP** view that renders 256×256 JPG/PNG street tiles from
  the SD card around the current fix, with zoom and a heading marker. Tile packs
  use `/0N3P0rK/maps/tiles/<zoom>/<x>/<y>`.
- Added `scripts/download_gps_map.py` to prepare regional, resumable tile packs
  and provider attribution for the SD card using Python's standard library.
- The standalone downloader can save tiles directly to the SD card's maps
  folder or to a removable drive selected on Windows.
- GPS pages can be selected with **1–4**; the MAP view supports manual panning
  independent of the live GPS position, with **-** / **=** reserved for map zoom.
- The GPS map now supports zoom levels 2–18 and can read Plai-style
  `dark/<zoom>/<x>/<y>.jpg` tile folders.
- GPS ground-speed readings below 2.5 km/h are treated as stationary to reduce
  apparent movement from receiver drift.
- Trail points are kept in a small rolling buffer and can be saved to
  `/0N3P0rK/gps/track.csv` on the SD card when storage is available.
- The GPS UART buffer and trail memory are allocated only while the mode is
  active and are freed when the task stops, keeping heap impact low.
- The ADV keeps the LoRa radio inactive while GPS runs so the position mode stays
  quiet and independent from the radio stack.
- Added **SETTINGS → GPS** controls for GPS on/off, baud rate, RX/TX GPIOs, and
  the live GPS view. UART changes are applied immediately while the service is
  running.
- GPS can continue tracking after leaving its display and resumes at boot when
  enabled. **TASKS** shows fix/search status and can force-stop the service.
- Added a separate, procedural GPS antenna object to the farm scene. It changes
  with the season, grows while GPS is enabled, shows green/yellow signal marks
  for fix/search status, and can be broken by three airborne stomps before it
  grows back. GPS does not override the season LED.
- Matched the Grove connection to UART2 with the Cardputer GPIO 1/2 defaults
  and the M5Stack Unit GPS v1.1 (AT6668) default of 115200 baud; retained GPIO
  15/13 and 115200 baud for the ADV LoRa cap. Older receivers can use CUSTOM
  with their documented baud rate.
- Added GPS source presets, optional UART power saving, configurable trail
  interval, and local-time offset settings.

#### Shared waits

- `joinHome` and `usbWaitHost` take an optional callback so DESK can redraw
  and read keys during those blocking waits. Callers that omit it, including
  Loot sync and the BadUSB screen, behave as before.

### 1.4.2

#### GPS maps and navigation

- Expanded offline map storage to
  `/0N3P0rK/maps/tiles/<style>/<zoom>/<x>/<y>.jpg|png`, with `dark`, `osm`,
  `voyager`, and `topo` styles. The firmware creates the map and style folders
  when the SD card is mounted; map images themselves remain user-supplied.
- Updated the standalone `scripts/download_gps_map.py` workflow for removable
  drives, local output, and direct SD-card use. Tile-provider attribution is
  saved on the card and shown in the map's bottom bar.
- Made MAP use the full area between the top and bottom bars. Navigation
  instructions and rotating attribution stay in the bottom bar so they do not
  cover the tiles.
- Added independent map panning with **W/A/S/D** (also `;` / `,` / `.` / `/`)
  and map zoom with **-** / **=**. The map can use a saved trail position or an
  available tile pack when there is no live GPS fix.
- Reworked WORLD as a flat, pannable map using a 240×120 Natural Earth land
  mask, with zoom levels 1–4 and the GPS position marker.
- Release the MAP image buffer when leaving MAP or closing the GPS view.
- Draw the farm's GPS antenna behind the pig, consistent with the scene's
  background-to-foreground order.

### 1.4.3(Mesh)

#### Meshtastic on the ADV LoRa cap

- Added **MESH** for the Cardputer ADV with the CAP LoRa-1262 (SX1262). It
  stays off on the original Cardputer, and its packet buffers and radio driver
  are allocated only while the SET mesh toggle is on.
- **SET → MESH** uses the same large-row menu as the other settings pages.
  **OPEN** there, or **CONNECT → MESH**, opens the radio screen. The SET tab
  holds the same knobs: region, modem, channel, PSK, short name, frequency,
  power, hops, slot, RX boost, and chat letter size. The default is one
  channel: LongFast, EU868, the Meshtastic default PSK, and short name PIG.
- **CHAT** is the channel only and turns yellow for an unread channel message.
  **PEOPLE** lists heard nodes, turns yellow with an envelope for a waiting
  direct message, and marks that row `SMS`. Enter opens that person's chat.
  Direct messages are not copied into the channel. **RADIO** shows this node,
  with `KEY` or `NO KEY` on the `you` line.
- Enter writes, and Enter sends. The bottom bar uses the same hints as the
  other menus: `</>` `^/v` `<>`, plus ENT, ESC, BKSP, and FN. Fn cycles
  EN / RU / UA. The writer keeps a large key map on the bottom that follows
  Shift and Caps Lock. Backspace on someone else in PEOPLE deletes that
  person and their direct-message file.
- Chat letters are **S**, **M**, or **L**. The screen scrolls. Storage holds
  32 channel lines, 16 direct messages per person, and 16 people.
- Direct messages use the other node's X25519 public key. Channel text stays
  on the channel PSK. The pig includes its public key in NodeInfo, answers a
  NodeInfo request addressed to it, and announces again after start. A short
  ring plays when a message arrives unless that conversation is already on
  screen.
- Settings are saved in `/0N3P0rK/PigMesh/cfg.bin` and come back after a flash clears
  NVS. Each channel log is its own file, so another channel does not wipe it.
  An older `/0N3P0rK/PigMesh/chat.bin` is still read when the channel stamp matches.
  Heard nodes, direct messages, and the key stay under `/0N3P0rK/PigMesh`. Other
  `/0N3P0rK` folders are left untouched.
- `ESC` leaves the screen without stopping the radio. **TASKS** or the MESH
  toggle stops it and returns the heap.

### 1.4.4(Mesh)

#### Mesh chat sizing

- Added independent **CHAT FONT** and **EMOJI SIZE** controls, each adjustable
  from **1x** to **10x** in both Mesh settings menus.
- Chat row height now follows the text size, not the emoji size. Emoji-only
  messages scale up to the space available in their fixed-height card; inline
  emoji stay within the text line height.
- Saved the emoji size in NVS and the SD Mesh config, with compatibility for
  existing configurations.

#### DESK

- Reverted experimental PC-audio streaming. DESK remains a monitor-picture
  viewer using JPEG frames over UDP.

---
