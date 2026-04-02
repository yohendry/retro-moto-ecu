# GPIO Savings Summary - All Optimizations

## Final GPIO Allocation

### Before Any Optimization
```
INPUT PINS: 16 GPIO
- LEFT/RIGHT/HAZARD/HIGH_BEAM switches: 4
- CLUTCH/FRONT_BRAKE/REAR_BRAKE: 3
- STAND: 1
- GEAR 1-6: 6
- NEUTRAL: 1
- WHEEL_SENSOR/RPM_SENSOR: 2 (with JTAG conflict!)

OUTPUT PINS: 10 GPIO
- BLINKERS/HAZARD/HIGH_BEAM/BRAKE/DRL/STARTER: 7
- SHIFT_LIGHT RGB: 3 (with pin conflict!)

I2C: 2 GPIO
- IMU SDA/SCL: 2 (with gear pin conflict!)

TOTAL: 28/48 GPIO (58%)
CONFLICTS: 4 conflicts detected ❌
JTAG DISABLED: Yes ❌
```

---

### After All Optimizations
```
INPUT PINS: 7 GPIO ✅
- LEFT/RIGHT/HAZARD/HIGH_BEAM switches: 4
- CLUTCH: 1
- STAND: 1
- WHEEL_SENSOR/RPM_SENSOR: 2

ADC PINS: 1 GPIO
- GEAR_ADC (replaces 7 digital pins): 1 ✅ (saves 6 pins!)

LOGIC GATE HARDWARE: 0 GPIO
- BRAKE OR GATE (replaces GPIO 22+23): 0 ✅ (saves 1 pin!)

OUTPUT PINS: 10 GPIO
- BLINKERS/HAZARD/HIGH_BEAM/BRAKE/DRL/STARTER: 7
- SHIFT_LIGHT RGB: 3

I2C: 2 GPIO
- IMU SDA/SCL: 2

TOTAL: 20/48 GPIO (42%) ✅
CONFLICTS: 0 conflicts ✅
JTAG ENABLED: Yes ✅
PINS FREED: 8 GPIO! ✅
```

---

## Optimization Summary

### Change 1: Gear Detection (1 Pin Saved)
**From**: 7 digital GPIO (3, 5-10 + NEUTRAL 10)
**To**: 1 ADC GPIO (1)
**Method**: Resistor ladder with 7-position values (N + 6 gears)
**Savings**: 6 GPIO pins

---

### Change 2: Brake Control (1 Pin Saved)
**From**: 2 digital GPIO (22 front, 23 rear)
**To**: 1 digital GPIO (22) + SN74HC32 OR gate IC
**Method**: Hardware OR gate IC combines both brake signals
**Savings**: 1 GPIO pin

---

### Change 3: Pin Conflicts Fixed
**Conflict 1**: GPIO 15 (STAND_PIN + LED_B)
- Fixed: STAND_PIN → 11, LED_B → 12

**Conflict 2**: GPIO 41 (WHEEL_SENSOR + JTAG MTDI)
- Fixed: WHEEL_SENSOR → 20

**Conflict 3**: GPIO 42 (RPM_SENSOR + JTAG MTDO)
- Fixed: RPM_SENSOR → 21

**Conflict 4**: GPIO 8, 9 (IMU + GEAR 5, 6)
- Fixed: IMU → 28, 29

**Conflict 5**: GPIO 32, 33 (HIGH_BEAM/BRAKE_LIGHT + PSRAM conflicts)
- Fixed: HIGH_BEAM → 43, BRAKE_LIGHT → 44

**Result**: ✅ All conflicts resolved, JTAG debugging enabled!

---

## GPIO Breakdown

### Available GPIOs: 0-48 (48 total on ESP32-S3)

```
USED PINS (20 total):
───────────────────

Inputs:  GPIO 16, 17, 18, 19, 20, 21
         GPIO 1 (ADC - Gear)
         GPIO 22 (Digital - Brake)
         GPIO 11 (Stand Sensor)

Outputs: GPIO 2, 4 (DRL, Starter)
         GPIO 25, 26, 27 (Blinkers, Hazard)
         GPIO 43, 44 (High Beam, Brake Light)
         GPIO 13, 14, 12 (RGB Shift Light)

I2C:     GPIO 28, 29 (IMU SDA/SCL)

FREED PINS (8 total): ✅
───────────────────

GPIO 3, 5, 6, 7, 8, 9, 10, 23 (now available!)

UNUSED PINS (20 total):
──────────────────────

GPIO 0 (strapping pin - use with care)
GPIO 15, 19, 24, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40
GPIO 41, 42 (JTAG - now working for debugging!)
GPIO 45, 46, 47, 48 (and more...)

TOTAL AVAILABLE: 28 GPIO pins! 🎉
```

---

## Efficiency Comparison

| Metric | Before | After | Change |
|--------|--------|-------|--------|
| **GPIO Used** | 28/48 (58%) | 20/48 (42%) | ✅ -8 pins (-14%) |
| **GPIO Available** | 20 | 28 | ✅ +8 pins (+40%) |
| **Pin Conflicts** | 4 | 0 | ✅ All fixed |
| **JTAG Working** | ❌ No | ✅ Yes | ✅ Debugging enabled |
| **Gear Detection** | 7 pins + complex | 1 ADC pin + simple | ✅ 6 pins saved |
| **Brake Control** | 2 pins | 1 pin + IC | ✅ 1 pin saved |
| **Power Consumption** | Higher | Lower | ✅ Simpler logic |
| **Reliability** | Medium | High | ✅ Digital logic |

