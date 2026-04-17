// Written by Just 'Cuz Robotics and Claude Code — 4-15-2026
//
// ESC Torture Test — Waveshare RP2040-Zero
// ==========================================
// Repeatedly ramps weapon ESCs up and down for endurance testing.
// Designed for combat robot ESCs with no braking (requires COOLDOWN).
//
// Required libraries (install via Library Manager):
//   - Servo           (included in Arduino-Pico core by Earle Philhower)
//   - Adafruit NeoPixel

#include <Servo.h>
#include <Adafruit_NeoPixel.h>

// === PIN DEFINITIONS ===
#define PIN_BIDIR_FWD   1   // GP1  — Bidirectional ESC forward:  1500–2000 µs
#define PIN_BIDIR_REV   3   // GP3  — Bidirectional ESC reverse:  1500–1000 µs
#define PIN_UNIDIR      5   // GP5  — Unidirectional ESC:         1000–2000 µs
#define PIN_NEOPIXEL    16  // GP16 — Onboard WS2812B RGB LED
#define PIN_THERMISTOR  26  // GP26 — Thermistor analog input (placeholder, A0)

// =============================================================================
// USER CONFIG — adjust these values before uploading
// =============================================================================
const int   RAMP_UP_TIME   = 2000;   // ms — time to ramp 0→100%  (1 = instant, up to 10000)
const int   RAMP_DOWN_TIME = 2000;   // ms — time to ramp 100→0%  (1 = instant, up to 10000)
const int   DWELL_TIME     = 3000;   // ms — hold at full throttle before ramping down
const int   COOLDOWN       = 5000;   // ms — wait after spin-down (no-brake ESCs need blade to stop)

const int   THERMISTOR_PIN = PIN_THERMISTOR;  // ADC pin — reserved for future ESC temp probe
const float TEMP_LIMIT     = 120.0f;          // °C    — stop test when ESC temp exceeds this (not yet implemented)
// =============================================================================

Servo escFwd;   // GP1 — bidirectional forward
Servo escRev;   // GP3 — bidirectional reverse
Servo escUni;   // GP5 — unidirectional

