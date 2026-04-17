# ESC Torture Test

Endurance test firmware for combat robot weapon ESCs. Repeatedly ramps ESCs up to full throttle and back down, counting spin-ups and indicating state via RGB LED.

**Target hardware:** Waveshare RP2040-Zero  
**Written by:** Just 'Cuz Robotics + Claude Code (April 2026)

---

## What It Does

Each cycle:
1. **Ramp up** — linearly sweeps throttle 0→100% (purple LED, dims→bright)
2. **Dwell** — holds full throttle for a configurable period (blue LED)
3. **Ramp down** — linearly sweeps throttle 100→0% (yellow LED, bright→dim)
4. **Cooldown** — waits for motor/blade to spin down (green LED)

Spin-up count is printed over Serial each cycle. A TM1637 7-segment display is stubbed out in the code for a future hardware counter.

---

## Pin Assignments (Waveshare RP2040-Zero)

| Pin | Function |
|-----|----------|
| GP1 | Bidirectional ESC — forward (1500–2000 µs) |
| GP3 | Bidirectional ESC — reverse (1500–1000 µs) |
| GP5 | Unidirectional ESC (1000–2000 µs) |
| GP16 | Onboard WS2812B NeoPixel |
| GP26 | Thermistor analog input (reserved, not yet implemented) |

---

## Configuration

Edit the constants at the top of `ESC-Torture-Test.ino` before uploading:

```cpp
const int RAMP_UP_TIME   = 2000;  // ms — 0→100% ramp duration
const int RAMP_DOWN_TIME = 2000;  // ms — 100→0% ramp duration
const int DWELL_TIME     = 3000;  // ms — hold at full throttle
const int COOLDOWN       = 5000;  // ms — wait after spin-down (no-brake ESCs need this)
```

Set `COOLDOWN` long enough for your blade/motor to fully stop before the next spin-up. No-brake ESCs will fight themselves if the next ramp starts while still spinning.

---

## Dependencies

Install via Arduino Library Manager:

- **Servo** — included in the [arduino-pico](https://github.com/earlephilhower/arduino-pico) core by Earle Philhower
- **Adafruit NeoPixel**

---

## Board Setup

1. Install the [arduino-pico](https://github.com/earlephilhower/arduino-pico) board package in Arduino IDE.
2. Select **Waveshare RP2040 Zero** as the target board.
3. Upload while holding BOOT and pressing RESET (or use the UF2 drag-and-drop method).

---

## LED State Reference

| Color | Phase |
|-------|-------|
| White | Arming (startup) |
| Purple (dim→bright) | Ramping up |
| Blue | Dwelling at full throttle |
| Yellow (bright→dim) | Ramping down |
| Green | Cooldown |

---

## Planned Features

- [ ] TM1637 4-digit display for persistent spin-up count
- [ ] Thermistor-based over-temperature shutoff
