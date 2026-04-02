# Right-Side Switch Options

Since left switch controls HIGH/LOW beam, here are common right-side functions:

---

## Option 1: Light ON/OFF Toggle

**Function**: Master control for all lights (except brake)

```
OFF      → All lights off
ON       → Lights available (use with left switch for beam height)
```

**Circuit**:
```
+3.3V
  │
[10kΩ]
  │
Light ON/OFF ──[100nF]──→ GPIO 17
Toggle
  │
 GND
```

**Code**:
```cpp
bool lights_enabled = !digitalRead(LIGHT_SWITCH_PIN);

void control_headlight() {
  if (!lights_enabled) {
    digitalWrite(LOW_BEAM_EN, LOW);
    digitalWrite(HIGH_BEAM_EN, LOW);
    digitalWrite(DRL_EN, LOW);
  } else {
    // Use left switch to determine beam height
    if (high_beam) {
      digitalWrite(HIGH_BEAM_EN, HIGH);
      digitalWrite(LOW_BEAM_EN, LOW);
    } else {
      digitalWrite(LOW_BEAM_EN, HIGH);
      digitalWrite(HIGH_BEAM_EN, LOW);
    }
  }
}
```

---

## Option 2: DRL (Daytime Running Light) ON/OFF

**Function**: Enable/disable automatic daytime running lights

```
OFF      → DRL disabled
ON       → DRL enabled (always on when engine running)
```

**Circuit**: Same as Option 1

**Code**:
```cpp
bool drl_enabled = !digitalRead(DRL_MODE_PIN);

void control_drl() {
  if (drl_enabled && rpm > 100) {
    digitalWrite(DRL_EN, HIGH);  // Auto DRL when engine running
  } else {
    digitalWrite(DRL_EN, LOW);
  }
}
```

---

## Option 3: Headlight Brightness (Dimmer)

**Function**: Adjust headlight brightness (3 levels)

```
DIM      → Low brightness (50%)
NORMAL   → Full brightness (100%)
BRIGHT   → Extra bright (120%)
```

**Circuit** (3-position):
```
         +3.3V
           │
        [10kΩ]
           │
DIM ────[1.2kΩ]──┬──[100nF]──→ GPIO 17 (ADC)
           │     │
NORMAL ─ (open)──┤
           │     │
BRIGHT ──[2.2kΩ]─┘
           │
          GND
```

**Code**:
```cpp
enum brightness { DIM = 0, NORMAL = 1, BRIGHT = 2 };

void update_brightness_mode() {
  int adc = analogRead(BRIGHTNESS_PIN);

  if (adc >= 3900) brightness_mode = NORMAL;
  else if (adc >= 1500) brightness_mode = BRIGHT;
  else brightness_mode = DIM;
}

void control_headlight_brightness() {
  int pwm_value = 255;  // Default full

  if (brightness_mode == DIM) {
    pwm_value = 128;  // 50%
  } else if (brightness_mode == BRIGHT) {
    pwm_value = 255;  // 100%
  }

  analogWrite(LOW_BEAM_EN, pwm_value);  // PWM dimming
}
```

---

## Option 4: Automatic Light Mode

**Function**: Enable/disable automatic lights based on ambient light

```
AUTO     → Lights auto-adjust based on light sensor
MANUAL   → Manual control via left switch
```

**Circuit**: 2-position toggle

**Code**:
```cpp
bool auto_light_mode = !digitalRead(AUTO_LIGHT_PIN);

void auto_light_control() {
  if (auto_light_mode) {
    // Read ambient light sensor
    int light_level = analogRead(LIGHT_SENSOR_PIN);

    if (light_level < 512) {  // Dark
      digitalWrite(LOW_BEAM_EN, HIGH);
    } else {
      digitalWrite(DRL_EN, HIGH);  // Just DRL in daylight
    }
  } else {
    // Manual control - use left switch (HIGH_BEAM_SWITCH)
    if (high_beam) {
      digitalWrite(HIGH_BEAM_EN, HIGH);
    } else if (lights_enabled) {
      digitalWrite(LOW_BEAM_EN, HIGH);
    }
  }
}
```

---

## Option 5: Fog Lights ON/OFF

**Function**: Control auxiliary fog lights (if equipped)

```
OFF      → Fog lights off
ON       → Fog lights on (with headlight)
```

**Circuit**: Simple toggle

**Code**:
```cpp
#define FOG_LIGHT_EN 31  // New output GPIO

bool fog_lights_on = !digitalRead(FOG_LIGHT_PIN);

void control_fog_lights() {
  if (fog_lights_on && rpm > 100) {
    digitalWrite(FOG_LIGHT_EN, HIGH);
  } else {
    digitalWrite(FOG_LIGHT_EN, LOW);
  }
}
```

