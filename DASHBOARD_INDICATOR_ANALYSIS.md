# Motorcycle Dashboard Indicator Lights - Ground Switch Analysis

## Critical Design Decision: Active HIGH vs Active LOW

The MOSFET circuit design **completely changes** depending on how dashboard indicator lights work:

```
OPTION 1: Ground Switch (Active LOW)
────────────────────────────────────
12V Battery (+)
    │
[Indicator Light Bulb]
    │
    ├─ To ECU GPIO (ECU pulls to GND to turn on)
    │
    └─ If open: Light OFF
       If grounded: Light ON

OPTION 2: 12V Switch (Active HIGH)
────────────────────────────────────
12V Battery (+)
    │
    ├─ To ECU GPIO (ECU connects to 12V to turn on)
    │
[Indicator Light Bulb]
    │
    └─ GND (Battery -)

    If LOW: Light OFF
    If HIGH (12V): Light ON
```

---

## How to Verify Your Motorcycle Type

### Quick Check #1: Visual Inspection (5 minutes)

1. **Find an indicator light** (check engine, oil pressure, coolant temp, fuel, etc.)
2. **Look at the connector** at the back of the dashboard
3. **Count the wires**:
   - **2 wires** → Likely ground switch (one from light, one from battery)
   - **1 wire** (plus common GND) → Likely 12V switch

### Quick Check #2: Continuity Test (10 minutes)

**You'll need**: Multimeter (continuity tester), no power needed

```
1. Turn OFF engine and all lights
2. Disconnect the indicator light connector
3. Set multimeter to continuity (beep mode)

FOR GROUND SWITCH:
├─ Probe 1 wire: Should beep to GND (battery negative) when grounded
├─ If unplugged: Light is OFF (open circuit)
└─ If grounded: Light is ON (closed to GND)

FOR 12V SWITCH:
├─ Probe 1 wire: Should beep to 12V (battery positive)
├─ If unplugged: Light is OFF (open circuit)
└─ If connected to 12V: Light is ON (closed to 12V)
```

### Quick Check #3: Power Test (15 minutes)

**You'll need**: Multimeter, jumper wires, battery connection

```
1. Locate a dashboard indicator light (e.g., check engine light)
2. With engine OFF, measure voltage at the connector:

FOR GROUND SWITCH:
├─ Voltage = 12V (when light is OFF)
├─ Voltage = 0V (when light turns ON, wire grounded)
├─ Light behavior: Voltage DROPS to GND = Light ON
└─ Control: Pull to GND to illuminate

FOR 12V SWITCH:
├─ Voltage = 0V (when light is OFF)
├─ Voltage = 12V (when light turns ON)
├─ Light behavior: Voltage RISES to 12V = Light ON
└─ Control: Connect to 12V to illuminate
```

---

## MOSFET Schematic for Ground Switch (Active LOW)

### If Dashboard Uses Ground Switch:

```
                12V Battery (+)
                      │
                  ┌───┴───┐
                  │       │
            [Indicator  [Bypass Cap]
             Light]      100µF 12V
                  │
    Ground Switch │ (pulls light to GND)
                  │
    GPIO Output ◄─┤
    (from ESP32)  │
                  │
    ┌─[100Ω]─────┘
    │ Gate Resistor
    │
Drain │ N-Channel MOSFET
    │ (2N7000)
    │
    │ [10kΩ Pull-down to GND]
    │
Source ├─────────────────── GND (Battery -)
    │
 GND ┘


CIRCUIT BEHAVIOR:
─────────────────
GPIO LOW (0V):
├─ Gate = 0V
├─ MOSFET OFF
└─ Light connected to +12V → LIGHT ON ✓

GPIO HIGH (3.3V):
├─ Gate = 3.3V
├─ MOSFET ON (conducts)
├─ MOSFET drain pulled LOW
└─ Light pulled to GND → LIGHT OFF ✗

⚠️ NOTE: Logic is INVERTED!
   GPIO HIGH = Light OFF
   GPIO LOW = Light ON
```

### Code Implementation for Ground Switch:

