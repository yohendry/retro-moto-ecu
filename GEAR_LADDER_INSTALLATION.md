# Gear Detection Resistor Ladder - Installation & Calibration Guide

## Overview

Replaced 7-pin digital gear detection with a **single ADC pin using a resistor ladder network**. This approach:
- ✅ Saves 6 GPIO pins (3, 5-10 now available for other uses)
- ✅ More reliable (no contact bounce issues)
- ✅ Cheaper (~$3 in resistors)
- ✅ Easier wiring (1 wire instead of 7)

---

## Hardware Setup

### Components Required

| Component | Value | Qty | Source |
|-----------|-------|-----|--------|
| Resistor | 10kΩ 1/4W | 1 | Any electronics supplier |
| Resistor | 470Ω 1/4W | 1 | For Neutral (N) position |
| Resistor | 820Ω 1/4W | 1 | For Gear 1 |
| Resistor | 1.5kΩ 1/4W | 1 | For Gear 2 |
| Resistor | 2.7kΩ 1/4W | 1 | For Gear 3 |
| Resistor | 3.9kΩ 1/4W | 1 | For Gear 4 |
| Resistor | 5.6kΩ 1/4W | 1 | For Gear 5 |
| Resistor | 8.2kΩ 1/4W | 1 | For Gear 6 |
| Resistor | 1kΩ 1/4W | 1 | Filter resistor |
| Capacitor | 100nF ceramic | 1 | Filter capacitor |
| Wire | 22 AWG | ~2m | - |
| Connector | JST or similar | 1 | - |

**Total Cost**: ~$3-5

### Wiring Instructions

1. **Build Resistor Ladder Network** (on breadboard or PCB):
   ```
   3.3V ──[10kΩ]──┬──[1kΩ filter]──┬──→ GPIO 1 (ADC)
                  │                 │
                  ├─[470Ω]─→ Neutral (N)
                  ├─[820Ω]─→ Gear 1
                  ├─[1.5kΩ]─→ Gear 2
                  ├─[2.7kΩ]─→ Gear 3
                  ├─[3.9kΩ]─→ Gear 4
                  ├─[5.6kΩ]─→ Gear 5
                  ├─[8.2kΩ]─→ Gear 6
                  │
                  └──[100nF]──→ GND
                     │
                     GND
   ```

2. **Connect Gear Selector Switch**:
   - One common wire from gear selector to GND
   - Each gear position to its corresponding ladder resistor
   - Example: Gear 1 switch closes → grounds through 820Ω resistor

3. **Connect to ESP32**:
   - Ladder junction → GPIO 1 (ADC input)
   - GND → ESP32 GND (common reference)
   - 3.3V → ESP32 3.3V

4. **Add Filter Capacitor**:
   - Connect 100nF capacitor directly from GPIO 1 to GND
   - Mount **very close** to ESP32 module
   - Use short traces on PCB or short wires on breadboard

---

## Code Implementation

### What Changed

**Pin Mapping**:
```cpp
// OLD (7 pins):
#define GEAR_1_PIN 3      #define GEAR_2_PIN 5
#define NEUTRAL_PIN 10    // ... etc

// NEW (1 pin):
#define GEAR_ADC_PIN 1    // GPIO 1, ADC channel 0
```

**Gear Detection Function**:
```cpp
void update_gear() {
  // Reads ADC, applies moving average filter, maps to gear
  // Hysteresis prevents noise from causing gear jumps

  gear_adc_raw = analogRead(GEAR_ADC_PIN);
  // Apply 3-sample moving average
  // Map ADC value to gear using hysteresis bands
}
```

**ADC Ranges** (with hysteresis):
| Gear | ADC Range | Voltage |
|------|-----------|---------|
| Neutral (N) | 80-250 | 0.06-0.20V |
| Gear 1 | 250-400 | 0.20-0.32V |
| Gear 2 | 450-600 | 0.36-0.48V |
| Gear 3 | 800-950 | 0.64-0.76V |
| Gear 4 | 1250-1380 | 1.00-1.11V |
| Gear 5 | 1850-2000 | 1.48-1.60V |
| Gear 6 | 2400-2580 | 1.92-2.06V |

---

## Installation Checklist

- [ ] Solder resistor ladder network
- [ ] Connect gear selector switch to ladder
- [ ] Connect ladder output to GPIO 1
- [ ] Connect filter capacitor near ESP32
- [ ] Connect GND and 3.3V
- [ ] Verify no solder bridges or shorts
- [ ] Flash firmware with updated code

---

## Calibration & Testing

### Step 1: Hardware Verification
Before flashing, use a **multimeter** to verify voltages:

1. Connect multimeter between ADC point and GND
2. Rotate gear selector to each position
3. Record voltage reading

**Expected Results**:
```
Neutral (N): ~0.15V
Gear 1: ~0.26V
Gear 2: ~0.43V
Gear 3: ~0.71V
Gear 4: ~1.07V
Gear 5: ~1.57V
Gear 6: ~2.02V
```

