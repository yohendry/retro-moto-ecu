# ESP32-S3 Pinout - Quick Reference Guide

## ⚠️ CRITICAL: GPIO CONFLICT ALERT

### The Problem
```
GPIO 21 is assigned to THREE functions:
  1. CLUTCH_PIN (digital input from clutch lever)
  2. RPM_SENSOR_PIN (pulse from ignition)
  3. Wire1 SDA (I2C for GPS module)

GPIO 22 is assigned to TWO functions:
  1. BRAKE_PIN (digital input from brake switch)
  2. Wire1 SCL (I2C for GPS module)

❌ You CANNOT use these pins for both digital I/O AND I2C simultaneously!
```

### The Solution
**Move GPS I2C from GPIO 21/22 to GPIO 8/9**

**File to Change**: `main.cpp` line 213

```cpp
// WRONG (current):
Wire1.begin(21, 22, 100000);

// CORRECT (fixed):
Wire1.begin(8, 9, 100000);
```

---

## Input Pins Summary

| GPIO | Function | Type | Source | Status |
|------|----------|------|--------|--------|
| 16 | HIGH_BEAM_SWITCH | Switch | Handlebar | ✅ OK |
| 18 | RIGHT_SWITCH | Switch | Handlebar | ✅ OK |
| 19 | LEFT_SWITCH | Switch | Handlebar | ✅ OK |
| 17 | HAZARD_SWITCH | Switch | Dashboard | ✅ OK |
| 11 | STAND_PIN | Switch | Kickstand | ✅ OK |
| **21** | **CLUTCH_PIN** | **Switch** | **Handlebar** | **⚠️ CONFLICT** |
| **22** | **BRAKE_PIN** | **Switch** | **Brake** | **⚠️ CONFLICT** |
| 20 | WHEEL_SENSOR | Pulse | Wheel hub | ✅ OK |
| **21** | **RPM_SENSOR** | **Pulse** | **Ignition** | **⚠️ DUPLICATE** |
| 1 | GEAR_ADC | ADC | Gearbox | ✅ OK |

---

## Output Pins Summary

| GPIO | Function | Type | Control | Status |
|------|----------|------|---------|--------|
| 25 | LEFT_BLINKER_EN | PWM | Relay | ✅ OK |
| 26 | RIGHT_BLINKER_EN | PWM | Relay | ✅ OK |
| 27 | HAZARD_EN | Digital | Relay | ✅ OK |
| 30 | LOW_BEAM_EN | Digital | Relay | ✅ OK |
| 43 | HIGH_BEAM_EN | Digital | Relay | ✅ OK |
| 44 | BRAKE_LIGHT_EN | Digital | Relay | ✅ OK |
| 2 | DRL_EN | Digital | Relay | ✅ OK |
| 4 | STARTER_PIN | Digital | Relay | ✅ OK |
| 13 | LED_R_PIN | PWM | RGB | ✅ OK (Fault indicator) |
| 14 | LED_G_PIN | PWM | RGB | ✅ OK |
| 12 | LED_B_PIN | PWM | RGB | ✅ OK |

---

## I2C Buses Summary

| Bus | SDA | SCL | Device | Address | Baud | Status |
|-----|-----|-----|--------|---------|------|--------|
| Wire | 28 | 29 | IMU (BMI160) | 0x69 | 100k | ✅ OK |
| Wire1 | **21** | **22** | GPS | 0x10 | 100k | **⚠️ CONFLICT** |
| Wire1 | **8** | **9** | GPS | 0x10 | 100k | **✅ RECOMMENDED** |

---

## Pin Availability

### Allocated
```
2, 4, 11, 12, 13, 14, 16, 17, 18, 19, 20, 21, 22, 25, 26, 27, 28, 29, 30, 43, 44
```

### Available (Can be reassigned)
```
1 (ADC), 3, 5, 6, 7, 8, 9, 10, 15, 23, 24, 31, 32, 33, 34, 35, 36, 37, 38, 39, 42, 45, 46, 47, 48
(Note: Some pins may have special functions - see datasheet)
```

### Reserved (Do not use)
```
0 (boot), 39, 40, 41 (JTAG), 37, 36 (USB)
```

---

## Motor/Component Power Requirements

| Component | Voltage | Current | Power | Control | Protection |
|-----------|---------|---------|-------|---------|------------|
| Starter Motor | 12V | 100-200A | 1.2-2.4kW | GPIO 4 relay | 15A fuse |
| Headlights (both) | 12V | 10-15A | 120-180W | GPIO 30, 43 relays | 20A fuse |
| Brake Light | 12V | 3-5A | 36-60W | GPIO 44 relay | 10A fuse |
| Turn Signals (both) | 12V | 5-8A | 60-96W | GPIO 25, 26, 27 relays | 10A fuse |
| DRL | 12V | 1-3A | 12-36W | GPIO 2 relay | 5A fuse |
| **ESP32 Logic** | **3.3V** | **0.3-0.5A** | **1-1.5W** | **VR output** | **None** |
| **Sensors** | **3.3V** | **20-50mA** | **0.1-0.2W** | **VR output** | **Inline 100Ω** |

---

## Implementation Checklist

### Before First Power-Up
- [ ] **FIX GPIO CONFLICT**: Change `Wire1.begin(21, 22)` to `Wire1.begin(8, 9)` in main.cpp
- [ ] Add 100Ω inline resistors to all GPIO inputs (protection)
- [ ] Add 100nF capacitors to all GPIO inputs (filtering)
- [ ] Verify voltage regulators (12V → 5V → 3.3V)
- [ ] Verify all GND connections are solid
- [ ] Check for correct relay wiring (12V power in, GPIO control)
- [ ] Verify I2C pull-up resistors (4.7kΩ on SDA/SCL)

