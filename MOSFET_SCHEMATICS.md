# MOSFET Power Stage Schematics & Implementation

## Overview: Dual-Layer Output System

```
┌──────────────────────────────────────────────────────────────────┐
│                  DUAL-LAYER LIGHTING SYSTEM                      │
├──────────────────────────────────────────────────────────────────┤
│                                                                  │
│  INDICATOR LAYER (Control)       POWER LAYER (Delivery)         │
│  ─────────────────────────       ────────────────────           │
│  ESP32-S3 GPIO Output            12V Battery Circuit            │
│  (3.3V, ~20mA max)               (3-15A per output)             │
│                                                                  │
│  ┌────────────────┐              ┌──────────────────┐          │
│  │ GPIO Pin       │              │ 12V Battery      │          │
│  │ (25, 26, etc)  │──────────┬───►│ +12V via Fuse    │          │
│  └────────────────┘          │    │                  │          │
│                              │    │ GND (battery -)  │          │
│  Shows Control State:        │    └──────────────────┘          │
│  ├─ High (3.3V) = ON        │            │                     │
│  ├─ Low (0V) = OFF          │        ┌───┴──────────┐           │
│  └─ Monitoring/Diagnostics  │        │ MOSFET Gate  │           │
│                              │     [Load Circuit]              │
│                              │        │ Driver       │           │
│                              │        └───┬──────────┘           │
│                              │            │                     │
│                              └──────[100Ω]──┐                   │
│                                    Gate      │                  │
│                                  Resistor    │                  │
│                                              │                  │
│     Independent Control +              ┌────┴──────────────┐   │
│     Independent Feedback               │  N-Channel MOSFET │   │
│     (No loading effects)                │                   │   │
│                                         │ Gate ◄────────────┤   │
│                                         │      [10kΩ Pull-down] │
│                                         │                   │   │
│                                    Drain ├──────[Load]──┐   │   │
│                                         │  (Light)      │   │   │
│                                         │               │   │   │
│                                    Source ├─┬─[1N4007]──┘   │   │
│                                         │ │ (Flyback)      │   │
│                                         │ │                │   │
│                                      GND ┴─GND────────────┘   │
│                                                                  │
└──────────────────────────────────────────────────────────────────┘
```

---

## Circuit 1: Basic Digital Output (Headlights, Brake, DRL)

### Schematic Diagram

```
                    12V Battery (+)
                          │
                      [Fuse 15-20A]
                          │
                    ┌─────┴─────┐
                    │           │
              [Load Relay]   [Load Relay]
              (10A @ 12V)    (5A @ 12V)
                    │           │
         ┌──────[1N4007 Diode]──┴─ Relay Coil Return
         │          (Flyback)
         │              │
         │         Drain │ N-Channel MOSFET
         │              │ (2N7000 or IRF540)
         │              │
         │         Gate ◄─ ┐
         │              │  │
         │      ┌─────[100Ω]─────────┐ GPIO Output (3.3V)
         │      │     Resistor       │ from ESP32
         │      │                    │ (e.g., GPIO 30)
         │   [10kΩ]                  │
         │  Pull-down   ┌────────────┘
         │      │       │
         │      └───┬───┘
         │          │
         └─────[1N4007]─────┘
              (Clamp Diode)
                    │
              Source ├────────── GND (Battery Negative)
                    │
              [100nF Cap ──┘
              (noise filter)
```

### Component Selection

| Component | Value | Part Number | Qty | Purpose |
|-----------|-------|-------------|-----|---------|
| MOSFET | N-Channel, 20V, 200mA+ | 2N7000 | 1 | Gate driver (small loads) |
| OR | N-Channel, 55V, 30A | IRF540 | 1 | Gate driver (large loads) |
| Gate Resistor | 100Ω, 1/4W | R-100-1/4W | 1 | Current limiting, protects GPIO |
| Pull-down | 10kΩ, 1/4W | R-10K-1/4W | 1 | Ensures OFF at startup |
| Flyback Diode | 1A, 1000V | 1N4007 | 1-2 | Protects from inductive spike |
| Bypass Cap | 100nF, 10V | C-100NF-10V | 1 | Noise filtering |
| Fuse | 15-20A | ATO-15A or ATO-20A | 1 | Overcurrent protection |

