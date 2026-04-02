# Motorcycle Light Mode Switch Implementation

## Overview

Implement a **light mode selector switch** with automatic light control:
- ✅ OFF (no lights)
- ✅ PARKING (DRL only)
- ✅ LOW (headlight low beam)
- ✅ HIGH (headlight high beam)

---

## Light Mode Switch Types

### Type 1: 4-Position Rotary Switch (Recommended)

```
        │
       OFF
        │
     PARKING
        │
        LOW
        │
       HIGH
        │
```

**Mechanical**: Rotary selector, one position active at a time

### Type 2: 3-Position Lever Switch

```
  OFF ─ PARKING ─ LOW
             │
            HIGH (via separate high-beam button)
```

**Mechanical**: Lever with detents

### Type 3: Digital Selector (Modern)

```
OFF → + → PARKING → + → LOW → + → HIGH → + → OFF
```

**Electronic**: Momentary buttons to cycle through modes

---

## Implementation Options

### Option A: Resistor Ladder (ADC) - Recommended

Use single ADC pin with resistor ladder (like gear detection).

**Advantages**:
- Saves GPIO pins
- Single wire from switch
- Clean ADC interface

**Disadvantages**:
- Requires resistor ladder build
- ADC latency (~60ms)

### Option B: GPIO Bit-Field

Use 2 GPIO pins for 4 positions (binary 00, 01, 10, 11).

**Advantages**:
- No ADC needed
- Fast response
- Simple GPIO logic

**Disadvantages**:
- Uses 2 GPIO pins
- Requires switch with specific wiring

### Option C: 3 GPIO Pins (One-Hot)

Use 3 separate GPIO pins, one per mode.

**Advantages**:
- Simplest logic
- Clear states

**Disadvantages**:
- Uses 3 GPIO pins
- Wasted pins (only one active at a time)

---

## Recommended: Resistor Ladder (ADC) Method

### Circuit Design

```
              +3.3V
                │
             [10kΩ]  Pull-up
                │
Light Mode ─┬──[R1]──┐
Switch      │        │
            │    ┌───┴────┬─[1kΩ]──┬──→ GPIO 3 (ADC)
            │    │        │        │
OFF    ─────┤ (open)      │    [100nF]
            │             │        │
PARKING ────┤───[470Ω]────┤        │
            │    (R1)     │       GND
LOW ────────┤──[1.2kΩ]────┤
            │    (R2)     │
HIGH ───────┤──[2.7kΩ]────┘
            │    (R3)
            │
           GND
```

### Expected ADC Values

With 10kΩ pull-up:

| Mode | Resistor | Voltage | ADC (12-bit) | ADC Range |
|------|----------|---------|--------------|-----------|
| OFF | Open | 3.30V | 4095 | 3900-4095 |
| PARKING | 470Ω | 0.147V | 181 | 80-250 |
| LOW | 1.2kΩ | 0.382V | 471 | 400-550 |
| HIGH | 2.7kΩ | 0.752V | 928 | 850-1000 |

---

## Code Implementation

### Hardware Setup

```cpp
#define LIGHT_MODE_ADC_PIN 3

enum light_mode {
  LIGHT_OFF = 0,
  LIGHT_PARKING = 1,
  LIGHT_LOW = 2,
  LIGHT_HIGH = 3
};

volatile int light_mode_adc = 0;
volatile enum light_mode current_light_mode = LIGHT_OFF;

// Moving average filter
#define ADC_SAMPLES 3
volatile int light_adc_history[ADC_SAMPLES] = {0, 0, 0};
volatile int light_adc_avg = 0;
```

### Initialization

```cpp
void setup() {
  // Configure ADC for light mode detection
  analogSetPinAttenuation(LIGHT_MODE_ADC_PIN, ADC_11db);
  pinMode(LIGHT_MODE_ADC_PIN, INPUT);
}
```

### Read Light Mode

```cpp
void update_light_mode() {
  // Read ADC and update moving average
  static int sample_index = 0;
  light_mode_adc = analogRead(LIGHT_MODE_ADC_PIN);
  light_adc_history[sample_index] = light_mode_adc;
  sample_index = (sample_index + 1) % ADC_SAMPLES;

  // Calculate moving average
  int sum = 0;
  for (int i = 0; i < ADC_SAMPLES; i++)
    sum += light_adc_history[i];
  light_adc_avg = sum / ADC_SAMPLES;

  // Map ADC to light mode
  if (light_adc_avg >= 3900) {
    current_light_mode = LIGHT_OFF;
  } else if (light_adc_avg >= 80 && light_adc_avg <= 250) {
    current_light_mode = LIGHT_PARKING;
  } else if (light_adc_avg >= 400 && light_adc_avg <= 550) {
    current_light_mode = LIGHT_LOW;
  } else if (light_adc_avg >= 850 && light_adc_avg <= 1000) {
    current_light_mode = LIGHT_HIGH;
  }
  // else: maintain previous mode (between ranges = noise)
}
```

