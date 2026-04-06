# 12V ↔ 3.3V Interface Circuits

Complete circuits for reading 12V signals and driving 12V accessories from ESP32 GPIO (3.3V logic).

---

## Part 1: 12V Input Reader (GPIO Input Protection)

**Purpose**: Read 12V motorcycle signals (brake switches, wheel sensors, etc.) safely on 3.3V GPIO pins.

### Voltage Divider Method (Recommended for switches)

**Best for**: Brake switches, high-impedance sensors, kickstand switches

```
12V Battery ────────┬────────────────────┐
                    │                    │
                  [R1: 10kΩ]           (External 12V source)
                    │
    ┌───────────────┼─────────────────┐
    │               │                 │
   GND            GPIO (3.3V)      [Switch or Sensor]
    │               │                 │
    │             [R2: 3.3kΩ]         │
    │               │                 │
    └───────────────┼────────[D1: 1N4148]──┘
                    │
                   GND
```

### Component List

| Component | Value | Qty | Purpose |
|-----------|-------|-----|---------|
| R1 | 10kΩ 1/4W | 1 | High-side resistor (voltage divider) |
| R2 | 3.3kΩ 1/4W | 1 | Low-side resistor (voltage divider) |
| D1 | 1N4148 | 1 | Reverse polarity protection |
| C1 | 100nF ceramic | 1 | Noise filtering capacitor |

### Voltage Calculation

**Voltage divider formula:**
```
V_gpio = 12V × R2 / (R1 + R2)
V_gpio = 12V × 3.3k / (10k + 3.3k)
V_gpio = 12V × 3.3 / 13.3
V_gpio ≈ 2.97V  ✅ (Safe for 3.3V GPIO, with margin)
```

### Wiring Steps

1. **High-side resistor (R1)**:
   - One end to 12V Battery (+)
   - Other end to GPIO junction

2. **Low-side resistor (R2)**:
   - One end from GPIO junction
   - Other end to GND

3. **Protection diode (D1)**:
   - Cathode (stripe) to GPIO junction
   - Anode to external sensor line
   - Prevents reverse polarity damage

4. **Filter capacitor (C1)**:
   - Between GPIO junction and GND
   - Smooths transients from switch noise

5. **GPIO Connection**:
   - Connect to ESP32 GPIO pin
   - Configure as INPUT_PULLUP in code

### GPIO Code Example

```cpp
#define BRAKE_SENSOR_INPUT 22

void setup() {
  pinMode(BRAKE_SENSOR_INPUT, INPUT_PULLUP);
  // Pin reads LOW when brake is active (12V present)
}

void loop() {
  bool brake_active = !digitalRead(BRAKE_SENSOR_INPUT);
  // brake_active = true when 12V applied to sensor line
}
```

### Logic Table

| Input State | GPIO Reading | Brake Status |
|-------------|--------------|--------------|
| Switch OPEN (no signal) | HIGH (3.3V) | Not active |
| Switch CLOSED (12V) | LOW (2.97V) | Active |

---

## Part 2: 3.3V to 12V Output Driver (GPIO Output Control)

**Purpose**: Drive 12V accessories (lights, solenoids, relays) from 3.3V GPIO pins.

### MOSFET Driver Method (Recommended for lights/solenoids)

**Best for**: Brake lights, turn signals, starter relay, solenoid valves

```
+12V Battery ─────[Accessory/Relay Coil]─────┐
                                              │
                                    [D2: 1N4007]
                                              │
                                          Drain
                                              │
                            ┌─────[MOSFET Gate]─────┐
                            │                       │
                         10kΩ Pull-down         GPIO (from ESP32)
                            │                       │
                           GND                    [R3: 220Ω]
                            │
                           GND
```

### Component List

| Component | Value | Qty | Purpose |
|-----------|-------|-----|---------|
| Q1 | IRLZ44N (N-channel MOSFET) | 1 | Switches 12V load |
| D2 | 1N4007 | 1 | Flyback diode (inductive load protection) |
| R3 | 220Ω - 1kΩ | 1 | Gate current limiting resistor |
| R4 | 10kΩ | 1 | Gate pull-down (optional, ensures off-state) |

