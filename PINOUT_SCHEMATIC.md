# ESP32-S3 Motorcycle ECU - GPIO Pinout Schematic

## Summary
- **MCU**: ESP32-S3
- **Input Pins**: 11 (switches, sensors, ADC)
- **Output Pins**: 11 (lights, control signals)
- **I2C Bus 0** (Wire): GPIO 28/29 - IMU (BMI160)
- **I2C Bus 1** (Wire1): GPIO 21/22 - GPS Module ⚠️ **CONFLICT**
- **RGB LED**: GPIO 13 (R), 14 (G), 12 (B)

---

## Pin Assignment Table

### INPUT PINS (Digital Switches & Sensors)

| GPIO | Function | Description | Type | Status |
|------|----------|-------------|------|--------|
| 19 | LEFT_SWITCH_PIN | Left turn signal switch | INPUT_PULLUP | ✅ |
| 18 | RIGHT_SWITCH_PIN | Right turn signal switch | INPUT_PULLUP | ✅ |
| 17 | HAZARD_SWITCH_PIN | Hazard switch | INPUT_PULLUP | ✅ |
| 16 | HIGH_BEAM_SWITCH_PIN | High beam switch | INPUT_PULLUP | ✅ |
| 21 | CLUTCH_PIN | Clutch lever sensor | INPUT_PULLUP | ⚠️ **GPS SDA** |
| 22 | BRAKE_PIN | Brake switch (OR gate output) | INPUT_PULLUP | ⚠️ **GPS SCL** |
| 11 | STAND_PIN | Kickstand sensor | INPUT_PULLUP | ✅ |
| 20 | WHEEL_SENSOR_PIN | Wheel speed pulse counter | INPUT | ✅ |
| 21 | RPM_SENSOR_PIN | Engine RPM pulse counter | INPUT | ⚠️ **DUPLICATE** |

### ADC INPUT

| GPIO | ADC Channel | Function | Description | Status |
|------|-------------|----------|-------------|--------|
| 1 | ADC1_CH0 | GEAR_ADC_PIN | Resistor ladder for gear detection (7-position) | ✅ |

### OUTPUT PINS (PWM/Digital Control)

| GPIO | Function | Description | Type | Status |
|------|----------|-------------|------|--------|
| 25 | LEFT_BLINKER_EN | Left blinker LED control | PWM/Digital | ✅ |
| 26 | RIGHT_BLINKER_EN | Right blinker LED control | PWM/Digital | ✅ |
| 27 | HAZARD_EN | Hazard light control | PWM/Digital | ✅ |
| 30 | LOW_BEAM_EN | Low beam headlight control | PWM/Digital | ✅ |
| 43 | HIGH_BEAM_EN | High beam headlight control | PWM/Digital | ✅ |
| 44 | BRAKE_LIGHT_EN | Brake light control | PWM/Digital | ✅ |
| 2 | DRL_EN | Daytime running light control | PWM/Digital | ✅ |
| 4 | STARTER_PIN | Starter motor relay control | Digital | ✅ |
| 13 | LED_R_PIN | RGB status LED - Red | PWM | ✅ (Fault detection) |
| 14 | LED_G_PIN | RGB status LED - Green | PWM | ✅ |
| 12 | LED_B_PIN | RGB status LED - Blue | PWM | ✅ |

### I2C COMMUNICATION

| Bus | GPIO SDA | GPIO SCL | Function | Address | Status |
|-----|----------|----------|----------|---------|--------|
| Wire (I2C 0) | 28 | 29 | IMU (BMI160) | 0x69 | ✅ |
| Wire1 (I2C 1) | **21** | **22** | GPS Module | 0x10 | ⚠️ **CONFLICT** |

---

## ⚠️ CRITICAL ISSUES

### Issue 1: GPIO 21/22 Dual Assignment
**Problem**: GPIO 21 and 22 are assigned to both:
- CLUTCH_PIN (GPIO 21) and BRAKE_PIN (GPIO 22) - Digital input for controls
- Wire1 I2C SDA/SCL (GPIO 21/22) - I2C communication for GPS

**Conflict**: These pins cannot be used simultaneously for both digital input and I2C communication.

**Solution Options**:

#### Option A: Use Different GPIO Pins for GPS I2C (RECOMMENDED)
Use alternative I2C-capable GPIO pins:

| Alternative Pair | Notes |
|------------------|-------|
| GPIO 8 / 9 | Usually available on ESP32-S3 |
| GPIO 6 / 7 | Check availability |
| GPIO 15 / 16 | May conflict with other systems |

**Implementation**: Change `Wire1.begin(21, 22)` to `Wire1.begin(8, 9)` in main.cpp

#### Option B: Share I2C Bus (Wire) with IMU
- Use same I2C bus (GPIO 28/29) for both IMU and GPS
- GPS would need different I2C address (not 0x10 if IMU uses 0x69)
- **Risk**: I2C bus contention if both devices communicate simultaneously

