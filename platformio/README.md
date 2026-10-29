# UWB ranging — Makerfabs ESP32 UWB (PlatformIO)

Six Makerfabs **ESP32 UWB DW3000** boards form the UWB system: **4 anchors and 2 tags**.
A seventh board, the Makerfabs **ESP32 UWB Pro with Display** (DWM1000), is the
**interface to the PC**: it receives both tags' results over **ESP-NOW**, computes each
tag's 2D position, prints everything as JSON lines on USB serial, and shows tag 1 on its
OLED.

The role and ID of each board are set **at build time per environment**, so you flash
each board with one command and never edit code.

The UWB firmware is a faithful port of the upstream Makerfabs multi-anchor/multi-tag
examples (SS-TWR over TDMA). See [What differs from upstream](#what-differs-from-upstream).

```
 anchor_1 (master, beacon)               tag_1, tag_2 (DW3000)                display_node (DWM1000 + OLED)
 anchor_2..4 (DW3000)       <──UWB──>   SS-TWR ranging, own     ──ESP-NOW──>  ranges + 2D position
                                        TDMA slot each                        ──USB serial──> PC
```

> **Why the display board doesn't do UWB:** it carries a **DW1000**, the previous chip
> generation, not a DW3000 (found with the `hw_probe` env, see the log). Neither library
> supports DW1000 ↔ DW3000 ranging. The radios overlap on channel 5 / 6.8 Mbps / PRF 64,
> but the protocols differ completely. So that board's ESP32 serves as a wireless display.

---

## Roles and IDs

| Env | Board | Chip | USB serial | COM (dev PC) | Role | ID | On-air address | Notes |
|-----|-------|------|------------|--------------|------|----|----------------|-------|
| `anchor_1` | ESP32 UWB DW3000 | DW3000 | `02E4BBC2` | COM12 | anchor | `ANCHOR_ID=1` | `0xA0` | **Master**: sends the TDMA beacon. Must be on for anything to work. |
| `anchor_2` | ESP32 UWB DW3000 | DW3000 | `030ADF4F` | COM15 | anchor | `ANCHOR_ID=2` | `0xA1` | |
| `anchor_3` | ESP32 UWB DW3000 | DW3000 | `030ADFF0` | COM16 | anchor | `ANCHOR_ID=3` | `0xA2` | Third anchor, enables a 2D position. |
| `anchor_4` | ESP32 UWB DW3000 | DW3000 | `030ADFF2` | COM17 | anchor | `ANCHOR_ID=4` | `0xA3` | Fourth anchor: 3D, or 2D with a redundant range. |
| `tag_1` | ESP32 UWB DW3000 | DW3000 | `02E4BC12` | COM14 | tag | `TAG_ID=1` | `0x0000`, slot 0 | JSON on serial; broadcasts each result over ESP-NOW. |
| `tag_2` | ESP32 UWB DW3000 | DW3000 | `030AE119` | COM18 | tag | `TAG_ID=2` | `0x0001`, slot 1 | Same firmware as `tag_1`. |
| `display_node` | ESP32 UWB Pro with Display | DW1000 (unused) | `02E4F981` | COM13 | display | `DISPLAY_TAG_ID=1` | — | No UWB. OLED shows the results of tag 1. Becomes the PC interface. |

**USB serial** is the CP2104 serial number (`custom_usb_serial` in `platformio.ini`). It is
how each env finds its board, whatever COM port Windows assigns. All boards report
`USB VID:PID=10C4:EA60` (Silicon Labs CP210x). On the dev PC on 2026-10-29 they showed
up as:

```
COM12  USB VID:PID=10C4:EA60 SER=02E4BBC2 LOCATION=1-4.3   -> anchor_1
COM15  USB VID:PID=10C4:EA60 SER=030ADF4F LOCATION=1-4.1   -> anchor_2
COM16  USB VID:PID=10C4:EA60 SER=030ADFF0 LOCATION=1-4.5   -> anchor_3
COM17  USB VID:PID=10C4:EA60 SER=030ADFF2 LOCATION=1-4.6   -> anchor_4
COM14  USB VID:PID=10C4:EA60 SER=02E4BC12 LOCATION=1-4.2   -> tag_1
COM18  USB VID:PID=10C4:EA60 SER=030AE119 LOCATION=1-4.7   -> tag_2
COM13  USB VID:PID=10C4:EA60 SER=02E4F981 LOCATION=1-4.4   -> display_node
```

COM number and `LOCATION` (the USB hub port) change with the PC and socket. Only `SER`
is fixed to the board.

IDs are 1-based in this project. On air they map onto the upstream scheme: anchor *n* →
`0xA0 + n − 1`, tag *n* → address and TDMA slot *n − 1*. A build with a missing or
out-of-range ID, or with more than one role set, stops with an `#error`.

---

## First-time setup (Windows)

### 1. USB driver: CP2104 (Silicon Labs CP210x)

Every Makerfabs ESP32 UWB board uses a **Silicon Labs CP2104** USB-to-UART chip.
Without its driver, Device Manager lists the board under *Andere Geräte / Other devices*
as **"CP2104 USB to UART Bridge Controller"** with a yellow warning, and the board gets
no COM port.

1. **Try Windows Update first:** right-click the entry → *Treiber aktualisieren / Update
   driver* → *Automatisch nach Treibern suchen / Search automatically*.
2. **If that doesn't work:** download the **CP210x Universal Windows Driver** from
   <https://www.silabs.com/developer-tools/usb-to-uart-bridge-vcp-drivers>, unzip it,
   then right-click `silabser.inf` → *Installieren / Install*.
3. **Check:** the board now appears under *Anschlüsse (COM & LPT) / Ports* as
   **Silicon Labs CP210x USB to UART Bridge (COMx)**.

One driver install covers all boards; each board gets its own COM number. Other entries
under *Andere Geräte* (Airoha, GSOUND, BTFASTPAIR, …) belong to Bluetooth audio devices
and are unrelated.

### 2. PlatformIO

PlatformIO Core is installed at `~/.platformio/penv/Scripts/pio.exe`, but it isn't on
PATH. Either add `%USERPROFILE%\.platformio\penv\Scripts` to PATH or use the VS Code
PlatformIO extension. List connected boards and their COM ports with:

```bash
pio device list
```

### 3. Boards are bound by USB serial number, not COM port

Each env in `platformio.ini` names its board by the CP2104's **USB serial number**
(`custom_usb_serial`). The COM port is looked up at upload or monitor time, so the
boards can sit in any USB socket, all plugged in at once:

- **Upload:** `scripts/port_by_serial.py` finds the matching port. If that board isn't
  connected, the upload stops with an error that lists the boards that *are* present,
  so it can't flash the wrong one.
- **Monitor:** `monitor_port = hwgrep://<serial>` (pyserial matches it against the port's
  hardware ID).
- **Overrides:** an explicit `upload_port` / `monitor_port` in an env, or `--upload-port` /
  `--port` on the command line, takes precedence.

**New or replaced board:** run `pio device list`, read the `SER=…` value, put it in that
env's `custom_usb_serial`, and update the [Board ↔ port map](#board--port-map).

> **Close serial monitors before uploading.** A port held open by a monitor can't be
> flashed. esptool then reports *"Could not open COMx, the port doesn't exist"*.

---

## Flashing

Run these from this folder (`platformio/`). All boards can stay connected.

```bash
pio run -e anchor_1 -t upload
```

```bash
pio run -e tag_1 -t upload
```

```bash
pio run -e display_node -t upload
```

Build all default envs without uploading:

```bash
pio run
```

Watch a board's serial output (115200 baud):

```bash
pio device monitor -e tag_1
```

The first build downloads the `espressif32@6.7.0` platform and toolchain (a few hundred MB).

---

## Serial output

**Display node (PC interface):** read this port on the PC. For every result of **every
tag** it prints two JSON lines: the ranges, then the position.

```json
{"tag":1,"seq":12,"beacon":5,"t":84210,"ranges":[{"anchor":1,"m":2.34,"ok":true},{"anchor":2,"m":1.80,"ok":true},{"anchor":3,"m":3.05,"ok":true},{"anchor":4,"m":null,"ok":false}]}
{"tag":1,"seq":12,"pos":{"x":1.52,"y":0.87,"anchors":3,"rms":0.00}}
```

- **Ranges line:** `m` is the distance in metres, or `null` if that anchor did not
  answer. `t` is the display node's receive time in ms.
- **Position line:** `x`/`y` in metres in the anchor coordinate system
  (`UWB_ANCHOR_POSITIONS_CM`, see [Position](#position)), `anchors` = ranges used, `rms` =
  root mean square of the range residuals in metres (0 with exactly 3 anchors; with 4 a
  measure of how well the ranges agree). `"pos":null` when fewer than 3 anchors answered.
  Tell the two line types apart by the `ranges` or `pos` key; match them by `tag` + `seq`.
- **Status lines** start with `#`: `# tag N synced` / `# tag N no beacon` when a tag's
  state changes, `# rx queue full, N packets dropped`, start-up messages. A parser can
  skip any line that doesn't start with `{`.

**Tags:** print the ranges line (not the position) for themselves, plus `#` status lines
(`# tag 1 ready, 4 anchors`, `# beacon lost`, …).

**Anchors:** unchanged upstream format. It prints every report the tag broadcasts, with
ranges in cm for all 8 anchor slots. Tag IDs here are the on-air ID, which is `TAG_ID − 1`.

```
T0,mask:1,seq:12,fail:0,range:(234,0,0,0,0,0,0,0),ancid:(0,-1,-1,-1,-1,-1,-1,-1)
```

---

## ESP-NOW link (tag → display node)

- **Mode:** broadcast to `FF:FF:FF:FF:FF:FF` on WiFi channel `ESPNOW_CHANNEL` (1). No
  router and no pairing are needed.
- **Packet:** `EspNowPacket` in [include/espnow_protocol.h](include/espnow_protocol.h).
  It carries magic `0x5755`, a version, a type (result or status), a *synced* flag, the
  tag ID, sequence, beacon, mask, anchor count and 8 ranges in cm. Receivers drop
  packets with another magic, version or tag ID, so bump `ESPNOW_VERSION` when the
  layout changes.
- **Status packets:** while the tag has no beacon, it sends one every second, so the
  display can tell *no beacon* from *tag off*.
- **Sending:** the tag sends asynchronously, after the UWB report frame. The ranging code
  only sees `result_publish()`. ESP-NOW is one more sink (`-DENABLE_ESPNOW`).

## Position

The display node computes a **2D position** (x, y) for each result with ≥ 3 good ranges:
a linear least-squares start value, refined by 5 Gauss-Newton steps on the range
residuals ([src/position/position.cpp](src/position/position.cpp)). With 4 anchors the
system is overdetermined, so one bad range shows up as a larger `rms`.

Configuration in [include/config.h](include/config.h); only the display node needs
reflashing after changing it:

- **`UWB_ANCHOR_POSITIONS_CM`**: `{x, y, z}` in cm per anchor, in `ANCHOR_ID` order.
  z is the antenna height. **Currently a placeholder** (corners of a 3 m × 3 m square,
  z = 0) until the anchors are set up and measured.
- **`UWB_TAG_HEIGHT_CM`**: assumed tag antenna height. Each range is projected onto the
  horizontal plane with the height difference to its anchor before solving.

Place the anchors so they **don't stand on one line**, ideally at the corners of the area,
and put anchor 1 where all tags can hear its beacon.

## OLED (display node)

```
TAG 1  b23  0.4s
────────────────────
A1   2.34 m  0.4s
A2   1.80 m  0.4s
A3   3.05 m  0.4s
A4    --- m  9.1s
X  1.52  Y  0.87 m
```

- **Header:**
  - `no signal`: no packet for `OLED_STALE_MS` (≈ 4.2 s); the tag is off or out of WiFi range.
  - `no beacon`: the tag is alive but not synced to anchor 1.
  - Otherwise: the last beacon number and the age of the last packet.
- **Shows tag `DISPLAY_TAG_ID`** (1); all tags go out on serial regardless.
- **Rows:** distance in metres with 2 decimals (`---` when stale) and the age of the last
  good reading per anchor. More than 3 anchors switch to one-line rows.
- **Position line** (with 4 anchors): the last position of that tag, `---` when stale.
  With ≤ 3 anchors the large rows leave no room for it.
- **Refresh:** at most every `OLED_REFRESH_MS` (150 ms, ≈ 6.7 Hz).

The same OLED code (`src/display/`) also works on a DW3000 board with a display
(`-DHAS_DISPLAY` in a tag env). There, a redraw is skipped when the ranging slot is less
than 40 ms away, so I²C never delays ranging.

---

## Pins

| Signal | DW3000 boards (anchor, tag) | Display node (DWM1000 board) |
|--------|-----------------------------|------------------------------|
| UWB SCK / MISO / MOSI | 18 / 19 / 23 | (18 / 19 / 23, unused) |
| UWB CS | **4** (library default) | (21, unused) |
| UWB RST / IRQ | 27 / 34 | (27 / 34, unused) |
| OLED SDA / SCL | — | **4 / 5** ✔ verified |
| OLED | — | SSD1306 128×64, I²C `0x3C` ✔ verified |

If the image is shifted by 2 px or has garbage columns, the panel is an SH1106: swap the
library for Adafruit SH110X.

**Unknown board?** Flash the `hw_probe` env (set its `custom_usb_serial` first) and read
its serial output. It scans I²C pin pairs and SPI/CS combinations and recognises DW3000
and DW1000 chips.

---

## Adding the new boards

**Target setup:** 4 anchors (`anchor_1`–`anchor_4`), 2 tags (`tag_1`, `tag_2`), and the
DWM1000 `display_node` as the interface to the PC. All boards are assigned (2026-10-29).
The four new DW3000 boards were connected **one at a time**, the next one only after the
previous one worked, in this order:

1. `anchor_2`
2. `anchor_3` (from here on, 3 anchors allow a 2D position)
3. `anchor_4` (3D, or 2D with a redundant range)
4. `tag_2`

Connecting one board at a time is what makes the serial assignment unambiguous: the new
board is the one whose `SER=…` in `pio device list` isn't in `platformio.ini` yet.

**New anchor** (`anchor_n`):

1. Set `custom_usb_serial` of `[env:anchor_n]` to the new `SER=…`. Add the env to
   `default_envs`.
2. In `include/config.h`, raise `UWB_NUM_ANCHORS` to `n`. This is the only list of
   anchors. The anchor reply delays, the tag's receive windows and the display rows all
   follow from it. Until then, `pio run -e anchor_n` stops with an `#error` on purpose.
3. Flash the new anchor and **reflash every tag**. The display node and the other
   anchors don't need reflashing.

**New tag** (`tag_n`):

1. Set `custom_usb_serial` of `[env:tag_n]` to the new `SER=…`. Add the env to
   `default_envs`.
2. Flash the new tag. Anchors don't need reflashing: each tag ranges in its own TDMA slot
   (`TAG_ID − 1`), and the frame has room for `UWB_MAX_TAGS` = 9 tags.

Then fill in the [Board ↔ port map](#board--port-map), label the board, and add a log
entry. Up to 8 anchors are supported (the report frame has 8 slots).

---

## Antenna-delay calibration

Each DW3000 adds a small internal delay that the firmware subtracts through
`UWB_TX_ANT_DLY` / `UWB_RX_ANT_DLY` in `include/config.h`. The default, `16385`, is
upstream's uncalibrated value. With it, expect a **constant offset of a few tens of cm**.

1. Place the tag and one anchor at a measured distance, e.g. **3.00 m**, with clear line
   of sight. Put them at the same height, away from walls and metal.
2. Log 50 or more readings, `pio device monitor -e tag_1`, and average them.
3. Compute `correction = (measured_cm − true_cm) / 0.94`. Raising **both** values by 1 on
   all boards shortens every distance by ≈ 0.94 cm.
4. Add the correction to both `UWB_TX_ANT_DLY` and `UWB_RX_ANT_DLY`: too long means
   increase, too short means decrease. Rebuild and reflash **anchor and tag**.
5. Repeat until the error is within a few cm. Check a second distance (e.g. 1 m) to
   confirm the error is constant and doesn't scale with distance.

If one board is consistently off on its own, give it its own values with
`-DUWB_TX_ANT_DLY=… -DUWB_RX_ANT_DLY=…` in that board's env.

---

## Project layout

```
platformio/
├── platformio.ini          shared [env] + anchor_1..4 / tag_1..2 / display_node (+ hw_probe)
├── include/
│   ├── config.h            roles/IDs checks, anchor list, radio, antenna delays, TDMA, ESP-NOW, OLED
│   ├── ranging_result.h    result struct + sink registry (shared by tag and display node)
│   ├── espnow_protocol.h   ESP-NOW packet layout
│   ├── position.h          2D position solver interface
│   ├── uwb_protocol.h      UWB frame layout + function codes (from upstream)
│   └── uwb_dw3000.h        includes the vendored library without its header warnings
├── docs/
│   └── DW3000_API.md       generated driver API reference (functions, descriptions, usage)
├── lib/Dw3000/             vendored upstream library (see UPSTREAM.md)
├── scripts/
│   ├── port_by_serial.py   upload port lookup by USB serial number
│   └── gen_dw3000_api_md.py  regenerates docs/DW3000_API.md from the driver headers
└── src/
    ├── common/             uwb_radio.*: shared DW3000 init/config
    ├── anchor/main.cpp     ported anchor
    ├── tag/
    │   ├── main.cpp        ported tag: beacon sync, TDMA slot, SS-TWR
    │   └── espnow_sink.cpp broadcasts results (-DENABLE_ESPNOW)
    ├── results/            sink registry + JSON-line serial sink
    ├── display/            OLED sink (-DHAS_DISPLAY)
    ├── espnow/             WiFi/ESP-NOW bring-up shared by tag and display node
    ├── position/           2D least-squares position from anchor ranges
    ├── display_node/       PC interface: ESP-NOW receive queue (all tags) -> sinks + position
    └── probe/              hw_probe: I2C + SPI/CS scan for unknown boards
```

Each env compiles only the folders it needs (`build_src_filter`). The tag's ranging code
hands each cycle's result to `result_publish()`. Outputs register with
`result_sink_add()`. The display node feeds received packets into the same sinks.

---

## What differs from upstream

Upstream source: `Makerfabs/Makerfabs-ESP32-UWB-DW3000` @ `9d449b8`, sketches
`Makerfabs_Multi_Anchor_Multi_Tag_{Anchor,Tag}.ino`.

| Area | Change |
|------|--------|
| Role / IDs | From build flags, with `#error` guards. IDs are 1-based and mapped to upstream's on-air IDs. |
| Anchor | Logic and serial output unchanged. |
| Tag receive windows | Waits for `UWB_NUM_ANCHORS` responses (now 4) instead of a fixed 8. The delay table comes from the same formula the anchors use. |
| Tag serial | JSON lines instead of `T0,mask:…`. Published *after* the report frame is sent. |
| Tag outputs | New: ESP-NOW broadcast; optional OLED (throttled, slot-aware). |
| Init | The duplicated DW3000 setup block moved to `uwb_radio_init()` (same calls, same order). |

**Toolchain.** `espressif32@6.7.0` = Arduino-ESP32 **2.0.16**, the core the upstream
sketches name. Core 3.x isn't tested with this library. Stock PlatformIO doesn't offer
it anyway.

---

## Known limitations

- **1 anchor = 1 distance.** No direction or position. 2 anchors still leave a mirror
  ambiguity; 2D needs ≥ 3 anchors not on one line, and 3D needs ≥ 4.
- **Update rate ≈ 0.7 Hz.** The tag ranges once per TDMA frame (`UWB_TDMA_FRAME_MS` =
  1400 ms), which is upstream behaviour. With few tags you can lower it in `config.h`
  (it must stay ≥ 20 ms + tags × 150 ms). Reflash anchors and tag after changing it.
- **Anchor 1 is a single point of failure.** Without its beacon the tag never syncs.
- **Uncalibrated antenna delays.** See [calibration](#antenna-delay-calibration).
- **The DWM1000 on the display board is unused.** See the note at the top.
- **WiFi on the tag** may add small jitter to its busy-wait loops. Distances come from
  hardware timestamps and shouldn't be affected; still to be compared on hardware.
- **Library licence is unclear.** See [`lib/Dw3000/UPSTREAM.md`](lib/Dw3000/UPSTREAM.md).
  The vendored library isn't covered by this repo's MIT licence.

## Hardware bring-up checklist

- [ ] Close all serial monitors, then flash `anchor_1`, `tag_1` and `display_node`.
- [ ] Anchor 1 prints `# anchor 1 (0xA0) master ready`.
- [ ] The tag prints `# ESP-NOW up …`, `# tag 1 ready, 1 anchors`, then JSON lines with
      `"ok":true` (anchor 1 starts beaconing 5 s after boot).
- [ ] Anchor 1 prints `T0,mask:1,…` report lines.
- [ ] The display node prints the same JSON lines, and the OLED shows `A1  x.xx m`.
- [ ] Calibrate the antenna delays at a known distance.

---

## Status and open items

> **Living section.** Update it whenever something is verified on hardware, a value
> changes, or a decision is made. Newest log entries go at the top.

### Board ↔ port map

The USB serial (`custom_usb_serial` in `platformio.ini`) is what binds an env to a board.
The COM port is only informational, because it depends on the PC and the USB socket.
**Label the boards physically** with their env name.

| Board | Env | USB serial | COM (this PC, 2026-10-29) | Antenna delay TX/RX | Notes |
|-------|-----|------------|---------------------------|---------------------|-------|
| ESP32 UWB DW3000 | `anchor_1` | `02E4BBC2` | COM12 | 16385 / 16385 | master |
| ESP32 UWB DW3000 | `anchor_2` | `030ADF4F` | COM15 | 16385 / 16385 | added 2026-10-29 |
| ESP32 UWB DW3000 | `anchor_3` | `030ADFF0` | COM16 | 16385 / 16385 | added 2026-10-29 |
| ESP32 UWB DW3000 | `anchor_4` | `030ADFF2` | COM17 | 16385 / 16385 | added 2026-10-29 |
| ESP32 UWB DW3000 | `tag_1` | `02E4BC12` | COM14 | 16385 / 16385 | was `anchor_2` until 2026-10-21; ESP-NOW MAC `B0:A7:32:AB:49:D8` |
| ESP32 UWB DW3000 | `tag_2` | `030AE119` | COM18 | 16385 / 16385 | added 2026-10-29; ESP-NOW MAC `B0:A7:32:AB:2B:A4` |
| ESP32 UWB Pro with Display (DWM1000) | `display_node` | `02E4F981` | COM13 | — | ESP-NOW MAC `48:9D:31:E9:8B:84`; PC interface |

### Open items

- [x] **Full chain verified on serial:** anchor → tag → ESP-NOW → display node (2026-10-21).
- [ ] **Check the OLED by eye:** the header shows `TAG 1  bN  x.xs` and the row shows `A1  x.xx m`.
- [x] **Anchor and tag boards are DW3000:** both pass the chip check and print `ready`.
- [ ] **Compare tag distances with and without `-DENABLE_ESPNOW`** (WiFi jitter check).
- [ ] **Check the panel type:** SSD1306 or SH1106?
- [ ] **Calibrate antenna delays**, then record the final values in the table above and
      in `include/config.h`.
- [ ] **Distances near 0 read as 0.00 m:** with all boards lying together, many readings
      are exactly 0.00 m (all three anchors), so values below 0 are probably clipped. Uncalibrated, so recheck after the
      antenna-delay calibration at a real distance.
- [ ] **Decide whether to lower `UWB_TDMA_FRAME_MS`** for a faster update rate. With 2
      tags it must stay ≥ 20 ms + 2 × 150 ms = 320 ms.
- [x] **Bring up the 4 new DW3000 boards**, one at a time (see
      [Adding the new boards](#adding-the-new-boards)):
  - [x] `anchor_2` (`030ADF4F`, verified 2026-10-29)
  - [x] `anchor_3` (`030ADFF0`, verified 2026-10-29)
  - [x] `anchor_4` (`030ADFF2`, verified 2026-10-29)
  - [x] `tag_2` (`030AE119`, verified 2026-10-29)
- [x] **Display node as PC interface and position output** (2026-10-29): receive queue for
      all tags, ranges + 2D position as JSON lines on serial, position line on the OLED.
- [ ] **Measure the anchor positions** and replace the placeholder
      `UWB_ANCHOR_POSITIONS_CM` (and `UWB_TAG_HEIGHT_CM`) in `config.h`; reflash
      `display_node`. Until then the positions are meaningless.
- [ ] **Verify the position on hardware** with the anchors set up: put a tag at a measured
      spot and compare. Needs calibrated antenna delays for cm accuracy.
- [ ] **Optional: 3D position** (all 4 anchors needed, and they must not all be at the
      same height).
- [ ] **Optional experiment:** DW1000 ↔ DW3000 ranging (same PHY settings possible,
      protocol port needed; uncertain).
- [ ] **`# beacon lost` every 3 cycles:** upstream behaviour. The tag syncs once, then
      only checks the 3-frame timeout and never re-syncs on later beacons, so it re-listens
      every ~4.2 s. In practice it costs ~30 ms and no ranging cycle (see log), but it could
      be fixed by re-syncing on each beacon.
- [ ] **`XTRIM OTP READ FAIL`** at boot on both DW3000 boards: the library finds no crystal
      trim in the chip's OTP and uses its default. Ranging works; a calibrated crystal trim
      could improve the clock-offset correction.
- [ ] **Resolve the licence question** of the vendored DW3000 library before publishing
      binaries.

### Key facts to remember

- **Display board chip:** it is a **DWM1000**, so it can't range with the DW3000 boards.
  It works as an ESP-NOW display.
- **Single point of failure:** anchor 1 (`0xA0`) is the beacon master. Without it, there
  is no ranging.
- **Reflashing:** after changing `UWB_NUM_ANCHORS`, reflash the tag. After changing
  anything TDMA or radio related, reflash anchors and tag. After changing
  `espnow_protocol.h` or `ESPNOW_CHANNEL`, reflash tag and display node.
- **Upstream pin:** `Makerfabs-ESP32-UWB-DW3000` @ `9d449b8bdb07f464791cf09ec3b36aeb3c4f6595`.
  Don't edit `lib/Dw3000`; re-vendor it instead.
- **Core pin:** `espressif32@6.7.0` = Arduino-ESP32 2.0.16. Core 3.x is untested.
- **USB driver:** Silicon Labs CP210x. See [First-time setup](#first-time-setup-windows).
- **Board binding:** boards are bound by USB serial number, not COM port. Replacing a
  board means updating its `custom_usb_serial`.
- **Uploads:** close serial monitors first. Closing the VS Code terminal *panel* isn't
  enough; a `pio device monitor` process can survive and keep the port. Kill the terminal,
  or end the process in Task Manager.
- **DW3000 API reference:** [docs/DW3000_API.md](docs/DW3000_API.md) lists every driver
  function with signature, short description, parameters, and whether we use it. It is
  generated from the doc comments of the vendored *DW3000 C0 Device Driver 04.00.00* by
  `scripts/gen_dw3000_api_md.py`, so it matches the code we run. Registers are in `dw3000_regs.h`, plus the DW3000 User Manual and
  datasheet on Qorvo's DW3110/DW3120 product pages. Qorvo's old "DWS3000 Software and
  API Guide" package is no longer on its website. The current DW3_QM33 SDK is for newer
  chips and drivers.
- **Git:** the branch `uwb-dw3000-platformio` is merged to `main`; work continues on `main`.

### Log

| Date | Entry |
|------|-------|
| 2026-10-29 | **Display node is now the PC interface with 2D position.** ESP-NOW packets of all tags go into an 8-entry queue (was a single buffer filtered to tag 1); every result is printed as the ranges line plus a new `pos` line (`x`, `y`, `anchors`, `rms`); the OLED stays on tag 1 and got a position line. Solver: linear least squares + 5 Gauss-Newton steps (`src/position/`). Anchor coordinates `UWB_ANCHOR_POSITIONS_CM` are a **placeholder** (3 m square). Only `display_node` was reflashed. Verified with all 7 boards (25 s capture after a simultaneous reset): `# tag 1 synced` / `# tag 2 synced`, then 15 results of tag 1 and 14 of tag 2 with 4 ranges each, each followed by its `pos` line, no `rx queue full`. All boards lie together (ranges ≈ 0), so the solver correctly lands in the middle of the placeholder square (≈ 1.50 / 1.50 m) with `rms` ≈ 2.1 m (= distance to the corners). Before the test `anchor_1` had dropped off USB; after replugging it was back on COM12. |
| 2026-10-29 | **`tag_2` added and verified; target hardware complete (4 anchors, 2 tags, display node).** New board `SER=030AE119` (COM18, ESP-NOW MAC `B0:A7:32:AB:2B:A4`) assigned to `tag_2`, added to `default_envs`. Only `tag_2` was flashed. Capture after a simultaneous reset (7 cycles): `# tag 2 ready, 4 anchors`; tag 2 ranges in slot 1, ≈ 110–220 ms after tag 1, all 4 anchors answered in 7/7 cycles. Tag 1: 6/7 cycles with all 4 anchors, 1 cycle with only anchor 1. All anchors print `T0` and `T1` reports (`mask:F`). The display node shows only tag 1 (`DISPLAY_TAG_ID` filter), so tag 2's ESP-NOW packets aren't forwarded yet (see open item *PC interface*). |
| 2026-10-29 | **`anchor_4` added and verified; all 4 anchors run.** New board `SER=030ADFF2` (COM17) assigned to `anchor_4`, `UWB_NUM_ANCHORS` = 4, added to `default_envs`. Flashed `anchor_4`, reflashed `tag_1`. 22 s capture after a simultaneous reset: `anchor_4` prints `DEVICE ID: deca0302`, `XTRIM OTP READ FAIL`, `# anchor 4 (0xA3) ready`; the tag prints `# tag 1 ready, 4 anchors`, then 12 results: anchors 1–3 12/12, anchor 4 11/12 (only the first cycle missed). The display node received all 12 results with 4 ranges. Boards lying next to each other: anchors 1–3 0.00–0.25 m, anchor 4 0.00–0.47 m (uncalibrated). |
| 2026-10-29 | **`anchor_3` added and verified.** New board `SER=030ADFF0` (COM16) assigned to `anchor_3`, `UWB_NUM_ANCHORS` = 3, added to `default_envs`. Flashed `anchor_3`, reflashed `tag_1`. 22 s capture after a simultaneous reset: `anchor_3` prints `DEVICE ID: deca0302`, `XTRIM OTP READ FAIL`, `# anchor 3 (0xA2) ready`; the tag prints `# tag 1 ready, 3 anchors`, then 12 results: anchor 1 11/12, anchor 2 12/12, anchor 3 12/12. All anchors print the reports (`mask:7`), and the display node received all 12 results with 3 ranges. Boards lying next to each other: 0.00–0.32 m, many exactly 0.00 (uncalibrated). |
| 2026-10-29 | **Target setup changed to 4 anchors + 2 tags** (+ `display_node` as PC interface). `tag_3` env replaced by `anchor_4`. Order of the remaining boards: `anchor_3`, `anchor_4`, `tag_2`. |
| 2026-10-29 | **`anchor_2` added and verified.** New board `SER=030ADF4F` (COM15) assigned to `anchor_2`, `UWB_NUM_ANCHORS` = 2, `anchor_2` added to `default_envs`. Flashed `anchor_2` and reflashed `tag_1` (anchor 1 and display node unchanged). 22 s capture after a simultaneous reset: `anchor_2` prints `DEVICE ID: deca0302`, `XTRIM OTP READ FAIL`, `# anchor 2 (0xA1) ready`. The tag prints `# tag 1 ready, 2 anchors`, then 12 results; anchor 1 answered 12/12, anchor 2 11/12 (only the first cycle missed). Both anchors print the reports with `mask:3`. The display node received all 12 results with both anchors. Boards lying next to each other: anchor 1 0.13–0.28 m, anchor 2 0.00–0.05 m (uncalibrated). |
| 2026-10-29 | **4 new DW3000 boards planned: 2 anchors + 2 tags.** Added envs `anchor_3`, `tag_2`, `tag_3` (tags now share `[tag_base]`), all `UNASSIGNED`. `tag_1`/`tag_2`/`tag_3`/`anchor_1` build. The boards are connected one at a time, `anchor_2` first. The DWM1000 board stays the ESP-NOW receiver and becomes the PC interface and position output (open item). On USB: `anchor_1` COM12, `tag_1` COM14, `display_node` COM13; no new board yet. |
| 2026-10-21 | Added [docs/DW3000_API.md](docs/DW3000_API.md), generated from the driver headers: 195 functions + 18 macros, 29 used by us, 5 declared but not implemented (checked against the `.cpp` files). Qorvo's own API guide is no longer downloadable. |
| 2026-10-21 | **Chain verified on hardware.** Flashed `anchor_1` and `tag_1`. Captured all three serial ports for 20 s after a simultaneous reset. Anchor: `# anchor 1 (0xA0) master ready` plus a report line per cycle. Tag: `# ESP-NOW up …`, `# tag 1 ready, 1 anchors`, then 11 results, one every 1.40 s, all `"ok":true`, 0.03–0.15 m (boards lying next to each other; uncalibrated). Display node received **11/11** results, 1–13 ms after the tag. Both DW3000 boards print `XTRIM OTP READ FAIL` (default crystal trim). The tag prints `# beacon lost` every 3 cycles (upstream re-sync behaviour, no lost cycles). The earlier upload failures were leftover `pio device monitor` processes holding COM12/COM14. |
| 2026-10-21 | **New layout: 1 anchor + DW3000 tag + DWM1000 display node over ESP-NOW.** `02E4BC12` moved from `anchor_2` to `tag_1`. `tag_display` was replaced by `display_node`. `anchor_2` is reserved (`UNASSIGNED`), and `UWB_NUM_ANCHORS` = 1. All default envs build with no warnings from our code. Flashed `display_node`: it boots, ESP-NOW is up, no OLED error. `anchor_1` / `tag_1` upload blocked because COM12/COM14 were open in a serial monitor. |
| 2026-10-21 | Module label on the display board confirmed: **DWM1000**. |
| 2026-10-21 | **Tag firmware stops with `# IDLE FAILED`.** The `hw_probe` env (`src/probe/`) run on the display board (SER `02E4F981`) found: OLED at 0x3C on SDA=4/SCL=5 ✔. The UWB chip on CS=21 returns `0xBC950360` in SPI modes 0–2 at 2 MHz and 500 kHz (mode 3: `0x782B07C0`). Both are the **DW1000** device ID `0xDECA0130` shifted by 1 and 3 bits; the DW3000 ID would be `0xDECA0302`/`0312`. Conclusion: this board is most likely the DW1000 "ESP32 UWB Pro with Display". The DW3000 firmware can't run on it, and DW1000 ↔ DW3000 ranging isn't supported by either library. The anchors weren't probed yet (their ports were open in a monitor). |
| 2026-10-21 | Bound envs to boards by USB serial (`custom_usb_serial` + `scripts/port_by_serial.py` for upload, `hwgrep://` for monitor). Resolution verified for all 3 boards. An unknown serial aborts the upload before flashing. |
| 2026-10-21 | Windows showed the CP2104 as an unknown device. The fix is the Silicon Labs CP210x driver (documented above). |
| 2026-10-21 | Project created. All three envs build cleanly on espressif32 6.7.0 (Arduino 2.0.16). Not yet tested on hardware. |
