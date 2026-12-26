# Firmware

[← Back to README](../README.md)

PlatformIO project, Arduino framework on ESP32, C++17. The build environment is `upesy_wroom`, defined in [`platformio.ini`](../platformio.ini).

## Architecture

```mermaid
flowchart TD
    main["main.cpp<br/>setup() / loop()"]
    web["WebInterface<br/>HTTP + JSON API"]
    portal["CaptivePortal<br/>AP + DNS"]
    sched["DoorScheduler<br/>time-based automation"]
    door["DoorController<br/>open / close / calibrate"]
    step["stepper<br/>timer ISR"]
    clock["SystemClock"]
    store["SettingsStore<br/>NVS"]
    log["EventLog"]
    led["status_led"]

    main --> portal & web & sched & door & clock & led
    web --> sched --> door --> step
    web --> door
    door --> store
    clock --> store
    web --> store
    sched --> clock
    door --> log
    web --> log
    log --> clock
```

Design rules:

- **One-way dependencies:** `web_interface → door_scheduler → door_controller → stepper`.
- **Single owner of the hardware:** only `stepper` touches the STEP/DIR/EN pins, and only `SettingsStore` writes to flash.
- **One place for tunables:** pins, Wi-Fi, mechanics, limits and timings all live in [`include/config.h`](../include/config.h).
- **Cooperative main loop:** `loop()` calls each module's `update()`. Nothing blocks except the 2 ms idle delay. Motion timing does not depend on the loop.

| Module | Responsibility |
|---|---|
| `stepper` | Step generation in a hardware-timer ISR; works in steps only |
| `DoorController` | Converts mm ↔ steps, runs the motion state machine, handles calibration, saves the position |
| `DoorScheduler` | Opens or closes when the schedule's target state changes |
| `SettingsStore` / `Settings` | User settings, position and clock in NVS |
| `SystemClock` | Time zone, clock set from the phone, restore after power loss |
| `CaptivePortal` | Soft-AP `Kotetsi` + DNS answering every name with `192.168.4.1` |
| `WebInterface` | Serves the embedded page and the JSON API; redirects unknown URLs to the portal |
| `EventLog` | Keeps the last event for the UI and echoes every event to serial |
| `status_led` | Blinks while moving (125 ms), solid while open |
| `timefmt` | `"HH:MM"` ⇄ minutes since midnight |

## Step generation (`stepper.cpp`)

Generic stepper libraries driven from `loop()` stuttered here: the Wi-Fi stack and the web server delay the loop. Pulses are therefore generated entirely in a **hardware-timer interrupt**:

- **Tick:** a 40 µs timer (25 kHz).
- **Phase accumulator (DDA):** every tick adds the current speed to an accumulator. When it overflows, the ISR emits a step. Speeds are kept in *milli-steps per second*, so the ISR uses **integer arithmetic only**.
- **Step pulse:** STEP is set high with a direct register write (`GPIO_OUT_W1TS_REG`) and cleared on the next tick, giving a 40 µs pulse, well above the A4988's 1 µs minimum.
- **Trapezoidal ramp:** every 1 ms the ISR updates the speed. It decelerates once `remaining ≤ v² / 2a + 1`, otherwise it accelerates up to the cruise speed. It starts and stops at 80 steps/s.
- **Thread safety:** all shared state is guarded by a `portMUX` spinlock. `stop()` zeroes the speed and sets `target = pos` in one critical section, so *Stop* takes effect on the next tick.
- **Portability:** it compiles against both the Arduino-ESP32 **2.x** and **3.x** timer APIs (`ESP_ARDUINO_VERSION_MAJOR`).
- **Setup times:** DIR is set 20 µs before the first step, and EN is given 5 ms to settle.

At the maximum speed of 12 mm/s the step rate is ≈ 5,270 steps/s (≈ 200 motor RPM through the 28:1 gearbox). The pulse is high for one 40 µs tick, so up to ≈ 12,500 steps/s it also stays low for at least one tick, as the A4988 needs. There is a comfortable margin.

