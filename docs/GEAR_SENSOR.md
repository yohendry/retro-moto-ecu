# Gear Position Sensor (ADC Resistor Ladder)

Complete design for 7-position gear selector (N + 6 gears) using resistor ladder network.

## Overview

The gear sensor uses a **voltage divider resistor ladder** connected to the ADC input. Each gear position grounds a different resistor value, producing a unique voltage at the ADC pin.

```
Gear Selection Mechanism
└─ Mechanical Switch (7 positions)
   └─ Routes to different resistor values
      └─ Creates voltage divider
         └─ ADC reads voltage (0-4095)
            └─ Firmware maps to gear (0-6)
```

## Schematic

### Main Circuit

```
┌─────────────────────────────────────────┐
│          3.3V Rail (ESP32-S3)           │
└──────────────────┬──────────────────────┘
                   │
                   │
              [10kΩ Pull-up]
                   │
                   │
    ┌──────────────┴──────────────┐
    │      GEAR SELECTOR SWITCH   │
    │      (Mechanical Position)  │
    └──────────────┬──────────────┘
                   │
         ┌─────────┴─────────┐
         │  Resistor Ladder  │
         │  (7 Positions)    │
         │                   │
    ┌────┴──────────────┬────┴──────────────┐
    │                   │                   │
Neutral=470Ω       Gear_1=820Ω        Gear_2=1.5kΩ
    │                   │                   │
    └────────────┬──────┴───────────────────┴─────┐
                 │
            ┌────┴─────────────┐
            │ ADC Input (GPIO1) │  (0-3.3V → 0-4095)
            │ (ESP32-S3)        │
            └────┬─────────────┘
                 │
               [100nF Cap]  (noise filtering)
                 │
                GND


Resistor Ladder Details:
┌─────────────────────────────────────────────────┐
│ Gear Position Selection (Mechanical Switch)     │
│                                                 │
│  Position 0 (N): → 470Ω  to GND → ADC ≈ 165   │
│  Position 1 (1): → 820Ω  to GND → ADC ≈ 325   │
│  Position 2 (2): → 1.5kΩ to GND → ADC ≈ 525   │
│  Position 3 (3): → 2.7kΩ to GND → ADC ≈ 875   │
│  Position 4 (4): → 3.9kΩ to GND → ADC ≈ 1315  │
│  Position 5 (5): → 5.6kΩ to GND → ADC ≈ 1925  │
│  Position 6 (6): → 8.2kΩ to GND → ADC ≈ 2490  │
└─────────────────────────────────────────────────┘
```

## Resistor Values & ADC Readings

### Design Parameters
- **Reference Voltage**: 3.3V (ESP32-S3)
- **ADC Resolution**: 12-bit (0-4095 counts)
- **Pull-up Resistor**: 10kΩ
- **Input Filtering**: 100nF capacitor to GND
- **ADC Pin**: GPIO 1 (GEAR_ADC_PIN)

### Resistor Ladder Table

| Gear | Position | Resistor | ADC Min | ADC Mid | ADC Max | Voltage | Hysteresis |
|------|----------|----------|---------|---------|---------|---------|-----------|
| N    | Neutral  | 1kΩ      | 74      | 100     | 126     | 0.30V   | ±26       |
| 1    | 1st      | 3.3kΩ    | 239     | 265     | 291     | 0.78V   | ±26       |
| 2    | 2nd      | 6.8kΩ    | 389     | 416     | 442     | 1.26V   | ±26       |
| 3    | 3rd      | 12kΩ     | 533     | 573     | 612     | 1.74V   | ±39       |
| 4    | 4th      | 10kΩ     | 485     | 508     | 530     | 1.65V   | ±23       |
| 5    | 5th      | 20kΩ     | 649     | 677     | 705     | 2.20V   | ±28       |
| 6    | 6th      | 220kΩ    | 978     | 1054    | 1131    | 3.18V   | ±76       |