---

## Option 6: Work/AUX Light ON/OFF

**Function**: Control additional work lights or auxiliary lights

```
OFF      → Aux lights off
ON       → Aux lights on
```

**Circuit**: Simple toggle

**Code**:
```cpp
#define AUX_LIGHT_EN 31

bool aux_lights_on = !digitalRead(AUX_LIGHT_PIN);

void control_aux_lights() {
  digitalWrite(AUX_LIGHT_EN, aux_lights_on ? HIGH : LOW);
}
```

---

## Option 7: Cornering Light

**Function**: Illuminate inside turn when leaning

```
OFF      → Disabled
ON       → When leaning > 30°, illuminate inside turn
```

**Requires**: IMU (roll angle detection)

**Code**:
```cpp
bool cornering_light_enabled = !digitalRead(CORNERING_PIN);

void cornering_light_control() {
  if (cornering_light_enabled && abs(roll_angle) > 30) {
    if (roll_angle > 0) {
      // Leaning right - light right turn
      digitalWrite(RIGHT_TURN_LIGHT_EN, HIGH);
    } else {
      // Leaning left - light left turn
      digitalWrite(LEFT_TURN_LIGHT_EN, HIGH);
    }
  }
}
```

---

## Option 8: Speed-Dependent Light

**Function**: Adjust light brightness based on speed

```
OFF      → Lights off
AUTO     → Brightness increases with speed (anti-glare)
```

**Code**:
```cpp
void speed_dependent_brightness() {
  if (speed < 20) {
    // Low speed - full brightness
    analogWrite(LOW_BEAM_EN, 255);
  } else if (speed < 60) {
    // Medium speed - 80%
    analogWrite(LOW_BEAM_EN, 200);
  } else {
    // High speed - 60% (reduce glare)
    analogWrite(LOW_BEAM_EN, 150);
  }
}
```

---

## Option 9: Light Mode Selector (OFF/PARKING/LOW)

**Function**: Simple 3-position light mode

```
OFF      → All lights off
PARKING  → DRL only
LOW      → Low beam headlight
```

**Circuit** (3-position rotary):
```
         +3.3V
           │
        [10kΩ]
           │
OFF ──── (open) ──┬──[100nF]──→ GPIO 17 (ADC)
           │     │
PARKING ──[820Ω]─┤
           │     │
LOW ──────[2.2kΩ]─┘
           │
          GND
```

---

## Comparison Table

| Option | Complexity | Components | Use Case |
|--------|-----------|-----------|----------|
| **1. Light ON/OFF** | Simple | 1 toggle | Basic control |
| **2. DRL Toggle** | Simple | 1 toggle | Auto DRL enable/disable |
| **3. Brightness** | Medium | 3-position | Adjust intensity |
| **4. Auto Light** | Medium | 1 toggle + sensor | Ambient light detection |
| **5. Fog Lights** | Simple | 1 toggle | If fog lights equipped |
| **6. Work Lights** | Simple | 1 toggle | If work lights equipped |
| **7. Cornering Light** | Advanced | IMU required | Modern motorcycle feature |
| **8. Speed Light** | Advanced | Speed data | Anti-glare feature |
| **9. Light Mode** | Medium | 3-position | Complete light control |

---

## My Recommendation

**For your setup** (left switch = HIGH/LOW beam):

I suggest **Option 1: Light ON/OFF Toggle**

**Reasons**:
- ✅ Simple (just 1 toggle switch)
- ✅ Complements left switch perfectly
- ✅ Minimal components
- ✅ Standard motorcycle behavior
- ✅ Easy to wire and code

**How it works together**:
```
Left Switch:   HIGH/LOW beam selector
Right Switch:  Turn all lights ON/OFF

Example usage:
- Right = OFF: No lights at all
- Right = ON, Left = HIGH: High beam
- Right = ON, Left = LOW: Low beam
```

---

## Or Option 9 (Advanced)

If you want **complete light control** without DRL separately:

**Option 9: 3-Position Light Mode**

```
OFF      → No lights
PARKING  → DRL only (parking lights)
LOW      → Use left switch to pick beam height
```

This gives you full control: OFF / PARKING / LOW or HIGH

---

## What Does Your Motorcycle Currently Have?

To help design the right circuit, tell me:

1. **What's on the right switch currently?** (DRL? Fog lights? Light ON/OFF?)
2. **How many positions?** (2-position toggle, 3-position, etc.)
3. **What behavior do you want?**

Then I'll design the exact circuit and code for your setup! 🏍️

