# UWB ranging — Makerfabs ESP32 UWB (PlatformIO)

Two Makerfabs **ESP32 UWB DW3000** boards range against each other (**one anchor + one
tag**). A third board, the Makerfabs **ESP32 UWB Pro with Display** (DWM1000), receives
the tag's results over **ESP-NOW** and shows the live distance on its OLED.

The role and ID of each board are set **at build time per environment**, so you flash
each board with one command and never edit code.

The UWB firmware is a faithful port of the upstream Makerfabs multi-anchor/multi-tag
examples (SS-TWR over TDMA). See [What differs from upstream](#what-differs-from-upstream).

```
 anchor_1 (DW3000)          tag_1 (DW3000)                    display_node (DWM1000 + OLED)
 beacon master   <──UWB──>  SS-TWR ranging  ──ESP-NOW 2.4 GHz──>  shows distance + age
                            JSON lines on USB serial              JSON lines on USB serial
```

> **Why the display board doesn't do UWB:** it carries a **DW1000**, the previous chip
> generation, not a DW3000 (found with the `hw_probe` env, see the log). Neither library
> supports DW1000 ↔ DW3000 ranging. The radios overlap on channel 5 / 6.8 Mbps / PRF 64,
> but the protocols differ completely. So that board's ESP32 serves as a wireless display.

---

## Roles and IDs

| Env | Board | Chip | USB serial | Role | ID | On-air address | Notes |
|-----|-------|------|------------|------|----|----------------|-------|
| `anchor_1` | ESP32 UWB DW3000 | DW3000 | `02E4BBC2` | anchor | `ANCHOR_ID=1` | `0xA0` | **Master**: sends the TDMA beacon. Must be on for anything to work. |
| `tag_1` | ESP32 UWB DW3000 | DW3000 | `02E4BC12` | tag | `TAG_ID=1` | `0x0000`, slot 0 | JSON on serial; broadcasts each result over ESP-NOW. |
| `display_node` | ESP32 UWB Pro with Display | DW1000 (unused) | `02E4F981` | display | `DISPLAY_TAG_ID=1` | — | No UWB. OLED shows the results of tag 1. |
| `anchor_2` | *(future 3rd DW3000)* | DW3000 | `UNASSIGNED` | anchor | `ANCHOR_ID=2` | `0xA1` | Reserved. See [Adding an anchor](#adding-an-anchor). |

**USB serial** is the CP2104 serial number (`custom_usb_serial` in `platformio.ini`). It is
how each env finds its board, whatever COM port Windows assigns. All boards report
`USB VID:PID=10C4:EA60` (Silicon Labs CP210x). On the dev PC on 2026-10-21 they showed
up as:

```
COM12  USB VID:PID=10C4:EA60 SER=02E4BBC2 LOCATION=1-4.4   -> anchor_1
COM13  USB VID:PID=10C4:EA60 SER=02E4F981 LOCATION=1-4.3   -> display_node
COM14  USB VID:PID=10C4:EA60 SER=02E4BC12 LOCATION=1-4.2   -> tag_1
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

**Tag and display node:** one JSON object per line for each ranging cycle. `m` is the
distance in metres, or `null` if that anchor did not answer. On the display node, `t` is
the receive time.

```json
{"tag":1,"seq":12,"beacon":5,"t":84210,"ranges":[{"anchor":1,"m":2.34,"ok":true}]}
```

Status lines start with `#` (`# tag 1 ready, 1 anchors`, `# ESP-NOW up on channel 1, …`,
`# beacon lost`, …), so a parser can skip any line that doesn't start with `{`.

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

## OLED (display node)

```
TAG 1  b23  0.4s
────────────────────
A1  2.34 m      0.4s
```

- **Header:**
  - `no signal`: no packet for `OLED_STALE_MS` (≈ 4.2 s); the tag is off or out of WiFi range.
  - `no beacon`: the tag is alive but not synced to anchor 1.
  - Otherwise: the last beacon number and the age of the last packet.
- **Rows:** distance in metres with 2 decimals (`---` when stale) and the age of the last
  good reading per anchor. More than 3 anchors switch to one-line rows.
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

## Adding an anchor

`anchor_2` is already prepared for a third DW3000 board.

1. In `platformio.ini`, set `custom_usb_serial` of `[env:anchor_2]` to the new board's
   `SER=…` (from `pio device list`). Add `anchor_2` to `default_envs`.
2. In `include/config.h`, raise `UWB_NUM_ANCHORS` to `2`. This is the only list of
   anchors. The anchor reply delays, the tag's receive windows and the display rows all
   follow from it. Until then, `pio run -e anchor_2` stops with an `#error` on purpose.
3. Flash the new anchor and **reflash the tag**. The display node and anchor 1 don't need
   reflashing.

For more anchors, copy an env with the next `ANCHOR_ID`. Up to 8 are supported (the
report frame has 8 slots).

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
├── platformio.ini          shared [env] + anchor_1 / tag_1 / display_node (+ anchor_2, hw_probe)
├── include/
│   ├── config.h            roles/IDs checks, anchor list, radio, antenna delays, TDMA, ESP-NOW, OLED
│   ├── ranging_result.h    result struct + sink registry (shared by tag and display node)
│   ├── espnow_protocol.h   ESP-NOW packet layout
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
    ├── display_node/       ESP-NOW receiver -> sinks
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
| Tag receive windows | Waits for `UWB_NUM_ANCHORS` responses (now 1) instead of a fixed 8. The delay table comes from the same formula the anchors use. |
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

| Board | Env | USB serial | COM (this PC, 2026-10-21) | Antenna delay TX/RX | Notes |
|-------|-----|------------|---------------------------|---------------------|-------|
| ESP32 UWB DW3000 | `anchor_1` | `02E4BBC2` | COM12 | 16385 / 16385 | master |
| ESP32 UWB DW3000 | `tag_1` | `02E4BC12` | COM14 | 16385 / 16385 | was `anchor_2` until 2026-10-21; ESP-NOW MAC `B0:A7:32:AB:49:D8` |
| ESP32 UWB Pro with Display (DWM1000) | `display_node` | `02E4F981` | COM13 | — | ESP-NOW MAC `48:9D:31:E9:8B:84` |
| *(not bought yet)* | `anchor_2` | `UNASSIGNED` | — | 16385 / 16385 | |

### Open items

- [x] **Full chain verified on serial:** anchor → tag → ESP-NOW → display node (2026-10-21).
- [ ] **Check the OLED by eye:** the header shows `TAG 1  bN  x.xs` and the row shows `A1  x.xx m`.
- [x] **Anchor and tag boards are DW3000:** both pass the chip check and print `ready`.
- [ ] **Compare tag distances with and without `-DENABLE_ESPNOW`** (WiFi jitter check).
- [ ] **Check the panel type:** SSD1306 or SH1106?
- [ ] **Calibrate antenna delays**, then record the final values in the table above and
      in `include/config.h`.
- [ ] **Decide whether to lower `UWB_TDMA_FRAME_MS`** for a faster update rate. Only one
      tag is used.
- [ ] **Buy a 3rd DW3000 board** → `anchor_2` (2 distances); 4 DW3000 boards are needed
      for 2D position.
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
- **Git:** work lives on the branch `uwb-dw3000-platformio`, which isn't merged to `main` yet.

### Log

| Date | Entry |
|------|-------|
| 2026-10-21 | Added [docs/DW3000_API.md](docs/DW3000_API.md), generated from the driver headers: 195 functions + 18 macros, 29 used by us, 5 declared but not implemented (checked against the `.cpp` files). Qorvo's own API guide is no longer downloadable. |
| 2026-10-21 | **Chain verified on hardware.** Flashed `anchor_1` and `tag_1`. Captured all three serial ports for 20 s after a simultaneous reset. Anchor: `# anchor 1 (0xA0) master ready` plus a report line per cycle. Tag: `# ESP-NOW up …`, `# tag 1 ready, 1 anchors`, then 11 results, one every 1.40 s, all `"ok":true`, 0.03–0.15 m (boards lying next to each other; uncalibrated). Display node received **11/11** results, 1–13 ms after the tag. Both DW3000 boards print `XTRIM OTP READ FAIL` (default crystal trim). The tag prints `# beacon lost` every 3 cycles (upstream re-sync behaviour, no lost cycles). The earlier upload failures were leftover `pio device monitor` processes holding COM12/COM14. |
| 2026-10-21 | **New layout: 1 anchor + DW3000 tag + DWM1000 display node over ESP-NOW.** `02E4BC12` moved from `anchor_2` to `tag_1`. `tag_display` was replaced by `display_node`. `anchor_2` is reserved (`UNASSIGNED`), and `UWB_NUM_ANCHORS` = 1. All default envs build with no warnings from our code. Flashed `display_node`: it boots, ESP-NOW is up, no OLED error. `anchor_1` / `tag_1` upload blocked because COM12/COM14 were open in a serial monitor. |
| 2026-10-21 | Module label on the display board confirmed: **DWM1000**. |
| 2026-10-21 | **Tag firmware stops with `# IDLE FAILED`.** The `hw_probe` env (`src/probe/`) run on the display board (SER `02E4F981`) found: OLED at 0x3C on SDA=4/SCL=5 ✔. The UWB chip on CS=21 returns `0xBC950360` in SPI modes 0–2 at 2 MHz and 500 kHz (mode 3: `0x782B07C0`). Both are the **DW1000** device ID `0xDECA0130` shifted by 1 and 3 bits; the DW3000 ID would be `0xDECA0302`/`0312`. Conclusion: this board is most likely the DW1000 "ESP32 UWB Pro with Display". The DW3000 firmware can't run on it, and DW1000 ↔ DW3000 ranging isn't supported by either library. The anchors weren't probed yet (their ports were open in a monitor). |
| 2026-10-21 | Bound envs to boards by USB serial (`custom_usb_serial` + `scripts/port_by_serial.py` for upload, `hwgrep://` for monitor). Resolution verified for all 3 boards. An unknown serial aborts the upload before flashing. |
| 2026-10-21 | Windows showed the CP2104 as an unknown device. The fix is the Silicon Labs CP210x driver (documented above). |
| 2026-10-21 | Project created. All three envs build cleanly on espressif32 6.7.0 (Arduino 2.0.16). Not yet tested on hardware. |
