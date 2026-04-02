# Fall & Crash Detection System

## Overview

The motorcycle ECU includes an advanced **fall and crash detection system** using the BMI160 IMU. When a fall or crash is detected, the system:

1. **Activates a red warning light** (full brightness)
2. **Logs the event to NVS** (non-volatile storage) with timestamp
3. **Exposes fault status via OBD-II** custom PIDs
4. **Requires manual reset** via BLE command

---

## Architecture

The system follows the **4-layer modular design**:

```
┌─────────────────────────────┐
│   Application Layer         │
│  (main.cpp - orchestration) │
└──────────────┬──────────────┘
               │
┌──────────────────────────────┐
│  Service Layer               │
│  FaultDetectionService       │
│  - Detects fall/crash        │
│  - Controls warning light    │
│  - Logs to NVS              │
└──────────────┬───────────────┘
               │
┌──────────────────────────────┐
│  Abstraction Layer           │
│  IIMU Interface              │
│  - getRollAngle()            │
│  - getAccelX/Y/Z()           │
│  - getGyroX/Y/Z()            │
└──────────────┬───────────────┘
               │
┌──────────────────────────────┐
│  Implementation Layer        │
│  BMI160Motion Driver         │
│  - Reads BMI160 hardware     │
│  - Calculates angles        │
│  - Applies filtering         │
└──────────────────────────────┘
```

---

## Components

### 1. IIMU Interface (`src/interfaces/IIMU.h`)

Abstract interface for any IMU. Defines methods:

```cpp
class IIMU {
  virtual float getRollAngle() const = 0;    // Left-right tilt (degrees)
  virtual float getPitchAngle() const = 0;   // Forward-backward tilt (degrees)
  virtual float getYawAngle() const = 0;     // Rotation (degrees)
  virtual float getAccelX/Y/Z() const = 0;   // Acceleration (m/s²)
  virtual float getGyroX/Y/Z() const = 0;    // Angular velocity (deg/s)
  virtual void update() = 0;                  // Read fresh data from hardware
};
```

**Benefits**:
- Easy to swap BMI160 with different IMU (just implement IIMU)
- Testable (can mock IIMU for unit tests)
- Clear contract between hardware and software

### 2. BMI160Motion Driver (`src/drivers/BMI160Motion.h`)

Concrete implementation of IIMU for BMI160:

```cpp
class BMI160Motion : public IIMU {
private:
  BMI160 imu;
  float roll_angle, pitch_angle, yaw_angle;
  float accel_x, accel_y, accel_z;
  float gyro_x, gyro_y, gyro_z;

public:
  bool begin();        // Initialize IMU
  void update() override;  // Read and process data
  // ... getters for all values
};
```

**Features**:
- Reads `getMotion6()` from BMI160 library
- Calculates roll/pitch from accelerometer
- Moving average filtering (3-sample window) for stability
- Gyro yaw integration (simple accumulation)

### 3. FaultDetectionService (`src/services/FaultDetectionService.h`)

Core detection logic. Monitors IMU data for faults:

```cpp
class FaultDetectionService {
private:
  IIMU* imu;
  int warning_light_pin;
  uint8_t current_fault;
  float fall_roll_threshold = 70.0;      // degrees
  float crash_accel_threshold = 0.8;     // G

public:
  void update();                         // Check for faults
  uint8_t getFaultStatus() const;        // Get fault code
  void clearFault(uint8_t mask);         // Manual reset
  // ... configuration methods
};
```

**Fault Detection**:
- **Fall**: `abs(roll_angle) > 70°` → activates warning light
- **Crash**: `deceleration > 0.8G` → activates warning light
- Both can occur simultaneously: fault code = 0x03

---

## Fault Codes

```
0x00 = FAULT_NONE   (no active faults)
0x01 = FAULT_FALL   (motorcycle tipped over)
0x02 = FAULT_CRASH  (deceleration detected)
0x03 = FAULT_BOTH   (both fall and crash)
```

---

## How It Works

### Initialization (setup)

```cpp
// IMU driver is created
BMI160Motion imu_motion;

// Service is instantiated with IMU pointer and warning light pin
fault_service = new FaultDetectionService(&imu_motion, LED_R_PIN);
```

### Per-Cycle Update (every 20ms in loop)

```cpp
void read_imu() {
  if (IMU_INSTALLED && fault_service != nullptr) {
    imu_motion.update();              // Read accel/gyro, calculate angles
    fault_service->update();          // Check for falls/crashes
  }
}
```

### Detection Logic

**Fall Detection**:
1. IMU measures roll angle (from accelerometer gravity vector)
2. Service checks: `if (abs(roll) > 70°) → FAULT_FALL`
3. Red LED turns on (full brightness)
4. Event logged to NVS

**Crash Detection**:
1. IMU measures forward acceleration
2. Service checks deceleration (rate of change): `delta_accel > 0.8G`
3. Red LED turns on
4. Event logged to NVS

### Warning Light Priority

When fault is active, shift light is disabled:

```cpp
void update_shift_light() {
  if (fault_service != nullptr && fault_service->getFaultStatus() != FAULT_NONE) {
    // Fault active: let fault detection control red LED
    analogWrite(LED_R_PIN, 255);  // Full brightness warning
    return;  // Skip normal shift light logic
  }

  // Normal shift light operation (no fault)
  // Green/Blue/Red based on RPM
}
```

---

## Configuration

### BLE Commands

Reset fault state:
```
CLEAR_FAULT=1    # Clear all faults
CLEAR_FAULT=2    # Clear crash fault only
CLEAR_FAULT=4    # Clear fall fault only
```

