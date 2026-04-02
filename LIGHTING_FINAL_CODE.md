# Final Lighting Control Code

## Simplified Implementation

### DRL: Always Active (unless disabled)
```cpp
#define DRL_EN 2

bool drl_enabled = true;  // Default: always on

void control_drl() {
  // DRL: Always ON (unless explicitly disabled via settings)
  // NO preconditions - no RPM check, no engine check
  if (drl_enabled) {
    digitalWrite(DRL_EN, HIGH);
  } else {
    digitalWrite(DRL_EN, LOW);
  }
}
```

### Fog Lights: Switch ON = Lights ON
```cpp
#define FOG_LIGHT_SWITCH_PIN 31
#define FOG_LIGHT_EN 45

bool fog_light_requested = false;

void read_inputs() {
  fog_light_requested = !digitalRead(FOG_LIGHT_SWITCH_PIN);
}

void control_fog_lights() {
  // Fog lights: Follow switch only
  // NO preconditions - no RPM check
  if (fog_light_requested) {
    digitalWrite(FOG_LIGHT_EN, HIGH);
  } else {
    digitalWrite(FOG_LIGHT_EN, LOW);
  }
}
```

### Main Loop
```cpp
void loop() {
  read_inputs();
  control_drl();          // Always on (unless disabled)
  control_fog_lights();   // Switch ON = lights ON
  // ... rest of code ...
  delay(20);
}
```

---

## BLE Configuration (DRL Only)

```cpp
// In BLE onWrite callback:
if (key == "DRL_ENABLED") {
  if (val == 0) {
    drl_enabled = false;    // Turn OFF
    prefs.putBool("DRL_EN", false);
  } else if (val == 1) {
    drl_enabled = true;     // Turn ON
    prefs.putBool("DRL_EN", true);
  }
}
```

**BLE Commands**:
- `DRL_ENABLED=1` → Always on (default)
- `DRL_ENABLED=0` → Turn off

---

## Complete Lighting Summary

| Light | Control | Behavior |
|-------|---------|----------|
| **DRL** | BLE setting | Always ON (configurable OFF) |
| **Fog Lights** | Right switch toggle | ON when switch ON (no preconditions) |
| **High/Low Beam** | Left switch | Manual select |
| **Brake Light** | Brake sensors | Auto when braking |
| **Blinkers** | Blinker switches | Auto when turning |

---

## Pin Assignment (Verified)

| Device | GPIO | Conflict? |
|--------|------|-----------|
| DRL | 2 | ✅ No |
| Low Beam | 30 | ✅ No |
| High Beam | 43 | ✅ No |
| Fog Light | 45 | ✅ No (newly available) |
| High Beam Switch | 16 | ✅ No |
| Fog Light Switch | 31 | ✅ No |

**All pins verified - no conflicts!** ✅