**If values are off**:
- Check resistor values (multimeter measure them)
- Check for solder bridges
- Verify 3.3V is stable (measure with multimeter)
- Check capacitor is good (100nF nominal)

### Step 2: Firmware Verification

Upload code and open **Serial Monitor** (115200 baud):

1. Add this debug line to your loop (temporarily):
   ```cpp
   void loop() {
     ...
     print_gear_calibration();  // Prints: "Gear ADC Raw: XXX, Avg: XXX, Gear: X"
     delay(100);  // Slow down for readability
   }
   ```

2. Rotate gear selector slowly and watch Serial Monitor

3. Verify output shows correct gear numbers and ADC values

**Expected behavior**:
```
Gear ADC Raw: 325, Avg: 320, Gear: 1
Gear ADC Raw: 328, Avg: 324, Gear: 1
Gear ADC Raw: 530, Avg: 527, Gear: 2
Gear ADC Raw: 533, Avg: 531, Gear: 2
Gear ADC Raw: 4095, Avg: 4092, Gear: 0  (Neutral)
```

### Step 3: Hysteresis Adjustment (if needed)

If you see gear flickering between adjacent positions, adjust hysteresis bands in `update_gear()`:

**Current bands** (10-15% margin on each side):
```cpp
if (gear_adc_avg >= 250 && gear_adc_avg <= 400)    // Gear 1, ±75 margin
```

**To increase margin** (for noisy wiring):
```cpp
if (gear_adc_avg >= 200 && gear_adc_avg <= 450)    // Wider band
```

**To decrease margin** (for better precision):
```cpp
if (gear_adc_avg >= 300 && gear_adc_avg <= 350)    // Narrower band
```

---

## Troubleshooting

### Problem: Gear always shows as 0 (Neutral)

**Causes**:
- ADC pin not connected
- Resistor ladder not wired correctly
- Gear selector switch stuck in open position

**Solution**:
- Check GPIO 1 is connected to ladder junction
- Verify gear selector switch closes properly
- Measure voltage at ADC pin with multimeter (should not be stuck at 3.3V)

### Problem: Gear jumps between adjacent positions

**Causes**:
- Noisy wiring (gear selector far from ECU)
- Loose connection
- Filter capacitor missing/bad

**Solution**:
- Verify filter capacitor 100nF is installed
- Use shielded cable for long gear selector runs
- Increase hysteresis bands (see step 3 above)
- Check for loose connections

### Problem: ADC reads all zeros

**Causes**:
- Wrong GPIO pin selected
- ADC pin set to output mode
- Attenuation not set correctly

**Solution**:
- Verify `#define GEAR_ADC_PIN 1` in code
- Check setup: `analogSetPinAttenuation(GEAR_ADC_PIN, ADC_11db);`
- Verify ADC pin is not declared as OUTPUT elsewhere

### Problem: Gear reads correctly in bench test, but not on motorcycle

**Causes**:
- Engine vibration affecting gear selector
- EMI from ignition/spark plug
- Loose connector

**Solution**:
- Use shielded cable from gear selector to ECU
- Add ferrite clamp on cable near ECU
- Tighten all connectors
- Mount resistor ladder/filter capacitor close to ECU (minimize trace length)

---

## Performance Characteristics

| Parameter | Value |
|-----------|-------|
| **ADC Resolution** | 12-bit (0-4095) |
| **Sampling Rate** | Every 20ms (50 Hz) |
| **Moving Average** | 3 samples (60ms lag) |
| **Response Time** | ~60-100ms gear change to detection |
| **Noise Immunity** | ±50 ADC counts typical |
| **Power Consumption** | Negligible (<1mA) |

---

## Future Optimization Options

1. **Improve Resolution**: Use 13 or 14-bit ADC mode
   ```cpp
   analogReadResolution(14);  // 0-16383 range
   ```

2. **Faster Response**: Reduce moving average to 2 samples
   ```cpp
   #define ADC_SAMPLES 2
   ```

3. **Add Temperature Compensation**: Measure 3.3V reference and adjust
   ```cpp
   float vref = analogReadMilliVolts(25);  // Internal temp reference
   ```

4. **Upgrade to MCP3008**: 10-channel SPI ADC for better accuracy
   - Not necessary for gear detection, but easier to calibrate

---

## Emergency Backup

If gear detection fails on the road:

1. **Manual Gear Override** (via BLE):
   ```
   GEAR_OVERRIDE=3    (manually set to gear 3)
   ```

2. **Hybrid Mode**: Add an additional digital gear input for safety
   - Keep one GPIO for neutral position switch only
   - Allows safe starting even if ADC fails

3. **Failsafe**: System defaults to Neutral if ADC reads invalid

---

## References

- [ESP32 ADC Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/adc.html)
- Resistor Ladder Calculator: https://www.analog.com/en/design-center/design-tools-and-calculators.html
- RC Filter Calculator: https://www.allaboutcircuits.com/tools/rc-lowpass-filter-calculator/

