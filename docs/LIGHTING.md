# Lighting System

Complete guide to controlling 10 independent motorcycle lighting outputs.

## Quick Overview

| Output | GPIO | Brightness | Purpose |
|--------|------|-----------|---------|
| Left Blinker | 25 | PWM | Turn signal (1 Hz blink) |
| Right Blinker | 26 | PWM | Turn signal (1 Hz blink) |
| Hazard | 27 | On/Off | Emergency flasher |
| Low Beam | 30 | Digital | Main headlight |
| High Beam | 43 | Digital | High beam override |
| Brake | 44 | Digital | Brake light |
| DRL | 2 | Digital | Daytime running light |
| RGB Red | 13 | PWM | Status LED (fault indicator) |
| RGB Green | 14 | PWM | Status LED (normal operation) |
| RGB Blue | 12 | PWM | Status LED (custom mode) |

## Circuit Design

### Dual-Layer System

```
┌─ Indicator Layer (3.3V Logic) ────────────────────┐
│                                                    │
│  GPIO Output ──[100Ω Resistor]─→ MOSFET Gate     │
│                                  (Input protection)
│                                                    │
│                              [10kΩ Pull-down]     │
│                                  │                 │
│  Drain ────→ 12V Load           │                 │
│  Source ───→ GND                │                 │
│             [1N4007 Flyback]     │                 │
│                                                    │
└─ Power Layer (12V Switching) ────────────────────┘
```

### MOSFET Selection

- **Small loads** (indicators, LEDs): 2N7000 (~$0.40)
  - Max 200mA drain current
  - Good for individual indicator lights

- **Large loads** (headlights, brake lights): IRF540N (~$3)
  - Max 33A drain current
  - Good for high-power outputs

### Protection

- **Gate Resistor** (100Ω): Limits gate current to ~33mA (safe for ESP32)
- **Pull-down Resistor** (10kΩ): Ensures MOSFET stays off at startup
- **Flyback Diode** (1N4007): Clamps inductive spikes (relays, solenoids)

## Indicator Light Types

**Critical Decision**: Your motorcycle uses ONE of two types. This determines the control logic.

### Ground Switch (Active LOW)

**Typical in**: Honda, Yamaha, Suzuki, Kawasaki (75% of bikes)

**Circuit**:
```
12V Battery (+)
    │
[Indicator Light]
    │
    └─ ECU pulls to GND to turn ON
       If open/floating: Light OFF
       If grounded: Light ON
```

**Voltage Test**:
- Key OFF: 12V at connector
- Key ON: 0V at connector (pulled to ground)

**Control Logic** (INVERTED):
```cpp
indicator->on()  → GPIO LOW  → MOSFET OFF → Light connected to +12V → LIGHT ON
indicator->off() → GPIO HIGH → MOSFET ON  → Light pulled to GND → LIGHT OFF
```

**Implementation**:
```cpp
MOSFETLight raw_light(GPIO_PIN);
ILight* indicator = new GroundSwitchIndicator(&raw_light);
indicator->on();   // Light turns ON
indicator->off();  // Light turns OFF
```

### 12V Switch (Active HIGH)

**Typical in**: Some BMW, Triumph, Harley, newer bikes (25% of bikes)

**Circuit**:
```
12V Battery (+)
    │
    ├─ ECU connects to 12V to turn ON
    │
[Indicator Light]
    │
    └─ GND (Battery -)
       If open: Light OFF
       If connected to 12V: Light ON
```

**Voltage Test**:
- Key OFF: 0V at connector
- Key ON: 12V at connector (connected to battery)

**Control Logic** (NORMAL):
```cpp
indicator->on()  → GPIO HIGH → MOSFET ON → Light connected to +12V → LIGHT ON
indicator->off() → GPIO LOW  → MOSFET OFF → Light open circuit → LIGHT OFF
```

**Implementation**:
```cpp
MOSFETLight raw_light(GPIO_PIN);
ILight* indicator = new TwelveVoltSwitchIndicator(&raw_light);
indicator->on();   // Light turns ON
indicator->off();  // Light turns OFF
```