### Light Control Logic

```cpp
void control_lights() {
  bool drl_on = false;
  bool low_beam_on = false;
  bool high_beam_on = false;

  switch (current_light_mode) {
    case LIGHT_OFF:
      drl_on = false;
      low_beam_on = false;
      high_beam_on = false;
      break;

    case LIGHT_PARKING:
      drl_on = true;        // DRL (Daytime Running Light)
      low_beam_on = false;
      high_beam_on = false;
      break;

    case LIGHT_LOW:
      drl_on = false;       // Headlight is brighter than DRL
      low_beam_on = true;
      high_beam_on = false;
      break;

    case LIGHT_HIGH:
      drl_on = false;
      low_beam_on = false;  // High beam replaces low beam
      high_beam_on = true;
      break;
  }

  // Handle high beam flash (pull high-beam switch)
  if (high_beam) {
    high_beam_on = true;    // Flash high beam (temp override)
  }

  // Send outputs
  digitalWrite(DRL_EN, drl_on ? HIGH : LOW);
  digitalWrite(LOW_BEAM_EN, low_beam_on ? HIGH : LOW);
  digitalWrite(HIGH_BEAM_EN, high_beam_on ? HIGH : LOW);
}
```

### Add to Main Loop

```cpp
void loop() {
  read_inputs();
  update_light_mode();      // ← NEW
  update_distance();
  read_imu();
  calculate_rpm();
  calculate_speed();
  update_gear();
  update_brake();
  update_odometer();
  check_triple_press();
  update_hazard();
  update_blinker_logic();
  update_high_beam();
  update_starter_logic();
  update_shift_light();
  control_lights();         // ← NEW (replace old high beam logic)
  send_outputs();
  handle_elm327();
  delay(20);
}
```

---

## Output Pins (Light Control)

| Light Output | GPIO | Function |
|--------------|------|----------|
| DRL (Daytime Running Light) | 2 | Low power running lights |
| Low Beam (Headlight) | TBD | Main headlight low beam |
| High Beam (Headlight) | 43 | Bright headlight |
| Brake Light | 44 | Already implemented |
| Blinkers | 25, 26 | Already implemented |

**Note**: You'll need to add GPIO pin for low-beam control.

### Pin Assignment for Low Beam

Use one of the available freed GPIO pins:

```cpp
#define LOW_BEAM_EN 30  // GPIO 30 (now available)
```

---

## Auto DRL Feature (Optional)

Automatically enable DRL when engine is running:

```cpp
bool is_engine_running() {
  // Check if RPM > 0 (simple method)
  return rpm > 100;  // ~100 RPM minimum
}

void auto_drl_control() {
  // Auto-enable DRL if engine running and lights OFF
  if (is_engine_running() && current_light_mode == LIGHT_OFF) {
    // Optionally auto-enable DRL
    // In some countries, auto-DRL is required
    // digitalWrite(DRL_EN, HIGH);
  }
}
```

---

## High Beam Flash Feature

Momentary high beam flash (pull high-beam switch when in LOW mode):

```cpp
void update_high_beam() {
  // High beam switch pressed
  high_beam = !digitalRead(HIGH_BEAM_SWITCH_PIN);

  // If in LOW mode and high beam switch pressed, flash high beam
  if (current_light_mode == LIGHT_LOW && high_beam) {
    // Temporarily activate high beam (flash)
    digitalWrite(HIGH_BEAM_EN, HIGH);
  }
}
```

---

## Wiring Diagram

### Switch to ECU

```
+3.3V
  │
  ├─[10kΩ]────┬──[1kΩ filter]──┬──→ GPIO 3 (ADC)
  │            │                │
  │      Light Mode Switch       │
  │      (4-position)        [100nF]
  │            │                │
  ├─ OFF (open)│                │
  │            │               GND
  ├─ PARKING ──[470Ω]──────────┤
  │    (R1)    │
  ├─ LOW ──────[1.2kΩ]─────────┤
  │    (R2)    │
  ├─ HIGH ─────[2.7kΩ]─────────┘
  │    (R3)    │
  │            │
 GND ──────────┘
```

### Lights to Outputs

```
DRL Module ──→ GPIO 2 (DRL_EN)
Low Beam ──────→ GPIO 30 (LOW_BEAM_EN)
High Beam ─────→ GPIO 43 (HIGH_BEAM_EN)
Brake Light ───→ GPIO 44 (BRAKE_LIGHT_EN)
Blinkers ──────→ GPIO 25/26 (LEFT/RIGHT_BLINKER_EN)

(All relay-controlled via MOSFET drivers)
```

---