## Door state machine (`door_controller.cpp`)

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Opening: open()
    Idle --> Closing: close()
    Idle --> Jogging: jog(±1)
    Opening --> Idle: target reached / stop()
    Closing --> Idle: target reached / stop()
    Jogging --> Idle: stop() / 400 mm limit
```

- Position `0` means **closed**. `openSteps() = travelMm × stepsPerMm` means **open**.
- While a move runs, only `stop()` is accepted. Other commands are ignored.
- With `kHoldOpen = false` (default: the worm gearbox is self-locking), the driver is **disabled** after every move and the position is saved to flash. At boot the saved position is restored.
- With `kHoldOpen = true` (direct drive, no gearbox), the motor stays energised while open and is disabled only at position 0. At boot the position is set to **0**: the unpowered motor could not have held the door, so it must be down.
- A power cut *during* a move leaves the saved position stale. Recalibrate if that happens.
- **Calibration:**
  - `markClosedHere()` sets position 0.
  - `markOpenHere()` stores the current height as `travelMm` (must be > 30 mm).
  - `toggleDirection()` inverts the DIR signal.

## Scheduler (`door_scheduler.cpp`)

```cpp
static bool isOpenPeriod(int now, int openMinute, int closeMinute) {
  if (openMinute <= closeMinute) return now >= openMinute && now < closeMinute;
  return now >= openMinute || now < closeMinute;   // close time after midnight
}
```

- The scheduler checks every **5 s**. It acts only when the *target* state changes (edge-triggered), so a manual open or close stays in effect until the next schedule boundary.
- **After a reboot it never moves the door.** The first evaluation only records the current target (`skipNext_`), so a power cut at night cannot open the coop.
- Saving settings or setting the clock calls `reevaluate()`, so the new schedule applies on the next check.

## Timekeeping without RTC or NTP (`system_clock.cpp`)

- Time zone: `EET-2EEST,M3.5.0/3,M10.5.0/4` (Greece, with automatic DST).
- The clock is set from the phone (`POST /api/settime` with the phone's epoch).
- It is saved to NVS every **10 minutes**, and never while the motor runs: flash writes stall interrupts.
- After a power loss, the last saved time + 60 s is restored and flagged **approximate**. The UI then shows a warning until the clock is set again.
- The ESP32 crystal drifts by a few seconds per day. Re-sync from the phone now and then.

## Persistence (NVS)

| Namespace | Key | Type | Meaning |
|---|---|---|---|
| `door` | `open` | int | Opening time, minutes since midnight |
| `door` | `close` | int | Closing time, minutes since midnight |
| `door` | `travelF` | float | Opening height, mm |
| `door` | `speed` | float | Speed, mm/s |
| `door` | `inv` | bool | Motor direction inverted |
| `door` | `pos` | int | Last position, steps (saved after every move) |
| `clock` | `epoch` | ulong | Last known time (UTC) |

The key names match the first firmware version, so upgrading keeps the stored settings.

## HTTP API

The base URL is `http://192.168.4.1`. Commands are `POST` with form-encoded parameters and return `200 ok`.

| Method | Path | Parameters | Action |
|---|---|---|---|
| GET | `/` | — | Control page (embedded `web/index.html`) |
| GET | `/api/status` | — | Current state (JSON) |
| POST | `/api/open` | — | Open |
| POST | `/api/close` | — | Close |
| POST | `/api/stop` | — | Stop immediately |
| POST | `/api/jog` | `dir` = `1` (up) / `-1` (down) | Move until *stop* (max 400 mm) |
| POST | `/api/setclosed` | — | Current position = closed (0) |
| POST | `/api/setopen` | — | Current position = open (stores travel) |
| POST | `/api/flipdir` | — | Invert motor direction |
| POST | `/api/settings` | `open`, `close` (`HH:MM`), `travel` (30–400 mm), `speed` (3–12 mm/s) | Save settings (values out of range are ignored) |
| POST | `/api/settime` | `epoch` (s, UTC) | Set the clock |
| * | anything else | — | `302` redirect to the portal |