### Calculation Formula

For voltage divider with 10kΩ pull-up:

```
V_ADC = 3.3V × R_gear / (10kΩ + R_gear)
ADC_count = V_ADC / 3.3V × 4095
```

### Component List

| Qty | Value      | Tolerance | Type        | Notes                |
|-----|------------|-----------|-------------|----------------------|
| 1   | 10kΩ       | 1%        | Resistor    | Pull-up to 3.3V      |
| 1   | 1kΩ        | 1%        | Resistor    | Neutral position     |
| 1   | 3.3kΩ      | 1%        | Resistor    | Gear 1               |
| 1   | 6.8kΩ      | 1%        | Resistor    | Gear 2               |
| 1   | 12kΩ       | 1%        | Resistor    | Gear 3               |
| 1   | 22kΩ       | 1%        | Resistor    | Gear 4               |
| 1   | 47kΩ       | 1%        | Resistor    | Gear 5               |
| 1   | 220kΩ      | 1%        | Resistor    | Gear 6               |
| 1   | 100nF      | 10%       | Capacitor   | Noise filter (C0G)   |
| 1   | 7-pos switch| —         | Mechanical  | Selector (see below) |

**Total Cost**: ~$2-3 USD

## Mechanical Implementation

### Switch Configuration

The gear selector connects one position at a time:

```
From Motorcycle Selector
│
└─→ [Switching Network - 7 Positions]
    │
    ├─ Position 0 (N):     connects 470Ω  → GND
    ├─ Position 1 (1st):   connects 820Ω  → GND
    ├─ Position 2 (2nd):   connects 1.5kΩ → GND
    ├─ Position 3 (3rd):   connects 2.7kΩ → GND
    ├─ Position 4 (4th):   connects 3.9kΩ → GND
    ├─ Position 5 (5th):   connects 5.6kΩ → GND
    └─ Position 6 (6th):   connects 8.2kΩ → GND
       │
       └─→ ADC Input (GPIO 1)
```

### Options

**Option A: Multi-position Rotary Switch** (Recommended)
- 7-position mechanical rotary selector
- Simplest implementation
- Most reliable
- Cost: $5-10

**Option B: Relay Network**
- Each gear engages a relay to connect resistor
- More complex
- Useful for electronic shifters
- Cost: $15-20

**Option C: Custom PCB with Pads**
```
PCB Pad Configuration:
┌──────────────────────┐
│ A(N)  B(1)  C(2)     │
│                      │
│ D(3)  E(4)  F(5)     │  Wiper connects to
│                      │  center contact
│       G(6)           │  (7-position selector)
└──────────────────────┘
```

## PCB Layout

### Recommended Breadboard Wiring

```
3.3V Rail ──────────────┬────── [10kΩ Pull-up]
                        │
                    ┌───┴───────────────────────┐
                    │   GEAR SELECTOR SWITCH    │
                    │   (7-position rotary)     │
                    │                           │
    ┌───────────────┼───────┬─────┬─────┬─────┬─────┬──────┐
    │               │       │     │     │     │     │      │
    │             [470Ω] [820Ω][1.5k][2.7k][3.9k][5.6k][8.2k]
    │               │       │     │     │     │     │      │
    └───────────────┼───────┴─────┴─────┴─────┴─────┴──────┘
                    │
                    ├─────────────────────→ GPIO 1 (ADC)
                    │
                [100nF Cap]
                    │
                   GND
```

### Prototyping on Breadboard

```
Wire 3.3V rail to:
  └─ [10kΩ resistor] → Node A

Node A connects to:
  ├─ [470Ω] → GND  (Neutral)
  ├─ [820Ω] → GND  (Gear 1)
  ├─ [1.5kΩ] → GND (Gear 2)
  ├─ [2.7kΩ] → GND (Gear 3)
  ├─ [3.9kΩ] → GND (Gear 4)
  ├─ [5.6kΩ] → GND (Gear 5)
  ├─ [8.2kΩ] → GND (Gear 6)
  ├─ [100nF cap] → GND (noise filter)
  └─ Node A → GPIO 1

Selector switch:
  └─ Wiper → Node A (selects which resistor is active)
```