## Indicator Type Detection

### Method 1: Voltage Test (5 minutes)

**Equipment**: Multimeter, jumper wires (optional)

**Procedure**:
1. Turn engine OFF
2. Locate dashboard indicator light (check engine, oil pressure, etc.)
3. Find connector at back of dashboard
4. Set multimeter to DC Voltage (20V range)
5. Probe connector:
   - **Key OFF**: Record voltage
   - **Key ON**: Record voltage again

**Interpretation**:
```
12V OFF → 0V ON   = Ground Switch (use GroundSwitchIndicator)
0V OFF → 12V ON   = 12V Switch (use TwelveVoltSwitchIndicator)
```

### Method 2: Continuity Test (10 minutes)

**Equipment**: Multimeter (continuity mode), no power needed

**Procedure**:
1. Turn OFF engine and all electronics
2. Disconnect indicator light connector
3. Set multimeter to continuity (beep mode)
4. Test both wires:
   - One wire should beep to GND (ground switch)
   - One wire should beep to 12V (12V switch)

### Method 3: Visual Inspection

**Count the wires**:
- **2 wires total** → Likely ground switch (12V + GND)
- **1 wire + common GND** → Likely 12V switch

## Blinker Signal Output

**Key Point**: ECU sends **SOLID signal** to external flasher relay.
External hardware handles the blinking pattern.

```
Motorcycle Blinker Switch
    ↓
ECU (BLINKER_MODE logic)
    ↓
GPIO Output: SOLID 12V signal (on = constant 12V, off = 0V)
    ↓
External Flasher Relay
    ↓
Output: Blinking pattern (1 Hz: 500ms on, 500ms off)
    ↓
Dashboard indicator light
```

The ECU modes control **how long** the solid signal stays active.

## Blinker Modes

### DIRECT_MODE (Mode 0)

Pass-through: Switch active = Signal ON

```cpp
BLINKER_MODE=0
```

**Behavior**:
- Press left switch → left signal ON (solid 12V to flasher relay)
- Release left switch → left signal OFF
- Both can be on simultaneously
- No auto-cancel (stays on while switch held)

### TIME_MODE (Mode 1)

Auto-cancel solid signal after configurable time

```cpp
BLINKER_MODE=1
TIME_LIMIT=5000     # Signal stays ON for 5 seconds
```

**Behavior**:
- Press blinker switch → signal ON
- Signal auto-turns OFF after TIME_LIMIT (5 seconds)
- Works even if you keep holding the switch
- Useful for urban riding

### DISTANCE_MODE (Mode 2)

Auto-cancel solid signal after traveling distance

```cpp
BLINKER_MODE=2
DISTANCE_LIMIT=50.0  # Signal stays ON for 50 meters
```

**Behavior**:
- Press blinker switch → signal ON while riding
- Signal auto-turns OFF after riding DISTANCE_LIMIT meters
- Useful for highway lane changes

### SMART_MODE (Mode 3)

Uses IMU yaw (turning) + distance (default)

```cpp
BLINKER_MODE=3
YAW_THRESHOLD=8.0    # Degrees per second (turning rate)
DISTANCE_LIMIT=50.0  # Meters
```

**Behavior**:
- Signal stays ON while:
  - You're turning (yaw rate > threshold), AND
  - You haven't traveled DISTANCE_LIMIT meters
- Signal auto-turns OFF when:
  - You stop turning, OR
  - You've traveled DISTANCE_LIMIT meters
- Most intelligent for sport riding

## Headlight Control

### Startup Delay

Prevents bright headlight from draining battery at startup:

```cpp
HEADLIGHT_DELAY=5   # Lights on 5 seconds after engine start
```

**Behavior**:
1. Engine starts (detected by RPM increase)
2. Low beam waits HEADLIGHT_DELAY seconds
3. Low beam turns on automatically
4. High beam available via switch

**BLE Control**:
```
HEADLIGHT_DELAY=0   # Lights on immediately
HEADLIGHT_DELAY=10  # Lights on after 10 seconds
```

