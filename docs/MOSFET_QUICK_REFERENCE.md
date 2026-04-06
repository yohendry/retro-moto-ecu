# Direct MOSFET Control - Quick Reference

No relays. Just MOSFETs. Cheaper, faster, simpler.

---

## Circuit 1: 12V Input Reader (All GPIO Inputs)

**Brake switches, wheel sensors, clutch, kickstand - everything that reads 12V**

```
12V Signal Line ──[10kΩ]──┬──→ GPIO (reads ~2.97V)
                          │
                       [3.3kΩ]
                          │
                         GND
```

| Component | Value | Cost |
|-----------|-------|------|
| R1 | 10kΩ | $0.01 |
| R2 | 3.3kΩ | $0.01 |
| C1 | 100nF | $0.05 |
| D1 | 1N4148 | $0.02 |
| **Total** | — | **$0.09** |

---

## Circuit 2: MOSFET Control for Lights (Brake, Turn Signals, Beams, DRL)

**No relay. MOSFET switches light directly. NO DIODE NEEDED (resistive load).**

```
+12V Battery ──[12V Light Bulb]──┐
                                 │
                              Drain
                                 │
                    ┌──[IRLZ44N]──┘
                    │    Drain
                    │      │
                [220Ω]    Source
                    │      │
                  GPIO    GND (Battery negative)
```

| Component | Value | Cost | Purpose |
|-----------|-------|------|---------|
| Q1 | IRLZ44N | $0.80 | MOSFET (switches light) |
| R3 | 220Ω | $0.01 | Gate current limiter |
| R4 | 10kΩ | $0.01 | Gate pull-down |
| — | NO DIODE | — | ✅ NOT needed for lights |
| **Total** | — | **$0.82** | |

**Wiring:**
```
Pin 1 (Gate) ← [220Ω] ← GPIO
Pin 2 (Drain) → [Light] → +12V
Pin 3 (Source) → GND
```

---

## Circuit 3: MOSFET Control for Solenoids (Starter, Fuel Pump, Injectors)

**Inductive load = MOSFET + 1N4007 FLYBACK DIODE REQUIRED**

```
+12V Battery ──[Solenoid Coil]──┬──[1N4007 Cathode]
                                │
                             Drain
                                │
                   ┌──[IRLZ44N]──┘
                   │
               [220Ω Gate R]
                   │
                 GPIO
```

| Component | Value | Cost | Purpose |
|-----------|-------|------|---------|
| Q1 | IRLZ44N | $0.80 | MOSFET (switches solenoid) |
| D2 | 1N4007 | $0.05 | **CRITICAL** - flyback protection |
| R3 | 220Ω | $0.01 | Gate current limiter |
| R4 | 10kΩ | $0.01 | Gate pull-down |
| **Total** | — | **$0.87** | |

**Wiring:**
```
Pin 1 (Gate) ← [220Ω] ← GPIO
Pin 2 (Drain) → [Solenoid] → +12V
    ↓
[1N4007 Anode] (goes back to +12V through diode cathode)
Pin 3 (Source) → GND
```

**Why the diode?**
- When MOSFET turns OFF, solenoid releases stored energy
- Without diode: voltage spike reaches 100V+ → **MOSFET destroyed**
- With diode: voltage clamped to 12.7V → **MOSFET safe**

---

## Your Motorcycle Wiring (Simplified)

```
12V Battery (+) ─────────────┬──[All 12V Accessories]──────┐
                             │                             │
                    Drain pins of all MOSFETs              │
                    (Q1, Q2, Q3... for each output)        │
                             │                             │
                        [IRLZ44N MOSFETs]                  │
                             │                             │
                         Gate pins                         │
                             │                             │
                [220Ω resistors]                          │
                             │                             │
                        ESP32 GPIOs                        │
                        (25, 26, 27, 30,                  │
                         43, 44, 2, 13, 14, 12)           │
                                                          │
12V Battery (-) ───────────────────────────────────────────┘
(Same as ESP32 GND)
```

---

