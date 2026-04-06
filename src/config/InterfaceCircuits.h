#pragma once

// ================= 12V INPUT READER CIRCUITS (GPIO Input Protection) =================
// Voltage divider: 12V → 3.3V (safe for GPIO reading)
// Formula: V_gpio = 12V × R2 / (R1 + R2) ≈ 2.97V

// Resistor values for voltage divider
const int INPUT_DIVIDER_R1 = 10000;  // 10kΩ high-side (to 12V)
const int INPUT_DIVIDER_R2 = 3300;   // 3.3kΩ low-side (to GND)
const float INPUT_VOLTAGE_GPIO = 2.97f;  // Expected GPIO voltage (12V input)

// Protection diode: 1N4148 (reverse polarity protection)
// Capacitor: 100nF ceramic (noise filtering)

// Input circuits: Brake switches, wheel sensors, etc.
struct InputCircuit {
  int gpio_pin;           // ESP32 GPIO number
  const char* signal_name;
  bool active_high;       // true: HIGH = active, false: LOW = active
};

// ================= 3.3V to 12V OUTPUT DRIVER CIRCUITS (GPIO Output Control) =================
// MOSFET Driver: IRLZ44N (logic-level, automotive-grade)
// Flyback Diode: 1N4007 (inductive load protection, CRITICAL for relays/solenoids)

// MOSFET driver specifications
const float MOSFET_GATE_VOLTAGE = 3.3f;      // Drive voltage from GPIO
const int MOSFET_GATE_RESISTOR = 220;        // 220Ω current limiting (Ohms)
const int MOSFET_PULLDOWN = 10000;           // 10kΩ pull-down (optional)
const float MOSFET_ONSTATE_VOLTAGE = 12.0f;  // Output voltage when ON

// Output power limits
const float MAX_OUTPUT_CURRENT = 30.0f;      // 30A max per MOSFET (IRLZ44N rated for 150A)
const float OUTPUT_MAX_POWER = 360.0f;       // 30A × 12V = 360W max per output

// Flyback diode protection (1N4007)
const float FLYBACK_CLAMP_VOLTAGE = 12.7f;   // 12V + diode drop (0.7V)

// ================= EXAMPLE OUTPUT CIRCUITS =================
// These are the known output drivers for 12V accessories

struct OutputCircuit {
  int gpio_pin;              // ESP32 GPIO number
  const char* accessory_name;
  float expected_current;    // Typical operating current in amps
  bool requires_flyback;     // true: inductive load (relay, solenoid), needs 1N4007
};

// Current setup (from main.cpp):
//
// OUTPUT CIRCUITS (with MOSFET drivers):
//   GPIO 25: Left blinker    (requires flyback for relay)
//   GPIO 26: Right blinker   (requires flyback for relay)
//   GPIO 27: Hazard lights   (requires flyback for relay)
//   GPIO 30: Low beam        (requires flyback for relay)
//   GPIO 43: High beam       (requires flyback for relay)
//   GPIO 44: Brake light     (requires flyback for relay)
//   GPIO 2:  DRL             (requires flyback for relay)
//   GPIO 13/14/12: RGB LEDs  (direct PWM, no flyback needed)
//
// INPUT CIRCUITS (with voltage dividers):
//   GPIO 22: Brake sensor    (OR gate from front + rear brakes)
//   GPIO 21: Clutch sensor   (12V input with voltage divider)
//   GPIO 20: Wheel sensor    (pulse input, 12V)
//   GPIO 18-19: Blinker switches (pull the GPIO line, 3.3V logic)
//   GPIO 1: Gear ADC         (0-3.3V, no 12V input)

// ================= CIRCUIT ASSEMBLY GUIDE =================
//
// For each 12V INPUT (e.g., brake switch, wheel sensor):
// 1. Add 10kΩ resistor from 12V signal to GPIO junction
// 2. Add 3.3kΩ resistor from GPIO junction to GND
// 3. Add 1N4148 diode: cathode to GPIO, anode to sensor line (optional for switches)
// 4. Add 100nF ceramic capacitor from GPIO to GND (for noise filtering)
// 5. Configure GPIO as INPUT_PULLUP
//
// For each 12V OUTPUT (relay, solenoid, light):
// 1. Add 220Ω resistor from GPIO to MOSFET gate
// 2. Add 10kΩ resistor from gate to GND (pull-down, optional but recommended)
// 3. Connect MOSFET source to battery GND (same reference as ESP32 GND)
// 4. Connect MOSFET drain to 12V accessory
// 5. **CRITICAL**: Add 1N4007 diode if accessory is inductive (relay coil, solenoid)
//    - Cathode to +12V
//    - Anode to accessory return (opposite end of coil)
// 6. Configure GPIO as OUTPUT
//
// ================= PCB LAYOUT RULES =================
//
// 1. Keep MOSFET gate resistor as close as possible to MOSFET gate pin
// 2. Keep flyback diode as close as possible to relay coil
// 3. Use ground plane if possible
// 4. Keep 12V input and output traces away from 3.3V signal lines
// 5. Add 100µF bulk capacitor near 12V connector (power supply noise)
// 6. Add 100nF bypass capacitor near MOSFET power pins
// 7. Single point ground connection for 12V battery negative and ESP32 GND
//

// ================= COST SUMMARY =================
//
// Per 12V input circuit:  ~$0.09 (2 resistors, 1 diode, 1 capacitor)
// Per 12V output circuit: ~$0.87 (MOSFET, flyback diode, 2 resistors)
//
// Full motorcycle ECU (7 outputs + 4 inputs):
//   7 × $0.87 = $6.09 (outputs)
//   4 × $0.09 = $0.36 (inputs)
//   Total:      $6.45 for all interface circuits
//
