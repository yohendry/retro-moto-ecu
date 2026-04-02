# BLE Configuration Commands

All commands are sent via the BLE characteristic in `key=value` format.

**Service UUID**: `12345678-1234-1234-1234-1234567890ab`
**Characteristic UUID**: `abcd1234-5678-90ab-cdef-1234567890ab`

## Command Format

```
KEY=VALUE
```

**Examples**:
```
HEADLIGHT_DELAY=5
FALL_THRESHOLD=75
BLINKER_MODE=1
```

## Fault Detection Commands

### CLEAR_FAULT

Clear active fault codes.

```
CLEAR_FAULT=1         # Clear all faults (fall + crash)
CLEAR_FAULT=2         # Clear crash only
CLEAR_FAULT=4         # Clear fall only
```

**Effect**:
- Clears fault state in memory
- Clears DTC codes from NVS
- Turns off red LED
- Increments clear counter

### FALL_THRESHOLD

Adjust fall detection sensitivity.

```
FALL_THRESHOLD=70     # Default
FALL_THRESHOLD=65     # More sensitive
FALL_THRESHOLD=85     # Less sensitive
```

**Range**: 0-90 degrees
**Meaning**: Motorcycle tilted > this angle triggers fall

### CRASH_THRESHOLD

Adjust crash detection sensitivity.

```
CRASH_THRESHOLD=0.8   # Default
CRASH_THRESHOLD=0.5   # More sensitive
CRASH_THRESHOLD=1.5   # Less sensitive
```

**Range**: 0-2.0G
**Meaning**: Deceleration > this force triggers crash

## Lighting Commands

### HEADLIGHT_DELAY

Startup delay before headlights turn on.

```
HEADLIGHT_DELAY=0     # Lights on immediately
HEADLIGHT_DELAY=5     # Lights on 5 seconds after engine start
HEADLIGHT_DELAY=30    # Maximum delay
```

**Range**: 0-30 seconds
**Purpose**: Prevents battery drain on startup

### BLINKER_MODE

Select blinker auto-cancel mode.

```
BLINKER_MODE=0        # DIRECT_MODE (no auto-cancel)
BLINKER_MODE=1        # TIME_MODE (auto-cancel after TIME_LIMIT)
BLINKER_MODE=2        # DISTANCE_MODE (auto-cancel after DISTANCE_LIMIT)
BLINKER_MODE=3        # SMART_MODE (use IMU yaw + distance) - Default
```

### TIME_LIMIT

Auto-cancel timeout for TIME_MODE.

```
TIME_LIMIT=3000       # Cancel after 3 seconds
TIME_LIMIT=5000       # Cancel after 5 seconds (default)
TIME_LIMIT=10000      # Cancel after 10 seconds
```

**Unit**: Milliseconds
**Used in**: TIME_MODE and SMART_MODE

### DISTANCE_LIMIT

Auto-cancel distance for DISTANCE_MODE and SMART_MODE.

```
DISTANCE_LIMIT=30.0   # Cancel after 30 meters
DISTANCE_LIMIT=50.0   # Cancel after 50 meters (default)
DISTANCE_LIMIT=100.0  # Cancel after 100 meters
```

**Unit**: Meters
**Used in**: DISTANCE_MODE and SMART_MODE

### YAW_THRESHOLD

Minimum turn rate to keep blinker active (SMART_MODE only).

```
YAW_THRESHOLD=5.0     # More sensitive to turns
YAW_THRESHOLD=8.0     # Default
YAW_THRESHOLD=15.0    # Less sensitive to turns
```

**Unit**: Degrees per second
**Meaning**: If not turning faster than this, cancel blinker

## Motorcycle Parameters

### WHEEL_CIRCUMFERENCE

Distance traveled per wheel revolution.

```
WHEEL_CIRCUMFERENCE=2.0    # 2 meters (common)
WHEEL_CIRCUMFERENCE=2.1    # Adjust for tire size
```

**Unit**: Meters
**How to measure**: Roll wheel one full rotation, measure distance

### NUM_CYLINDERS

Engine cylinder count (for shift light calculations).

```
NUM_CYLINDERS=1            # Single cylinder (default)
NUM_CYLINDERS=2            # Twin cylinder
NUM_CYLINDERS=4            # 4-cylinder
```

**Effect**: Affects RPM calculation from pulse sensor

## Odometer Commands

### TRIP_RESET_A

Reset trip counter A.

