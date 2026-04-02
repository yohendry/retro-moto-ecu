# Blinker Modes - Detailed Guide

The motorcycle ECU supports 4 different blinker control modes, selectable via the `BLINKER_MODE` BLE command.

---

## Mode 0: DIRECT MODE ✨ (NEW)

**The simplest mode - pure pass-through control.**

### Behavior
- **Left signal active** → Left blinker **ON**
- **Right signal active** → Right blinker **ON**
- **Both signals active** → **Both blinkers ON simultaneously**
- Blinker stays on **as long as you hold the switch** - no auto-off

### Use Case
- Street bikes where you want full manual control
- Testing/debugging
- Riders who prefer traditional blinker feel
- Minimal electronics logic

### How to Enable
```
BLE Command: BLINKER_MODE=0
```

### Example Scenarios
| Switch Position | Left Light | Right Light | Notes |
|-----------------|-----------|------------|-------|
| Left held | ON | OFF | Standard left turn |
| Right held | OFF | ON | Standard right turn |
| Both held | ON | ON | Both on simultaneously |
| Released | OFF | OFF | Immediate turn off |

---

## Mode 1: TIME MODE

**Auto-cancel after X seconds of switch press.**

### Behavior
- **Press left switch** → Left blinker turns on for `TIME_LIMIT` milliseconds, then auto-off
- **Release switch** → Blinker continues for remaining time, then auto-offs
- **Press again before timeout** → Timer resets
- Useful for lane changes where you don't want to hold the switch

### Use Case
- Sportbikes
- Riders doing quick lane changes
- Highway riding

### How to Enable & Configure
```
BLE Command: BLINKER_MODE=1
BLE Command: TIME_LIMIT=5000        (milliseconds, default 5 sec)
```

### Example Scenarios
| Action | Left Light | Duration | Notes |
|--------|-----------|----------|-------|
| Press switch | ON | 5 sec | Timer starts |
| Release at 2 sec | Stays ON | 3 sec more | Timer continues |
| Release at 5 sec | Turns OFF | - | Auto-cancel |
| Press again at 4 sec | Resets | 5 sec | New timer |

---

## Mode 2: DISTANCE MODE

**Auto-cancel after traveling X meters.**

### Behavior
- **Press left switch** → Left blinker turns on
- **While blinker is on** → ECU counts distance traveled from wheel sensor
- **After `DISTANCE_LIMIT` meters** → Blinker auto-off
- Useful for highways where time-based is inaccurate (varying speeds)

### Use Case
- Long-distance riding
- Consistent lane changes regardless of speed
- Adventure bikes

### How to Enable & Configure
```
BLE Command: BLINKER_MODE=2
BLE Command: DIST_LIMIT=50           (meters, default 50m)
```

### Example Scenarios
| Speed | Distance to Auto-off | Notes |
|-------|---------------------|-------|
| 30 km/h | 50m → ~6 seconds | Slow riding |
| 60 km/h | 50m → ~3 seconds | Normal riding |
| 100 km/h | 50m → ~1.8 seconds | Highway |

---

## Mode 3: SMART MODE (Default)

**Uses IMU yaw (lean angle) to auto-cancel - no manual action needed!**

### Behavior
- **Press left switch** → Left blinker turns on
- **Lean left (negative yaw)** → Blinker auto-cancels when lean angle > `YAW_THRESHOLD`
- **Lean right** → Right blinker auto-cancels
- **No lean detected** → Blinker stays on until manual cancel
- **Requires BMI160 IMU sensor installed**

### Use Case
- Modern sport-touring bikes
- Riders who want fully automatic turn management
- IMU-equipped setups

### How to Enable & Configure
```
BLE Command: BLINKER_MODE=3
BLE Command: YAW_THRESHOLD=8        (degrees, default 8°)
IMU_INSTALLED = true                (must be enabled in code)
```

### Example Scenarios
| Action | Left Blinker | Right Blinker | Notes |
|--------|-------------|---------------|-------|
| Press left, lean left >8° | Auto-OFF | - | Smart cancel |
| Press left, no lean | Stays ON | - | Waits for turn |
| Press left, lean right | Stays ON | - | Wrong direction |
| Press both, lean left | Auto-OFF | Stays ON | Individual control |