Configure thresholds:
```
FALL_THRESHOLD=75         # Change to 75 degrees (default 70)
CRASH_THRESHOLD=0.9       # Change to 0.9G (default 0.8)
```

### Data Logging

All events logged to NVS:
```cpp
FALL_COUNT      // Total falls detected
CRASH_COUNT     // Total crashes detected
FAULT_TIME      // Timestamp of last fault
FAULT_STATUS    // Current fault code
FAULT_CLEARS    // Total times faults were cleared
```

---

## OBD-II Diagnostics

Query fault data via WiFi ELM327 interface:

### Custom PIDs

| PID | Command | Response | Data |
|-----|---------|----------|------|
| 0221 | `0221` | `41 21 XX` | Fault status (0=none, 1=fall, 2=crash, 3=both) |
| 0222 | `0222` | `41 22 XX XX` | Roll angle in degrees (signed 16-bit) |
| 0223 | `0223` | `41 23 XX` | Acceleration (m/s², 0-255 mapped) |
| 0224 | `0224` | `41 24 XX XX XX XX` | Fault timestamp (milliseconds, 32-bit) |
| 0225 | `0225` | `41 25 XX XX` | Event counts (fall, crash) |

### Example Usage

Connect via telnet:
```bash
telnet 192.168.4.1 35000

# Query fault status
0221
→ 41 21 00  (no fault currently)

# Query roll angle
0222
→ 41 22 00 00  (0 degrees)

# Query event counts
0225
→ 41 25 02 01  (2 falls, 1 crash detected)
```

---

## Thresholds & Calibration

### Default Thresholds

- **Fall Detection**: Roll angle > 70°
  - Typical motorcycle lean angle: 50-60° (safe)
  - Threshold at 70° = tip-over (emergency)

- **Crash Detection**: Deceleration > 0.8G
  - Hard braking: 0.5-0.6G
  - Collision: 1.0G+ (threshold + margin)

### Calibration Tips

1. **Test Fall Threshold**:
   - Slowly tilt motorcycle on stand
   - Note the angle when 70° is reached
   - Adjust `FALL_THRESHOLD=XX` if needed

2. **Test Crash Threshold**:
   - Hard brake test on safe area
   - Measure deceleration via phone accelerometer app
   - Adjust `CRASH_THRESHOLD=X.X` if needed

3. **Verify IMU Mounting**:
   - IMU must be level on motorcycle
   - Mounting angle affects roll/pitch calculations
   - Factory calibration assumes flat mounting

---

## Testing

### Unit Tests (without hardware)

1. **Mock IMU Test**:
   ```cpp
   class MockIMU : public IIMU {
     float roll = 0;
     void setRoll(float deg) { roll = deg; }
     float getRollAngle() const override { return roll; }
     // ... other methods
   };

   // Test: roll > 70° triggers fall
   MockIMU mock;
   FaultDetectionService fault_service(&mock, 13);
   mock.setRoll(75.0);
   fault_service.update();
   assert(fault_service.getFaultStatus() == FAULT_FALL);
   ```

### Integration Tests (with hardware)

1. **Fall Detection**:
   - Carefully tilt motorcycle on stand to 70°+
   - Observe red LED activation
   - Verify fault via BLE or OBD-II

2. **Crash Detection**:
   - Hard brake in safe area
   - Observe red LED (if deceleration > 0.8G)
   - Verify event logged in NVS

3. **Manual Reset**:
   - Trigger fault
   - Send BLE: `CLEAR_FAULT=1`
   - Verify red LED turns off
   - Verify shift light resumes normal operation

---

## Performance Notes

- **Update Rate**: 50Hz (20ms cycle in main loop)
- **Detection Latency**: ~20-60ms (3 consecutive readings for hysteresis)
- **Warning Light**: Immediate full brightness (no fade)
- **NVS Writes**: On event only (minimal flash wear)
- **Power Consumption**: Minimal (accelerometer always powered)

---

## Future Enhancements

**Short Term**:
- Hysteresis tuning (prevent flickering)
- Automatic recovery (clear fault after 30 min if no motion)
- Email/SMS alerts via WiFi

**Medium Term**:
- Real CAN bus support (replace WiFi ELM327)
- GPS logging of fault location
- Multi-axis crash detection (lateral impact)

**Long Term**:
- Machine learning crash detection
- Redundant IMU (dual sensors for reliability)
- Cloud telemetry and incident analysis

---

## Troubleshooting

### Red LED won't turn on for fall

1. **IMU not installed**: Set `IMU_INSTALLED = true` in setup
2. **IMU not responding**: Check I2C connection (SDA=28, SCL=29)
3. **Threshold too high**: Lower `FALL_THRESHOLD=50` for testing
4. **Fault service null**: Check initialization in setup()

### False positives (LED activates on smooth ride)

1. **Threshold too low**: Increase `FALL_THRESHOLD=80`
2. **Mounting angle off**: Check IMU is level on bike
3. **Accelerometer offset**: Calibrate IMU (store offset in NVS)

### OBD-II PIDs not responding

1. **WiFi not connected**: Check SSID "ScramblerJhonjansonBCM"
2. **Port not open**: Telnet to 192.168.4.1:35000
3. **Custom PIDs not recognized**: Some OBD readers don't support 0x22-0x25
4. **Check serial monitor**: Look for "Fault detection initialized"

---

## References

- **BMI160 Datasheet**: Roll/Pitch calculations from accelerometer
- **OBD-II Standard**: PID format and response structure
- **Motorcycle Physics**: Typical lean angles (50-60°), crash deceleration (0.8-1.5G)