```cpp
// For ground switch: Must INVERT the logic
void updateGroundSwitchIndicator(MOSFETLight* indicator, bool should_be_on) {
  if (should_be_on) {
    indicator->off();      // GPIO LOW → MOSFET OFF → Light ON
  } else {
    indicator->on();       // GPIO HIGH → MOSFET ON → Light OFF
  }
}

// Or create a wrapper class:
class GroundSwitchIndicator : public ILight {
private:
  MOSFETLight* mosfet;

public:
  void on() override {
    mosfet->off();  // Inverted logic!
  }

  void off() override {
    mosfet->on();   // Inverted logic!
  }

  bool isOn() const override {
    return !mosfet->isOn();  // Inverted!
  }
};
```

---

## MOSFET Schematic for 12V Switch (Active HIGH)

### If Dashboard Uses 12V Switch:

```
                12V Battery (+)
                      │
                  ┌───┴───┐
                  │       │
              [MOSFET   [Bypass Cap]
              Drain]    100µF 12V
                  │
         12V Switch │ (connects light to 12V)
                  │
    ┌─────────────┤
    │             │
    │         ┌───┴────┐
    │         │        │
    │    [Indicator  [1N4007]
    │     Light]  (Flyback diode)
    │         │
    │         │
    └─────────┤
              │
    GPIO High ├─[100Ω]────┐
    (3.3V)   │            │
              │         [MOSFET Gate]
              │      ┌─[10kΩ Pull-down]─┘
              │      │
    Drain ────┴──────┘
              │
    Source ───┴─────────────────── GND (Battery -)


CIRCUIT BEHAVIOR:
─────────────────
GPIO LOW (0V):
├─ Gate = 0V
├─ MOSFET OFF (off state)
├─ No connection to 12V
└─ Light OFF (open circuit) ✓

GPIO HIGH (3.3V):
├─ Gate = 3.3V
├─ MOSFET ON (conducts)
├─ Drain connected to +12V
└─ Light connected to 12V → LIGHT ON ✓

✓ NOTE: Logic is NORMAL (not inverted)
  GPIO HIGH = Light ON
  GPIO LOW = Light OFF
```

### Code Implementation for 12V Switch:

```cpp
// For 12V switch: Normal logic (no inversion needed)
void update12VSwitchIndicator(MOSFETLight* indicator, bool should_be_on) {
  if (should_be_on) {
    indicator->on();   // GPIO HIGH → MOSFET ON → Light ON
  } else {
    indicator->off();  // GPIO LOW → MOSFET OFF → Light OFF
  }
}

// Standard MOSFETLight class works directly
// No wrapper needed!
```

---

## Side-by-Side Comparison

| Aspect | Ground Switch | 12V Switch |
|--------|---------------|-----------|
| **Logic Level** | Active LOW | Active HIGH |
| **Light ON when** | GPIO pulled LOW | GPIO set HIGH |
| **Light OFF when** | GPIO floating/HIGH | GPIO set LOW |
| **MOSFET state (Light ON)** | MOSFET OFF | MOSFET ON |
| **MOSFET state (Light OFF)** | MOSFET ON | MOSFET OFF |
| **Inversion needed** | YES ⚠️ | NO ✓ |
| **Common in** | Older bikes, Japanese bikes | Some European bikes |
| **Dashboard wiring** | Light → GND wire | Light → 12V wire |

---

## How to Check Specific Indicators

### Check Engine / Malfunction Indicator Light (MIL)

```
1. Engine OFF → Light should be OFF
2. Turn key to ON (before starting) → Light should BLINK or stay ON briefly
3. Start engine → Light should turn OFF

Test procedure:
├─ Locate the MIL connector (usually under dashboard)
├─ With engine OFF, measure voltage at connector
├─ Turn key to ON, measure again
├─ Record voltages:
│  - Ground Switch: 12V OFF, 0V ON
│  - 12V Switch: 0V OFF, 12V ON
```

### Oil Pressure Warning Light

```
Procedure:
1. Engine OFF → Light should be OFF
2. Engine RUNNING at idle → Check light status
3. Rev engine to 2000 RPM → Light should turn OFF (pressure increases)

Why?
- Most oil pressure lights are GROUND SWITCHES
- Sender unit connects to GND when pressure is LOW
- Sender unit disconnects (opens) when pressure is HIGH
```