Range: 0-30 seconds (enforced in code)

## RGB Status LED

### Color Coding

| Color | Status | Code |
|-------|--------|------|
| Green | Normal operation | `light_service->setStatusGreen()` |
| Red | Fault detected (fall/crash) | `light_service->setStatusRed()` |
| Blue | Custom/debugging | `light_service->setStatusBlue()` |
| Yellow | GPS active | `light_service->setStatusYellow()` |
| Cyan | Multiple features active | `light_service->setStatusCyan()` |
| Off | Lights off | `light_service->setStatusOff()` |

### Default Behavior

- **On startup**: Green (normal)
- **Fall detected**: Red (overrides other colors)
- **Crash detected**: Red (overrides other colors)
- **When fault cleared**: Green (back to normal)

### Custom Colors

Set any RGB value (0-255 per channel):

```cpp
light_service->setStatusColor(255, 0, 0);  // Red
light_service->setStatusColor(0, 255, 0);  // Green
light_service->setStatusColor(0, 0, 255);  // Blue
light_service->setStatusColor(255, 255, 0); // Yellow
```

## Blinker Timing

All blinkers (left, right, hazard) blink at **1 Hz**:
- 500ms ON
- 500ms OFF
- Cycle time: 1 second

## Implementation Example

### Setting Up All Lights

```cpp
// In main.cpp setup():

// Create raw MOSFET drivers
MOSFETLight* raw_left = new MOSFETLight(GPIO_LEFT_BLINKER, true);  // PWM capable

// Wrap with appropriate adapter
ILight* left_blinker = new GroundSwitchIndicator(raw_left);  // Inverted logic

// Create light control service with all 10 outputs
light_service = new LightControlService(
  left_blinker,      // GPIO 25
  right_blinker,     // GPIO 26
  hazard,            // GPIO 27
  low_beam,          // GPIO 30
  high_beam,         // GPIO 43
  brake,             // GPIO 44
  drl,               // GPIO 2
  rgb_red,           // GPIO 13
  rgb_green,         // GPIO 14
  rgb_blue           // GPIO 12
);

// Set initial state
light_service->setStatusGreen();
light_service->setBrakeLight(false);
light_service->setHeadlightStartupDelay(5000);  // 5 seconds
```

### Controlling Lights

```cpp
// Turn on left blinker (in TIME_MODE, auto-cancels)
light_service->setLeftBlinker(true);

// Turn on brake light
light_service->setBrakeLight(true);

// Set custom color (yellow)
light_service->setStatusColor(255, 255, 0);

// Clear fault (back to green)
light_service->setStatusGreen();
```

## Troubleshooting

### Issue: Light doesn't turn on

**Check**:
1. GPIO pin connected to MOSFET gate?
2. MOSFET drain connected to light?
3. MOSFET source connected to GND?
4. Is it a ground switch or 12V switch? (Wrong adapter type?)
5. Test GPIO with digitalWrite directly (bypass service)

### Issue: Wrong light behavior (on when should be off)

**Likely**: Using wrong indicator adapter type
- If ground switch but using 12V adapter: Logic inverted
- **Fix**: Swap adapters based on voltage test

### Issue: Light dims when others turn on

**Likely**: Voltage sag (12V supply insufficient)
- Ground switch lights draw less power than 12V switches
- **Fix**: Upgrade power supply or reduce load

### Issue: Blinker won't stop blinking

**Check**:
1. Current MODE: `BLINKER_MODE=?`
2. If TIME_MODE: Is TIME_LIMIT configured?
3. If DISTANCE_MODE: Is DISTANCE_LIMIT > 0?
4. If SMART_MODE: Is YAW_THRESHOLD reasonable?

**Fix**: Set mode explicitly:
```cpp
BLINKER_MODE=1        # TIME_MODE
TIME_LIMIT=5000       # 5 seconds
```

---

**Next**: [Fault Detection](FAULT_DETECTION.md) or [BLE Commands](../docs/BLE_COMMANDS.md)