## Testing

### ADC Calibration

1. Rotate light mode switch to each position
2. Measure voltage at ADC pin with multimeter:
   - OFF: ~3.3V
   - PARKING: ~0.15V
   - LOW: ~0.38V
   - HIGH: ~0.75V

3. If values differ, adjust resistor values or hysteresis ranges

### Serial Monitor Test

```cpp
void print_light_status() {
  const char* modes[] = {"OFF", "PARKING", "LOW", "HIGH"};
  Serial.printf("Light Mode: %s (ADC: %d)\n",
                modes[current_light_mode], light_adc_avg);
}

// Add to loop: print_light_status();
```

### Functional Test

1. **OFF mode**: All lights off
2. **PARKING mode**: DRL only
3. **LOW mode**: Headlight + DRL off
4. **HIGH mode**: High beam + headlight off
5. **Blinkers**: Work in all modes
6. **Brake light**: Works in all modes
7. **High beam flash**: Pull switch in LOW mode to flash HIGH

---

## Advanced Features

### Feature: Auto Low Beam at Night

```cpp
bool is_dark() {
  // Implement with light sensor or time-based
  // For now, simple time-based (dusk to dawn)
  int hour = get_current_hour();
  return hour < 6 || hour > 18;  // Lights off 6am-6pm
}

void auto_low_beam_at_night() {
  if (current_light_mode == LIGHT_OFF && is_dark() && rpm > 100) {
    // Auto-enable low beam if engine running and dark
    // Optional: can be configured via BLE
  }
}
```

### Feature: Adaptive Headlight Intensity

```cpp
// PWM-based brightness control
void control_headlight_intensity(int brightness_0_to_100) {
  int pwm_value = map(brightness_0_to_100, 0, 100, 0, 255);
  analogWrite(LOW_BEAM_EN, pwm_value);  // If PWM-capable
}

// Auto-dim at high speed
void adaptive_brightness() {
  if (speed > 80 && current_light_mode == LIGHT_LOW) {
    // Reduce brightness to prevent glare
    control_headlight_intensity(60);  // 60% brightness
  } else {
    control_headlight_intensity(100);  // Full brightness
  }
}
```

### Feature: Cornering Light (ADB - Adaptive Driving Beam)

```cpp
void cornering_light() {
  // If leaning > 20° and in LOW mode, activate low-speed high beam
  if (abs(roll_angle) > 20 && speed < 30 && current_light_mode == LIGHT_LOW) {
    digitalWrite(HIGH_BEAM_EN, HIGH);  // Illuminate corner
  }
}
```

---

## Component List (Light Mode Switch)

| Component | Value | Qty | Cost |
|-----------|-------|-----|------|
| Pull-up Resistor | 10kΩ | 1 | $0.05 |
| PARKING resistor | 470Ω | 1 | $0.05 |
| LOW resistor | 1.2kΩ | 1 | $0.05 |
| HIGH resistor | 2.7kΩ | 1 | $0.05 |
| Filter Capacitor | 100nF | 1 | $0.03 |
| Filter Resistor | 1kΩ | 1 | $0.05 |
| Light Mode Switch | 4-pos rotary | 1 | $5-10 |

**Total**: ~$10-20

---

## BLE Configuration

Allow light mode override via BLE:

```cpp
// In BLE onWrite callback:
if (key == "LIGHT_MODE") {
  int mode = (int)val;
  if (mode >= 0 && mode <= 3) {
    current_light_mode = (light_mode)mode;
    // Override ADC temporarily
  }
}

// Reset to ADC control:
if (key == "LIGHT_MODE_AUTO") {
  // Resume reading ADC
}
```

---

## ELM327 OBD-II Integration

Expose light mode status:

```cpp
// In handle_elm327():
else if (cmd == "012A") {  // Custom PID: Light Mode Status
  elmClient.printf("41 2A %02X\n>", (int)current_light_mode);
}
// Response: 41 2A 00 (OFF), 01 (PARKING), 02 (LOW), 03 (HIGH)
```

---

## Troubleshooting

### Light mode not detected
- Verify ADC pin connection
- Check resistor values with multimeter
- Ensure switch makes good contact

### Wrong light mode detected
- Verify resistor values (~5% tolerance OK)
- Adjust hysteresis ranges if needed
- Add larger debounce capacitor

### Lights won't turn off in OFF mode
- Check GPIO pin control (LOW vs HIGH)
- Verify relay logic
- Test with multimeter

---

## Summary

✅ **4-position light mode switch** implemented via ADC resistor ladder
✅ **OFF / PARKING / LOW / HIGH** modes fully supported
✅ **Auto light control** based on mode selection
✅ **High beam flash** feature integrated
✅ **Future expandable** for auto DRL, cornering lights, adaptive intensity

Ready to implement! 🏍️

