# Control Input Hardware Design - Switch Interface

## Overview

Design safe, noise-resistant circuits for connecting motorcycle switches (12V system) to ESP32 (3.3V logic).

Covers:
- ✅ Blinker switches (left/right momentary)
- ✅ High beam toggle switch
- ✅ DRL (Daytime Running Light) switch
- ✅ Clutch safety switch
- ✅ Brake switches (front/rear via OR gate)
- ✅ Stand sensor

---

## Switch Types & Characteristics

### 1. Momentary Switch (Blinker)
- **Press behavior**: Activates while pressed, deactivates when released
- **Return**: Spring-return to off
- **Use case**: Blinker left/right, horn
- **Pins**: 2 (input, GND)

### 2. Toggle Switch (High Beam)
- **Press behavior**: Press once = ON, press again = OFF
- **Return**: Latching (stays in position)
- **Use case**: High beam, DRL, headlight
- **Pins**: 2 (input, GND) or 3 (input, GND, 12V power)

### 3. Safety Switch (Clutch, Stand)
- **Press behavior**: Activates when clutch pulled / stand raised
- **Return**: Auto-returns when released
- **Use case**: Prevent starting in gear, with stand down
- **Pins**: 2 (input, GND)

---

## Circuit Design Principles

### Pull-Up Configuration

All switches use **INPUT_PULLUP** in ESP32:
```
3.3V ─[10kΩ Pull-up]─┬──→ GPIO (input pin)
                     │
                 [Switch]
                     │
                    GND
```

**When switch open**: GPIO reads HIGH (3.3V)
**When switch closed**: GPIO reads LOW (0V)
**Code**: `bool switch_active = !digitalRead(GPIO);`

---

## Circuit 1: Blinker Switch (Momentary)

### Schematic

```
     +3.3V
       │
   [10kΩ R1]
       │
       ├─[100nF C1]─┐
       │            │
    ┌──┴───────────→ GPIO 19 (Left Blinker)
    │  │
    │  └──(to ECU)
    │
Left Blinker Switch
(momentary, spring-return)
    │
   GND
```

### PCB Layout

```
+3.3V
  │
  ├─[R1 10k]─┬──[C1 100nF]───┬──→ GPIO 19
  │          │                │
  │          └─[R2 10Ω]───────┘
  │
Switch
  │
 GND
```

### Component List

| Part | Value | Purpose |
|------|-------|---------|
| R1 | 10kΩ | Pull-up to 3.3V |
| R2 | 10Ω | Series resistance (noise) |
| C1 | 100nF | Debounce filter |

### Code

```cpp
#define LEFT_SWITCH_PIN 19

void read_inputs() {
  // LEFT_SWITCH_PIN uses INPUT_PULLUP
  // Press = LOW, Release = HIGH
  left_signal = !digitalRead(LEFT_SWITCH_PIN);
}
```

### How It Works

1. **Switch open** (not pressed):
   - Pull-up R1 pulls GPIO to 3.3V
   - C1 capacitor charged to 3.3V
   - GPIO reads HIGH → left_signal = FALSE

2. **Switch closed** (pressed):
   - Switch shorts GPIO to GND
   - C1 discharges through R2 (10Ω series resistor)
   - GPIO voltage drops → reads LOW
   - left_signal = TRUE

3. **Switch releases**:
   - R1 recharges C1 back to 3.3V
   - Capacitor prevents bounce noise

---

## Circuit 2: High Beam Toggle Switch

### Schematic

```
     +3.3V
       │
   [10kΩ R1]
       │
       ├─[100nF C1]─┐
       │            │
    ┌──┴───────────→ GPIO 16 (High Beam)
    │  │
    │  └──(to ECU)
    │
High Beam Switch
(toggle: ON/OFF/ON)
    │
   GND
```

### PCB Layout (Same as Blinker)

```
+3.3V
  │
  ├─[R1 10k]─┬──[C1 100nF]───┬──→ GPIO 16
  │          │                │
  │          └─[R2 10Ω]───────┘
  │
Toggle Switch
  │
 GND
```

### Code

```cpp
#define HIGH_BEAM_SWITCH_PIN 16

void read_inputs() {
  high_beam = !digitalRead(HIGH_BEAM_SWITCH_PIN);
}

void update_high_beam() {
  // Toggle switch: pressing updates state
  // Code just reads current state
  digitalWrite(HIGH_BEAM_EN, high_beam ? HIGH : LOW);
}
```

**Note**: Toggle switch maintains its position. ESP32 just reads the current state.

---

## Circuit 3: DRL (Daytime Running Light) Switch

### Schematic (Simple Toggle)

```
     +3.3V
       │
   [10kΩ R1]
       │
       ├─[100nF C1]─┐
       │            │
    ┌──┴───────────→ GPIO 2
    │  │
    │  └──(to ECU)
    │
DRL Switch
(toggle or push)
    │
   GND
```

