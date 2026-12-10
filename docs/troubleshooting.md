# Troubleshooting

[← Back to README](../README.md)

These are the real problems hit while building this project, and what fixed them.

## Motor jerks or does not turn when Wi-Fi is on

**Symptom:** the motor runs fine in a test sketch without Wi-Fi. As soon as the access point starts, it jerks, buzzes or does not turn at all.

**Root cause:** the board was set to **"ESP32-WROOM-DA Module"**. That board definition uses **GPIO25** (this project's STEP pin) and GPIO2 for **antenna diversity switching**, so the Wi-Fi driver takes over the pin.

**Fix:**
- Use the `upesy_wroom` environment in `platformio.ini`, or in the Arduino IDE choose **Tools → Board → ESP32 Dev Module**.
- As a safeguard, the firmware also re-initialises the motor pins after Wi-Fi starts (`stepper::initPins()`, `gpio_reset_pin` + `pinMode`).

None of these was the cause: changing the stepper library, moving step generation into an ISR, turning Wi-Fi off during moves, lowering TX power. They are worth knowing as dead ends.

## Upload fails: "Wrong boot mode" / stuck on "Connecting…"

- Hold the **BOOT** button while the uploader prints `Connecting…`, and release it when writing starts.
- Permanent fix: a **10 µF** capacitor between `EN` and `GND` on the ESP32 board.
- If the 12 V supply is also connected, unplug the buck's 5 V wire first. See [hardware.md](hardware.md#power-notes).

## The page does not open

- The phone must be connected to the **`Kotetsi`** Wi-Fi network, not to the home network.
- Browse to `http://192.168.4.1` (http, not https).
- Some phones leave a network without internet. Turn off mobile data, or confirm "stay connected".
- ESP32-WROOM-32**UE** boards have **no on-board antenna**. Without an external antenna on the U.FL connector, the range is a few centimetres.

## The motor hums but does not lift, or skips steps

- Check the **load torque**. A 1.5 kg door at r ≈ 10 mm is too much for a small NEMA17 (see [mechanical.md](mechanical.md#torque-budget)).
- Check **Vref**: too low means too little torque.
- Lower the **speed** in the schedule settings. Stepper torque drops as speed rises.
- Check that the door slides freely in its guides.

## The motor is hot or noisy while the door is open

With `kHoldOpen = true`, the motor is energised all day while the door is open. This is normal, but:

- Lower **Vref** for a light door, e.g. ≈ 0.35 V with R200 sense resistors (≈ 0.22 A).
- For zero holding current, use a counterweight and set `kHoldOpen = false`, or fit a self-locking worm gearbox (roadmap).

## ▲ lowers the door

The cable is wound the other way. Tap **↕ Αλλαγή φοράς μοτέρ** once. The setting is saved.

## "Stop" did not stop / the door started moving by itself at power-on

These were early bugs, fixed in the current firmware:
- Stop is handled inside the timer ISR's critical section and takes effect on the next 40 µs tick.
- After boot, the scheduler only *observes* the schedule and never moves the door until the next change.

If you see this again, check the reset reason in the serial log: an unexpected reboot looks like a "spontaneous" move.

## The time shows "κατά προσέγγιση" (approximate)

The ESP32 was restarted (power loss) and restored its last saved time. Tap **Ρύθμιση ώρας από το κινητό** (set time from phone).

## Reset reason "brownout"

The supply voltage dipped, usually when the motor starts or Wi-Fi transmits:
- Check the buck converter output under load (5.0 V).
- Use short, thick wires to the `5V` pin.
- Make sure the 100 µF capacitor is on VMOT.

## Arduino IDE: "'DoorState' was not declared in this scope"

This only affects the old single-file `.ino` version. The Arduino IDE generates function prototypes at the top of the sketch, *before* your type declarations. Declare enums and structs above the first function. The PlatformIO project does not have this problem.
