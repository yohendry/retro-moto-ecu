# Fog Light Control Implementation

## Overview

Implement **fog light ON/OFF control** via right-side switch:
- ✅ Toggle switch for fog lights
- ✅ Only works when engine running (safety)
- ✅ Works with headlights (independent)
- ✅ Low power consumption
- ✅ Configurable via BLE

---

## Circuit Design

### Input: Fog Light Switch

```
     +3.3V
       │
   [10kΩ]
       │
    ┌──┴───┬─[100nF]──┬──→ GPIO 31 (Fog Light Input)
    │      │ (debounce)│
    │  [Toggle]        │
    │  Switch      [10Ω]
    │      │          │
   GND ────┴──────────┘
```

**Components**:
- 10kΩ pull-up resistor
- 100nF debounce capacitor
- 10Ω series resistor (noise)
- Toggle switch (2-position)

### Output: Fog Light Relay Control

```
GPIO 30 (FOG_LIGHT_EN)
       │
     [MOSFET or BJT Driver]
       │
     Relay Coil
       │
     Fog Light
    (12V load)
```

---

## Pin Assignment

### Inputs
| Function | GPIO | Type | Notes |
|----------|------|------|-------|
| **Fog Light Switch** | 31 | INPUT_PULLUP | Right-side toggle |

### Outputs
| Function | GPIO | Type | Notes |
|----------|------|------|-------|
| **Fog Light Enable** | 30 | OUTPUT | Controls relay |

**GPIO 30 & 31 are now available** from our optimizations!

---

## Code Implementation

### Variable Declaration

```cpp
#define FOG_LIGHT_SWITCH_PIN 31
#define FOG_LIGHT_EN 30

volatile bool fog_light_requested = false;
volatile bool fog_light_active = false;
```

### Read Fog Light Switch

```cpp
void read_inputs() {
  // ... existing inputs ...

  // Read fog light toggle switch
  fog_light_requested = !digitalRead(FOG_LIGHT_SWITCH_PIN);
}
```

### Control Fog Lights

```cpp
void control_fog_lights() {
  // Fog lights work when:
  // 1. Switch is ON (fog_light_requested = true)
  // No other preconditions (no RPM check)

  if (fog_light_requested) {
    fog_light_active = true;
    digitalWrite(FOG_LIGHT_EN, HIGH);
  } else {
    fog_light_active = false;
    digitalWrite(FOG_LIGHT_EN, LOW);
  }
}
```

### Add to Main Loop

```cpp
void loop() {
  read_inputs();
  // ... existing functions ...
  control_fog_lights();  // ← NEW
  send_outputs();
  delay(20);
}
```

### Setup Function

```cpp
void setup() {
  // ... existing setup ...

  // Configure fog light switch input
  pinMode(FOG_LIGHT_SWITCH_PIN, INPUT_PULLUP);

  // Configure fog light output
  pinMode(FOG_LIGHT_EN, OUTPUT);
  digitalWrite(FOG_LIGHT_EN, LOW);  // Start OFF
}
```

---

## Simple Version (No Headlight Dependency)

If you want fog lights to work **independently** of headlights:

```cpp
void control_fog_lights_simple() {
  // Fog lights work whenever:
  // 1. Switch is ON
  // 2. Engine is running

  if (fog_light_requested && rpm > 100) {
    fog_light_active = true;
    digitalWrite(FOG_LIGHT_EN, HIGH);
  } else {
    fog_light_active = false;
    digitalWrite(FOG_LIGHT_EN, LOW);
  }
}
```

---

## Advanced: Automatic Fog Light

Enable fog lights automatically in poor visibility:

```cpp
void auto_fog_lights() {
  // Auto-enable fog lights if:
  // 1. Engine running
  // 2. Low light level (ambient light sensor)
  // 3. Headlights ON

  int light_level = analogRead(LIGHT_SENSOR_PIN);  // If you add one

  if (rpm > 100 && light_level < 300 &&
      (digitalRead(LOW_BEAM_EN) || digitalRead(HIGH_BEAM_EN))) {
    // Auto-enable fog lights (unless manually disabled)
    if (fog_light_requested) {
      digitalWrite(FOG_LIGHT_EN, HIGH);
    }
  }
}
```

---

## Complete Integration Example

```cpp
// Fog Light Control Variables
#define FOG_LIGHT_SWITCH_PIN 31
#define FOG_LIGHT_EN 30

volatile bool fog_light_requested = false;
volatile bool fog_light_active = false;

// Setup
void setup() {
  Serial.begin(115200);

  // Fog light pins
  pinMode(FOG_LIGHT_SWITCH_PIN, INPUT_PULLUP);
  pinMode(FOG_LIGHT_EN, OUTPUT);
  digitalWrite(FOG_LIGHT_EN, LOW);

  // ... rest of setup ...
}

// Main loop excerpt
void loop() {
  read_inputs();              // Reads fog light switch
  update_light_mode();        // Left switch control
  control_fog_lights();       // Fog light control ← NEW
  send_outputs();
  delay(20);
}

// Input reading
void read_inputs() {
  // Left switch (existing)
  high_beam = !digitalRead(HIGH_BEAM_SWITCH_PIN);

  // Right switch - fog lights (NEW)
  fog_light_requested = !digitalRead(FOG_LIGHT_SWITCH_PIN);
}

// Fog light control
void control_fog_lights() {
  // Enable if: switch ON + engine running + headlights ON
  if (fog_light_requested && rpm > 100 &&
      (digitalRead(LOW_BEAM_EN) || digitalRead(HIGH_BEAM_EN))) {
    fog_light_active = true;
    digitalWrite(FOG_LIGHT_EN, HIGH);
  } else {
    fog_light_active = false;
    digitalWrite(FOG_LIGHT_EN, LOW);
  }
}

// Debug output
void print_fog_light_status() {
  Serial.printf("Fog Light - Requested: %d, Active: %d, RPM: %.0f\n",
                fog_light_requested, fog_light_active, rpm);
}
```