### MOSFET Specifications

**IRLZ44N** (recommended for 12V automotive):
- Logic-level gate (3.3V compatible)
- 150A max drain current (overkill for any accessory)
- 50mΩ on-resistance (very low power loss)
- TO-220 package (easy to solder)
- Cost: ~$0.50-1.00 each

### Flyback Diode Explanation

**Why 1N4007 is critical:**
- Inductive loads (relay coils, solenoids) store energy when powered
- When MOSFET turns off, coil releases energy as voltage spike
- Spike can reach 100V+ and destroy MOSFET
- Diode clamps spike to ~0.7V above 12V supply

```
When MOSFET OFF:
Coil energy flows: Coil → Diode anode → +12V → back to coil cathode
Voltage clamped to: 12V + 0.7V = 12.7V (safe)
```

### Wiring Steps

1. **MOSFET Gate Circuit**:
   - ESP32 GPIO → [220Ω resistor] → Gate pin (1)
   - Gate pull-down: Connect 10kΩ from Gate to GND (optional but recommended)

2. **MOSFET Drain (output)**:
   - Connect to 12V accessory/relay coil

3. **MOSFET Source (common)**:
   - Connect to Battery GND (same as ESP32 GND)

4. **Flyback Diode (D2)**:
   - **Critical for coil loads only** (relays, solenoids)
   - Cathode (stripe) to +12V
   - Anode to accessory pin (opposite side of coil)

   ```
   +12V ─────[Coil]─────[D2 Anode]
                        D2 Cathode
                             │
                           +12V
   ```

5. **Ground Reference**:
   - Battery GND = ESP32 GND (must be common reference)

### GPIO Code Example

```cpp
#define BRAKE_LIGHT_EN 44

void setup() {
  pinMode(BRAKE_LIGHT_EN, OUTPUT);
  digitalWrite(BRAKE_LIGHT_EN, LOW);  // Start with light off
}

void loop() {
  if (brake_active) {
    digitalWrite(BRAKE_LIGHT_EN, HIGH);   // Turn on brake light
  } else {
    digitalWrite(BRAKE_LIGHT_EN, LOW);    // Turn off brake light
  }
  delay(100);
}
```

### Logic Table

| GPIO Level | MOSFET State | Accessory |
|------------|--------------|-----------|
| LOW (0V) | OFF | **Not powered** |
| HIGH (3.3V) | ON | **Powered (12V flows)** |

---

## Part 3: Complete Brake System Integration

### Full Schematic (Input + Output)

```
FRONT BRAKE SWITCH (12V)           REAR BRAKE SWITCH (12V)
         │                                  │
    [10k-3.3k]                         [10k-3.3k]
         │                                  │
    ┌────┴─────────────────────────────────┴────┐
    │                                            │
    │        ╔═══════════════════╗               │
    │        ║  ESP32-S3 GPIO    ║               │
    │        ║    PIN 22         ║               │
    │        ║  (Input OR gate)  ║               │
    │        ╚═════════╤═════════╝               │
    │                  │                         │
    │                  ├──→ Brake detection logic
    │                  │                         │
    │        ╔═════════╤═════════╗               │
    │        ║  ESP32-S3 GPIO    ║               │
    │        ║    PIN 44         ║               │
    │        ║  (Output driver)  ║               │
    │        ╚═╤═════════════╤═══╝               │
    │          │             │                   │
    │       [220Ω]      [10kΩ]                   │
    │          │             │                   │
    │          └─ Gate ─→ [IRLZ44N MOSFET]       │
    │                        │ Drain              │
    │                        │                    │
    │                   [Brake Light Relay Coil] │
    │                        │                    │
    │                    [1N4007 Flyback]         │
    │                        │                    │
    └────────────────────────┴────────────────────┘
                             │
                           +12V
                             │
                            GND (Battery negative)
```

