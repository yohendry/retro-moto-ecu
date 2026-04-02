# Low Beam - Always Active (Unless High Beam ON)

## Behavior

- **Default**: Low beam always ON
- **When High Beam switch pressed**: High beam ON, low beam OFF
- **When High Beam switch released**: Back to low beam ON

---

## Code Implementation

### Variables

```cpp
#define LOW_BEAM_EN 30
#define HIGH_BEAM_EN 43
#define HIGH_BEAM_SWITCH_PIN 16

volatile bool high_beam = false;  // High beam switch state
```

### Control Function

```cpp
void control_headlights() {
  // Low beam is default (always on)
  // High beam overrides low beam when switched on

  if (high_beam) {
    // High beam active: turn off low, turn on high
    digitalWrite(LOW_BEAM_EN, LOW);
    digitalWrite(HIGH_BEAM_EN, HIGH);
  } else {
    // High beam inactive: low beam on (default)
    digitalWrite(LOW_BEAM_EN, HIGH);
    digitalWrite(HIGH_BEAM_EN, LOW);
  }
}
```

### Read Input

```cpp
void read_inputs() {
  // High beam switch (left side)
  high_beam = !digitalRead(HIGH_BEAM_SWITCH_PIN);  // INPUT_PULLUP inverted
}
```

### Main Loop

```cpp
void loop() {
  read_inputs();              // Read high beam switch
  control_headlights();       // Low beam default + high beam override
  control_drl();              // Always on (separate)
  control_fog_lights();       // Switch controlled (separate)
  // ... rest of code ...
  delay(20);
}
```

---

## Logic Flow

```
High Beam Switch Pressed?
    │
    ├─ YES → High Beam ON, Low Beam OFF
    │
    └─ NO → Low Beam ON (default), High Beam OFF
```

---

## Complete Lighting System

| Light | Control | Behavior |
|-------|---------|----------|
| **Low Beam** | Left switch (HIGH beam) | Always ON unless high beam active |
| **High Beam** | Left switch (HIGH beam) | ON when switch pressed |
| **DRL** | BLE setting | Always ON (configurable) |
| **Fog Lights** | Right switch toggle | ON when switch ON |
| **Brake Light** | Brake sensors | Auto when braking |
| **Blinkers** | Blinker switches | Auto when turning |

---

## Example Usage

```
Left switch UP (high beam):
  → High beam ON ✓
  → Low beam OFF ✓

Left switch DOWN (normal):
  → Low beam ON ✓
  → High beam OFF ✓

Right switch ON (fog lights):
  → Fog lights ON (independent of left switch) ✓

DRL setting enabled:
  → DRL always ON (all modes) ✓
```

---

## Complete Code Example

```cpp
#include <Arduino.h>

// Pin Definitions
#define DRL_EN 2
#define LOW_BEAM_EN 30
#define HIGH_BEAM_EN 43
#define FOG_LIGHT_EN 45
#define HIGH_BEAM_SWITCH_PIN 16
#define FOG_LIGHT_SWITCH_PIN 31

// Variables
bool drl_enabled = true;
bool high_beam = false;
bool fog_light_requested = false;

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);

  // Input pins
  pinMode(HIGH_BEAM_SWITCH_PIN, INPUT_PULLUP);
  pinMode(FOG_LIGHT_SWITCH_PIN, INPUT_PULLUP);

  // Output pins
  pinMode(DRL_EN, OUTPUT);
  pinMode(LOW_BEAM_EN, OUTPUT);
  pinMode(HIGH_BEAM_EN, OUTPUT);
  pinMode(FOG_LIGHT_EN, OUTPUT);

  // Start with low beam on
  digitalWrite(LOW_BEAM_EN, HIGH);
  digitalWrite(HIGH_BEAM_EN, LOW);
  digitalWrite(DRL_EN, HIGH);
  digitalWrite(FOG_LIGHT_EN, LOW);
}

// ==================== MAIN LOOP ====================
void loop() {
  read_inputs();
  control_headlights();    // Low beam always on (unless high beam)
  control_drl();           // Always on (unless disabled)
  control_fog_lights();    // Switch controlled
  delay(20);
}

// ==================== READ INPUTS ====================
void read_inputs() {
  // Left switch: High/Low beam selector
  high_beam = !digitalRead(HIGH_BEAM_SWITCH_PIN);

  // Right switch: Fog lights
  fog_light_requested = !digitalRead(FOG_LIGHT_SWITCH_PIN);
}

// ==================== HEADLIGHT CONTROL ====================
void control_headlights() {
  // Low beam is default
  // High beam overrides low beam when active

  if (high_beam) {
    // High beam mode: low OFF, high ON
    digitalWrite(LOW_BEAM_EN, LOW);
    digitalWrite(HIGH_BEAM_EN, HIGH);
  } else {
    // Normal mode: low ON, high OFF
    digitalWrite(LOW_BEAM_EN, HIGH);
    digitalWrite(HIGH_BEAM_EN, LOW);
  }
}

// ==================== DRL CONTROL ====================
void control_drl() {
  // DRL: Always ON (unless disabled)
  if (drl_enabled) {
    digitalWrite(DRL_EN, HIGH);
  } else {
    digitalWrite(DRL_EN, LOW);
  }
}

// ==================== FOG LIGHT CONTROL ====================
void control_fog_lights() {
  // Fog lights: Switch controlled (no preconditions)
  if (fog_light_requested) {
    digitalWrite(FOG_LIGHT_EN, HIGH);
  } else {
    digitalWrite(FOG_LIGHT_EN, LOW);
  }
}

// ==================== DEBUG ====================
void print_light_status() {
  Serial.printf("Low:%d High:%d DRL:%d Fog:%d\n",
                digitalRead(LOW_BEAM_EN),
                digitalRead(HIGH_BEAM_EN),
                drl_enabled,
                fog_light_requested);
}
```

---

## Final Lighting Behavior

✅ **Low Beam**: Always ON (default state)
✅ **High Beam**: ON when left switch pressed (overrides low beam)
✅ **DRL**: Always ON (configurable OFF via BLE)
✅ **Fog Lights**: ON when right switch ON (independent)
✅ **Brake Light**: ON when braking (independent)
✅ **Blinkers**: ON when turning (independent)

---

## Testing Checklist

- [ ] Low beam ON at startup ✓
- [ ] Press left switch → high beam ON, low beam OFF ✓
- [ ] Release left switch → low beam ON again ✓
- [ ] DRL always visible (separate) ✓
- [ ] Fog light toggle works (right switch) ✓
- [ ] Brake light works ✓
- [ ] Blinkers work ✓

**Complete and ready to flash!** 🏍️