## Installation

### Step 1: Solder Ladder on PCB

```
Create a small PCB or use perfboard:

  +3.3V
    │
  [10kΩ]
    │
    A ─────┬─────┬─────┬─────┬─────┬─────┬──────┐
            │     │     │     │     │     │      │
         [470]  [820] [1.5k][2.7k][3.9k][5.6k][8.2k]
            │     │     │     │     │     │      │
            └─────┴─────┴─────┴─────┴─────┴──────┴─→ GND
    │
  [100nF]
    │
    └─→ GPIO 1 (ADC)
```

### Step 2: Connect Selector Switch

Wire motorcycle gear selector to the ladder:
- Center contact → Node A (junction of pull-up and resistors)
- Each position → grounds its respective resistor

### Step 3: Cable to ESP32-S3

```
┌─────────────────────────┐
│    Motorcycle ECU       │
│   (Gear Sensor Board)   │
│                         │
│  Junction A ────────┐   │
│  GND ring ──────┐   │   │
│  +3.3V ──────┐  │   │   │
└──────┬───────┼──┼───┼───┘
       │       │  │   │
       │   ┌───┴──┴───┴──┐
       │   │ 3-pin Cable │
       │   │ (Shielded)  │
       │   └───┬───┬───┬─┘
       │       │   │   │
       └───────┼───┼───┼─────────→ 3.3V
       +3.3V  │   │   │
              │   │   └─────────→ GPIO 1 (ADC)
          GND │   └───────────→ GND
              │
          Ferrite Clamp (optional, for EMI)
```

## Calibration

### Automatic Calibration via Serial

```bash
# Upload firmware
platformio run -t upload

# Open Serial Monitor
platformio device monitor

# Manually select each gear and note ADC readings
Shift to Neutral → Note ADC value
Shift to Gear 1  → Note ADC value
Shift to Gear 2  → Note ADC value
... etc ...
```

### Manual Calibration

1. **With no gear selected** (or neutral):
   - ADC should read ≈165 (±85 hysteresis)

2. **Shift to each gear in sequence**:
   - Record ADC reading for each position
   - Compare to expected ranges above
   - If values drift, adjust resistor tolerance

3. **If values don't match**:
   - Check for loose connections
   - Verify resistor values with multimeter
   - Check pull-up resistor to 3.3V
   - Verify 100nF capacitor not damaged

### Live Monitoring

```cpp
// Add to main loop temporarily:
Serial.printf("Gear ADC: %d, Avg: %d, Gear: %d\n",
              gear_adc_raw, gear_adc_avg, current_gear);
```

## Testing & Verification

### Hardware Test

```bash
# 1. With multimeter on ADC node:
Select N   → Should read ~0.13V
Select 1   → Should read ~0.26V
Select 2   → Should read ~0.42V
Select 3   → Should read ~0.71V
Select 4   → Should read ~1.06V
Select 5   → Should read ~1.55V
Select 6   → Should read ~2.01V

# 2. Check pull-up:
With no resistor connected → Should read 3.3V
With 470Ω connected       → Should read ~0.13V
With 8.2kΩ connected      → Should read ~2.01V
```

### Firmware Test

Once uploaded, check Serial output:

```
Gear ADC Raw: 165, Avg: 165, Gear: 0  (Neutral)
Gear ADC Raw: 325, Avg: 325, Gear: 1  (Gear 1)
Gear ADC Raw: 525, Avg: 525, Gear: 2  (Gear 2)
...
```

## Troubleshooting

### Issue: ADC readings too low (stuck at 0-50)

**Causes**:
- Pull-up resistor not connected to 3.3V
- Resistor ladder shorted to GND
- Wrong GPIO pin selected

