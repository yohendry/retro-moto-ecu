# Troubleshooting Guide

Common issues and solutions.

## Hardware Issues

### ESP32 Won't Flash

**Symptom**: Upload hangs or "Failed to connect"

**Solutions**:
1. Try different USB cable (data cable, not charging-only)
2. Hold BOOT button while plugging in USB
3. Install CH340 driver (for some boards)
4. Check board selection: Tools → Board → "ESP32-S3-WROOM"
5. Try different USB port

### LEDs Not Turning On

**Symptom**: GPIO outputs set but lights don't illuminate

**Check**:
1. MOSFET gate connected to GPIO? (via 100Ω resistor)
2. MOSFET drain connected to 12V load?
3. MOSFET source connected to GND?
4. Pull-down resistor in place? (10kΩ to source)
5. Is it ground switch or 12V switch? (Wrong logic?)

**Fix**:
```cpp
// Test GPIO directly (bypass service)
digitalWrite(GPIO_PIN, HIGH);
delay(500);
digitalWrite(GPIO_PIN, LOW);
// Light should toggle
```

### IMU Not Detected

**Symptom**: Serial shows "IMU not detected"

**Check**:
1. BMI160 wired to GPIO 28 (SDA), GPIO 29 (SCL)?
2. 4.7kΩ pull-up resistors on I2C lines?
3. BMI160 powered (3.3V)?
4. I2C not stuck (use multimeter on SDA/SCL - should be ~1.6V idle)

**Fix**:
```cpp
// Disable IMU if not installed
IMU_INSTALLED = false;  // Skip IMU init
```

### WiFi Not Visible

**Symptom**: WiFi AP "ScramblerJhonjansonBCM" not broadcasting

**Check**:
1. Check Serial output: Is setup() running?
2. WiFi antenna connected to ESP32?
3. Power supply stable (>5V)?

**Fix**:
```cpp
// Verify WiFi startup in setup()
WiFi.softAP("ScramblerJhonjansonBCM", "13374200");
Serial.println(WiFi.softAPIP());  // Should print 192.168.4.1
```

---

## Software Issues

### Red LED Always On

**Symptom**: Red warning LED stuck on even after clearing fault

**Check**:
1. Is fault actually active? Query OBD-II: `0221` → Should see `62 21 00`
2. Did clear command execute? Check Serial for "Fault cleared"
3. Did you send `CLEAR_FAULT=1` via BLE correctly?

**Fix**:
```
Clear via BLE: CLEAR_FAULT=1
Or via OBD-II: Send "14" (Service 0x14)
```

### Fall/Crash Never Detects

**Symptom**: Threshold exceeded but no fault

**Check**:
1. Is IMU installed and detected?
2. Is roll angle actually changing? Query `0222`
3. Threshold too high? Try lower value temporarily:
   ```
   FALL_THRESHOLD=30     # Very sensitive (for testing)
   CRASH_THRESHOLD=0.3   # Very sensitive (for testing)
   ```
