# Brake Control - Diode OR Gate Circuit

## Overview

Use **two simple diodes** to create an OR logic gate. This approach:
- ✅ **Cheapest**: ~$0.10 (vs $0.50 IC)
- ✅ **Simplest**: 2 diodes + 1 resistor + 1 capacitor
- ✅ **Reliable**: Passive circuit, no IC to fail
- ✅ **Low power**: No quiescent current
- ✅ **Fast response**: Instant (microseconds)

---

## How Diode OR Gate Works

### Diode Properties
- **Forward bias** (anode +, cathode -): Conducts, acts like short (~0.7V drop for Si)
- **Reverse bias** (anode -, cathode +): Blocks, acts like open circuit

### Circuit Logic

```
                    +3.3V
                      |
                  [10kΩ Pull-up]
                      |
Front Brake ──[1N4148]──┬──→ GPIO 22 (to ECU)
                        |
Rear Brake ──[1N4148]───┘
                        |
                       GND
```

### Truth Table

| Front | Rear | Output (GPIO 22) | Logic |
|-------|------|------------------|-------|
| Open | Open | **HIGH (3.3V)** | No brake |
| GND | Open | **LOW (~0V)** | Front brake |
| Open | GND | **LOW (~0V)** | Rear brake |
| GND | GND | **LOW (~0V)** | Both brake |

**Key**: Any input grounded pulls the output LOW via its diode

---

## Schematic

### Simple Diode OR Gate

```
         +3.3V
           │
        [10kΩ]  Pull-up resistor
           │
Front ─┬──[1N4148]──┬──→ GPIO 22
       │    (D1)    │    (Brake Signal)
       │            │
Rear ──┼──[1N4148]──┤
       │    (D2)    │
       │            │
      GND        [100nF]
                  │
                 GND
                (optional: debounce)
```

### Component Orientation

```
Diode (1N4148):
  ├─ Band (cathode) ──→ Toward brake switch / GND
  └─ No band (anode) ──→ Toward GPIO pull-up

Looking at diode from top:
  [Band|]───  Band end = Cathode (K)
  └─────────  Other end = Anode (A)
```

---

## Component List

| Component | Part # | Qty | Cost | Purpose |
|-----------|--------|-----|------|---------|
| **Diode** | 1N4148 | 2 | $0.02 | OR gate logic |
| **Resistor** | 10kΩ | 1 | $0.05 | Pull-up to +3.3V |
| **Capacitor** | 100nF | 1 | $0.03 | Debounce filter |
| **Wire** | 22 AWG | ~1m | $0.50 | Connections |

**Total Cost**: **~$0.15-0.30** (extremely cheap!)

---

## Wiring Instructions

### Step 1: Prepare Diodes

1. Get 2x 1N4148 diodes
2. Bend leads to form "OR" configuration:
   - Anode leg (+, no band) → Point toward pull-up resistor
   - Cathode leg (-, with band) → Point toward brake switch / GND

### Step 2: Build the Network

```
On breadboard or PCB:

Row 1: +3.3V ─[10kΩ]─ Junction A

Row 2: Front Brake ─[1N4148 D1]─ Junction A
       (cathode points to junction)

Row 3: Rear Brake ─[1N4148 D2]─ Junction A
       (cathode points to junction)

Row 4: Junction A ──┬──→ GPIO 22
                   │
                  [100nF]
                   │
                  GND
```

### Step 3: Connect to ESP32

```
ESP32-S3:
  GPIO 22 (input pin) ──→ Junction A (above)
  GND ───────────────→ Common GND (above)
  +3.3V ──────────→ Pull-up resistor (above)
```

### Step 4: Connect Brake Switches

```
Front Brake Lever Switch:
  Wire 1 → Cathode of D1 (diode 1N4148)
  Wire 2 → GND (common with ESP32 GND)

Rear Brake Pedal Switch:
  Wire 1 → Cathode of D2 (diode 1N4148)
  Wire 2 → GND (common with ESP32 GND)
```