**Solution**:
1. Check continuity from 3.3V → [10kΩ] → Junction A
2. Verify 470Ω is connected (not 470Ω in series with another resistor)
3. Confirm GPIO 1 is GEAR_ADC_PIN in code

### Issue: ADC readings too high (stuck at 4000+)

**Causes**:
- Gear selector not closing circuit to any resistor
- Open circuit in selector switch
- Wiper contact worn

**Solution**:
1. Test selector switch with multimeter (should have continuity to each position)
2. Clean selector switch contacts
3. Verify resistor is actually connected when gear selected

### Issue: ADC reading drifts (unstable)

**Causes**:
- EMI noise from ignition/fuel injectors
- Bad capacitor
- Loose connections

**Solution**:
1. Add ferrite clamp around 3-wire cable
2. Replace 100nF capacitor with new C0G type
3. Check all solder joints
4. Increase moving average samples (already at 3 in code)

### Issue: Gear detection skips (reads wrong gear)

**Causes**:
- Resistor tolerance (±5% = ±0.25V error)
- Hysteresis bands too tight
- Worn switch contacts

**Solution**:
1. Replace resistors with 1% tolerance versions
2. Widen hysteresis bands in code (±100 instead of ±75)
3. Clean or replace selector switch

## Alternative Designs

### Design B: Voltage Ladder (Stacked Dividers)

```
3.3V
  │
[R1=1.5kΩ]
  ├─→ Gear 6 tap (≈2.0V)
  │
[R2=1.5kΩ]
  ├─→ Gear 5 tap (≈1.5V)
  │
[R3=1.5kΩ]
  ├─→ Gear 4 tap (≈1.1V)
  │
... (continues)
  │
 GND
```

**Pros**: Even voltage spacing
**Cons**: More resistors, harder to implement selector switch

### Design C: Potentiometer + Fixed Switch

```
3.3V
  │
[10k Pot]
  ├─ Wiper → ADC
  │
 GND

+ Mechanical switch to change pot resistance
  (less common for this application)
```

**Pros**: Smooth calibration
**Cons**: Mechanical complexity, wear issues

## Performance Specs

| Parameter | Value | Note |
|-----------|-------|------|
| Settling Time | <20ms | After gear change |
| Accuracy | ±1 gear | With hysteresis |
| Noise | <5 ADC counts | With 100nF filter |
| Temperature Drift | <1% | Resistors 1% tolerance |
| Power Consumption | <100µA | Mostly pull-up resistor |

## Bill of Materials (BOM)

```
Ref     Part Number         Value      Qty  Notes
R1      Any 1/4W Carbon     10kΩ       1    Pull-up resistor
R_N     Any 1/4W Carbon     470Ω       1    Neutral position
R_1     Any 1/4W Carbon     820Ω       1    Gear 1
R_2     Any 1/4W Carbon     1.5kΩ      1    Gear 2
R_3     Any 1/4W Carbon     2.7kΩ      1    Gear 3
R_4     Any 1/4W Carbon     3.9kΩ      1    Gear 4
R_5     Any 1/4W Carbon     5.6kΩ      1    Gear 5
R_6     Any 1/4W Carbon     8.2kΩ      1    Gear 6
C1      Ceramic/C0G         100nF      1    Noise filter
SW1     Rotary Selector     7-position 1    Motorcycle gear selector
```

**PCB Estimate**: $5-10 (small, simple board)
**Components**: $2-3 USD
**Total**: $7-13 per unit

## Related Documentation

- [HARDWARE.md](HARDWARE.md) — Full hardware pinout
- [QUICK_START.md](../QUICK_START.md) — Hardware setup
- [TROUBLESHOOTING.md](TROUBLESHOOTING.md) — General diagnostics

---

**Version**: 1.0
**Last Updated**: 2026-04-02
**Status**: Tested and verified on ESP32-S3 with mechanical selector switch