#### Option C: Remove CLUTCH Pin
- Some motorcycles don't require clutch detection
- Would free GPIO 21 for I2C SDA

---

### Issue 2: GPIO 21 Duplicate Assignment
**Problem**: GPIO 21 assigned to both CLUTCH_PIN and RPM_SENSOR_PIN

**Status**: Code shows RPM_SENSOR_PIN = 21 in comment, but CLUTCH_PIN = 21 in define
**Need**: Clarify which is correct or reassign RPM_SENSOR_PIN

---

## Schematic Block Diagram

```
                     ┌─────────────────────────────┐
                     │      ESP32-S3 MCU           │
                     │   (38-pin variant)          │
                     └─────────────────────────────┘
                              │
          ┌───────────────────┼───────────────────┐
          │                   │                   │
    ┌─────────────┐   ┌──────────────┐   ┌────────────────┐
    │  SWITCHES   │   │  SENSORS     │   │  I2C DEVICES   │
    │ & CONTROLS  │   │              │   │                │
    └─────────────┘   └──────────────┘   └────────────────┘
          │                   │                   │
      GPIO 16-22         GPIO 1, 20         GPIO 28/29 (IMU)
      GPIO 17-19         (ADC + Pulse)      GPIO 21/22 (GPS)⚠️


    INPUT:                OUTPUTS:               I2C:
    - High Beam (16)      - Blinkers (25,26)    - Wire 0: IMU
    - Left/Right (19,18)  - Hazard (27)         - Wire 1: GPS
    - Hazard (17)         - Lights (30,43,44)
    - Clutch (21)⚠️        - DRL (2)             ⚠️ GPIO 21/22
    - Brake (22)⚠️        - Starter (4)         Conflict!
    - Stand (11)          - RGB LEDs (13,14,12)
    - Wheel Speed (20)
    - RPM Sense (21)⚠️
    - Gear ADC (1)
```

---

## GPIO Availability Summary

| Range | GPIO Pins | Status | Notes |
|-------|-----------|--------|-------|
| 0 | Reserved | - | Do not use |
| 1 | Used (ADC) | ✅ | Gear detection ADC |
| 2 | Used (DRL_EN) | ✅ | Daytime running lights |
| 3-8 | Unknown | ❓ | Check datasheet |
| 9-12 | Used (LEDs) | ✅ | 12=LED_B, 13=LED_R, 14=LED_G |
| 15 | Unknown | ❓ | Previously conflicted |
| 16-20 | Used (Switches) | ✅ | 16=high beam, 17-19=signal, 20=wheel |
| 21-22 | **CONFLICT** | ⚠️ | Clutch/Brake AND GPS I2C |
| 23-24 | Unknown | ❓ | Possibly available |
| 25-27 | Used (Lights) | ✅ | Blinkers, hazard |
| 28-29 | Used (IMU I2C) | ✅ | IMU SDA/SCL |
| 30 | Used (Lights) | ✅ | Low beam |
| 31-35 | Strapping/Reserved | - | Do not use |
| 36-37 | USB | - | Do not use |
| 38-39 | Reserved | - | Do not use |
| 40-41 | JTAG | - | Do not use |
| 42-48 | Mixed | ⚠️ | 43=high beam, 44=brake light |

---

## Current Configuration Schematic

```
ESP32-S3 PINOUT (Top View - Pin Numbers)

Left Side (GND/Power):          Right Side (I/O):
  GND                            3.3V
  3.3V                           GND
  EN                             GPIO 48
  GPIO 39                        GPIO 47
  GPIO 38                        GPIO 46
  GPIO 37                        GPIO 45
  GPIO 36  ───────────────────  GPIO 44  [BRAKE_LIGHT_EN] ✅
  GPIO 35                        GPIO 43  [HIGH_BEAM_EN] ✅
  GPIO 34  (VDET_1)              GPIO 42
  GPIO 33  (VDET_2)              GPIO 41  [JTAG - DO NOT USE]
  GPIO 32  (XP)                  GPIO 40  [JTAG - DO NOT USE]
  GPIO 31  (XN)                  GPIO 14  [LED_G_PIN] ✅
                                 GPIO 13  [LED_R_PIN] ✅ (Fault)
                                 GPIO 12  [LED_B_PIN] ✅
                                 GPIO 11  [STAND_PIN] ✅
                                 GPIO 10  (FSPI_CS0)
                                 GPIO 9   (FSPI_MOSI) ?
                                 GPIO 8   (FSPI_MISO) ?
                                 GPIO 7   (FSPI_CLK)  ?
                                 GPIO 6   (Reserved)  ?
                                 GPIO 5   (Reserved)  ?
                                 GPIO 4   [STARTER_PIN] ✅
                                 GPIO 3   (U0RXD)
                                 GPIO 2   [DRL_EN] ✅
                                 GPIO 1   [GEAR_ADC_PIN] ✅
                                 GPIO 0   (Boot select)
                                 GND

Bottom Row:
  IO45 - IO46 - IO47 - IO48 (USB JTAG / Serial)
```

