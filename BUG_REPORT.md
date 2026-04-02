# Bug Report & Analysis - ESP32-S3 Motorcycle ECU

## CRITICAL BUGS

### 1. ⛔ PIN CONFLICT - GPIO 15 Used Twice
**Severity: CRITICAL**
- `STAND_PIN 15` (line 54)
- `LED_B_PIN 15` (line 78)

**Impact:** Both will try to control the same GPIO. Will cause unpredictable behavior.

**Fix:** Change one of these. Suggested:
- Move `LED_B_PIN` to GPIO 12 (available, not used)
- Or move `STAND_PIN` to GPIO 11

---

### 2. ⛔ INVALID GPIO PINS - ESP32-S3 Pinout Error
**Severity: CRITICAL**

ESP32-S3 available GPIO: 0-21, 26-48 (GPIO 22-25 reserved for USB)

**Invalid pins in code:**
- `GEAR_1_PIN 34` ✓ (actually valid, 26-48)
- `GEAR_2_PIN 35` ✓
- `GEAR_3_PIN 36` ✓
- `GEAR_4_PIN 37` ✓
- `GEAR_5_PIN 38` ✓
- `GEAR_6_PIN 39` ✓
- `NEUTRAL_PIN 40` ✓
- `WHEEL_SENSOR_PIN 41` ✓ (input-only, JTAG MTDI)
- `RPM_SENSOR_PIN 42` ✓ (input-only, JTAG MTDO)

**Issue:** GPIO 41-42 are JTAG pins (input-only). They *will* work as inputs but disable JTAG debugging. Fine for production, but risky during development.

**Recommendation:** Use GPIO 3-9 (not used) or move to 43-48 if available on your module.

---

### 3. ⛔ RPM Calculation Broken
**Severity: CRITICAL**

```cpp
void calculate_rpm() {
  rpm = rpm_pulses * 60.0 / 2.0;  // WRONG!
  rpm_pulses = 0;
}
```

Called every **20ms in the loop**, but formula assumes **1-second interval**.

**Impact:** RPM reading will be **50x too low** (1000ms / 20ms).

**Fix:** Either:
- Multiply by 50: `rpm = rpm_pulses * 50.0 * 60.0 / 2.0;`
- Or use time-based calculation with `millis()`

---

### 4. ⛔ Speed Never Calculated
**Severity: HIGH**

`speed` variable initialized to 0, never updated in any function.
- `update_distance()` tracks left_distance/right_distance but never calculates speed (km/h or m/s)
- ELM327 responds with `speed` = 0 always

**Fix:** Add proper speed calculation from wheel pulses with time tracking.

---

### 5. ⛔ Blinker TIME_MODE Logic Broken
**Severity: HIGH**

```cpp
case TIME_MODE:
  if (left_signal && left_activation_time == 0)
    left_activation_time = now;
  if (!left_signal)
    left_activation_time = 0;  // <-- RESETS IMMEDIATELY when switch released!
  bool left_active = (left_activation_time > 0 && (now - left_activation_time) < TIME_LIMIT);
```

**Issue:** When you release the switch, `left_activation_time` resets to 0, so the blinker won't stay on for the TIME_LIMIT period.

**Fix:** Track a separate "activation expired time" variable that persists after switch release.

---

### 6. ⛔ BLE Configuration Parser Not Implemented
**Severity: MEDIUM**

```cpp
void onWrite(BLECharacteristic *pChar) {
  std::string value = pChar->getValue();
  if (value.length() > 0) {
    String s = String(value.c_str());
    // parse BLE config for wheel circumference, trips reset, gear ratios...
    prefs.putFloat("WHEEL_CIRC", WHEEL_CIRCUMFERENCE);  // <-- Saves same value!
    save_settings_to_nvs();
  }
}
```

**Issue:** BLE write handler has no parsing logic. Always saves the hardcoded `WHEEL_CIRCUMFERENCE` regardless of input.

**Fix:** Implement actual string parsing (split on `=`, extract value, validate).

---

## NON-CRITICAL ISSUES

### 7. ELM327 Responses Have Formatting Issues
- Some PIDs not properly implemented
- Missing OBD-II standard PIDs

### 8. No Speed Calculation from Wheel Sensor
- Wheel pulses counted but never converted to speed

### 9. IMU Error Handling Minimal
- Only prints error on init, doesn't set a fallback mode

### 10. No Bounds Checking
- Setting values via BLE not validated (negative values, too large, etc.)

---

## SUMMARY

| Bug | Severity | Fix Time |
|-----|----------|----------|
| PIN 15 conflict | 🔴 Critical | 2 min |
| RPM calc × 50 error | 🔴 Critical | 5 min |
| Speed never calculated | 🔴 Critical | 10 min |
| Blinker TIME_MODE logic | 🟠 High | 15 min |
| BLE parser missing | 🟠 High | 20 min |
| JTAG pins risky | 🟡 Medium | 10 min (optional) |

