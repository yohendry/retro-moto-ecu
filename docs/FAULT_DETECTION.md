# Fault Detection System

Real-time fall and crash detection with warning light and NVS logging.

## Quick Reference

| Event | Trigger | Response | Clear Method |
|-------|---------|----------|--------------|
| **Fall** | Roll > 70° | Red LED on | `CLEAR_FAULT=1` or Service 0x14 |
| **Crash** | Decel > 0.8G | Red LED on | `CLEAR_FAULT=1` or Service 0x14 |

## How It Works

```
BMI160 IMU (mounted on frame)
  ↓
Read acceleration & gyro (6 axes)
  ↓
Calculate roll angle from accelerometer
  ↓
Monitor deceleration (accel delta)
  ↓
FaultDetectionService.update()
  ├─ Roll > 70°? → Set FAULT_FALL, turn on red LED
  └─ Decel > 0.8G? → Set FAULT_CRASH, turn on red LED
  ↓
Store P1601 or P1602 DTC to NVS
  ↓
Increment event counter
  ↓
OBD-II reader can query status
```

## Thresholds (Configurable)

### Fall Detection

**Default**: 70° roll angle

**Meaning**: Motorcycle tilted 70° from vertical
- 0° = upright
- 45° = 45° lean (aggressive cornering)
- 70° = aggressive lean or tip-over
- 90° = flat on side

**Adjust via BLE**:
```
FALL_THRESHOLD=75     # Less sensitive (requires 75° lean)
FALL_THRESHOLD=65     # More sensitive (only 65° needed)
```

**Valid range**: 0-90 degrees

### Crash Detection

**Default**: 0.8G deceleration

**Meaning**: Sudden acceleration spike of 0.8G
- 0.2G = gentle braking
- 0.5G = moderate braking
- 0.8G = hard braking or collision
- 1.5G = emergency stop or hard crash

**Adjust via BLE**:
```
CRASH_THRESHOLD=1.0   # Less sensitive (harder impact)
CRASH_THRESHOLD=0.6   # More sensitive (gentler braking triggers)
```

**Valid range**: 0-2.0G

## NVS Data Storage

Fault events stored in "ECU" namespace:

| Key | Type | Meaning |
|-----|------|---------|
| `FAULT_STATUS` | uint8 | 0=none, 1=fall, 2=crash, 3=both |
| `FAULT_TIME` | uint32 | Milliseconds since boot when fault occurred |
| `FALL_COUNT` | uint32 | Total falls detected (lifetime) |
| `CRASH_COUNT` | uint32 | Total crashes detected (lifetime) |
| `FAULT_CLEARS` | uint32 | Manual clear count |
| `DTC_FALL` | uint8 | P1601 active (1) or cleared (0) |
| `DTC_CRASH` | uint8 | P1602 active (1) or cleared (0) |

**Persists across**: Power loss, reboots, firmware updates

## Detection Pipeline

### Fall Detection

```cpp
1. Roll angle calculated from accelerometer
   roll = atan2(accel_y, accel_z) * RAD_TO_DEG
   
2. Compare to threshold
   if (abs(roll) > fall_roll_threshold)
     FAULT_FALL = true
     
3. Turn on warning light
   warning_light->setBrightness(255)
   
4. Log to NVS
   Store P1601 DTC
   Increment FALL_COUNT
   Record timestamp
```

### Crash Detection

```cpp
1. Monitor acceleration delta (change in accel_x)
   accel_delta = prev_accel_x - current_accel_x
   
2. Compare to threshold (in m/s²)
   threshold_ms2 = crash_accel_threshold * 9.81
   if (accel_delta > threshold_ms2)
     FAULT_CRASH = true
     
3. Turn on warning light
   warning_light->setBrightness(255)
   
4. Log to NVS
   Store P1602 DTC
   Increment CRASH_COUNT
   Record timestamp
```

## Manual Reset

### Via BLE

```
CLEAR_FAULT=1         # Clear all faults (fall + crash)
CLEAR_FAULT=2         # Clear crash only (keep fall if active)
CLEAR_FAULT=4         # Clear fall only (keep crash if active)
```

**Effect**:
- Clears fault state in memory
- Clears DTC codes from NVS
- Turns off red LED
- Increments FAULT_CLEARS counter

### Via OBD-II Service 0x14