### Code

```cpp
#define DRL_SWITCH_PIN 2  // Or read from a configuration command

void update_drl() {
  // DRL can be:
  // 1. Controlled by switch (read GPIO)
  // 2. Controlled by light sensor
  // 3. Controlled by time-based schedule
  // 4. Controlled via BLE command

  // Simple switch control:
  bool drl_requested = !digitalRead(DRL_SWITCH_PIN);
  digitalWrite(DRL_EN, drl_requested ? HIGH : LOW);
}
```

---

## Circuit 4: Clutch Safety Switch

### Schematic

```
     +3.3V
       │
   [10kΩ R1]
       │
       ├─[100nF C1]─┐
       │            │
    ┌──┴───────────→ GPIO 21 (Clutch)
    │  │
    │  └──(to ECU)
    │
Clutch Switch
(safety: pulled = active)
    │
   GND
```

### Code

```cpp
#define CLUTCH_PIN 21

void update_starter_logic() {
  // Starter only engages if:
  // 1. Clutch is pulled (clutch switch active), OR
  // 2. Bike is in neutral (current_gear == 0)
  // 3. AND stand is raised (if installed)
  // 4. AND starter button is pressed

  bool clutch_pulled = !digitalRead(CLUTCH_PIN);
  bool can_start = (clutch_pulled || current_gear == 0);

  if (can_start && !STAND_SENSOR_INSTALLED) {
    digitalWrite(STARTER_PIN, HIGH);
  } else if (can_start && !digitalRead(STAND_PIN)) {
    digitalWrite(STARTER_PIN, HIGH);  // Stand raised
  } else {
    digitalWrite(STARTER_PIN, LOW);
  }
}
```

---

## Circuit 5: Brake Switches (Diode OR Gate)

### Combined Front + Rear (via OR gate)

```
          +3.3V
            │
         [10kΩ R1]
            │
Front ──[1N4148]──┬──[100nF C1]──┬──→ GPIO 22
                  │               │
Rear ──[1N4148]───┤               │
                  │          [10Ω R2]
                  │               │
                 GND ─────────────┘
```

### Code

```cpp
#define BRAKE_PIN 22

void update_brake() {
  // Diode OR gate combines front + rear brakes
  brake_active = !digitalRead(BRAKE_PIN);
}

void send_outputs() {
  // Activate brake light if either brake pressed
  digitalWrite(BRAKE_LIGHT_EN, brake_active ? HIGH : LOW);
}
```

---

## Circuit 6: Stand Sensor (Safety)

### Schematic

```
     +3.3V
       │
   [10kΩ R1]
       │
       ├─[100nF C1]─┐
       │            │
    ┌──┴───────────→ GPIO 11 (Stand)
    │  │
    │  └──(to ECU)
    │
Stand Sensor
(raised = open, down = closed)
    │
   GND
```

### Code

```cpp
#define STAND_PIN 11

bool is_stand_down() {
  return !digitalRead(STAND_PIN);  // Pulled down when stand is down
}

void update_starter_logic() {
  // Prevent starting if stand is down
  if (!STAND_SENSOR_INSTALLED || !is_stand_down()) {
    // Safe to start
  }
}
```

---

## General Input Protection Circuit

### Recommended for All Switches

```
              +3.3V
                │
             [10kΩ]
                │
External ───[1kΩ]───┬──[100nF]────┬──→ GPIO
Switch         R_series│ C_debounce│
                │       │
                └─[10Ω]─┴──→ GND
                  R_damping
```

### Why Each Component?

| Component | Purpose |
|-----------|---------|
| **10kΩ Pull-up** | Ensures GPIO is HIGH when switch open |
| **1kΩ R_series** | Limits current surge from switch |
| **100nF C_debounce** | RC filter removes switch bounce |
| **10Ω R_damping** | Damps ringing/oscillation on wires |

### Benefits

✅ Noise immunity (automotive EMI)
✅ Debouncing (mechanical switch bounce)
✅ Overvoltage protection
✅ ESD protection

---

## Advanced: 12V to 3.3V Level Shifting

If switches are 12V logic (rare for motorcycles):

### Voltage Divider Method (NOT RECOMMENDED)

```
12V Switch ─[10kΩ R1]─┬──→ GPIO (3.3V max)
                      │
                   [22kΩ R2]
                      │
                     GND

V_out = 12V × R2/(R1+R2) = 12V × 22k/32k = 8.25V ❌ TOO HIGH!
```

### Proper 12V to 3.3V Shifter

```
12V Switch ──[1k]──┬──[20kΩ]──→ GND
                   │
                [3.3V Zener]
                   │
              ┌────┴────→ GPIO
              │ (Zener limits to ~3.3V)
            [1kΩ]
              │
            GND
```