Adafruit_NeoPixel led(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

int spinUpCount = 0;

// TODO: 7-segment spin counter display
// Hardware: TM1637 4-digit module (WW2MD8 / RBC-Apr-87)
// Wiring: CLK → any GP pin, DIO → any GP pin, VCC → 3.3V, GND → GND
// Library: "TM1637Display" by Avishay Orpaz (install via Library Manager)
// Usage: display.showNumberDec(spinUpCount, false);

// ---------------------------------------------------------------------------
// setThrottle: command all three ESC outputs to the same throttle percentage.
//
// pct = 0.0 (idle/neutral) to 100.0 (full throttle)
//
//   GP1 bidir fwd : 1500 + 500*(pct/100)  →  1500 µs at 0%,  2000 µs at 100%
//   GP3 bidir rev : 1500 - 500*(pct/100)  →  1500 µs at 0%,  1000 µs at 100%
//   GP5 unidir    : 1000 + 1000*(pct/100) →  1000 µs at 0%,  2000 µs at 100%
// ---------------------------------------------------------------------------
void setThrottle(float pct) {
    pct = constrain(pct, 0.0f, 100.0f);
    escFwd.writeMicroseconds((int)(1500.0f + 5.0f   * pct));  // 1500–2000
    escRev.writeMicroseconds((int)(1500.0f - 5.0f   * pct));  // 1500–1000
    escUni.writeMicroseconds((int)(1000.0f + 10.0f  * pct));  // 1000–2000
}

// ---------------------------------------------------------------------------
// setLED: set the onboard NeoPixel to an RGB color.
// ---------------------------------------------------------------------------
void setLED(uint8_t r, uint8_t g, uint8_t b) {
    led.setPixelColor(0, led.Color(r, g, b));
    led.show();
}

// ---------------------------------------------------------------------------
// rampThrottle: linearly interpolate throttle from 'from' to 'to'
//               over duration_ms milliseconds (~1 ms update resolution).
//               LED color (r,g,b) is updated each step with brightness
//               scaled 20% at 0% throttle → 100% at 100% throttle.
//               If duration_ms <= 1, steps instantly to 'to'.
// ---------------------------------------------------------------------------
void rampThrottle(float from, float to, int duration_ms, uint8_t r, uint8_t g, uint8_t b) {
    auto applyLED = [&](float pct) {
        // brightness: 51 (20%) at pct=0  →  255 (100%) at pct=100
        uint8_t brightness = (uint8_t)(51.0f + 204.0f * (pct / 100.0f));
        led.setBrightness(brightness);
        setLED(r, g, b);
    };

    if (duration_ms <= 1) {
        setThrottle(to);
        applyLED(to);
        return;
    }
    unsigned long start = millis();
    unsigned long elapsed;
    while ((elapsed = millis() - start) < (unsigned long)duration_ms) {
        float t   = (float)elapsed / (float)duration_ms;
        float pct = from + (to - from) * t;
        setThrottle(pct);
        applyLED(pct);
        delay(1);
    }
    setThrottle(to);   // guarantee exact endpoint value
    applyLED(to);
}

// ---------------------------------------------------------------------------
void setup() {
    Serial.begin(115200);

    // Init NeoPixel
    led.begin();
    led.setBrightness(64);  // ~25% brightness (0–255)
    setLED(255, 255, 255);  // white = arming phase

    // Attach servo outputs
    escFwd.attach(PIN_BIDIR_FWD);
    escRev.attach(PIN_BIDIR_REV);
    escUni.attach(PIN_UNIDIR);

    // Send neutral/min signals so ESCs can arm
    setThrottle(0);

    Serial.println("=== ESC Torture Test ===");
    Serial.println("Arming ESCs (2s)...");
    Serial.print  ("Config — RAMP_UP: ");   Serial.print(RAMP_UP_TIME);
    Serial.print  ("ms  RAMP_DOWN: ");      Serial.print(RAMP_DOWN_TIME);
    Serial.print  ("ms  DWELL: ");          Serial.print(DWELL_TIME);
    Serial.print  ("ms  COOLDOWN: ");       Serial.print(COOLDOWN);
    Serial.println("ms");

    delay(2000);  // arming window
    Serial.println("Armed. Starting test...\n");
}

// ---------------------------------------------------------------------------
void loop() {

    // --- RAMP UP (purple LED, brightness 20%→100%) ---
    Serial.print("Ramping up over ");
    Serial.print(RAMP_UP_TIME);
    Serial.println("ms...");
    rampThrottle(0.0f, 100.0f, RAMP_UP_TIME, 128, 0, 255);

    spinUpCount++;
    Serial.print(">>> Full throttle reached. Spin-up count: ");
    Serial.println(spinUpCount);

    // --- DWELL at full throttle (blue LED, full brightness) ---
    led.setBrightness(64);
    setLED(0, 0, 255);
    Serial.print("Dwelling ");
    Serial.print(DWELL_TIME);
    Serial.println("ms...");
    delay(DWELL_TIME);

    // --- RAMP DOWN (yellow LED, brightness 100%→20%) ---
    Serial.print("Ramping down over ");
    Serial.print(RAMP_DOWN_TIME);
    Serial.println("ms...");
    rampThrottle(100.0f, 0.0f, RAMP_DOWN_TIME, 255, 128, 0);
    Serial.println("Throttle at zero.");

    // --- COOLDOWN (green LED, 25% brightness) — allow motor/blade to stop ---
    led.setBrightness(64);
    setLED(0, 255, 0);
    Serial.print("Cooldown ");
    Serial.print(COOLDOWN);
    Serial.print("ms — total spin-ups this session: ");
    Serial.println(spinUpCount);
    Serial.println();
    delay(COOLDOWN);
}