---

## Comparison Table

| Feature | DIRECT | TIME | DISTANCE | SMART |
|---------|--------|------|----------|-------|
| **Hardware Required** | Switch only | Switch | Switch + wheel sensor | Switch + IMU |
| **Simplicity** | ⭐⭐⭐⭐⭐ | ⭐⭐⭐ | ⭐⭐⭐ | ⭐⭐ |
| **Manual Control** | Full | Partial | Partial | Automatic |
| **Speed Dependent** | No | No | Yes | No |
| **Lean Dependent** | No | No | No | Yes |
| **Both Blinkers Simultaneous** | ✅ Yes | ❌ No | ❌ No | ❌ No |
| **Auto-Cancel** | ❌ No | ✅ Yes | ✅ Yes | ✅ Yes |
| **Best For** | Testing, simple bikes | Street riding | Highway | Sport-touring |

---

## Hazard Mode (All Modes)

Regardless of blinker mode, **hazard lights override everything:**
- Activate via `HAZARD_SWITCH_PIN` if installed
- Or **triple-click left/right switch in <1 second**
- Both blinkers flash together
- Cancel with another switch press

---

## Recommended Mode Selection

### For Your Carbureted Motorcycle:
| Scenario | Recommended | Reason |
|----------|------------|--------|
| Budget/Simple build | DIRECT | No extra sensors needed |
| Street/Daily | TIME | Nice balance, auto-cancel works |
| Highway touring | DISTANCE | Cancels based on travel distance |
| Sport setup with IMU | SMART | Most advanced, fully automatic |

---

## BLE Command Reference

### Switch Between Modes
```
BLINKER_MODE=0     → DIRECT mode
BLINKER_MODE=1     → TIME mode
BLINKER_MODE=2     → DISTANCE mode
BLINKER_MODE=3     → SMART mode
```

### Configure Mode Parameters
```
TIME_LIMIT=5000         (milliseconds, default 5000)
DIST_LIMIT=50           (meters, default 50)
YAW_THRESHOLD=8         (degrees, default 8)
```

### Example: Setup for Highway Touring
```
BLINKER_MODE=2
DIST_LIMIT=75           (increase distance for highway speeds)
```

### Example: Setup for Sport Riding
```
BLINKER_MODE=1
TIME_LIMIT=3000         (shorter timeout for quick lane changes)
```

---

## Testing Each Mode

### Test DIRECT Mode
1. Set `BLINKER_MODE=0`
2. Press left switch → left light on
3. Press right switch → right light on
4. Press both → both lights on
5. Release → lights off immediately ✅

### Test TIME Mode
1. Set `BLINKER_MODE=1` and `TIME_LIMIT=5000`
2. Press and **hold** left switch for 2 seconds
3. **Release** switch
4. Light should stay on for remaining 3 seconds, then auto-off ✅

### Test DISTANCE Mode
1. Set `BLINKER_MODE=2` and `DIST_LIMIT=20` (short for testing)
2. Press left switch
3. Roll motorcycle forward ~20 meters
4. Light should auto-off after distance ✅

### Test SMART Mode
1. Set `BLINKER_MODE=3` and `YAW_THRESHOLD=8`
2. Ensure IMU is installed and working
3. Press left switch
4. Carefully lean left >8°
5. Light should auto-off when lean detected ✅

---

## Shift Light & Warning Light Priority

When the **fall/crash detection system** activates a fault:

- **Red LED**: Controlled entirely by fault detection (full brightness warning)
- **Green/Blue LEDs**: Still available for other indications
- **Shift light logic**: Disabled (skipped) while fault is active

This ensures that a **warning light takes absolute priority** over normal shift light operation. Once the fault is cleared via BLE command (`CLEAR_FAULT=1`), the shift light resumes normal operation.

**Example**:
```
Normal operation:  RPM < 6500 → Green LED
Fault active:      Red LED (warning) → Green/Blue disabled
Clear fault:       CLEAR_FAULT=1 → Shift light resumes
```

