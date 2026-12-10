# Hardware

[← Back to README](../README.md)

## Bill of materials

| # | Part | Qty | Notes |
|---|---|---|---|
| 1 | ESP32-WROOM-32 dev board (e.g. ESP32-WROOM-32UE) | 1 | The **UE** variant needs an external 2.4 GHz antenna on the U.FL connector |
| 2 | 2.4 GHz antenna, U.FL (flat adhesive) or U.FL→SMA pigtail | 1 | The enclosure has a 6.5 mm hole for an SMA connector |
| 3 | A4988 stepper driver module | 1 | Fit a heatsink |
| 4 | NEMA17 stepper, 42BYGHW208 | 1 | 12 V, 0.4 A/phase, ≈ 30 Ω/phase, ≈ 0.2–0.26 Nm holding torque |
| 5 | 12 V DC power supply, ≥ 1 A | 1 | 5.5 × 2.1 mm plug |
| 6 | Buck converter (e.g. LM2596 / MP1584) | 1 | Set to **5.0 V** *before* connecting the ESP32 |
| 7 | Electrolytic capacitor 100 µF / 25 V | 1 | Across VMOT–GND, right next to the A4988 |
| 8 | DC jack, female, panel/PCB 5.5 × 2.1 mm | 1 | Held in a cradle inside the enclosure |
| 9 | Perfboard 5 × 7 cm, female headers | 1 | Socket the ESP32 and A4988 |
| 10 | PG7 cable gland | 1 | Motor cable exit |
| 11 | Bicycle **brake** cable, Ø 1.5 mm, with nipple | 1 | Inner wire only |
| 12 | M3 screws (≈ 8–10 mm) | ~10 | They self-tap into 2.9 mm printed holes |
| 13 | M3 grub screw | 1 | Locks the drum on the motor shaft's D-flat |
| 14 | PETG filament | ≈ 300 g | Door ≈ 210 g, plus drum, enclosure and bracket |

Optional: a 10 µF capacitor between ESP32 `EN` and `GND`, for reliable auto-boot during upload.

## Wiring

```mermaid
flowchart LR
    subgraph PWR["12 V supply"]
        V12["+12 V"]
        G["GND"]
    end
    subgraph BUCK["Buck converter"]
        BIN["IN+"]
        BOUT["OUT+ (5 V)"]
    end
    subgraph ESP["ESP32"]
        E5["5V"]
        E33["3V3"]
        E25["GPIO25"]
        E26["GPIO26"]
        E27["GPIO27"]
    end
    subgraph DRV["A4988"]
        VMOT["VMOT"]
        VDD["VDD"]
        MS["MS1 + MS2"]
        STEP["STEP"]
        DIR["DIR"]
        EN["EN"]
        RS["RESET ⇄ SLEEP"]
        OUT["1A 1B 2A 2B"]
    end
    V12 --> BIN
    V12 --> VMOT
    BOUT --> E5
    E33 --> VDD
    E33 --> MS
    E25 --> STEP
    E26 --> DIR
    E27 --> EN
    OUT --> M["NEMA17"]
```

All grounds are common: supply GND, buck GND, ESP32 GND and both A4988 GND pins.

### Connection table

| From | To | Notes |
|---|---|---|
| 12 V + | A4988 `VMOT`, buck `IN+` | |
| 12 V − | A4988 `GND` (motor side), buck `IN−` | |
| 100 µF + (long leg) | A4988 `VMOT` | − (striped side) to GND. Protects the driver from voltage spikes |
| Buck `OUT+` (5.0 V) | ESP32 `5V` | |
| Buck `OUT−` | ESP32 `GND` | |
| ESP32 `3V3` | A4988 `VDD` | Logic supply |
| ESP32 `GND` | A4988 `GND` (logic side) | |
| ESP32 `GPIO25` | A4988 `STEP` | |
| ESP32 `GPIO26` | A4988 `DIR` | |
| ESP32 `GPIO27` | A4988 `EN` | LOW = driver on |
| ESP32 `3V3` | A4988 `MS1`, `MS2` | `MS3` low (unconnected) → **1/8 step** |
| A4988 `RESET` | A4988 `SLEEP` | Bridge the two pins |
| A4988 `1A`/`1B` | Motor coil A | 42BYGHW208: usually black / green |
| A4988 `2A`/`2B` | Motor coil B | Usually red / blue |

> [!TIP]
> To find the coil pairs, measure with a multimeter: two wires of the same coil read about 30 Ω, wires of different coils read open. If the motor turns the wrong way, use the **↕** button in the UI instead of rewiring.

> [!WARNING]
> **Never connect or disconnect the motor while VMOT is powered.** That destroys the A4988.
>
> **USB and 12 V together:** when the ESP32 is on USB for flashing, unplug the buck's **5 V** wire (keep GND connected). That way the buck and the USB port don't both drive the 5 V rail.

## Setting the motor current (Vref)

The A4988 limits the coil current according to the voltage on its trimmer (Vref):

```
I_max = Vref / (8 × R_sense)      →      Vref = 8 × R_sense × I
```

The module used here has **R200** sense resistors (0.200 Ω), so `Vref = 1.6 × I`.

| Target current | Vref | When |
|---|---|---|
| 0.40 A (motor rating) | **0.64 V** | Maximum torque (heavy door) |
| ≈ 0.22 A | **≈ 0.35 V** | Light printed door: less heat and noise when holding open |

Measure between the trimmer's metal top and GND, with 12 V applied and the motor idle. Turn the trimmer slowly.
Check the sense resistor marking on *your* board: many clones use **R100** (0.1 Ω), which gives `Vref = 0.8 × I`.

## Power notes

- The ESP32 is powered from the **5V** pin via the buck converter. The on-board regulator makes the 3.3 V.
- If the reset reason on the page or serial log reads **"brownout"**, check the buck output under load, the wiring to the `5V` pin, and the supply rating.
- With `kHoldOpen = true` (default), the motor stays energised while the door is open, so it draws current all day. With the door closed, the driver is switched off.