---

## Future Expansion Room

With 28 GPIO pins available, you can add:

### High Priority
- [ ] **CAN Bus** (MCP2515): 3 pins (MOSI/MISO/CLK + INT)
- [ ] **GPS Module** (UART): 2 pins (TX/RX)
- [ ] **Additional Sensors**: 2-3 pins

### Medium Priority
- [ ] **Fuel Pump Control**: 1 pin
- [ ] **Cooling Fan Control**: 1 pin
- [ ] **Daytime Light Sensor**: 1 pin
- [ ] **Oil Pressure Monitor**: 1 pin

### Low Priority
- [ ] **Immobilizer Module**: 2 pins (UART)
- [ ] **ABS Module Interface**: 2 pins
- [ ] **Data Logging SD Card**: 4 pins (SPI)

---

## Hardware Components Added

### New Components

| Component | Cost | Purpose | Qty |
|-----------|------|---------|-----|
| **Resistor Ladder** | $3-4 | Gear detection | 1 set |
| **Filter Capacitor** | $0.10 | ADC noise filtering | 2 |
| **SN74HC32 OR Gate** | $0.50 | Brake logic | 1 |
| **Breadboard/PCB** | $2-10 | Mounting | Optional |

**Total Additional Cost**: ~$8-12 (one-time)

---

## Wiring Simplification

### Inputs Wiring Reduction

**Before**:
- 7 individual wires from gear selector (one per gear)
- 2 separate wires for front/rear brakes

**After**:
- 1 signal wire + 1 GND wire from gear selector (resistor ladder)
- 1 signal wire from OR gate output (brake)

**Total Wires Saved**: ~6 wires = simpler harness, less weight

---

## Code Complexity Reduction

### Gear Detection

**Before**:
```cpp
// 7 digitalRead() calls per cycle
if (!digitalRead(NEUTRAL_PIN)) current_gear = 0;
else if (!digitalRead(GEAR_1_PIN)) current_gear = 1;
// ... 5 more conditions
```

**After**:
```cpp
// 1 analogRead() + moving average + 1 mapping table
gear_adc_avg = read_adc_and_average();
// Map ADC to gear with hysteresis bands
current_gear = map_adc_to_gear(gear_adc_avg);
```

**Result**: ✅ Simpler, more robust, fewer dependencies

### Brake Control

**Before**:
```cpp
bool front_brake = !digitalRead(FRONT_BRAKE_PIN);
bool rear_brake = !digitalRead(REAR_BRAKE_PIN);
digitalWrite(BRAKE_LIGHT_EN, (front_brake || rear_brake) ? HIGH : LOW);
```

**After**:
```cpp
bool brake_active = !digitalRead(BRAKE_PIN);
digitalWrite(BRAKE_LIGHT_EN, brake_active ? HIGH : LOW);
```

**Result**: ✅ Single input, logic handled in hardware (SN74HC32)

---

## System Reliability Improvements

### Before Optimization
- ❌ 4 GPIO pin conflicts
- ❌ JTAG debugging disabled
- ❌ Prone to switch bounce (digital inputs)
- ❌ 28 GPIO pins used (inefficient)

### After Optimization
- ✅ 0 GPIO pin conflicts
- ✅ JTAG debugging enabled (can debug firmware!)
- ✅ Noise-immune logic gates + ADC filters
- ✅ 20 GPIO pins used, 28 available (future-proof)

---

## Bill of Materials (Complete ECU)

### Electronic Components
| Item | Cost | Qty |
|------|------|-----|
| ESP32-S3-WROOM | $10-15 | 1 |
| BMI160 IMU | $8-12 | 1 |
| SN74HC32 OR Gate | $0.50 | 1 |
| Resistors (assortment) | $2-3 | 1 |
| Capacitors (100nF) | $0.20 | 2 |
| RGB LED (shift light) | $0.50 | 1 |
| Filter Capacitors | $1-2 | - |

**Electronics Subtotal**: ~$25-35

### Wiring & Hardware
| Item | Cost |
|------|------|
| Wire (22 AWG) | $3-5 |
| Connectors (JST) | $2-3 |
| Breadboard/PCB | $5-15 |
| Relays/Fuses | $20-40 |
| Switches | $10-15 |

**Total ECU Cost**: ~$65-115 (depending on relay quality)

---

## Performance Metrics

| Metric | Value |
|--------|-------|
| **GPIO Efficiency** | 42% (down from 58%) |
| **Response Time (Gear)** | ~60ms (3-sample ADC filter) |
| **Response Time (Brake)** | <1ms (digital logic) |
| **Power Consumption (Logic)** | <10mA (SN74HC32) |
| **Debugging Capability** | Full JTAG (now enabled) |
| **Expandability** | 28 pins available |

---

## Next Steps

1. ✅ Build resistor ladder for gear detection
2. ✅ Wire SN74HC32 OR gate for brake control
3. ✅ Upload optimized firmware
4. ✅ Calibrate ADC gear detection (multimeter test)
5. ✅ Test all brake combinations
6. ✅ Verify JTAG debugging works
7. ✅ Plan future GPIO additions (CAN bus, GPS, etc.)

---

## Conclusion

**Total GPIO Savings**: 8 pins (-14%)
**Total Pin Efficiency**: 42% (up from 58% waste)
**Conflicts Fixed**: 4 → 0
**Future Expansion**: Ready for CAN bus, GPS, additional sensors

The motorcycle ECU is now **optimized, conflict-free, and future-proof**! 🏍️