### PCB Layout Tips

1. **Keep traces short**:
   - Gate resistor as close as possible to MOSFET
   - Diode as close as possible to coil

2. **Ground plane**:
   - Single point connection for all GND signals
   - 12V battery negative = ESP32 GND

3. **Keep MOSFET and diode near coil**:
   - Minimizes loop area
   - Reduces EMI/noise radiation

4. **Filter capacitors**:
   - 100µF electrolytic across 12V rail (bulk storage)
   - 100nF ceramic near MOSFET (high-frequency bypass)

---

## Part 4: Bill of Materials (Complete Interface)

### Input Circuits (per sensor)

| Qty | Reference | Part | Value | Cost |
|-----|-----------|------|-------|------|
| 1 | R1 | 1/4W Resistor | 10kΩ | $0.01 |
| 1 | R2 | 1/4W Resistor | 3.3kΩ | $0.01 |
| 1 | D1 | Diode | 1N4148 | $0.02 |
| 1 | C1 | Ceramic Cap | 100nF | $0.05 |
| — | — | **Per sensor total** | — | **$0.09** |

### Output Circuits (per accessory)

| Qty | Reference | Part | Value | Cost |
|-----|-----------|------|-------|------|
| 1 | Q1 | MOSFET | IRLZ44N | $0.80 |
| 1 | D2 | Diode | 1N4007 | $0.05 |
| 1 | R3 | 1/4W Resistor | 220Ω-1kΩ | $0.01 |
| 1 | R4 | 1/4W Resistor | 10kΩ | $0.01 |
| — | — | **Per output total** | — | **$0.87** |

**Total for full system** (2 inputs, 3 outputs): ~$3-5

---

## Part 5: Alternative Approaches

### Option A: Optoisolator (Galvanic Isolation)

**Use when**: You need complete electrical isolation (high EMI environment)

```
12V Signal ──[Current-limiting R]──→ [Optoisolator LED] ──┐
                                                           │
            GND ←──────────────────────────────────────────┘

                                  [Optoisolator Photodetector]
                                        │
                                   ESP32 GPIO
```

**Pros**:
- Complete isolation (no ground loop noise)
- Immune to 12V system noise

**Cons**:
- Slower response time
- More expensive (~$0.50-2.00)
- Overkill for most motorcycle applications

---

### Option B: Zener Diode Clamp (Simple Protection)

**Use when**: You want minimal components for input protection

```
12V Signal ──[10k R]──┬──→ GPIO
                      │
                  [10k to GND]
                      │
                  [5.1V Zener to GND]
```

**Pros**:
- Very few components
- Cheap
- Good noise immunity

**Cons**:
- Less precise voltage levels
- Higher power consumption

---

## Testing Checklist

- [ ] Measure GPIO voltage with multimeter (should be ~2.97V for 12V input)
- [ ] Verify 12V accessory turns on when GPIO goes HIGH
- [ ] Verify 12V accessory turns off when GPIO goes LOW
- [ ] Check for voltage spikes with oscilloscope (optional)
- [ ] Verify no damage with rapid on/off cycling (1Hz for 1 minute)
- [ ] Test with actual motorcycle 12V battery (not lab supply)

---

## Common Mistakes to Avoid

❌ **Don't forget the flyback diode** on inductive loads (relay coils, solenoids)
❌ **Don't use pullup resistors on 12V input** (use voltage divider instead)
❌ **Don't skip the gate resistor** (limits gate current, prevents ringing)
❌ **Don't forget common GND** between 12V battery and ESP32
❌ **Don't exceed GPIO input rating** (3.6V absolute max on ESP32)

---

## References

- IRLZ44N Datasheet: Logic-level MOSFET for 12V switching
- 1N4007: Standard rectifier diode for flyback protection
- 1N4148: Fast switching diode for logic circuits
- ESP32-S3 Datasheet: GPIO ratings and electrical characteristics
