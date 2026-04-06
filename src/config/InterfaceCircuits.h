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

// ================= DIRECT MOSFET OUTPUT CIRCUITS =================
// These drive 12V accessories directly (no relays)

struct OutputCircuit {
  int gpio_pin;              // ESP32 GPIO number
  const char* accessory_name;
  float expected_current;    // Typical operating current in amps
  bool is_inductive;         // true: solenoid/coil (needs 1N4007), false: light/LED
};

// Current setup (from main.cpp):
//
// OUTPUT CIRCUITS (Direct MOSFET control - NO RELAYS):
//   GPIO 25: Left blinker    (light - 2-5A, NO flyback diode)
//   GPIO 26: Right blinker   (light - 2-5A, NO flyback diode)
//   GPIO 27: Hazard lights   (light - 2-5A, NO flyback diode)
//   GPIO 30: Low beam        (light - 5-10A, NO flyback diode)
//   GPIO 43: High beam       (light - 5-10A, NO flyback diode)
//   GPIO 44: Brake light     (light - 2-5A, NO flyback diode)
//   GPIO 2:  DRL             (light - 1-2A, NO flyback diode)
//   GPIO 13/14/12: RGB LEDs  (LED - <1A, NO flyback diode)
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
// For each 12V OUTPUT - DIRECT MOSFET CONTROL (no relay):
//
// LIGHTS (Brake lights, turn signals, low beam, high beam, DRL):
// 1. Add 220Ω resistor from GPIO to MOSFET gate
// 2. Add 10kΩ resistor from gate to GND (pull-down, recommended)
// 3. Connect MOSFET source (pin 3) to Battery GND
// 4. Connect MOSFET drain (pin 2) to one side of light bulb
// 5. Connect other side of light bulb to +12V battery
// 6. **NO DIODE NEEDED** - lights are resistive loads, no voltage spikes
// 7. Configure GPIO as OUTPUT (digitalWrite for on/off, analogWrite for PWM)
//
// SOLENOIDS (Fuel injectors, valve solenoids, etc.):
// 1. Add 220Ω resistor from GPIO to MOSFET gate
// 2. Add 10kΩ resistor from gate to GND (pull-down, recommended)
// 3. Connect MOSFET source (pin 3) to Battery GND
// 4. Connect MOSFET drain (pin 2) to one side of solenoid coil
// 5. Connect 1N4007 diode in parallel with coil:
//    - Cathode (stripe) to +12V
//    - Anode to solenoid return (MOSFET drain side)
// 6. Connect other side of solenoid to +12V battery
// 7. Configure GPIO as OUTPUT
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

// ================= COST SUMMARY (DIRECT MOSFET - NO RELAYS) =================
//
// Per 12V input circuit:      ~$0.09 (2 resistors, 1 diode, 1 capacitor)
//
// Per 12V output:
//   - Light (no diode):       ~$0.82 (MOSFET, 2 resistors)
//   - Solenoid (with diode):  ~$0.87 (MOSFET, flyback diode, 2 resistors)
//
// Typical motorcycle ECU (no relays):
//   - 4 inputs (brake, clutch, wheels, stand): 4 × $0.09 = $0.36
//   - 6 light outputs (blinkers, beams, brake, DRL): 6 × $0.82 = $4.92
//   - 1 solenoid output (starter, fuel pump, etc.): 1 × $0.87 = $0.87
//
//   TOTAL: $6.15 (cheaper than relays, more reliable, faster switching, less heat)
//
// Advantages over relay-based design:
// ✅ Cheaper (no $5-10 relays per circuit)
// ✅ Faster switching (no relay coil inductance)
// ✅ More reliable (no moving contacts to wear out)
// ✅ Less heat dissipation in engine bay
// ✅ Better PWM capability (for LED brightness control)
// ✅ Built-in current limiting (MOSFET on-resistance)
//