4. Is fault already active? (Can't trigger twice)

**Fix**:
```cpp
// Monitor sensor values in Serial
Serial.printf("Roll: %.1f°, Accel: %.2f G\n", 
  imu_motion.getRollAngle(),
  imu_motion.getAccelX());
```

### Blinkers Won't Stop Blinking

**Symptom**: Blinker stuck blinking even after releasing switch

**Check**:
1. Which mode? `BLINKER_MODE=?`
2. If TIME_MODE: Is TIME_LIMIT > 0?
3. If DISTANCE_MODE: Is DISTANCE_LIMIT > 0?
4. If SMART_MODE: Is yaw data available? (Needs IMU)

**Fix**:
```
Set mode explicitly:
BLINKER_MODE=1         # TIME_MODE
TIME_LIMIT=5000        # 5 second timeout
```

### OBD-II Connection Fails

**Symptom**: Can't connect to port 35000

**Check**:
1. Connected to correct WiFi? "ScramblerJhonjansonBCM"
2. Port 35000 listening? 
   ```bash
   nc 192.168.4.1 35000
   # Should connect immediately
   ```
3. Power sufficient? (WiFi needs 300mA peak)
4. Firewall blocking?

**Fix**:
```bash
# Test connection with terminal
ping 192.168.4.1           # Should respond
nc 192.168.4.1 35000      # Should connect
send: ATZ                  # Should respond: ELM327 v1.0
```

### BLE Commands Not Working

**Symptom**: Send command but nothing happens

**Check**:
1. BLE connected? (Phone app shows "Connected")
2. Command format correct? (`KEY=VALUE`, uppercase)
3. Value within range?
4. Check Serial for acceptance message

**Example**:
```
Send: FALL_THRESHOLD=75
Should see in Serial: "Fall threshold set to 75.0 degrees"
```

---

## Sensor Issues

### Accelerometer Reading Always Zero

**Symptom**: OBD-II PID 0223 returns 0x00 always

**Check**:
1. IMU mounted level and flat?
2. At rest, should see gravity (1G on Z-axis)
3. Moving, should see acceleration values

**Fix**:
```cpp
// Debug: Print raw accel values
Serial.printf("X:%.2f Y:%.2f Z:%.2f\n",
  imu_motion.getAccelX(),
  imu_motion.getAccelY(),
  imu_motion.getAccelZ());
// At rest: X≈0, Y≈0, Z≈-9.81 (or +9.81 if inverted)
```

### Roll Angle Always 0°

**Symptom**: OBD-II PID 0222 shows 0° even when tilted

**Check**:
1. IMU mounted on motorcycle frame?
2. Not upside-down?
3. Has gravity component in accel? (See above)

**Fix**: Verify physical mounting - IMU must be level and flat

---

## Performance Issues

### Loop Running Slowly (> 20ms)

**Symptom**: Delays in light control, sluggish response

**Check**:
1. WiFi active? (Can spike to 500ms)
2. NVS write happening? (Can take 100-200ms)
3. Serial debug output slowing things down?

**Optimize**:
```cpp
// Reduce debug output
// Serial.println(...);  // Comment out frequent logs

// Move NVS writes outside loop
// (Only write on change, not every cycle)
```

### High CPU Usage

**Symptom**: Power draw higher than expected

**Check**:
1. WiFi constantly active? (Should only transmit on request)
2. I2C bus hanging? (Check for stuck SDA/SCL)
3. Multiple updates in loop?

**Optimize**:
```cpp
// Skip updates if not needed
if (imu_needed) {
  imu_motion.update();  // Only call when IMU used
}
```

---

## Data Integrity Issues

### Odometer Values Wrong

**Symptom**: Distance doesn't match actual riding distance

**Check**:
1. WHEEL_CIRCUMFERENCE set correctly?
   ```
   Measure: Roll wheel once, measure distance
   Set: WHEEL_CIRCUMFERENCE=X
   ```
2. Wheel sensor pulse count correct?

**Fix**:
```cpp
// Calibrate wheel circumference
// Ride 1 km, check ECU odometer
// If ECU shows 1.2 km, set:
WHEEL_CIRCUMFERENCE = 2.0 * (1.0 / 1.2)  // = 1.67m
```

### NVS Settings Lost After Reboot

**Symptom**: Settings don't persist

**Check**:
1. Did command execute? (Check Serial for confirmation)
2. Are you checking the right key in NVS?

**Fix**:
```cpp
// Force write to NVS
Preferences prefs;
prefs.begin("ECU", false);
prefs.putFloat("WHEEL_CIRC", WHEEL_CIRCUMFERENCE);
prefs.end();
```

---

## Getting Help

### Enable Debug Logging

Modify main.cpp to add more Serial output:

```cpp
// In setup():
Serial.begin(115200);
Serial.println("\n\n=== ECU Starting ===");
Serial.printf("Free RAM: %d bytes\n", esp_get_free_heap_size());

// In loop():
Serial.printf("Roll: %.1f° Accel: %.2f G Fault: 0x%02X\n",
  imu_motion.getRollAngle(),
  imu_motion.getAccelX(),
  fault_service->getFaultStatus());
```

### Collect Diagnostic Info

Before asking for help, gather:
1. **Serial output** (copy/paste to text file)
2. **OBD-II responses** (from terminal)
3. **BLE commands sent** (what did you send?)
4. **Steps to reproduce** (exactly how to trigger issue)
5. **Hardware config** (which components installed?)

### Test Systematically

1. Test one component at a time
2. Isolate: Does it work with WiFi off?
3. Compare: Does it work on different GPIO?
4. Document: What works, what doesn't

---

## Quick Reference: Serial Baud Rate

All Serial output is at **115200 baud**.

If you see garbage characters, change baud rate in Serial monitor.

---

**Still stuck?** Check the detailed docs:
- [Hardware Setup](HARDWARE.md)
- [Fault Detection](FAULT_DETECTION.md)
- [OBD-II Interface](OBD2.md)
- [BLE Commands](BLE_COMMANDS.md)
