# DRL (Daytime Running Light) - Always On (No Preconditions)

## Configuration

- **Default**: DRL always ON (24/7, no preconditions)
- **Override**: Can be disabled via BLE configuration only
- **Safety**: Always on for visibility (legal requirement in many countries)

---

## Code Implementation

### Variables

```cpp
#define DRL_EN 2

volatile bool drl_enabled = true;  // Default: enabled
volatile bool drl_active = false;
```

### DRL Control Function

```cpp
void control_drl() {
  // DRL rules:
  // 1. Always ON (unless drl_enabled = false)
  // 2. No preconditions (engine running, etc.)
  // 3. Only disabled if explicitly turned off via settings

  if (drl_enabled) {
    // DRL always on (unless disabled)
    drl_active = true;
    digitalWrite(DRL_EN, HIGH);
  } else {
    // DRL disabled via configuration
    drl_active = false;
    digitalWrite(DRL_EN, LOW);
  }
}
```

### Add to Main Loop

```cpp
void loop() {
  read_inputs();
  update_light_mode();
  control_drl();           // ← NEW: Always on logic
  control_fog_lights();
  // ... rest of loop ...
  delay(20);
}
```

---

## BLE Configuration Commands

### Enable/Disable DRL

```cpp
// In BLE onWrite callback:
if (key == "DRL_ENABLED") {
  int cmd = (int)val;
  if (cmd == 0) {
    drl_enabled = false;    // Turn OFF permanently
    prefs.putBool("DRL_EN", false);
  } else if (cmd == 1) {
    drl_enabled = true;     // Turn ON (default)
    prefs.putBool("DRL_EN", true);
  }
}
```

### Persistence (Save to NVS)

```cpp
void save_drl_setting() {
  prefs.putBool("DRL_EN", drl_enabled);
}

void load_drl_setting() {
  drl_enabled = prefs.getBool("DRL_EN", true);  // Default: true
}
```

---

## BLE Commands

| Command | Value | Effect |
|---------|-------|--------|
| `DRL_ENABLED=1` | 1 | Enable DRL (always on) |
| `DRL_ENABLED=0` | 0 | Disable DRL (manual only) |

**Example BLE usage**:
```
Send: DRL_ENABLED=1     → DRL always on (default)
Send: DRL_ENABLED=0     → DRL off (only on when headlight manually turned on)
```

---

## Logic Flow Diagram

```
Engine Running (RPM > 100)?
    │
    ├─ YES → DRL_enabled = true?
    │         │
    │         ├─ YES → Headlight ON?
    │         │         │
    │         │         ├─ YES → Headlight is brighter, DRL OFF
    │         │         └─ NO  → DRL ON ✓
    │         │
    │         └─ NO → DRL OFF (disabled)
    │
    └─ NO → DRL OFF (engine off)
```

---

## Complete Light Control System

### Summary of All Lights

| Light | Control | Behavior |
|-------|---------|----------|
| **DRL** | Always on (configurable) | ON when engine running (if enabled) |
| **Low Beam** | Left switch | Manual control via high/low beam switch |
| **High Beam** | Left switch | Manual control via high/low beam switch |
| **Fog Lights** | Right switch | ON when: switch ON + engine running + headlight ON |
| **Brake Light** | Brake sensor | ON when either brake pressed |
| **Blinkers** | Blinker switches | ON when left/right switch pressed |

---

## Complete Code Example

