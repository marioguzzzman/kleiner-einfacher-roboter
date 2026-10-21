# UWB ranging — Makerfabs ESP32 UWB DW3000 (PlatformIO)

Three Makerfabs ESP32 UWB DW3000 boards range against each other: **two anchors**
(no display) and **one tag** (with an OLED) that shows its live distance to each anchor.
The role and ID of each board are set **at build time per environment**, so you flash
each board with one command and never edit code.

The firmware is a faithful port of the upstream Makerfabs multi-anchor/multi-tag
examples (SS-TWR over TDMA). See [What differs from upstream](#what-differs-from-upstream).

---

## Roles and IDs

| Env | Board | Role | ID | On-air address | Notes |
|-----|-------|------|----|----------------|-------|
| `anchor_1` | DW3000, no display | anchor | `ANCHOR_ID=1` | `0xA0` | **Master**: sends the TDMA beacon. Must be on for anything to work. |
| `anchor_2` | DW3000, no display | anchor | `ANCHOR_ID=2` | `0xA1` | |
| `tag_display` | DW3000 + OLED | tag | `TAG_ID=1` | `0x0000`, slot 0 | Shows distances; prints JSON lines. |

IDs are 1-based in this project. On air they map onto the upstream scheme: anchor *n* →
`0xA0 + n − 1`, tag *n* → address and TDMA slot *n − 1*. A build with a missing or
out-of-range ID, or with both roles set, stops with an `#error`.

---

## First-time setup (Windows)

### 1. USB driver: CP2104 (Silicon Labs CP210x)

Every Makerfabs ESP32 UWB DW3000 board uses a **Silicon Labs CP2104** USB-to-UART chip.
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

One driver install covers all three boards; each board gets its own COM number. Other
entries under *Andere Geräte* (Airoha, GSOUND, BTFASTPAIR, …) belong to Bluetooth audio
devices and are unrelated.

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

---

## Flashing

Run these from this folder (`platformio/`). All boards can stay connected: each env
finds its own board by USB serial number (see
[First-time setup](#3-boards-are-bound-by-usb-serial-number-not-com-port)).

```bash
pio run -e anchor_1 -t upload
```

```bash
pio run -e anchor_2 -t upload
```

```bash
pio run -e tag_display -t upload
```

Build all three without uploading:

```bash
pio run
```

Watch a board's serial output (115200 baud):

```bash
pio device monitor -e tag_display
```

The first build downloads the `espressif32@6.7.0` platform and toolchain (a few hundred MB).

---

## Serial output

**Tag:** one JSON object per line for each ranging cycle. `m` is the distance in metres,
or `null` if that anchor did not answer.

```json
{"tag":1,"seq":12,"beacon":5,"t":84210,"ranges":[{"anchor":1,"m":2.34,"ok":true},{"anchor":2,"m":null,"ok":false}]}
```

Status lines start with `#` (`# tag 1 ready, 2 anchors`, `# beacon lost`, …), so a parser
can skip any line that doesn't start with `{`.

**Anchors:** unchanged upstream format. It prints every report the tag broadcasts, with
ranges in cm for all 8 anchor slots. Tag IDs here are the on-air ID, which is `TAG_ID − 1`.

```
T0,mask:3,seq:12,fail:0,range:(234,187,0,0,0,0,0,0),ancid:(0,1,-1,-1,-1,-1,-1,-1)
```

---

## OLED (tag)

```
TAG 1  beacon 23
────────────────────
A1  2.34 m      0.4s
A2  1.87 m      0.4s
```

- **Distance:** in metres with 2 decimals. It shows `---` when there has been no good
  reading for `OLED_STALE_MS` (3 TDMA frames ≈ 4.2 s).
- **Age:** time since that anchor last answered.
- **Header:** reads `no beacon` until the tag has synced to anchor 1.
- **Refresh:** at most every `OLED_REFRESH_MS` (150 ms, ≈ 6.7 Hz). A redraw is skipped
  when the tag's ranging slot is less than 40 ms away, so the I²C transfer never delays
  ranging.

---

## Pins

| Signal | Anchors | Tag (display board) |
|--------|---------|---------------------|
| DW3000 SCK / MISO / MOSI | 18 / 19 / 23 | 18 / 19 / 23 |
| DW3000 CS | **4** (library default) | **21** (`-DDW3000_PIN_CS=21`) |
| DW3000 RST / IRQ | 27 / 34 | 27 / 34 |
| OLED SDA / SCL | — | 4 / 5 |
| OLED | — | SSD1306 128×64, I²C `0x3C` |

> ⚠ **The display-board pins are an assumption.** Makerfabs only documents the display
> variant for its DW1000 board ("ESP32 UWB Pro with Display", whose example uses CS=21,
> SDA=4, SCL=5 and an SSD1306 at 0x3C). We assume the DW3000 display board uses the same
> layout.
> - If the tag prints `# IDLE FAILED`, the CS pin is wrong.
> - If it prints `# OLED init failed`, the I²C pins or address are wrong.
>
> Fix the values in the `tag_display` env. If the image is shifted by 2 px or has garbage
> columns, the panel is an SH1106: swap the library for Adafruit SH110X.

---

## Adding an anchor

1. Add an env to `platformio.ini`:
   ```ini
   [env:anchor_3]
   extends = anchor_base
   build_flags = ${anchor_base.build_flags} -DANCHOR_ID=3
   ```
2. In `include/config.h`, raise `UWB_NUM_ANCHORS` to `3`. This is the only list of
   anchors. Both the anchor reply delays and the tag's receive windows come from it.
3. Rebuild and **reflash the tag**, and flash the new anchor. The existing anchors don't
   need reflashing.

Up to 8 anchors are supported (the report frame has 8 slots). The OLED switches to
one-line rows once you have more than 3 anchors.

---

## Antenna-delay calibration

Each DW3000 adds a small internal delay that the firmware subtracts through
`UWB_TX_ANT_DLY` / `UWB_RX_ANT_DLY` in `include/config.h`. The default, `16385`, is
upstream's uncalibrated value. With it, expect a **constant offset of a few tens of cm**.

1. Place the tag and one anchor at a measured distance, e.g. **3.00 m**, with clear line
   of sight. Put them at the same height, away from walls and metal.
2. Log 50 or more readings, `pio device monitor -e tag_display`, and average them.
3. Compute `correction = (measured_cm − true_cm) / 0.94`. Raising **both** values by 1 on
   all boards shortens every distance by ≈ 0.94 cm.
4. Add the correction to both `UWB_TX_ANT_DLY` and `UWB_RX_ANT_DLY`: too long means
   increase, too short means decrease. Rebuild and reflash **all** boards.
5. Repeat until the error is within a few cm. Check a second distance (e.g. 1 m) to
   confirm the error is constant and doesn't scale with distance.

If one board is consistently off on its own, give it its own values with
`-DUWB_TX_ANT_DLY=… -DUWB_RX_ANT_DLY=…` in that board's env.

---

## Project layout

```
platformio/
├── platformio.ini        shared [env] + anchor_1 / anchor_2 / tag_display
├── include/
│   ├── config.h          roles/IDs checks, anchor list, radio, antenna delays, TDMA, OLED
│   ├── uwb_protocol.h    frame layout + function codes (from upstream)
│   └── uwb_dw3000.h      includes the vendored library without its header warnings
├── lib/Dw3000/           vendored upstream library (see UPSTREAM.md)
├── scripts/
│   └── port_by_serial.py upload port lookup by USB serial number
└── src/
    ├── common/           uwb_radio.*: shared DW3000 init/config
    ├── anchor/main.cpp   ported anchor
    └── tag/
        ├── main.cpp          ported tag: beacon sync, TDMA slot, SS-TWR
        ├── ranging_result.*  result struct + sink registry
        ├── serial_sink.cpp   JSON-line output
        └── display_sink.cpp  OLED output (-DHAS_DISPLAY only)
```

Each env compiles only `common/` plus its role folder (`build_src_filter`). Ranging code
hands each cycle's result to `result_publish()`. Outputs register themselves with
`result_sink_add()`, so a later optional `-DENABLE_WIFI` module would be one more sink
registered in `setup()`, and the ranging code would stay untouched.

---

## What differs from upstream

Upstream source: `Makerfabs/Makerfabs-ESP32-UWB-DW3000` @ `9d449b8`, sketches
`Makerfabs_Multi_Anchor_Multi_Tag_{Anchor,Tag}.ino`.

| Area | Change |
|------|--------|
| Role / IDs | From build flags, with `#error` guards. IDs are 1-based and mapped to upstream's on-air IDs. |
| Anchor | Logic and serial output unchanged. |
| Tag receive windows | Waits for `UWB_NUM_ANCHORS` responses (2) instead of a fixed 8. The delay table comes from the same formula the anchors use. |
| Tag serial | JSON lines instead of `T0,mask:…`. Published *after* the report frame is sent. |
| Tag OLED | New; throttled and slot-aware. |
| Init | The duplicated DW3000 setup block moved to `uwb_radio_init()` (same calls, same order). |

**Toolchain.** `espressif32@6.7.0` = Arduino-ESP32 **2.0.16**, the core the upstream
sketches name. Core 3.x isn't tested with this library. Stock PlatformIO doesn't offer
it anyway.

---

## Known limitations

- **2 anchors give distances only.** Two circles meet in two points (mirror ambiguity),
  so there's no unambiguous 2D position. 2D needs ≥ 3 anchors that don't lie on one line;
  3D needs ≥ 4.
- **Update rate ≈ 0.7 Hz.** The tag ranges once per TDMA frame (`UWB_TDMA_FRAME_MS` =
  1400 ms), which is upstream behaviour. With few tags you can lower it in `config.h`
  (it must stay ≥ 20 ms + tags × 150 ms). Reflash every board after changing it.
- **Anchor 1 is a single point of failure.** Without its beacon the tag never syncs.
- **Uncalibrated antenna delays.** See [calibration](#antenna-delay-calibration).
- **Display pins aren't verified** on real hardware. See [Pins](#pins).
- **Library licence is unclear.** See [`lib/Dw3000/UPSTREAM.md`](lib/Dw3000/UPSTREAM.md).
  The vendored library isn't covered by this repo's MIT licence.
- **No WiFi/OTA** yet. The sink structure is ready for it.

## Hardware bring-up checklist

- [ ] Flash all three boards. Anchor 1 prints `# anchor 1 (0xA0) master ready`.
- [ ] The tag OLED changes from `no beacon` to `beacon N` within ~5 s of powering anchor 1
      (it starts beaconing 5 s after boot).
- [ ] The tag serial shows JSON lines with `"ok":true` for both anchors.
- [ ] The anchor serial shows `T0,mask:3,…` report lines.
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
| Anchor, no display | `anchor_1` | `02E4BBC2` | COM12 | 16385 / 16385 | master |
| Anchor, no display | `anchor_2` | `02E4BC12` | COM14 | 16385 / 16385 | |
| Tag with OLED | `tag_display` | `02E4F981` | COM13 | 16385 / 16385 | |

### Open items

- [ ] **Verify the display-board pins** (CS=21, SDA=4, SCL=5, SSD1306 @ 0x3C) and record
      the result here.
- [ ] **Check the panel type:** SSD1306 or SH1106?
- [ ] **Calibrate antenna delays**, then record the final values in the table above and
      in `include/config.h`.
- [ ] **Decide whether to lower `UWB_TDMA_FRAME_MS`** for a faster update rate. Only one
      tag is used.
- [ ] **Consider a 3rd anchor** for unambiguous 2D position.
- [ ] **Optional later:** add an `-DENABLE_WIFI` sink to stream results. Don't touch the
      ranging code for this.
- [ ] **Resolve the licence question** of the vendored DW3000 library before publishing
      binaries.

### Key facts to remember

- **Single point of failure:** anchor 1 (`0xA0`) is the beacon master. Without it, there
  is no ranging.
- **Reflashing:** after changing `UWB_NUM_ANCHORS`, reflash the tag. After changing
  anything TDMA or radio related, reflash **all** boards.
- **Upstream pin:** `Makerfabs-ESP32-UWB-DW3000` @ `9d449b8bdb07f464791cf09ec3b36aeb3c4f6595`.
  Don't edit `lib/Dw3000`; re-vendor it instead.
- **Core pin:** `espressif32@6.7.0` = Arduino-ESP32 2.0.16. Core 3.x is untested.
- **USB driver:** Silicon Labs CP210x. See [First-time setup](#first-time-setup-windows).
- **Board binding:** boards are bound by USB serial number, not COM port. Replacing a
  board means updating its `custom_usb_serial`.
- **Git:** work lives on the branch `uwb-dw3000-platformio`, which isn't merged to `main` yet.

### Log

| Date | Entry |
|------|-------|
| 2026-10-21 | Bound envs to boards by USB serial (`custom_usb_serial` + `scripts/port_by_serial.py` for upload, `hwgrep://` for monitor). Resolution verified for all 3 boards. An unknown serial aborts the upload before flashing. The tag (OLED) is SER `02E4F981`. |
| 2026-10-21 | Windows showed the CP2104 as an unknown device. The fix is the Silicon Labs CP210x driver (documented above). |
| 2026-10-21 | Project created. All three envs build cleanly on espressif32 6.7.0 (Arduino 2.0.16). Not yet tested on hardware. |
