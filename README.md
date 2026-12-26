# 🐔 ESP32 Automatic Chicken Coop Door

[![PlatformIO](https://img.shields.io/badge/PlatformIO-espressif32-orange?logo=platformio)](https://platformio.org/)
[![Framework](https://img.shields.io/badge/framework-Arduino-00979D?logo=arduino)](https://docs.espressif.com/projects/arduino-esp32/)
[![MCU](https://img.shields.io/badge/MCU-ESP32--WROOM--32-E7352C?logo=espressif)](https://www.espressif.com/)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)](https://en.cppreference.com/w/cpp/17)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

**[Ελληνικά](README.el.md)** · English

A stand-alone automatic door for a chicken coop. An **ESP32** drives a **NEMA17 stepper** through an **A4988** driver. Through a 3D-printed **28:1 worm gearbox**, the motor winds a string onto a drum to lift the door, and lets it out to lower it. The worm gear does not back-drive, so the door stays put with the motor switched off.

The coop has no internet, so the ESP32 runs its **own Wi-Fi access point** with a captive portal. Connect a phone and the control page opens by itself. From there you can open or close the door, calibrate it, and set a daily schedule.

<p align="center">
  <img src="docs/images/3d-parts.png" alt="3D-printed parts: winch drum, door, enclosure and lid" width="640">
</p>

---

## Features

- **Fully offline.** It needs no internet, cloud, RTC module or limit switches: just the ESP32, a driver and a motor.
- **Captive-portal web UI.** Join the `Kotetsi` Wi-Fi and the page opens automatically (or go to `http://192.168.4.1`).
- **Greek and English.** The **ΕΛ | EN** switch changes the page language, and the phone remembers the choice.
- **Daily schedule.** It opens and closes at set times, including close times after midnight.
- **Smooth, reliable motion.** Steps come from a **hardware-timer ISR** with a trapezoidal speed profile. *Stop* works instantly even while the web server is busy.
- **No holding current.** The self-locking worm gearbox holds the door, so the motor is switched off after every move. The position is saved to flash after each move.
- **Survives power cuts.** Settings, position and the clock are stored in flash (NVS). After a reboot the door **never moves on its own**; it waits for the next schedule change.
- **Calibration from the phone.** Jog ▲/▼, mark *closed* and *open*, and flip the motor direction if the cable is wound the other way.
- **Status LED.** It blinks while the door moves and stays on while the door is open.
- **Modular firmware.** Single-responsibility C++17 modules with one-way dependencies. Only the stepper module touches the motor pins, and only the settings module writes to flash.

## How it works

```mermaid
flowchart LR
    Phone["📱 Phone<br/>(Wi-Fi: Kotetsi)"] -- "HTTP / JSON" --> ESP32
    subgraph Enclosure
        PSU["12 V PSU"] --> Buck["Buck 12→5 V"] --> ESP32["ESP32-WROOM-32"]
        PSU --> A4988["A4988 driver"]
        ESP32 -- "STEP / DIR / EN" --> A4988
    end
    A4988 --> Motor["NEMA17<br/>42BYGHW208"] --> Gear["Worm gearbox<br/>28:1"] --> Drum["Drum Ø30"] -- "string" --> Door["Printed door<br/>≈ 210 g"]
```

| Item | Value |
|---|---|
| Drum (effective Ø, incl. string) | 32.5 mm → 102.1 mm of string per drum revolution |
| Gearbox | Worm 28:1 → 3.65 mm per motor revolution |
| Resolution | 200 steps × 1/8 microstep = 1600 µsteps/rev ≈ **438.8 µsteps/mm** |
| Default travel / speed | 250 mm at 12 mm/s (≈ 21 s per open/close) |
| Jog speed (calibration) | 8 mm/s, auto-stops after 400 mm |
| Acceleration | 40 mm/s² |

## Hardware at a glance

| Part | Notes |
|---|---|
| ESP32-WROOM-32 / 32UE dev board | The 32UE needs an external antenna (U.FL) |
| A4988 stepper driver | 1/8 microstepping, Vref set for the motor current |
| NEMA17 42BYGHW208 | 12 V, 0.4 A/phase |
| 12 V power supply + buck converter (5 V) | The buck feeds the ESP32 `5V` pin |
| 100 µF / 25 V capacitor | Across VMOT–GND, close to the A4988 |
| Bicycle brake cable (Ø 1.5 mm, with nipple) | Wound on the printed drum |
| 3D-printed parts (PETG) | Drum, door, enclosure, lid, motor bracket |

Full bill of materials, wiring and current setting: **[docs/hardware.md](docs/hardware.md)**

### Pinout

| ESP32 | Connects to | Function |
|---|---|---|
| GPIO25 | A4988 `STEP` | Step pulses (from the timer ISR) |
| GPIO26 | A4988 `DIR` | Direction |
| GPIO27 | A4988 `EN` | Enable, **active LOW** |
| GPIO2 | On-board LED | Status |
| 3V3 | A4988 `VDD`, `MS1`, `MS2` | Logic supply + 1/8 step |
| 5V | Buck converter output | Board supply |

> [!IMPORTANT]
> Build for **`upesy_wroom`** or **ESP32 Dev Module**, **not** "ESP32-WROOM-DA Module". The DA board definition uses **GPIO25** for antenna switching, so the STEP pin gets hijacked as soon as Wi-Fi starts and the motor jerks or stalls. See [troubleshooting](docs/troubleshooting.md#motor-jerks-or-does-not-turn-when-wi-fi-is-on).

## Getting started

### 1. Build and upload

Requires [PlatformIO](https://platformio.org/) (VS Code extension or CLI).

```bash
git clone https://github.com/MichalisPapa19/ESP32_Chicken_Door.git
cd ESP32_Chicken_Door

pio run                  # build
pio run -t upload        # flash (hold BOOT if it stays on "Connecting…")
pio device monitor       # serial log, 115200 baud
```

The control page (`web/index.html`) is embedded in the firmware at build time, so there is no separate filesystem upload.

Before your first build, **set your own Wi-Fi password**: copy [`include/secrets.example.h`](include/secrets.example.h) to `include/secrets.h` and change `kApPassword` (at least 8 characters). `secrets.h` is git-ignored; without it the password is `password`.

### 2. Connect

1. Join the Wi-Fi network **`Kotetsi`** from your phone.
2. The page opens by itself. If it doesn't, browse to **`http://192.168.4.1`**. Turn off mobile data if the phone keeps leaving the network.
3. Tap **EN** at the top right to switch the page to English (it starts in your phone's language).
4. Tap **Set time from phone** to set the clock.

### 3. Calibrate (once)

1. **▼ Down** until the door is fully down, then **■ STOP** → **It's CLOSED here**.
2. **▲ Up** until the door is fully up, then **■ STOP** → **It's OPEN here**. This stores the travel height.
3. If ▲ lowers the door, tap **↕ Reverse motor direction** once.

### 4. Set the schedule

In **Schedule**, set the opening time, the closing time, the opening height (30–400 mm) and the speed (3–12 mm/s). The new schedule applies immediately.

## Project structure

```
ESP32_Chicken_Door/
├── platformio.ini          # build environment (board: upesy_wroom), embeds web/index.html
├── include/
│   └── config.h            # ALL tunables: pins, Wi-Fi, mechanics, limits, timings
├── src/
│   ├── main.cpp            # wiring of the modules, setup() / loop()
│   ├── stepper.cpp         # hardware-timer step generator (ramp, ISR-safe stop)
│   ├── door_controller.cpp # open / close / jog / calibrate, door state
│   ├── door_scheduler.cpp  # time-based automation (edge-triggered)
│   ├── settings.cpp        # user settings + NVS persistence
│   ├── system_clock.cpp    # clock without RTC/NTP, restore after power loss
│   ├── captive_portal.cpp  # Wi-Fi AP + DNS catch-all
│   ├── web_interface.cpp   # HTTP server + JSON API
│   ├── event_log.cpp       # last event (web page + serial)
│   ├── status_led.cpp      # status LED
│   └── time_format.cpp     # "HH:MM" ⇄ minutes
├── web/index.html          # control page (vanilla JS, no external assets)
├── hardware/               # parametric Python generators + ready-to-print STL files
└── docs/                   # hardware, mechanics, firmware, troubleshooting
```

The dependencies point one way: `web_interface → door_scheduler → door_controller → stepper`.
For the module design, the step-generation algorithm and the full HTTP API, see **[docs/firmware.md](docs/firmware.md)**.

## Documentation

| Document | Contents |
|---|---|
| [docs/hardware.md](docs/hardware.md) | Bill of materials, wiring, power, A4988 current (Vref) |
| [docs/mechanical.md](docs/mechanical.md) | Winch drum, printed door, enclosure, torque budget, print settings |
| [docs/firmware.md](docs/firmware.md) | Architecture, stepper ISR, scheduler, persistence, HTTP API |
| [docs/troubleshooting.md](docs/troubleshooting.md) | Problems hit during development and their fixes |

## Project history

| Stage | Change | Why |
|---|---|---|
| v1 | Rack & pinion, metal door (1.5 kg), limit switch, DS3231 | First design |
| v2 | No switches, no RTC; captive portal, calibration from the UI | No internet at the coop; simpler wiring |
| v3 | Own timer-ISR step generator instead of a library | Reliable *Stop*; smooth motion while Wi-Fi is busy |
| v4 | Fixed the board definition (GPIO25 conflict) | Root cause of the "motor jerks with Wi-Fi" bug |
| v5 | Cable winch instead of rack | Simpler mechanics; the door closes by gravity |
| v6 | 3D-printed door (≈ 210 g) instead of 1.5 kg metal | The NEMA17 could not lift the metal door reliably |
| v7 | Modular PlatformIO project | Maintainability |

## Roadmap

- [ ] 3D-printed **worm gearbox (≈ 1:20)**: self-locking, so the door stays open with the motor off.
- [ ] Optional homing sensor (reed or hall) as a safety check for the closed position.
- [ ] Sunrise/sunset schedule computed from date and location.
- [ ] OTA firmware updates over the AP.
- [ ] Solar + battery power.

## License

Released under the [MIT License](LICENSE).

## Author

**Michael Papaioannou**, Informatics & Computer Engineering graduate. Interested in embedded systems, IoT and automation.