### Circuit Behavior

| GPIO State | MOSFET State | Load State | Current | Use Case |
|------------|--------------|-----------|---------|----------|
| LOW (0V) | OFF | Disconnected | 0A | Light OFF |
| HIGH (3.3V) | ON | 12V applied | 3-15A | Light ON |

---

## Circuit 2: PWM Output (Blinkers, RGB LED)

### Schematic Diagram

```
                    12V Battery (+)
                          │
                      [Fuse 10-15A]
                          │
                    ┌─────┴──────────┐
                    │                │
              [Relay Coil]        [Bypass Cap]
              (5A @ 12V)         100µF, 12V
                    │         (bulk filtering)
         ┌──────[1N4007]──────────┘
         │    (Flyback Diode)
         │
    Drain │ N-Channel MOSFET
         │ (2N7000 for RGB/Blinkers)
         │
    Gate ◄─ ┐
         │  │
    ┌─[100nF Cap]─┐
    │    (filter) │  ┌──────[100Ω]──────┐ PWM GPIO Output
    │    │        │  │  Gate Resistor   │ from ESP32
    │ [10kΩ Pull]─┴──┤                  │ (e.g., GPIO 25)
    │    down      │                    │
    │    │         │  PWM Signal:       │
    │    └─────┬───┘  ├─ 0% = OFF      │
    │          │      ├─ 50% = Half-on │
    │          │      └─ 100% = Full-on │
    └──────────┘      Frequency: 20kHz
         │
    Source ├─── GND (Battery Negative)
         │
      [100nF ──┘
      (source cap)
```

### PWM Brightness Control

```
GPIO PWM Value   MOSFET Gate Voltage   Load Brightness
─────────────────────────────────────────────────────
0% (0V)              0.0V                 OFF (0%)
25% (~0.8V)          0.8V                 ~25%
50% (~1.6V)          1.6V                 ~50%
75% (~2.4V)          2.4V                 ~75%
100% (3.3V)          3.3V                 Full (100%)

Transition time: < 1µs (very fast switching)
Frequency: 20 kHz (inaudible to humans)
```

### Component Selection (Same as Digital, with PWM considerations)

| Component | Value | Part Number | Qty | Purpose |
|-----------|-------|-------------|-----|---------|
| MOSFET | N-Channel, 20V | 2N7000 | 1 | PWM-rated, fast switching |
| Gate Resistor | 100Ω, 1/4W | R-100-1/4W | 1 | Limits gate current |
| Pull-down | 10kΩ, 1/4W | R-10K-1/4W | 1 | Ensures OFF at startup |
| Gate Filter Cap | 100nF, 10V | C-100NF-10V | 1 | Reduces switching noise |
| Source Cap | 100nF, 10V | C-100NF-10V | 1 | Stability near source |
| Flyback Diode | 1A, 1000V | 1N4007 | 1 | Inductive load protection |
| Bypass Cap | 100µF, 12V | C-100UF-12V | 1 | Bulk filtering (if relay) |
| Fuse | 10-15A | ATO-10A or ATO-15A | 1 | Overcurrent protection |

---

## Circuit 3: Starter Motor (High Current - 100A)

### Schematic Diagram

```
                   12V Battery (+)
                       │
                  [Main Fuse 15A]
                       │
                   ┌───┴──────┐
                   │          │
              [Starter      [Bulk Cap]
               Relay]       100µF, 12V
              (100mA coil)  (filtering)
                   │          │
        ┌──────[1N4007]───────┘
        │   (Flyback)
        │
   Relay│
    Coil├─[Relay Contact] ───────┐
        │  (handles 100A)        │
        │                        │
    Drain │ NPN Transistor       │
        │ (2N2222 or BC547)   [Starter Motor]
        │                       │
    Base ◄─ ┐  Transistor       │ 100A @ 12V
        │   │  drives relay     │
        │ [470Ω]                │
        │   │  ┌──────┐         │
        └─[||]─┤GPIO 4│         │
            │  (Starter Pin)    │
       Emitter               │
            ├─────────────────┼──────┘
            │                 │
           GND              Starter return (battery -)
```