Or use **voltage divider with Zener clamp**:

```
12V ──[10k]──┬──[22k]──→ GND
             │
          [3.3V Zener]
             │
         ┌───┴───→ GPIO
         │
       [1k]
         │
        GND
```

**Result**: GPIO protected, reads LOW at 12V, HIGH at open

---

## Complete Input Summary

| Input | GPIO | Type | Circuit | Protection |
|-------|------|------|---------|------------|
| Left Blinker | 19 | Momentary | Pull-up | RC filter |
| Right Blinker | 18 | Momentary | Pull-up | RC filter |
| Hazard | 17 | Momentary | Pull-up | RC filter |
| High Beam | 16 | Toggle | Pull-up | RC filter |
| Clutch | 21 | Safety | Pull-up | RC filter |
| Stand Sensor | 11 | Safety | Pull-up | RC filter |
| Brake (Diode OR) | 22 | Diode logic | R+C+Diodes | RC filter |
| Wheel Sensor | 20 | Interrupt | Pull-up | RC filter |
| RPM Sensor | 21 | Interrupt | Pull-up | RC filter |
| Gear ADC | 1 | Analog | Resistor ladder | RC filter |

---

## PCB Design Recommendations

### Layout

```
┌─────────────────────────────┐
│      INPUT FILTER BANK      │
│                             │
│  For each input GPIO:       │
│  ┌──────────────────────┐   │
│  │ [10k]─┬─[C 100nF]┬──┤   │
│  │       │          │  │   │
│  │   [10Ω]──────────┘  │   │
│  └────────→ GPIO PIN   │   │
│                        │   │
│        (Repeat ×8)     │   │
│                        │   │
│  All GND ───→ Common GND   │
│  All 3.3V ──→ Common 3.3V  │
└─────────────────────────────┘
          │
          ├──→ ESP32 GPIO Pins
          ├──→ ADC Pin 1
          └──→ ADC Pin 2
```

### Component Placement

1. **Place capacitors close to GPIO pins** (short leads = better filtering)
2. **Use ground plane** underneath (lower impedance)
3. **Separate analog (ADC) from digital grounds** if possible
4. **Keep switch wiring away from power/ignition lines**

---

## Testing

### Multimeter Test

For each switch:
1. Switch open: GPIO should read ~3.3V
2. Switch closed: GPIO should read ~0V
3. Transition should be clean (no oscillation)

### Serial Monitor Test

```cpp
void print_switch_status() {
  Serial.printf("L:%d R:%d HB:%d C:%d B:%d S:%d\n",
    digitalRead(LEFT_SWITCH_PIN),
    digitalRead(RIGHT_SWITCH_PIN),
    digitalRead(HIGH_BEAM_SWITCH_PIN),
    digitalRead(CLUTCH_PIN),
    digitalRead(BRAKE_PIN),
    digitalRead(STAND_PIN));
}

// Add to loop: print_switch_status();
```

### Functional Test

1. Press each switch → verify detection
2. Rapidly press/release → verify no bouncing
3. Engine running → verify no interference

---

## Troubleshooting

### Issue: Switch not detected
**Cause**: GPIO not configured, pull-up missing, or wiring error
**Fix**: Verify INPUT_PULLUP mode, check continuity with multimeter

### Issue: Constant detection (always pressed)
**Cause**: Switch stuck, short circuit, or GPIO shorted
**Fix**: Check switch mechanically, measure voltage

### Issue: Unreliable detection (intermittent)
**Cause**: Loose connection, corrosion, or noise
**Fix**: Add larger RC filter (2x capacitor), check connectors

### Issue: Bouncing (jittering readings)
**Cause**: Long wires, no debouncing, EMI
**Fix**: Add 220nF capacitor, shorten cable, move away from ignition

---

## Wire Gauge Recommendations

| Cable Run | Distance | Wire Gauge | Purpose |
|-----------|----------|-----------|---------|
| Switch → ECU | <1m | 22 AWG | Control signals |
| Switch → ECU | 1-2m | 20 AWG | Control signals (longer) |
| Sensor → ECU | <1m | 24 AWG | Digital signals |
| Power | Any | 18 AWG | 3.3V distribution |
| GND | Any | 18 AWG | Common ground |

---

## Final Checklist

- [ ] All switches have 10kΩ pull-ups
- [ ] All switches have 100nF debounce capacitors
- [ ] Common GND for all switches and ESP32
- [ ] Common 3.3V for all pull-ups
- [ ] No 12V signals reaching GPIO directly
- [ ] Wire shielding for long runs
- [ ] Connectors verified and tight
- [ ] Serial monitor test successful
- [ ] Functional test on motorcycle successful

You now have a **rock-solid, noise-resistant input system**! 🏍️