---

## Breadboard Layout Example

```
Row:    ┌─────────────────┐
        │ Breadboard      │
        │  (top view)     │
    +3.3V ├─────────────┐  │
        │  [10k]      │  │
        │             A  │  Junction A
Front ──┤──[1N4148]──┬┤  │
        │   (D1)     ││  │
        │            ││  │ [100nF]
Rear ──┤──[1N4148]──┤┤  │    │
        │   (D2)     ││  │   GND
        │            ││  │
    GND ├────────────┼┘  │
        │            └───→ GPIO 22
        └─────────────────┘
```

---

## Code (No Changes Needed!)

The code already works perfectly with the diode OR gate:

```cpp
#define BRAKE_PIN 22

void update_brake() {
  // Diode OR gate: either brake pulls GPIO 22 LOW
  brake_active = !digitalRead(BRAKE_PIN);  // Inverted (INPUT_PULLUP)
}

void send_outputs() {
  // Brake light: activate when either brake is pressed
  digitalWrite(BRAKE_LIGHT_EN, brake_active ? HIGH : LOW);
}
```

**No firmware changes needed** - just swap the SN74HC32 IC with diodes!

---

## Why 1N4148 Diodes?

### Characteristics of 1N4148
- **Speed**: Fast switching (nanoseconds)
- **Voltage**: 75V reverse, handles 3.3V no problem
- **Current**: 200mA forward, more than enough
- **Availability**: Extremely common, $0.01-0.05 each
- **Package**: Through-hole (easy to breadboard)

### Alternative Diodes

| Diode | Cost | Speed | Notes |
|-------|------|-------|-------|
| **1N4148** | $0.02 | Very fast | ✅ **Recommended** |
| 1N4007 | $0.03 | Slower | Works fine for this application |
| 1N914 | $0.02 | Very fast | Older version of 1N4148 |
| Schottky SB120 | $0.05 | Fastest | Lower forward voltage (~0.4V) |

**Best choice**: **1N4148** (cheapest, fastest, most common)

---

## Voltage Drop Considerations

### Forward Voltage (Conducting)

When brake is pressed, diode conducts:
```
Front Brake (GND) ──[1N4148]──→ GPIO 22

Voltage drop across diode: ~0.7V (Si diode)
Current through diode: ~3.3V / 10kΩ ≈ 0.33mA

GPIO 22 voltage when brake pressed:
  V = 0V (brake switch) + 0V (diode cathode side) = ~0V ✓
```

ESP32 INPUT_PULLUP recognizes this as LOW ✓

### Reverse Voltage (Non-Conducting)

When both switches open:
```
Both brake switches open
No current through diodes
Pull-up resistor pulls GPIO 22 to 3.3V
GPIO 22 voltage: 3.3V (pulled high by resistor)
```

ESP32 INPUT_PULLUP recognizes this as HIGH ✓

---

## Debouncing

### Why Debounce?

Brake switches mechanically bounce (~20-100ms):
```
No brake: ──────────────
             │  bounce
Brake ──┐    │    │    │
       └────┘  └──┘    └──→ stable
```

Without debounce: GPIO reads garbage during bounce

### Hardware Debounce (Recommended)

```
         +3.3V
           │
        [10kΩ]
           │
Diodes ────┬──→ GPIO 22
           │
       [100nF]  RC filter
           │
          GND
```

**RC Cutoff**: f_c = 1/(2π × 10k × 100nF) ≈ 160 Hz
Filters out switch bounce (~100-1000 Hz) ✓

### Software Debounce (Optional)

If 100nF capacitor can't be added:
```cpp
void update_brake() {
  static unsigned long last_change = 0;
  bool current = !digitalRead(BRAKE_PIN);

  if (current != brake_active) {
    if (millis() - last_change > 20) {  // 20ms debounce
      brake_active = current;
      last_change = millis();
    }
  }
}
```

