# v2 — ESP32-C3 SuperMini rebuild (walk + obstacle-stop + voice)

Second generation of the Little Dog quadruped. Same 3D body as
[v1](archive/v1/), but rebuilt around an **ESP32-C3 SuperMini** and given a
**synthesized voice** (a dial-up-modem "handshake") via an I2S amplifier.
Electronics bring-up is **complete and verified** — the robot trots, freezes
when something comes within 10 cm, and "speaks" when it stops. It now runs on
the custom carrier board **[v4a](../hardware/pcb/v4a/)**.

> Full wiring (ASCII schematic, power rails, common-ground star) and the
> debugging lessons live in **[docs/HANDOFF_WIRING.md](../docs/HANDOFF_WIRING.md)**
> and **[docs/HANDOFF_LEARNINGS.md](../docs/HANDOFF_LEARNINGS.md)**. Read those first.

---

## Hardware

| Component | Role |
|-----------|------|
| ESP32-C3 SuperMini | MCU (USB-C, 3.3 V logic) |
| PCA9685 (HW-170) | 16-ch PWM servo driver, I2C @ **0x40** |
| 4× SG90 180° micro servos (DIYMall 9g) | legs (fore/aft swing); the earlier perfboard build used MS18 |
| HC-SR04 + 1k/2k divider | distance sensor ("eyes") |
| MAX98357A + speaker | I2S mono amp — the "voice" |
| 5 V bench supply (~3 A) | servo power into PCA9685 V+ |

## Pin map (ESP32-C3)

| GPIO | Net | | GPIO | Net |
|------|-----|-|------|-----|
| 0 | HC-SR04 TRIG        | | 6 | PCA9685 SDA |
| 1 | HC-SR04 ECHO (÷)    | | 7 | PCA9685 SCL |
| 3 | MAX98357A BCLK      | | 10 | (unused — ex-OE) |
| 4 | MAX98357A LRC       | | | |
| 5 | MAX98357A DIN       | | | |

Power: PCA9685 **VCC ← 3.3 V** (logic) and **V+ ← 5 V** (servos) are separate.
MAX98357A **SD → 3.3 V** (enable), **GAIN → GND** (15 dB). **All grounds common**,
including the bench supply's negative. See the schematic in [`docs/`](../docs/).

---

## Firmware

Flagship program: **`firmware/little_dog_walk/`**. Walks with a crawl gait (one
leg forward at a time, then all four push back slowly), freezes all legs when an
obstacle is within `STOP_CM` (10 cm), and plays the modem-handshake voice on the
stop edge. Tunables at the top: `g_volume`, `SWING`, `STOP_CM`, `LEG_STEP_MS`,
`PUSH_MS`, and `GAIT_CRAWL` (set to 0 for the old diagonal trot, which only rocks
in place because the legs can't lift).

| Sketch | Purpose |
|--------|---------|
| `little_dog_walk/` | ⭐ main: walk + obstacle-stop + modem voice |
| `little_dog_tuner/` | same robot, tuned live from your phone over WiFi (see below) |
| `tests/little_dog_test_1/` | full 5-part test (center → per-leg → trot → distance → chirp) |
| `tests/little_dog_test_v2/` | flag-based staged test (`TEST_LEGS/DISTANCE/AUDIO`) |
| `examples/obstacle_stop/` | earlier walk+stop demo with a simple two-tone chirp |
| `diagnostics/esp32_alive/` | bare MCU sanity + LED blink |
| `diagnostics/motors_only/` | PCA9685 + servo sweep in isolation |
| `diagnostics/leg_map/` | one channel at a time, "+" only, held 3 s: find which leg + which way |
| `diagnostics/hold_center/` | park servos, measure holding current |
| `diagnostics/distance_only/` | HC-SR04 raw pulse + cm |
| `diagnostics/audio_only/` | amp test + I2S bytes-written diagnostic |
| `diagnostics/modem_chirp/` | standalone dial-up "voice" for tuning |

### Live tuning from your phone (`little_dog_tuner/`)

First copy `little_dog_tuner/secrets.example.h` to `secrets.h` in the same
folder and fill it in: the password of the robot's own network, and optionally
your home WiFi. Git ignores `secrets.h`, so the passwords stay on your computer.

Upload `little_dog_tuner`, then open the page either way:

- **Robot's own WiFi (always on):** join **`LittleDog`** (password from
  `secrets.h`) and open **http://192.168.4.1**.
