# Your Motorcycle - Complete Wiring Schematic

## GPIO Mapping

### **Signal Lights (Indicator Outputs - RGB LEDs or small bulbs)**
These are dashboard indicators that show status, NOT the main power lights.

| GPIO | Signal Light | Type | Notes |
|------|--------------|------|-------|
| 13 | RGB Red (Shift/ECU) | PWM | Red channel |
| 14 | RGB Green (Shift/ECU) | PWM | Green channel |
| 12 | RGB Blue (Shift/ECU) | PWM | Blue channel |
| — | Hazard Indicator | GPIO | (Dashboard LED) |
| — | Left Turn Indicator | GPIO | (Dashboard LED) |
| — | Right Turn Indicator | GPIO | (Dashboard LED) |
| — | Brake Indicator | GPIO | (Dashboard LED) |
| — | H-Beam Indicator | GPIO | (Dashboard LED) |

---

### **Power Outputs for Main Lights & Accessories (12V MOSFET-Driven)**

| GPIO | Light/Accessory | Current | Diode? | Circuit | Cost |
|------|-----------------|---------|--------|---------|------|
| 25 | Left Turn Light | 2-5A | NO | Circuit 2 (Light) | $0.82 |
| 26 | Right Turn Light | 2-5A | NO | Circuit 2 (Light) | $0.82 |
| 30 | Low Beam | 5-10A | NO | Circuit 2 (Light) | $0.82 |
| 43 | H-Beam (High Beam) | 5-10A | NO | Circuit 2 (Light) | $0.82 |
| 44 | Brake Light | 2-5A | NO | Circuit 2 (Light) | $0.82 |
| 2 | DRL (Daytime Running Lights) | 1-3A | NO | Circuit 2 (Light) | $0.82 |
| — | Horn | 5-15A | NO | Circuit 2 (Light) | $0.82 |
| — | Acc1 (Accessory 1) | TBD | NO | Circuit 2 (Light) | $0.82 |
| — | Acc2 (Accessory 2) | TBD | NO | Circuit 2 (Light) | $0.82 |

---

### **Solenoid Output (Inductive Load - Requires Flyback Diode)**

| GPIO | Output | Current | Load Type | Diode? | Circuit | Cost |
|------|--------|---------|-----------|--------|---------|------|
| 21 | Starter Solenoid | 50-100A | Inductive Coil | **YES 1N4007** | Circuit 3 (Solenoid) | $0.87 |

---

## Complete Wiring Diagram

```
┌─────────────────── 12V BATTERY (+) ──────────────────┐
│                                                       │
│   ┌──[Left Turn]──┐  ┌──[Right Turn]──┐             │
│   │               │  │                │             │
│   └─[MOSFET]──────┴──┴─[MOSFET]────────┤             │
│                                        │             │
│   ┌──[Low Beam]──┐  ┌──[H-Beam]──┐    │             │
│   │              │  │            │    │             │
│   └─[MOSFET]─────┴──┴─[MOSFET]───┤    │             │
│                                   │    │             │
│   ┌──[Brake Light]──┐  ┌──[DRL]──┐   │             │
│   │                 │  │         │   │             │
│   └─[MOSFET]────────┴──┴─[MOSFET]─┤  │             │
│                                    │  │             │
│   ┌──[Horn]──┐  ┌──[Acc1]──┐      │  │             │
│   │          │  │          │      │  │             │
│   └─[MOSFET]┴──┴─[MOSFET]─┤      │  │             │
│                            │      │  │             │
│   ┌──[Acc2]──┐             │      │  │             │
│   │          │             │      │  │             │
│   └─[MOSFET]─┤             │      │  │             │
│              │             │      │  │             │
│        ┌─────┴─────────────┴──────┴──┴─────┐       │
│        │                                   │       │
│        │   MOSFET Drain Connections        │       │
│        │   (All lights/accessories)        │       │
│        │                                   │       │
│    ┌───┴──────────────────────────────────┘       │
│    │                                              │
│    │   ┌──[Starter Solenoid]──┬──[1N4007]──┐    │
│    │   │                      │             │    │
│    │   └─[MOSFET w/ Diode]───┘             │    │
│    │                                        │    │
│    │   MOSFET Gate Lines                    │    │
│    │   (GPIO 25, 26, 30, 43, 44, 2, etc)   │    │
│    │   [220Ω resistors]                     │    │
│    │        ↓                                │    │
│    │   ESP32-S3 GPIOs                       │    │
│    │                                        │    │
│    │   [Dash Indicator LEDs]                │    │
│    │   RGB (13, 14, 12)                     │    │
│    │   Signal Lights (hazard, turn, etc)    │    │
│    │                                        │    │
│    └────────────────────────────────────────┴────┘
│                                                    │
└──────────────────── GND ──────────────────────────┘
```

---

## Circuit Summary for Your System

### **8× Light/Accessory Outputs (MOSFET with NO diode)**

Each uses **Circuit 2** (Light Control):

```
+12V ──[Light]──┐
               Drain
                 │
      ┌─[IRLZ44N]─┘
      │
   [220Ω]
      │
    GPIO
      │
   [10kΩ]
      │
     GND
```

**Cost per output:** $0.82
**Total for 8 outputs:** $6.56

---

### **1× Starter Solenoid Output (MOSFET WITH diode)**

Uses **Circuit 3** (Solenoid Control):

```
+12V ──[Solenoid]──┬──[1N4007 Cathode]
                  │
               Drain
                  │
     ┌─[IRLZ44N]─┘
     │
  [220Ω]
     │
   GPIO
     │
  [10kΩ]
     │
    GND
```