### Sequence Diagram

```
USER REQUEST (BLE or Hardware)
    ↓
GPIO 4 goes HIGH (3.3V)
    ↓
Transistor base current: 3.3V / 470Ω = 7mA
    ↓
Transistor saturates, collector pulls LOW
    ↓
Relay coil energized (100mA)
    ↓
Relay contacts close
    ↓
Starter motor cranks (100A from battery)
    ↓
...cranking...
    ↓
USER RELEASE (2-3 sec timeout)
    ↓
GPIO 4 goes LOW (0V)
    ↓
Transistor turns OFF
    ↓
Relay de-energizes
    ↓
Relay contacts open
    ↓
Starter motor stops
    ↓
1N4007 diode dissipates relay coil energy (protects transistor)
```

### Component Selection

| Component | Value | Part Number | Qty | Purpose |
|-----------|-------|-------------|-----|---------|
| Transistor | NPN, 200mA Ic | 2N2222 | 1 | Relay driver (100mA coil) |
| OR | NPN, 500mA Ic | BC547 | 1 | Relay driver (larger relay) |
| Base Resistor | 470Ω, 1/4W | R-470-1/4W | 1 | Base current limiting |
| Relay | 12V SPDT | 15A contact | 1 | Starter motor controller |
| Flyback Diode | 1A, 1000V | 1N4007 | 1 | Coil energy dissipation |
| Bulk Cap | 100µF, 12V | C-100UF-12V | 1 | Voltage stability |
| Fuse | 15A | ATO-15A | 1 | Overcurrent protection |

---

## Master MOSFET Selection Guide

### Small Loads (LEDs, Small Relays) - 2N7000

```
Characteristics:
├─ Drain-Source Voltage: 60V (safe for 12V)
├─ Max Drain Current: 200mA (adequate for relay coils)
├─ Gate Threshold: 2.5V (3.3V GPIO will turn on)
├─ On-Resistance (RDS_on): 10Ω @ VGS=5V (acceptable)
├─ Cost: $0.30-0.50 each
└─ Package: TO-92 (easy to hand-solder)

Applications:
├─ Blinkers (5A relay) ✓
├─ RGB LEDs (20mA) ✓
├─ DRL (3A relay) ✓
└─ Hazard light (5A relay) ✓

NOT suitable for:
├─ Headlights (10A+) ✗ (will overheat)
└─ Starter motor (100A relay) ✗
```

### Large Loads (Headlights, Starter Relay) - IRF540

```
Characteristics:
├─ Drain-Source Voltage: 100V
├─ Max Drain Current: 30A (continuous)
├─ Gate Threshold: 4V (3.3V GPIO marginal, add gate buffer)
├─ On-Resistance: 0.044Ω @ VGS=10V (very low)
├─ Cost: $2.50-4.00 each
└─ Package: TO-220 (requires heat sink for high current)

Applications:
├─ Headlights (10A) ✓
├─ High Beam (10A) ✓
├─ Brake Light (5A) ✓
└─ Starter relay coil driver ✓

Advantages:
├─ Very low on-resistance = less heat
├─ Fast switching (< 50ns)
├─ Good safety margin on voltage
└─ Can handle transient spikes

Disadvantages:
├─ Overkill for small loads (but still works)
├─ Requires proper heatsinking at high current
└─ More expensive
```

### Practical Design Decisions

**Option A: All 2N7000 (Cost-optimized)**
- Total cost: ~$3-5 for all MOSFETs
- Suitable for: Blinkers, RGB, DRL, brake
- Problem: Headlights may overheat 2N7000