### Electronics Testing
- [ ] Measure 3.3V on ESP32 power pins (should be stable)
- [ ] Measure GPIO voltages at rest (should be 0V or 3.3V depending on pull-up)
- [ ] Test I2C with scanner (should detect 0x69 IMU and 0x10 GPS)
- [ ] Test each GPIO output (should control relay/LED)
- [ ] Test each GPIO input (should change when switch pressed)

### Firmware Testing
- [ ] Compile without errors
- [ ] Upload to ESP32-S3
- [ ] Serial output shows "GPS tracking service initialized"
- [ ] Verify all OBD-II PIDs respond correctly
- [ ] Test BLE commands (GPS_ENABLED=1, etc.)

### Integration Testing
- [ ] All switches respond correctly
- [ ] All lights turn on/off as expected
- [ ] ADC gear detection returns correct values
- [ ] Wheel speed calculation matches expected values
- [ ] IMU readings are reasonable
- [ ] GPS data updates correctly (if module installed)
- [ ] Fault detection triggers on simulated fall/crash

---

## Common Issues & Solutions

### Issue: GPIO 21/22 Don't Work as I2C
**Cause**: They're already assigned to CLUTCH_PIN and BRAKE_PIN
**Solution**: Use GPIO 8/9 instead (or GPIO 6/7)
**Action**: Change `Wire1.begin(8, 9, 100000);` in main.cpp

### Issue: RPM Sensor Not Reading
**Cause**: GPIO 21 is already used for CLUTCH_PIN
**Solution**: Move RPM sensor to different GPIO (need to decide which)
**Action**: Define RPM_SENSOR_PIN to available GPIO, update code

### Issue: GPS Module Not Detected on I2C
**Cause**: Wrong pins (still using 21/22) or I2C bus conflict
**Solution**: Verify using GPIO 8/9, check 4.7kΩ pull-ups
**Action**:
1. Run I2C scanner to verify address 0x10 is found
2. Check that GPS module has power and is connected
3. Verify pull-up resistors are installed

### Issue: High current draw at startup
**Cause**: Starter motor connected directly to ESP32 (wrong!)
**Solution**: Must use relay with transistor driver (see schematic)
**Action**: Verify GPIO 4 is not directly driving motor, use relay

### Issue: Erratic ADC readings (gear detection)
**Cause**: No capacitor filter on ADC input
**Solution**: Add 100nF capacitor from GPIO 1 to GND
**Action**: Solder capacitor directly at ESP32 pin

---

## Pin Assignment History (Changes)

| Pin | Previous | Current | Reason |
|-----|----------|---------|--------|
| 15 | LED_B (conflicted) | 12 | Freed for other use |
| 21 | JTAG | IMU I2C (then changed) | JTAG freed, assigned as GPIO |
| 42 | JTAG/RPM | (removed from main) | Kept as JTAG |
| 28 | Unused | IMU SDA | Dedicated I2C for IMU |
| 29 | Unused | IMU SCL | Dedicated I2C for IMU |
| 8/9 | Unused | GPS I2C (recommended) | Avoid GPIO 21/22 conflict |

---

## Next Steps

1. **Immediate** (Before building hardware):
   ```cpp
   // In main.cpp line 213, change:
   Wire1.begin(21, 22, 100000);  // ❌ WRONG
   // To:
   Wire1.begin(8, 9, 100000);    // ✅ CORRECT
   ```

2. **Soon** (Design phase):
   - Verify GPIO 8/9 availability (no special functions)
   - Create PCB schematic with correct pin assignments
   - Design all protection circuits (resistors, caps, level shifters)
   - Plan power distribution (fuses, voltage regulators)

3. **Before Assembly**:
   - Order all components with correct pin assignments
   - Create wiring harness diagram
   - Have second person review schematic
   - Prepare test plan

4. **During Assembly**:
   - Follow GPIO_CONNECTIONS_MAP.md for each connection
   - Test each connection before adding next
   - Verify continuity with multimeter
   - Check for shorts before powering on

5. **After Assembly**:
   - Follow "Electronics Testing" checklist above
   - Follow "Firmware Testing" checklist above
   - Follow "Integration Testing" checklist above

---

## Quick GPIO Lookup

**Find a GPIO by function:**
```
grep "GPIO \|#define.*PIN\|#define.*EN" main.cpp
```

**Find what's on a specific GPIO:**
```
Ctrl+F in main.cpp for "GPIO XX" or the pin number
```

**Verify all I2C assignments:**
```
Look for: Wire.begin() and Wire1.begin()
Should be:
  Wire.begin(28, 29)
  Wire1.begin(8, 9)  ← Changed from 21, 22
```

---

## Files Reference

- **PINOUT_SCHEMATIC.md** - Detailed pin table, issues, and solutions
- **SCHEMATIC_ASCII.txt** - ASCII circuit diagrams and block layouts
- **GPIO_CONNECTIONS_MAP.md** - Wire-by-wire connections and testing
- **main.cpp** - Actual code with pin definitions (lines 57-83)

---

## Contact / Questions

If unclear about any pin assignment:
1. Check PINOUT_SCHEMATIC.md for issue explanation
2. Check GPIO_CONNECTIONS_MAP.md for wire details
3. Review main.cpp GPIO definitions
4. Consult ESP32-S3 datasheet for pin capabilities