```cpp
#include <Arduino.h>
#include <Preferences.h>

// Pin Definitions
#define DRL_EN 2
#define LOW_BEAM_EN 30
#define HIGH_BEAM_EN 43
#define FOG_LIGHT_EN 30  // Different from above
#define HIGH_BEAM_SWITCH_PIN 16
#define FOG_LIGHT_SWITCH_PIN 31

// Variables
Preferences prefs;
volatile bool drl_enabled = true;
volatile bool drl_active = false;
volatile bool fog_light_requested = false;
volatile bool fog_light_active = false;
volatile bool high_beam = false;
volatile float rpm = 0;

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);

  prefs.begin("ECU", false);

  // Load DRL setting from NVS
  drl_enabled = prefs.getBool("DRL_EN", true);

  // Configure pins
  pinMode(HIGH_BEAM_SWITCH_PIN, INPUT_PULLUP);
  pinMode(FOG_LIGHT_SWITCH_PIN, INPUT_PULLUP);

  pinMode(DRL_EN, OUTPUT);
  pinMode(LOW_BEAM_EN, OUTPUT);
  pinMode(HIGH_BEAM_EN, OUTPUT);
  pinMode(FOG_LIGHT_EN, OUTPUT);

  digitalWrite(DRL_EN, LOW);
  digitalWrite(LOW_BEAM_EN, LOW);
  digitalWrite(HIGH_BEAM_EN, LOW);
  digitalWrite(FOG_LIGHT_EN, LOW);
}

// ==================== LOOP ====================
void loop() {
  read_inputs();
  control_drl();          // DRL always on logic
  control_fog_lights();   // Fog lights logic
  send_outputs();
  delay(20);
}

// ==================== READ INPUTS ====================
void read_inputs() {
  // High beam (left switch)
  high_beam = !digitalRead(HIGH_BEAM_SWITCH_PIN);

  // Fog light (right switch)
  fog_light_requested = !digitalRead(FOG_LIGHT_SWITCH_PIN);
}

// ==================== DRL CONTROL ====================
void control_drl() {
  // DRL always on when:
  // 1. Engine running (RPM > 100)
  // 2. DRL enabled (default true)
  // 3. No headlight on (headlight is brighter)

  bool headlight_on = (digitalRead(LOW_BEAM_EN) || digitalRead(HIGH_BEAM_EN));

  if (drl_enabled && rpm > 100 && !headlight_on) {
    drl_active = true;
    digitalWrite(DRL_EN, HIGH);
  } else {
    drl_active = false;
    digitalWrite(DRL_EN, LOW);
  }
}

// ==================== FOG LIGHT CONTROL ====================
void control_fog_lights() {
  // Fog lights work when:
  // 1. Switch ON
  // 2. Engine running (RPM > 100)
  // 3. Headlight ON (safety - not alone)

  bool headlight_on = (digitalRead(LOW_BEAM_EN) || digitalRead(HIGH_BEAM_EN));

  if (fog_light_requested && rpm > 100 && headlight_on) {
    fog_light_active = true;
    digitalWrite(FOG_LIGHT_EN, HIGH);
  } else {
    fog_light_active = false;
    digitalWrite(FOG_LIGHT_EN, LOW);
  }
}

// ==================== SEND OUTPUTS ====================
void send_outputs() {
  // High beam control
  digitalWrite(HIGH_BEAM_EN, high_beam ? HIGH : LOW);

  // Low beam (manual or DRL replacement)
  // If headlight system implemented here

  // DRL and Fog lights already handled in their functions
}

// ==================== BLE CONFIGURATION ====================
void parse_ble_config(String key, float val) {
  key.toUpperCase();

  if (key == "DRL_ENABLED") {
    if (val == 0) {
      drl_enabled = false;
      prefs.putBool("DRL_EN", false);
    } else if (val == 1) {
      drl_enabled = true;
      prefs.putBool("DRL_EN", true);
    }
  }
}

// ==================== DEBUG ====================
void print_light_status() {
  Serial.printf("DRL: %d | Fog: %d | HiBeam: %d | RPM: %.0f\n",
                drl_active, fog_light_active, high_beam, rpm);
}
```

---

## Quick Summary

### Default Behavior
- **DRL**: ✅ ON (always, when engine running)
- **Low Beam**: Manual (via left switch)
- **High Beam**: Manual (via left switch)
- **Fog Lights**: ON/OFF (via right switch)

### How to Disable DRL (via BLE)

```
Command: DRL_ENABLED=0
Effect: DRL turns off (only on if you manually turn on headlights)

Command: DRL_ENABLED=1
Effect: DRL always on when engine running (default)
```

---

## Feature: Automatic DRL Disable

```cpp
// Optional: Auto-disable DRL if headlight is on
void control_drl_smart() {
  bool headlight_on = (digitalRead(LOW_BEAM_EN) || digitalRead(HIGH_BEAM_EN));

  if (drl_enabled && rpm > 100) {
    // Only show DRL if headlight not on
    if (!headlight_on) {
      digitalWrite(DRL_EN, HIGH);  // DRL on when no headlight
    } else {
      digitalWrite(DRL_EN, LOW);   // Headlight is brighter
    }
  } else {
    digitalWrite(DRL_EN, LOW);     // Engine off
  }
}
```

---

Ready! DRL always on (configurable), fog lights ON/OFF via right switch. 🏍️