## Code Example (All Outputs Same)

```cpp
// Turn on brake light
digitalWrite(44, HIGH);   // GPIO 44 → MOSFET gate HIGH → Light ON

// Turn off brake light
digitalWrite(44, LOW);    // GPIO 44 → MOSFET gate LOW → Light OFF

// PWM brightness control
analogWrite(44, 128);     // 50% brightness
analogWrite(44, 255);     // Full brightness
```

---

## Component Specification: IRLZ44N MOSFET

**Why this one?**
- Logic-level gate (works with 3.3V GPIO) ✅
- High current rating (150A - overkill, but safe margin)
- Low on-resistance (50mΩ - minimal heat)
- Automotive-grade ✅
- Cheap (~$0.80 each)
- Available in TO-220 package (easy to solder)

**Pin Configuration (TO-220):**
```
    ┌─────┐
  1 │Gate │
  2 │Drain│
    ├─────┤
  3 │Source│  (Metal case = Gate, NOT connected)
    └─────┘
```

---

## Complete Wiring Checklist

✅ **For each 12V input circuit:**
- [ ] 10kΩ from sensor to GPIO
- [ ] 3.3kΩ from GPIO to GND
- [ ] 100nF cap from GPIO to GND
- [ ] 1N4148 protection diode (optional)

✅ **For each LIGHT output circuit:**
- [ ] IRLZ44N MOSFET
- [ ] 220Ω gate resistor
- [ ] 10kΩ gate pull-down
- [ ] Light bulb between drain and +12V
- [ ] Source to GND
- [ ] ~~1N4007~~ (NOT needed for lights)

✅ **For each SOLENOID output circuit:**
- [ ] IRLZ44N MOSFET
- [ ] 220Ω gate resistor
- [ ] 10kΩ gate pull-down
- [ ] **1N4007 flyback diode** (REQUIRED!)
- [ ] Solenoid coil between drain and +12V
- [ ] Source to GND

✅ **Critical for everything:**
- [ ] **Same GND reference**: Battery (-) = ESP32 GND
- [ ] Short gate resistor traces
- [ ] Short diode traces (for solenoids)

---

## Cost Breakdown (Typical Motorcycle)

| Circuit | Qty | Cost Each | Total |
|---------|-----|-----------|-------|
| 12V Inputs | 4 | $0.09 | $0.36 |
| Light Outputs | 6 | $0.82 | $4.92 |
| Solenoid Outputs | 1 | $0.87 | $0.87 |
| **TOTAL** | — | — | **$6.15** |

**Compare to relay design:**
- 1 relay per circuit = $5-10 each
- 7 relays = $35-70
- Plus relay drivers, harnesses, etc.

**Your design saves $30-65 and is faster/more reliable!**

---

## Common Mistakes

❌ **Using 1N4007 diode on a light circuit** - Not needed, wastes money
❌ **Forgetting 1N4007 diode on solenoid** - Destroys MOSFET instantly
❌ **Wrong gate resistor value** - Use 220Ω, not 10k or 100
❌ **Forgetting common GND** - Everything must reference same GND
❌ **Using wrong MOSFET** - Must be logic-level (3.3V gate), not power-level
❌ **Gate resistor too far from gate** - Causes noise/ringing

---

## Testing

1. **Multimeter test**: Gate voltage should swing 0V-3.3V
2. **Load test**: Verify light turns on/off or solenoid clicks
3. **Inrush test**: No voltage spikes on multimeter (oscilloscope preferred)
4. **Heat test**: MOSFET should be warm, not hot (unless driving >10A)

---

**Ready to order parts? You need:**
- [ ] 6× IRLZ44N MOSFET
- [ ] 10× 220Ω 1/4W resistors
- [ ] 16× 10kΩ 1/4W resistors
- [ ] 4× 3.3kΩ 1/4W resistors
- [ ] 1× 1N4007 diode (for solenoid)
- [ ] 4× 1N4148 diode (protection)
- [ ] 4× 100nF capacitor

**Total cost: <$15 for all components**