```
TRIP_RESET_A=1         # Reset Trip A to 0
```

**Effect**: Sets TRIP_A to 0 immediately

### TRIP_RESET_B

Reset trip counter B.

```
TRIP_RESET_B=1         # Reset Trip B to 0
```

**Effect**: Sets TRIP_B to 0 immediately

## GPS Commands

### GPS_ENABLED

Enable/disable GPS tracking.

```
GPS_ENABLED=0          # Disable GPS
GPS_ENABLED=1          # Enable GPS
```

**Effect**: Controls whether GPS coordinates are logged with ride data
**Requires**: GPS module installed

## Shift Light Commands (Advanced)

### MAX_TORQUE

Maximum torque RPM for shift light.

```
MAX_TORQUE=6500        # Typical for sport bikes
MAX_TORQUE=7500        # Higher redline
```

**Effect**: Shift light turns yellow at this RPM

### MAX_POWER

Maximum power RPM for shift light.

```
MAX_POWER=8500         # Typical for sport bikes
MAX_POWER=10000        # Higher redline
```

**Effect**: Shift light turns red at this RPM

## Usage Examples

### Example 1: Adjust Fall Sensitivity

You're getting false positives (fall triggers during normal riding).

```
FALL_THRESHOLD=80      # More permissive, requires 80° lean
```

Test: Lean to 80° to verify detection still works.

### Example 2: Set Blinker Mode to TIME

You want blinkers to auto-cancel after 5 seconds.

```
BLINKER_MODE=1         # TIME_MODE
TIME_LIMIT=5000        # 5 seconds
```

Test: Press blinker, should cancel after 5 seconds.

### Example 3: Enable GPS Tracking

You want to log your rides with coordinates.

```
GPS_ENABLED=1          # Enable tracking
```

Test: After ride, coordinates should be available via OBD-II PID 0170-0177.

### Example 4: Configure for Your Bike

Your bike has 2-meter wheel circumference and 2 cylinders.

```
WHEEL_CIRCUMFERENCE=2.0
NUM_CYLINDERS=2
BLINKER_MODE=3         # SMART_MODE
```

## Persistence

All commands are automatically saved to NVS (non-volatile storage):
- Survive power loss
- Survive firmware updates
- Persist across reboots

**Check current values**: Serial monitor at 115200 baud

## Command Verification

### How to Know a Command Was Accepted

1. **Serial Output**: Watch serial monitor at 115200 baud
   ```
   FALL_THRESHOLD set to 75 degrees
   GPS tracking enabled
   ```

2. **Behavior Change**: Verify the effect
   - Change MODE → Blinker behavior changes immediately
   - Change THRESHOLD → Next fault trigger uses new threshold

3. **OBD-II Verification**: Query relevant PIDs
   - Change GPS_ENABLED → Query PID 0170, should respond with coordinates

### Troubleshooting Commands

If command doesn't work:

1. **Check format**: Uppercase key, proper separator (`=`), no spaces
2. **Check range**: Value within valid range for that command
3. **Reset connection**: Reconnect to ECU via BLE
4. **Check Serial**: Look for error messages or acceptance confirmation

## Reference Table

| Command | Type | Range | Default | Unit |
|---------|------|-------|---------|------|
| CLEAR_FAULT | Action | 1,2,4 | - | - |
| FALL_THRESHOLD | Config | 0-90 | 70 | ° |
| CRASH_THRESHOLD | Config | 0-2.0 | 0.8 | G |
| HEADLIGHT_DELAY | Config | 0-30 | 5 | s |
| BLINKER_MODE | Config | 0-3 | 3 | - |
| TIME_LIMIT | Config | 0-60000 | 5000 | ms |
| DISTANCE_LIMIT | Config | 0-500 | 50 | m |
| YAW_THRESHOLD | Config | 0-45 | 8 | °/s |
| WHEEL_CIRCUMFERENCE | Config | 1-3 | 2.0 | m |
| NUM_CYLINDERS | Config | 1-12 | 1 | - |
| TRIP_RESET_A | Action | 1 | - | - |
| TRIP_RESET_B | Action | 1 | - | - |
| GPS_ENABLED | Config | 0-1 | 0 | - |
| MAX_TORQUE | Config | 3000-15000 | 6500 | RPM |
| MAX_POWER | Config | 3000-15000 | 8500 | RPM |

---

**Next**: [Troubleshooting](TROUBLESHOOTING.md)