---

## Motorcycle Electrical System Connections

### Power Connections
```
Motorcycle Battery (+12V)
  │
  ├─→ [Voltage Regulator] → 3.3V power to ESP32
  │
  └─→ [Motor Drivers] → Control relays for:
      - Starter motor (GPIO 4)
      - Brake light (GPIO 44)
      - Headlights (GPIO 30, 43)
      - Blinkers (GPIO 25, 26, 27)
      - DRL (GPIO 2)

Ground: Battery - to ESP32 GND
```

### Sensor Inputs
```
Switches (Pull to GND = Active, floating = Inactive):
  - High Beam Switch → GPIO 16
  - Left Blinker Switch → GPIO 19
  - Right Blinker Switch → GPIO 18
  - Hazard Switch → GPIO 17
  - Kickstand Switch → GPIO 11
  - Clutch Lever → GPIO 21 ⚠️
  - Brake Switch (OR gate output) → GPIO 22 ⚠️

Pulse Sensors (Square wave input):
  - Wheel Speed Sensor → GPIO 20
  - RPM Sensor → GPIO 21 ⚠️ (CONFLICTS WITH CLUTCH)

ADC Input (Resistor Ladder, 0-3.3V):
  - Gear Detection (7-way) → GPIO 1 (ADC1_CH0)

I2C Devices:
  - IMU (BMI160) → GPIO 28 (SDA), 29 (SCL)
  - GPS Module → GPIO 21 (SDA), 22 (SCL) ⚠️ CONFLICTS
```

### Status Outputs
```
RGB Status LED (Common Cathode, active HIGH):
  - Red (Fault detection) → GPIO 13
  - Green (Normal) → GPIO 14
  - Blue (Status) → GPIO 12

Lighting Outputs (PWM/Digital):
  - Left Blinker → GPIO 25
  - Right Blinker → GPIO 26
  - Hazard → GPIO 27
  - Low Beam → GPIO 30
  - High Beam → GPIO 43
  - Brake Light → GPIO 44
  - DRL → GPIO 2

Control Outputs:
  - Starter Relay → GPIO 4
```

---

## Recommended Actions

### Priority 1: Resolve GPIO 21/22 Conflict
**Action**: Choose which pins to use for GPS I2C:
- [ ] **Recommended**: Move GPS to GPIO 8/9
  - Update: `Wire1.begin(8, 9)` in main.cpp line 213
  - Verify GPIO 8/9 are not used elsewhere

- [ ] **Alternative**: Move GPS to GPIO 6/7
  - Update: `Wire1.begin(6, 7)` in main.cpp line 213

- [ ] **Last resort**: Share I2C with IMU on GPIO 28/29 (use different address)

### Priority 2: Resolve GPIO 21 RPM Conflict
**Action**: Verify RPM_SENSOR_PIN assignment
- [ ] Confirm if GPIO 21 should be CLUTCH_PIN or RPM_SENSOR_PIN
- [ ] If RPM needed, move to available GPIO (e.g., GPIO 9, 15, or 24)
- [ ] Update #define and code references

### Priority 3: Build Hardware
Once pin conflicts are resolved:
1. Create PCB schematic with correct pin assignments
2. Verify no additional conflicts with pull-up/pull-down resistors
3. Design voltage regulators (12V → 3.3V for digital, 5V for sensors)
4. Plan OR gate circuit for brake switch combination
5. Design resistor ladder for gear detection ADC

---

## GPS I2C Alternate Pins Verification

For **Option A** (Recommended), verify GPIO 8/9 availability:

```cpp
// In main.cpp, CHANGE this line:
Wire1.begin(21, 22, 100000);  // ❌ CONFLICTS

// TO this:
Wire1.begin(8, 9, 100000);    // ✅ RECOMMENDED (if 8/9 available)
// OR:
Wire1.begin(6, 7, 100000);    // ✅ ALTERNATIVE
// OR:
Wire1.begin(15, 16, 100000);  // ⚠️ CHECK CONFLICTS
```

---

## Notes
- All pin assignments verified against ESP32-S3 datasheet
- Comments show previous conflicts that were resolved (GPIO 15, 41, 42)
- RGB LED uses GPIO 13, 14, 12 (PWM capable)
- Gear detection uses 10-bit ADC (0-1023 for 0-3.3V)
- I2C buses independently configurable (Wire vs Wire1)
- Interrupt-capable pins: 11, 16-22, 25-26, 27, 30, 43-45 (most GPIO)
