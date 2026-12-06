# Mini Robot Swarm Unit: "Little Dog"

A small 3D-printed quadruped robot. Each unit senses its surroundings, moves on
four servo legs, and has a synthesized "voice." A two-board ESP-NOW broadcast
link between units has been demonstrated; there is no mesh or multi-robot
coordination in the code yet.

**Current robot:** v2 firmware ([`firmware/`](firmware/)) on the v4a carrier
board ([`hardware/pcb/v4a/`](hardware/pcb/v4a/)). Next step: a MuJoCo walking
simulation ([`simulation/`](simulation/)).

---

## Repository layout

The repo is organized by kind of work. The current version of each part sits at
the top of its folder; older versions live in an `archive/` folder next to it.

```
kleiner-einfacher-roboter/
├── firmware/                  robot firmware (Arduino, ESP32-C3 SuperMini)
│   ├── little_dog_walk/       ⭐ main program: walk + obstacle-stop + voice
│   ├── little_dog_tuner/      same, with live tuning from your phone over WiFi
│   ├── tests/                 full-robot test sketches
│   ├── examples/              smaller demos (obstacle_stop)
│   ├── diagnostics/           one sketch per subsystem (motors, distance, audio, mic…)
│   ├── experiments/esp_now/   ESP-NOW radio experiments (ping-pong, vvvv link…)
│   └── archive/               v0 first sketch, v1 Feather ESP32 V2 robot
├── hardware/
│   ├── pcb/v4a/               ⭐ current KiCad carrier board (+ WIRING_GUIDE.md, production files)
│   ├── pcb/archive/           original and v3 boards
│   └── body/                  printable STL files: body, legs, cover
├── simulation/mujoco/         MuJoCo simulation (in progress)
├── integrations/xiaozhi/      voice control: talk to a xiaozhi assistant to walk / sit / stop
├── docs/                      wiring handoff, learnings, recommendations
├── platformio/                UWB positioning: DW3000 anchors + tags, ESP-NOW display node
└── vl/                        vvvv patches (DW3000, serial port)
```

Snapshots of earlier states are kept as git tags (`v2` = the repo before this
reorganization).

---

## Robot generations

| | **v1** (archived) | **v2** (current) |
|---|--------|--------|
| Folder | [`firmware/archive/v1/`](firmware/archive/v1/) | [`firmware/`](firmware/) |
| MCU | Adafruit Feather ESP32 V2 | ESP32-C3 SuperMini |
| Servos | 4× MG90S | 4× SG90 180° (DIYMall Micro Servo 9g); the perfboard build used MS18 |
| Sensing | HC-SR04 ultrasonic | HC-SR04 ultrasonic (+ 1k/2k echo divider) |
| Audio | none | MAX98357A I2S amp + speaker ("modem voice") |
| Behavior | pose-based (sit / wave / walk / lay down) | crawl + obstacle-stop (<10 cm) + voice on stop |
| I2C pins | GPIO21/22 | GPIO6/7 |
| Board | perfboard | custom carrier PCB **v4a** |

v2 is a continuation of v1, not a separate project: same body, new brain.

---

## Getting started

- **Build and flash the current robot:** [firmware/README.md](firmware/README.md),
  then [docs/HANDOFF_WIRING.md](docs/HANDOFF_WIRING.md) for the full wiring.
- **The carrier board:** [hardware/pcb/v4a/](hardware/pcb/v4a/) (KiCad project,
  PDF, [WIRING_GUIDE.md](hardware/pcb/v4a/WIRING_GUIDE.md), production files).
- **Print the body:** [hardware/body/](hardware/body/) (`main_body.stl`, `leg.stl`,
  `cover.stl`), based on the
  [Cobot Four-Servo-Legs Robot](https://makerworld.com/en/models/523448-cobot-four-servo-legs-and-distance-sensor-robot) on MakerWorld.
- **UWB distance ranging** (Makerfabs ESP32 UWB DW3000 anchors + tag):
  [platformio/README.md](platformio/README.md).
- **The original design:** [firmware/archive/v1/README.md](firmware/archive/v1/README.md).

---

## License

- **Firmware and software:** MIT, see [LICENSE](LICENSE).
- **Hardware design files** (schematics, PCB layout, fabrication outputs):
  CERN-OHL-S v2, see [LICENSE-HARDWARE](LICENSE-HARDWARE).
- **Documentation:** CC BY-SA 4.0.

## Credits

- 3D model: [Cobot Four Servo Legs Robot](https://makerworld.com/en/models/523448-cobot-four-servo-legs-and-distance-sensor-robot) on MakerWorld
- Built with Arduino / ESP32, PCA9685, MAX98357A, and Adafruit libraries.