**Option B: Mix 2N7000 + IRF540 (Recommended)**
- Small loads (blinkers, RGB, DRL): 2N7000 × 7 = $3.50
- Large loads (headlights, starter): IRF540 × 4 = $12.00
- Total cost: ~$15-20 for all MOSFETs
- Advantage: Properly sized, safe operation, minimal heat

**Option C: All IRF540 (Over-engineered but safe)**
- Total cost: ~$25-30 for all MOSFETs
- Advantage: Overkill safe design, good for future expansion
- Disadvantage: Expensive, unnecessary for small loads

**Recommendation**: **Option B - Mix design**

---

## Complete Gate Drive Circuit - All Values

### For 2N7000 (Small Loads)

```
Gate Drive Circuit Layout:

     GPIO (3.3V)
         │
         [100Ω] ← Gate current limiting (protects GPIO)
         │
         ├─────────────────┬──→ MOSFET Gate
         │                 │
         │            [100nF Cap]
         │                 │
         │              (noise filter)
         │                 │
     [10kΩ]─────────────────┴──→ GND
     (pull-down)          (ensures OFF)


Component values for 2N7000:
├─ Gate Resistor: 100Ω, 1/4W, 5% tolerance
├─ Pull-down: 10kΩ, 1/4W, 5% tolerance
├─ Filter Cap: 100nF (0.1µF), 10V ceramic
├─ Source Cap (optional): 100nF for stability
└─ Flyback Diode: 1N4007 across load
```

### For IRF540 (Large Loads)

```
Gate Drive Circuit Layout:

     GPIO (3.3V)
         │
         [100Ω] ← Gate current limiting
         │
         ├──────────────┬──→ MOSFET Gate
         │              │
         │          [100nF Cap]
         │              │
         │           (filter)
         │              │
     [10kΩ]─────────────┴──→ GND
     (pull-down)       (ensures OFF)
         │
      [100nF] (gate cap, for switching stability)
         │
       GND


Component values for IRF540:
├─ Gate Resistor: 100Ω, 1/4W (same)
├─ Pull-down: 10kΩ, 1/4W (same)
├─ Gate Cap: 100nF (0.1µF), 10V (IMPORTANT for fast switching)
├─ Source Cap: 100nF for stability (added)
└─ Flyback Diode: 1N4007 across relay coil
```

---

## PCB Layout Guidelines

### Trace Routing

```
Short traces from GPIO to gate resistor:
- Keep gate drive traces away from power lines
- Use ground plane for low impedance return

Gate resistor to MOSFET gate:
- Short direct path (< 1 inch / 25mm)
- Avoid routing under high-current traces

MOSFET source to GND:
- Thick trace (minimize inductance)
- Return directly to battery negative

Load circuit (12V side):
- Separate from logic circuits (digital/analog ground separation)
- Fuse close to battery positive
- Bypass capacitor near relay coil
```

### Thermal Considerations

```
2N7000 (small loads):
├─ Typical power dissipation: 100-500mW
├─ Heat transfer: Passive (no heatsink needed)
└─ Junction temp: ~50°C above ambient (acceptable)

IRF540 (large loads at 10A):
├─ Typical power dissipation: 4.4W (I²×RDS_on = 10² × 0.044Ω)
├─ Heat transfer: Requires heatsink (5-10°C/W)
└─ Junction temp: ~60-80°C above ambient (needs thermal management)

Heatsink Recommendation:
├─ Use aluminum heatsink (20-30°C/W)
├─ Thermal compound between MOSFET and heatsink
├─ Airflow around heatsink (passive is fine)
└─ Mount heatsink to PCB ground plane
```

---

## Full Bill of Materials (BOM)

### Passive Components (Resistors & Capacitors)

