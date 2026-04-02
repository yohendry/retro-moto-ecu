# ESP32 Wiring Diagram (retro-moto-ecu)

This diagram maps the **ESP32 pins used in `main.cpp`** to the expected motorcycle inputs (switches, sensors) and outputs (lights/relays/MOSFETs). It also shows how to safely **clean inputs from switches and coil RPM** using simple protection circuits.

## 1) Pin Mapping (from `main.cpp`)

### 1.1 Inputs (active LOW, using `INPUT_PULLUP`)

| ESP32 GPIO | Signal | Notes |
|------------|--------|-------|
| 19 | LEFT_SWITCH | 12 V switch output → series resistor → GPIO (pull-up to 3.3V) |
| 18 | RIGHT_SWITCH | same protection as other switches |
| 17 | HAZARD_SWITCH | |
| 16 | HIGH_BEAM_SWITCH | |
| 21 | CLUTCH_SWITCH | |
| 22 | FRONT_BRAKE_SWITCH | |
| 23 | REAR_BRAKE_SWITCH | |
| 15 | STAND_SWITCH | NOTE: conflicts with `LED_B_PIN` in code (same GPIO 15) |
| 34 | GEAR_1 | input-only pin, safe for sensors |
| 35 | GEAR_2 | |
| 36 | GEAR_3 | |
| 37 | GEAR_4 | |
| 38 | GEAR_5 | |
| 39 | GEAR_6 | |
| 40 | NEUTRAL_SWITCH | |
| 41 | WHEEL_SENSOR | pulse input for speed/odometer |
| 42 | RPM_SENSOR | pulse input from ignition coil / RPM source |

> ⚠️ **Note:** ESP32 GPIO 34–39 are *input-only* pins. They cannot be used for outputs.

### 1.3 Optional I²C (IMU)

| ESP32 GPIO | Function | Notes |
|------------|----------|-------|
| 8 | IMU_SDA | I²C data line (BMI160) |
| 9 | IMU_SCL | I²C clock line (BMI160) |

### 1.2 Outputs (driving MOSFETs / relays)

| ESP32 GPIO | Output | Suggested driver |
|------------|--------|------------------|
| 25 | LEFT_BLINKER_EN | N‑MOSFET gate (low-side switch) |
| 26 | RIGHT_BLINKER_EN | |
| 27 | HAZARD_EN | |
| 32 | HIGH_BEAM_EN | |
| 33 | BRAKE_LIGHT_EN | |
| 2 | DRL_EN | |
| 4 | STARTER_PIN | |
| 13 | LED_R (shift light) | via MOSFET or resistor to RGB LED |
| 14 | LED_G (shift light) | |
| 15 | LED_B (shift light) | **conflicts with STAND_SWITCH pin** |

## 2) Input Protection Circuit (Switches / 12V Signals)

Use the following pattern for all 12 V switch inputs (blinkers, high beam, brakes, etc.). This keeps the ESP32 safe from spikes and ensures clean, debounced logic.

```text
12V SWITCH OUTPUT
       |
      [1kΩ - 2kΩ]  <- series resistor (limits fault current)
       |
       +-----> ESP32 GPIO (INPUT_PULLUP)
       |
      |>|  <-- Schottky clamp diode (e.g. BAT54) to 3.3V
       |
      3.3V
```

- The ESP32 internal pull-up holds the pin HIGH when the switch is open.
- When the switch closes, the pin is driven HIGH through the resistor; the clamp diode prevents the pin from exceeding ~3.3 V.
- Add a small capacitor (e.g., 100 nF) from GPIO to GND for additional noise filtering.

### 2.1 RPM / Coil pulse input

**Do not connect the ignition coil directly to the ESP32.** Coil pulses are high-voltage and noisy. Use an isolator or dedicated sensor interface.

Example using an optocoupler (recommended):

```text
IGNITION COIL PRIMARY (via 12V harness)            ESP32
        |                                           |
       / \  (diode clamp)                           |
        |                                           |
      [10kΩ]  series resistor ->+->| LED (optocoupler)  |
                                |                  GPIO (INPUT_PULLUP)
                               GND

(Optocoupler transistor side: collector -> 3.3V pull-up, emitter -> GND)
```

Or use a small **hall-effect RPM pick-up** / **ignition pickup module** with built-in conditioning.

## 3) Output Driver Circuit (MOSFET Low-Side Switching)

The ESP32 drives logic-level MOSFET gates; the MOSFET switches the load to ground.

```text
ESP32 GPIO
      |
     [100Ω]  gate resistor (optional but recommended)
      |
     ===  MOSFET Gate (e.g. IRLZ44N, IRLZ34N, AOZxx)
      |
     [100kΩ] gate pulldown (ensures MOSFET stays OFF at boot)
      |
      |--------------------------
      |                          |
     Drain                      Source
      |                          |
   LOAD (12V)                  GND
      |
     +12V
```

- For each light/relay you can use a single N-channel MOSFET. Connect the load to +12V and drain; source to GND.
- Use a flyback diode across inductive loads (relays/coils) if you drive them directly.

## 4) Recommended Component List

- **MOSFETs (logic-level)**: IRLZ44N, IRLZ34N, FDN306N, IRLZ44S, etc.
- **Schottky clamp diodes**: BAT54, SS14
- **TVS diode (optional)**: SMBJ15A for 12V line
- **Optocoupler (for RPM/coil)**: 4N25, PC817, or similar
- **Resistors**:
  - 1–2 kΩ for input series protection
  - 100 Ω gate resistors
  - 100 kΩ gate pulldowns
- **Capacitors**:
  - 100 nF across 3.3 V and GND near the ESP32
  - 100 nF (or 10 nF) from each switch input to GND for debouncing

---

> ✅ **Tip:** Verify each input pin in code matches the physical wiring before powering the system. Pin conflicts (e.g., `STAND_PIN` and `LED_B_PIN` both on GPIO 15) must be resolved in code or wiring.

If you want, I can also generate a simple Wokwi circuit file (`diagram.json`) that includes MOSFETs and switches for simulation.