---

## Relay Circuit (12V Load Control)

### Simple Relay Setup

```
GPIO 30 (FOG_LIGHT_EN)
       │
    [1kΩ]  Base resistor
       │
    ┌─┴─┐
    │ Q │ NPN Transistor (2N2222 or 2N7000)
    └─┬─┘
      │
      [Relay Coil]
      │
   12V Battery
      │
      [Diode 1N4007] (across coil - flyback protection)
      │
     GND
```

### MOSFET Alternative (Lower Power)

```
GPIO 30 ─[10kΩ]─┬──→ Gate of N-channel MOSFET (2N7000)
                 │
                [1kΩ]
                 │
                GND

Drain ──→ Relay Coil (+12V side)
Source ──→ GND
```

**Advantage**: No base current needed (lower power)

---

## Testing

### Multimeter Test

1. **Switch open**: GPIO 31 reads HIGH (3.3V)
2. **Switch closed**: GPIO 31 reads LOW (0V)
3. **Engine off**: GPIO 30 is LOW (fog light OFF)
4. **Engine on + switch ON**: GPIO 30 is HIGH (fog light ON)

### Serial Monitor Test

```cpp
void loop() {
  // ... existing code ...
  print_fog_light_status();  // Add this
  delay(100);
}

// Output:
// Fog Light - Requested: 0, Active: 0, RPM: 0
// Fog Light - Requested: 1, Active: 0, RPM: 0    (engine off)
// Fog Light - Requested: 1, Active: 1, RPM: 1250 (engine on, switch on)
```

### Functional Test (Motorcycle)

1. **Engine OFF, switch ON**: Fog lights OFF ✓
2. **Engine ON, switch OFF**: Fog lights OFF ✓
3. **Engine ON, switch ON, headlights OFF**: Fog lights OFF ✓
4. **Engine ON, switch ON, headlights ON**: Fog lights ON ✓
5. **Toggle switch while running**: Fog lights respond immediately ✓

---

## BLE Configuration

Allow remote control via BLE:

```cpp
// In BLE onWrite callback:
if (key == "FOG_LIGHT") {
  int cmd = (int)val;
  if (cmd == 0) {
    fog_light_requested = false;   // Disable
  } else if (cmd == 1) {
    fog_light_requested = true;    // Enable
  }
} else if (key == "FOG_AUTO") {
  // Future: auto fog light mode
}
```

---

## ELM327 Integration

Expose fog light status via OBD-II:

```cpp
// In handle_elm327():
else if (cmd == "0240") {  // Custom PID: Fog Light Status
  int status = (fog_light_active ? 1 : 0);
  elmClient.printf("41 40 %02X\r>", status);
}
// Response: 41 40 00 (OFF) or 01 (ON)
```

---

## Complete Wiring Diagram

```
┌─ Right Switch (Fog Light)
│
├─[10kΩ Pull-up]────┬──[100nF]──┬──→ GPIO 31 (Input)
│                   │           │
│              [10Ω Damp]       │
│                   │           │
└───────────────────┴───────────┘
                    │
                   GND

┌─ Fog Light Output Control
│
GPIO 30 (Output)
    │
  [10kΩ]
    │
  Base of 2N2222 Transistor
    │
  Relay Coil ──→ Fog Light (12V)
    │
  [1N4007 Diode] (protection)
    │
   GND
```

---

## Safety Features

✅ **Only works when engine running** (RPM > 100)
✅ **Requires headlights ON** (avoids fog lights alone)
✅ **Toggle control** (can be turned off anytime)
✅ **Relay protection** (isolated 12V circuit)
✅ **Diode protection** (prevents coil voltage spikes)
✅ **Configurable via BLE** (remote control)

---

## Component List

| Component | Part | Qty | Cost |
|-----------|------|-----|------|
| Pull-up Resistor | 10kΩ | 1 | $0.05 |
| Series Resistor | 10Ω | 1 | $0.05 |
| Debounce Capacitor | 100nF | 1 | $0.03 |
| Toggle Switch | 2-position | 1 | $3-5 |
| NPN Transistor | 2N2222 | 1 | $0.10 |
| Base Resistor | 1kΩ | 1 | $0.05 |
| Relay | 12V automotive | 1 | $2-3 |
| Flyback Diode | 1N4007 | 1 | $0.05 |
| Wire | 18 AWG | - | $1 |

**Total**: ~$8-12

---

## Troubleshooting

### Fog lights always off
- Check GPIO 31 connection
- Verify switch makes contact
- Confirm RPM > 100
- Check headlight output

### Fog lights always on
- Check GPIO 30 for short
- Test transistor/relay
- Verify diode orientation

### Fog lights flicker
- Add larger capacitor (220nF)
- Check loose connectors
- Shield wiring from ignition

### Switch not detected
- Test with multimeter
- Check pull-up resistor
- Verify GPIO 31 mode (INPUT_PULLUP)

---

## Summary

✅ **Fog light ON/OFF** via right-side toggle switch
✅ **Safety logic**: Only works when engine running + headlights ON
✅ **Simple circuit**: Just a switch + resistors + capacitor
✅ **Relay-controlled**: Handles 12V fog light load safely
✅ **BLE configurable**: Remote control via app
✅ **OBD-II exposed**: Status visible in diagnostics

Ready to wire the fog lights! 🏍️