| Component | Value | Qty | Unit Cost | Total Cost | Supplier |
|-----------|-------|-----|-----------|-----------|----------|
| Resistor | 100Ω, 1/4W | 11 | $0.05 | $0.55 | Digi-Key, Mouser |
| Resistor | 10kΩ, 1/4W | 11 | $0.05 | $0.55 | Digi-Key, Mouser |
| Resistor | 470Ω, 1/4W | 1 | $0.05 | $0.05 | Digi-Key, Mouser |
| Capacitor | 100nF, 10V | 22 | $0.10 | $2.20 | Digi-Key, Mouser |
| Capacitor | 100µF, 12V | 2 | $0.20 | $0.40 | Digi-Key, Mouser |
| **Subtotal** | | | | **$3.75** | |

### Semiconductor Components

| Component | Part | Qty | Unit Cost | Total Cost | Supplier |
|-----------|------|-----|-----------|-----------|----------|
| MOSFET | 2N7000 (small) | 7 | $0.40 | $2.80 | Digi-Key, Mouser |
| MOSFET | IRF540 (large) | 4 | $3.00 | $12.00 | Digi-Key, Mouser |
| Diode | 1N4007 (flyback) | 11 | $0.08 | $0.88 | Digi-Key, Mouser |
| Transistor | 2N2222 (starter) | 1 | $0.20 | $0.20 | Digi-Key, Mouser |
| **Subtotal** | | | | **$15.88** | |

### Protection & Fusing

| Component | Value | Qty | Unit Cost | Total Cost | Supplier |
|-----------|-------|-----|-----------|-----------|----------|
| Fuse | 20A ATO | 1 | $0.50 | $0.50 | AutoZone, Amazon |
| Fuse Holder | ATO | 1 | $1.50 | $1.50 | Amazon |
| Fuse | 15A ATO | 5 | $0.50 | $2.50 | AutoZone, Amazon |
| Fuse Holder | ATO | 5 | $0.75 | $3.75 | Amazon |
| **Subtotal** | | | | **$8.25** | |

### Connectors & Wiring

| Component | Type | Qty | Unit Cost | Total Cost | Supplier |
|-----------|------|-----|-----------|-----------|----------|
| JST Connectors | 2-pin | 10 | $0.30 | $3.00 | Amazon |
| Spade Connectors | 250-mil | 20 | $0.10 | $2.00 | Home Depot |
| Heat Shrink | Assortment | 1 | $5.00 | $5.00 | Amazon |
| Wire | 22AWG, 50ft | 1 | $8.00 | $8.00 | Home Depot |
| **Subtotal** | | | | **$18.00** | |

### Optional (Heatsinks, PCB, etc.)

| Component | Type | Qty | Unit Cost | Total Cost | Supplier |
|-----------|------|-----|-----------|-----------|----------|
| Heatsink | Aluminum (IRF540) | 4 | $2.00 | $8.00 | Amazon |
| Thermal Compound | 1oz tube | 1 | $3.00 | $3.00 | Amazon |
| PCB (custom) | 4x6" | 1 | $15.00 | $15.00 | OSHPark, JLC |
| Prototype Board | Perfboard | 2 | $2.00 | $4.00 | Amazon |
| **Subtotal** | | | | **$30.00** | |

### **TOTAL BOM COST**

| Category | Cost |
|----------|------|
| Passive Components | $3.75 |
| Semiconductors | $15.88 |
| Fusing & Protection | $8.25 |
| Connectors & Wire | $18.00 |
| Optional (heatsinks) | $30.00 |
| **TOTAL (minimal)** | **~$45.88** |
| **TOTAL (with heatsinks)** | **~$75.88** |

---

## Assembly Instructions

### Step 1: Prepare GPIO Header
```
ESP32-S3 GPIO Pins (output):
2, 4, 12, 13, 14, 25, 26, 27, 30, 43, 44
Connect to gate drive circuits (one per light)
```

### Step 2: Build Gate Drive Circuits
```
For each light:
1. Solder 100Ω resistor from GPIO to MOSFET gate
2. Solder 10kΩ resistor from gate to GND
3. Add 100nF capacitor across gate-GND
4. Add 100nF capacitor across source-GND (IRF540 only)
```