- **Home WiFi (if set in `secrets.h`):** open **http://littledog.local**, or the
  IP the Serial Monitor prints. The xiaozhi voice bridge
  ([`../integrations/xiaozhi/`](../integrations/xiaozhi/)) reaches the robot this way.

The robot starts standing still. From the page you can:

- WALK / STOP / CENTER / SIT, plus LEFT / BACK / RIGHT; switch between crawl and trot
- adjust the sit pose (back legs and front legs sliders)
- change swing, leg-step time, push time and trot time while it walks
- trim each leg's center and move single legs back / center / forward
- turn obstacle-stop and the voice on or off, set the volume
- SAVE the settings to the ESP32 (kept after restart) or RESET to defaults

Sliders are capped (swing at 100, trim at ±40) so a servo can't be driven into its
end stop. When you find good values, copy them into `little_dog_walk` too.
The voice blocks the page for a few seconds while it plays. SIT swings the back
legs forward under the body; moving a sit slider shows the pose, SAVE keeps it.
LEFT / RIGHT turn on the spot: one side crawls forward while the other crawls
back. Only forward walking stops at obstacles, so the robot can back away.
Commands also take a step count, e.g. `/cmd?c=left&n=3` turns three steps and stops.

The `diagnostics/` sketches exist so each subsystem can be verified alone —
invaluable when something doesn't work (see the learnings doc).

`experiments/esp_now/` holds the ESP-NOW radio experiments (two-board
ping-pong, proximity-to-servo, and the vvvv link). Old firmware generations
live in `archive/` (`v0/` first sketch, `v1/` Feather ESP32 V2 robot).

---

## Build & flash

**Board:** ESP32C3 Dev Module. **Critical:** set **`USB CDC On Boot → Enabled`**
or the USB-C serial monitor stays blank.

Arduino IDE → Tools → Board → *esp32* → **ESP32C3 Dev Module**, then
`USB CDC On Boot: Enabled`, pick the port, Upload.

CLI equivalent:
```bash
# run from the repository root
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc firmware/little_dog_walk
arduino-cli upload  -p COM3 --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc firmware/little_dog_walk
```
Libraries: **Adafruit PWM Servo Driver** (+ Adafruit BusIO). I2S uses the
built-in ESP32 `driver/i2s.h`.

### If the COM port keeps dropping / won't upload

The SuperMini uses **native USB CDC**, so every reset re-enumerates the port —
it can appear to go "in and out," and the COM number hops on replug
(seen as COM3 / COM5 / COM9). If a normal upload can't catch it, **force
download mode** — this holds a stable port that doesn't run user code:

1. **Hold BOOT** (GPIO9) — keep holding.
2. While holding BOOT, **tap RESET** once, release RESET.
3. **Release BOOT.** Now upload. Tap RESET again afterward to run the sketch.

The order matters — BOOT must be held *across* the reset pulse; pressing both
together does nothing. (One-button boards: hold BOOT while plugging in the USB.)

Note: **`USB CDC On Boot`** is a *compile-time* option — toggling it in the menu
does nothing until you flash a sketch built with it enabled.

---

## What changed from v1

- MCU **Feather ESP32 V2 → ESP32-C3 SuperMini** (3.3 V logic, native USB-C).
- I2C moved to **GPIO6/7** (v1 used 21/22); OE left unconnected (onboard pulldown).
- Added the **MAX98357A "voice"** and the **obstacle-stop** behavior.
- Servos **MG90S → MS18** (perfboard) **→ SG90 180°** (v4a robot); distance echo now through a **1k/2k divider**.

## Status / next

Bring-up done. Leg map measured with `diagnostics/leg_map`: ch0 = back-left,
ch1 = back-right, ch2 = front-left, ch3 = front-right; the left servos are mirrored.
`little_dog_walk` now uses that map (`LEG_DIR`). Next: test the crawl on the floor
and set per-leg center trim (`LEG_TRIM`) if needed. See [`docs/HANDOFF_LEARNINGS.md`](../docs/HANDOFF_LEARNINGS.md).