### Fuel Level Indicator

```
Most fuel gauges are VARIABLE voltage (not on/off)
- Empty tank: 0Ω (0V) → Gauge reads E
- Full tank: 90Ω (12V drop across resistor) → Gauge reads F
- NOT a simple ground switch!
- Requires analog input, not digital GPIO
```

---

## Typical Motorcycle Indicator Light Wiring

### Japanese Bikes (Honda, Yamaha, Suzuki)

```
Most common: GROUND SWITCH
────────────────────────────
Typically:
├─ Check engine light: Ground switch
├─ Oil pressure: Ground switch
├─ Coolant temp: Ground switch
├─ Neutral light: Ground switch (usually)
└─ Fuel low: Analog (fuel sender, not digital)

Wiring pattern:
    12V (+) ─ [Indicator Light] ─ [Sender Unit] ─ GND
                                      │
                              (pulls to GND when activated)
```

### European Bikes (BMW, Triumph, Harley)

```
Mixed: BOTH types possible
────────────────────────
Some indicators: 12V switch (newer technology)
Some indicators: Ground switch (older design)

You MUST verify each light individually!
```

### Modern ECU/Dashboard Systems

```
Newer bikes: OFTEN 12V SWITCH
─────────────────────────────
Reason: ECUs prefer driving outputs HIGH (more stable, less noise)
└─ Easier to implement with H-bridge or relay circuits
```

---

## Testing Your Specific Motorcycle

### Step-by-Step Voltage Test

**Equipment needed:**
- Digital multimeter
- Jumper wires (optional)
- Engine key (no need to start)

**Procedure:**

1. **Locate indicator light connector** (e.g., check engine light)
   - Usually plugged into dashboard
   - May need to remove dashboard trim

2. **Set multimeter to DC Voltage (20V range)**

3. **Engine OFF - Baseline:**
   ```
   Probe (+) → Light wire connector
   Probe (-) → Battery GND (or engine block)
   Record voltage: _____ V
   ```

4. **Turn key to ON (don't start):**
   ```
   Record voltage: _____ V
   Observe light: (on/off)
   ```

5. **Interpretation:**
   ```
   IF voltage drops from 12V→0V when light turns on:
   └─ GROUND SWITCH (active LOW)

   IF voltage rises from 0V→12V when light turns on:
   └─ 12V SWITCH (active HIGH)
   ```

### Example Results:

**Ground Switch Result:**
```
Engine OFF: 12V (light OFF)
Key ON: 0V (light ON - pulled to GND)
→ GROUND SWITCH confirmed ✓
```

**12V Switch Result:**
```
Engine OFF: 0V (light OFF)
Key ON: 12V (light ON - connected to 12V)
→ 12V SWITCH confirmed ✓
```

---

## Next Steps

### Once You Know Your Type:

**If GROUND SWITCH (most likely):**
1. ⚠️ Update MOSFETLight driver to support inverted logic
2. Create `GroundSwitchIndicator` wrapper class
3. Update MOSFET schematic to show ground switch circuit
4. Invert control signals in LightControlService

**If 12V SWITCH:**
1. ✓ Current MOSFETLight design works as-is
2. No changes needed
3. MOSFET schematic confirmed correct

---

## Updated MOSFET Schematic (Generic - Your Input)

Currently, the MOSFET_SCHEMATICS.md shows **12V switch design** (load on drain, MOSFET pulls to GND).

Once you verify your motorcycle type, I'll update the schematic with:
1. **Correct circuit for ground vs 12V switches**
2. **Proper MOSFET polarity**
3. **Correct control signal logic**
4. **Code examples for your specific type**

---

## Summary Checklist

- [ ] **Locate dashboard indicator light** (check engine, oil pressure, etc.)
- [ ] **Measure voltage with key OFF**: _____ V
- [ ] **Measure voltage with key ON**: _____ V
- [ ] **Light status (ON/OFF)**: _________
- [ ] **Determine type**:
  - [ ] GROUND SWITCH (12V drops to 0V when ON)
  - [ ] 12V SWITCH (0V rises to 12V when ON)
- [ ] **Report findings to update schematics**

Once you verify this, I can provide the exact MOSFET circuit for your motorcycle!