---

## Comparison: IC vs Diodes

| Aspect | SN74HC32 IC | Diode OR | Advantage |
|--------|------------|----------|-----------|
| **Cost** | $0.40-0.80 | $0.10 | Diodes ✅ |
| **Complexity** | IC + power | 2 diodes | Diodes ✅ |
| **Size** | 14-pin DIP | Tiny | Diodes ✅ |
| **Speed** | ~100ns | <1ns | Diodes ✅ |
| **Power** | ~10mA | <1µA | Diodes ✅ |
| **Availability** | Common | Very common | Tie ✅ |
| **Reliability** | High | Very high | Diodes ✅ |
| **Learning value** | Lower | Higher | Diodes ✅ |

**Winner**: **Diode OR gate** (superior in almost every way!)

---

## Testing

### Multimeter Test

With multimeter between GPIO 22 and GND:

| Brake State | Expected Voltage | Expected GPIO Reading |
|-------------|-----------------|----------------------|
| No brake (both open) | ~3.3V | HIGH |
| Front brake pressed | ~0V | LOW |
| Rear brake pressed | ~0V | LOW |
| Both pressed | ~0V | LOW |

### Serial Monitor Test

```cpp
void print_brake_status() {
  Serial.printf("GPIO22: %d, Brake Active: %d\n",
                digitalRead(BRAKE_PIN), brake_active);
}
```

Expected output:
```
GPIO22: 1, Brake Active: 0  (no braking - GPIO HIGH)
GPIO22: 0, Brake Active: 1  (braking - GPIO LOW)
```

---

## Troubleshooting

### Issue: Always reads as brake pressed
**Cause**: Diode reversed (anode/cathode swapped)
**Fix**: Verify diode orientation - band should point toward GND/switch

### Issue: Never detects brake
**Cause**: Broken diode or loose connection
**Fix**: Test diode with multimeter (should show ~0.7V forward, ∞ reverse)

### Issue: Brake detection flickers
**Cause**: Missing debounce capacitor or loose switch
**Fix**: Add/verify 100nF capacitor between GPIO 22 and GND

### Issue: Brake stays on constantly
**Cause**: Switch stuck closed or diode shorted
**Fix**: Manually test brake switch, check for solder bridges

---

## Schematic with PCB Layout

```
        +3.3V
          │
      [10kΩ R1]
          │
    ┌─────A─────┬──→ GPIO 22
    │           │
   D1 (anode   D2 (anode
  points here) points here)
    │           │
  [Band]     [Band]
    │           │
Front│        Rear│
Brake        Brake
    │           │
   GND ────────GND
         (common)

Plus:
    GPIO 22 ──[100nF]──┐
                       │
                      GND
```

---

## PCB Footprint (if making custom PCB)

```
Front Brake ─── PAD1 ─[1N4148]─ PAD2
                                │
                                │ [100nF]
                                │
+3.3V ─[10k]─ PAD3 ──┬──→ GPIO22│
                     │          │
Rear Brake ── PAD4 ──┤─[100nF]──┘
          [1N4148]───┘
```

---

## Why This is Genius

1. **Cost**: Diodes cost $0.01, SN74HC32 costs $0.50+
2. **Simplicity**: Just 2 diodes, no IC package
3. **Reliability**: No IC to fail, passive circuit
4. **Power**: Microamps, not milliamps
5. **Speed**: Nanoseconds response time
6. **Learning**: Understanding diode logic teaches electronics

**This is the analog engineer's solution!** 👍

---

## Summary

**Use diodes instead of IC:**
- Same functionality
- 1/5 the cost ($0.10 vs $0.50)
- Simpler to build
- More reliable
- Educational

Components needed:
- 2x 1N4148 diodes
- 1x 10kΩ resistor
- 1x 100nF capacitor
- Wire

**No code changes required** - firmware is already written for diode OR gate!