Example `GET /api/status`:

```json
{
  "state": "open",
  "pos": 250,
  "time": "10/12 07:00",
  "approx": false,
  "event": { "time": "10/12 07:00", "code": "opened", "args": [] },
  "cfg": { "open": "07:00", "close": "20:00", "travel": 250, "speed": 12 }
}
```

The firmware sends **language-neutral codes**. The page translates them (see [Web UI](#web-ui)).

- `state`: `closed`, `open`, `opening`, `closing`, `moving` (jogging), `stopped` (stopped in between).
- `time`: local time, or `null` if the clock has never been set.
- `event`: the last event, or `null` if there is none yet. `event.time` is `null` if the clock was not set at that moment. `event.code` is one of:

| `code` | `args` |
|---|---|
| `boot` | reset reason (`power_on`, `reset_button`, `software`, `panic`, `watchdog`, `brownout`, `unknown`), door state |
| `opening`, `closing`, `stopped`, `closed`, `opened` | — |
| `closed_position_set` | — |
| `open_position_set` | travel in mm |
| `direction_flipped`, `settings_saved`, `clock_set` | — |

The same events are printed on the serial port, e.g. `10/12 07:00 opened` or `-- boot (brownout, closed)`.

Example with `curl` (from a laptop joined to `Kotetsi`):

```bash
curl -X POST http://192.168.4.1/api/open
curl -X POST -d "open=06:45&close=20:30" http://192.168.4.1/api/settings
curl http://192.168.4.1/api/status
```

## Web UI

`web/index.html` is a single page with no external dependencies (vanilla JS and inline CSS), so it works with no internet. PlatformIO embeds it in the firmware (`board_build.embed_txtfiles`). The page polls `/api/status` every 1.5 s.

**Languages: Greek and English.** The **ΕΛ | EN** switch in the header changes the language instantly. The choice is stored in the phone's browser (`localStorage`). On the first visit the page follows the phone's language: Greek if it is Greek, English otherwise. All texts live in the `I18N` table at the top of the script. To add a language, add one more entry with the same keys and a button with `data-lang="…"`.

## Boot sequence

1. Serial at 115200 baud. Stepper pins and the timer ISR start with the driver **disabled**.
2. Settings are loaded, the position restored and the clock restored.
3. The Wi-Fi AP and DNS start. **The motor pins are re-initialised** afterwards, as a safeguard against anything the Wi-Fi start-up reconfigures.
4. The HTTP server starts.
5. A boot event is logged with the **reset reason** (power-on, EN button, panic, watchdog, brownout…), which is useful for diagnosing power problems in the field.

## Configuration reference (`include/config.h`)

| Constant | Default | Meaning |
|---|---|---|
| `kApSsid` / `kApPassword` | `Kotetsi` / `password` | Access point. Set your own password in `include/secrets.h` (git-ignored, copy from `secrets.example.h`) |
| `kTimezone` | Greece | POSIX TZ string |
| `kPinStep` / `kPinDir` / `kPinEnable` / `kPinLed` | 25 / 26 / 27 / 2 | Pins |
| `kDrumDiameterMm` | 32.5 | Effective drum diameter (drum + string) |
| `kGearRatio` | 28 | Worm gearbox ratio |
| `kMicrosteps` | 8 | Must match MS1–MS3 wiring |
| `kJogSpeedMmS` / `kJogLimitMm` | 8 / 400 | Calibration jog |
| `kAccelMmS2` | 40 | Ramp |
| `kHoldOpen` | `false` | `true` keeps the motor energised while open (only without a self-locking gearbox) |
| `kTravelMinMm` … `kSpeedMaxMmS` | 30–400 mm, 3–12 mm/s | Accepted setting ranges |
| `kDefaultOpenMinute` / `kDefaultCloseMinute` | 07:00 / 20:00 | Factory schedule |
| `kScheduleCheckIntervalMs` | 5000 | Scheduler period |
| `kClockSaveIntervalMs` | 600000 | Clock save period |