```
Request:  14
Response: 54           # Success
```

**Effect**: Same as `CLEAR_FAULT=1` (all faults cleared)

## Testing

### Test 1: Verify IMU Data

```bash
# Connect to WiFi and query OBD-II
nc 192.168.4.1 35000

0222              # Query roll angle
62 22 00 00       # Response: 0° (upright)

0223              # Query acceleration
62 23 7F          # Response: ~0.5G
```

### Test 2: Trigger Fall (Safe Location)

```
1. Engine running, low speed (< 5 km/h)
2. Slowly tip bike to > 70° lean
3. Red LED should turn ON
4. OBD-II: Send "0221" → See "62 21 01" (P1601 active)
5. BLE: Send "CLEAR_FAULT=1"
6. Red LED should turn OFF
7. OBD-II: Send "0221" → See "62 21 00" (no fault)
```

### Test 3: Trigger Crash (Parking Lot)

```
1. Engine running, low speed
2. Hard braking (simulate impact)
3. Deceleration > 0.8G should trigger crash
4. Red LED should turn ON
5. OBD-II: Send "0221" → See "62 21 02" (P1602 active)
6. Clear via OBD-II: Send "14"
7. Red LED should turn OFF
```

## Performance

- **Update Rate**: Every 20ms (50Hz)
- **Response Time**: <40ms (2 cycles max)
- **Memory**: ~500 bytes static
- **CPU**: <1% overhead
- **Moving Average**: 3-sample filter (reduces noise)
- **Hysteresis**: 3-sample hysteresis (prevents flickering)

## Typical Scenarios

### Scenario 1: Motorcycle Tips Over

```
Rider tips bike slowly at gas station
Roll exceeds 70°
Fall detected → Red LED on → P1601 stored
Rider sets bike upright
Fault remains active (manual reset required)
Rider sends BLE: CLEAR_FAULT=1
Fault cleared → Red LED off
```

### Scenario 2: Emergency Braking

```
Rider hard brakes at intersection
Deceleration > 0.8G
Crash detected → Red LED on → P1602 stored
Rider verifies bike OK
Rider sends BLE: CLEAR_FAULT=1
Fault cleared → Red LED off
```

### Scenario 3: Aggressive Cornering

```
Rider leans aggressively (65° lean, within limit)
Roll angle monitored but < 70° threshold
No fault (normal behavior)
If rider leans > 70°, fault triggers
```

## Troubleshooting

### Fall never detects

**Check**:
1. IMU mounted flat and level (not inverted)
2. Threshold too high: Try `FALL_THRESHOLD=50` temporarily
3. Verify roll angle changes: Query OBD-II PID 0222
4. Check Serial for "IMU not detected" message

**Solution**:
```
FALL_THRESHOLD=50     # Test with lower threshold
(Physically tilt bike to 50° to verify detection)
```

### Crash never detects

**Check**:
1. Threshold too high: Try `CRASH_THRESHOLD=0.5` temporarily
2. Verify acceleration values: Query OBD-II PID 0223
3. Hard braking might not reach 0.8G (depends on braking force)

**Solution**:
```
CRASH_THRESHOLD=0.5   # Test with lower threshold
(Perform hard braking to trigger)
```

### False positives (constant falling)

**Likely causes**:
1. IMU mounted improperly (inverted or tilted at rest)
2. Vibration noise from engine
3. Threshold too low

**Solutions**:
```
# Increase threshold
FALL_THRESHOLD=85     # More permissive
CRASH_THRESHOLD=1.2   # More permissive

# Or remount IMU properly (flat, level)
```

### Red LED stays on after clearing

**Check**:
1. Did clear command execute? (Check Serial output)
2. Is a NEW fall/crash occurring? (Check actual roll angle)
3. Try clearing again:
```
CLEAR_FAULT=1
```

**Debug**:
```bash
# Query current fault status
0221
62 21 00    # Should be 00 if cleared
```

## Future Enhancements

- Auto-recovery after 30 minutes of stable motion
- Configurable hysteresis (prevent flickering)
- Machine learning crash detection (v2.0)
- Multi-stage detection (warning, then critical)
- Integration with SMS/email alerts

---

**Next**: [OBD-II Interface](OBD2.md) or [BLE Commands](BLE_COMMANDS.md)