**Cost:** $0.87
**Critical:** Must have 1N4007 flyback diode to protect MOSFET

---

## GPIO Pin Assignment Summary

```
MOSFET Outputs (12V Power Control):
  GPIO 25  → Left Turn Light
  GPIO 26  → Right Turn Light
  GPIO 30  → Low Beam
  GPIO 43  → H-Beam (High Beam)
  GPIO 44  → Brake Light
  GPIO  2  → DRL
  GPIO  ?  → Horn
  GPIO  ?  → Acc1
  GPIO  ?  → Acc2
  GPIO 21  → Starter Solenoid (WITH 1N4007 DIODE)

Status Indicator Outputs (3.3V GPIO):
  GPIO 13  → RGB Red (Shift/ECU status)
  GPIO 14  → RGB Green
  GPIO 12  → RGB Blue

  Hazard, Turn, Brake, H-Beam indicators → (use PWM from main light GPIOs or separate)

Input Circuits (12V voltage dividers to 3.3V):
  GPIO 22  → Brake sensor input
  GPIO 21  → Clutch sensor input
  GPIO 20  → Wheel sensor input
  GPIO  1  → Gear position ADC
```

---

## Bill of Materials

### **Power Outputs (8× lights/accessories)**
| Component | Qty | Cost Each | Total |
|-----------|-----|-----------|-------|
| IRLZ44N MOSFET | 8 | $0.80 | $6.40 |
| 220Ω resistor | 8 | $0.01 | $0.08 |
| 10kΩ resistor | 8 | $0.01 | $0.08 |
| **Subtotal** | — | — | **$6.56** |

### **Solenoid Output (1× starter)**
| Component | Qty | Cost Each | Total |
|-----------|-----|-----------|-------|
| IRLZ44N MOSFET | 1 | $0.80 | $0.80 |
| 1N4007 Diode | 1 | $0.05 | $0.05 |
| 220Ω resistor | 1 | $0.01 | $0.01 |
| 10kΩ resistor | 1 | $0.01 | $0.01 |
| **Subtotal** | — | — | **$0.87** |

### **Input Circuits (4× sensors)**
| Component | Qty | Cost Each | Total |
|-----------|-----|-----------|-------|
| 10kΩ resistor | 4 | $0.01 | $0.04 |
| 3.3kΩ resistor | 4 | $0.01 | $0.04 |
| 100nF capacitor | 4 | $0.05 | $0.20 |
| 1N4148 diode | 4 | $0.02 | $0.08 |
| **Subtotal** | — | — | **$0.36** |

### **Status Indicators (RGB LEDs)**
| Component | Qty | Cost Each | Total |
|-----------|-----|-----------|-------|
| RGB Common-Cathode LED | 1 | $0.20 | $0.20 |
| 220Ω resistor (R,G,B) | 3 | $0.01 | $0.03 |
| **Subtotal** | — | — | **$0.23** |

### **TOTAL SYSTEM COST**
```
Power outputs:  $6.56
Solenoid:       $0.87
Inputs:         $0.36
Indicators:     $0.23
───────────────────
TOTAL:         $8.02
```

---

## Wiring Checklist

### **For each light/accessory output:**
- [ ] IRLZ44N MOSFET
- [ ] 220Ω gate resistor (from GPIO to gate)
- [ ] 10kΩ gate pull-down (from gate to GND)
- [ ] Light/accessory between drain and +12V
- [ ] Source to Battery GND
- [ ] ~~1N4007~~ (NOT needed - resistive load)

### **For starter solenoid:**
- [ ] IRLZ44N MOSFET
- [ ] 220Ω gate resistor (from GPIO to gate)
- [ ] 10kΩ gate pull-down (from gate to GND)
- [ ] Solenoid coil between drain and +12V
- [ ] **1N4007 flyback diode** (CRITICAL!)
  - Cathode (stripe) to +12V
  - Anode to solenoid return (drain side)
- [ ] Source to Battery GND

### **Critical for entire system:**
- [ ] **Battery GND = ESP32 GND** (same reference)
- [ ] All gate resistors close to MOSFET gates
- [ ] Flyback diode close to solenoid coil

---

## Code Example

```cpp
// Turn on brake light
digitalWrite(44, HIGH);

// Turn off brake light
digitalWrite(44, LOW);

// Start the motorcycle (engage starter solenoid)
digitalWrite(21, HIGH);   // Solenoid ON
delay(500);               // Hold for 500ms
digitalWrite(21, LOW);    // Solenoid OFF

// Control turn signals
digitalWrite(25, HIGH);   // Left turn ON
digitalWrite(26, LOW);    // Right turn OFF

// Control beams
digitalWrite(43, HIGH);   // H-beam (high beam) ON
digitalWrite(30, LOW);    // Low beam OFF

// DRL on
digitalWrite(2, HIGH);

// Shift indicator (RGB LED)
digitalWrite(13, HIGH);   // Red ON (warning)
digitalWrite(14, LOW);    // Green OFF
digitalWrite(12, LOW);    // Blue OFF
```

---

## Next Steps

1. **Assign remaining GPIOs** for Horn, Acc1, Acc2 (choose from available pins)
2. **Verify all pins don't conflict** with existing assignments
3. **Order components** (~$15 total for complete system)
4. **Breadboard test** before soldering to PCB
5. **Verify 12V battery GND = ESP32 GND** (most critical!)