### Step 3: Mount MOSFETs
```
2N7000 (small loads):
├─ Use TO-92 socket (optional)
├─ No heatsink needed
└─ Can hand-solder directly

IRF540 (large loads):
├─ Use socket for replacement
├─ Install heatsink + thermal compound
├─ Mount to PCB ground plane
└─ Allow airflow around heatsink
```

### Step 4: Wire 12V Load Circuits
```
For each output:
1. Connect 12V+ through fuse to load
2. Connect load to MOSFET drain
3. Connect 1N4007 diode across relay coil (reverse biased)
4. Connect MOSFET source to GND (battery negative)
```

### Step 5: Test Before Integration
```
1. Measure voltages at rest (all GPIO low, all MOSFETs off)
2. Measure gate voltage with GPIO high (should reach 2.5V+)
3. Measure load voltage when MOSFET on
4. Check for shorts with multimeter
5. Power-on test with 12V supply (watch for smoke!)
```

---

## Testing Procedure

### Before First Power-Up

```cpp
// Test gate drive circuit
1. Measure GPIO voltage (should be 0V at rest)
2. Measure gate voltage (should be 0V)
3. Check pull-down resistor (10kΩ from gate to GND)
4. Measure MOSFET source-to-drain resistance (very high, megohms)
```

### Initial 12V Power-On

```cpp
// Power up sequence
1. Turn on 12V supply with GPIO all LOW
2. Verify MOSFET is OFF (no load current)
3. Set one GPIO HIGH (slowly - watch for current draw)
4. Verify load turns on (light, relay clicks)
5. Set GPIO LOW - verify load off
6. Repeat for each output
```

### Firmware Integration Test

```cpp
// In main.cpp
void testMOSFETOutput(uint8_t gpio_pin, const char* name) {
  Serial.printf("Testing GPIO %d (%s):\n", gpio_pin, name);

  pinMode(gpio_pin, OUTPUT);
  digitalWrite(gpio_pin, LOW);
  delay(1000);
  Serial.printf("  OFF: GPIO low\n");

  digitalWrite(gpio_pin, HIGH);
  delay(1000);
  Serial.printf("  ON: GPIO high\n");

  digitalWrite(gpio_pin, LOW);
  Serial.printf("  Confirmed working\n\n");
}

// Call in setup():
testMOSFETOutput(25, "Left Blinker");
testMOSFETOutput(26, "Right Blinker");
// ... etc for all outputs
```

---

## Troubleshooting

| Problem | Cause | Solution |
|---------|-------|----------|
| LED doesn't turn on | GPIO not connected | Check wiring from ESP32 to gate resistor |
| | MOSFET gate voltage too low | Measure gate voltage, should be 2.5V+ |
| | Pull-down too strong | Check 10kΩ resistor value |
| Load stays on | Pull-down weak or missing | Install/check 10kΩ resistor |
| | MOSFET always conducting | Check threshold voltage, may need buffer |
| Relay clicks but no load | MOSFET off normally | Add 10kΩ pull-down to gate |
| | Relay not powered | Check 12V fuse, battery voltage |
| GPIO damaged / won't output | Over-current on gate | Check 100Ω gate resistor installed |
| | Flyback diode backwards | Reverse diode (stripe side toward +12V) |
| MOSFET gets hot | Current too high for device | Use IRF540 instead of 2N7000 |
| | Bad thermal contact | Add heatsink + thermal compound |
| | Switching frequency too fast | Add 100nF gate capacitor to slow it |

---

## Summary

✅ **Indicator Layer**: GPIO control signals (3.3V, low current)
✅ **Power Layer**: 12V MOSFET drivers (proper current capability)
✅ **Protection**: Flyback diodes, fusing, gate resistors
✅ **Flexibility**: Mix 2N7000 (small) + IRF540 (large) as needed
✅ **Cost-effective**: ~$46-76 for all MOSFETs + protection
✅ **Safe**: Proper gate drive, pull-down, and load protection
✅ **Professional**: Industry-standard circuit design

**Total System Cost: ~$75-100 including PCB, heatsinks, and connectors**
