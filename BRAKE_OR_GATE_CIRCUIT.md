# Brake Control - OR Logic Gate Circuit

## Overview

Combined **front and rear brake** inputs into a **single GPIO pin** using a simple **OR logic gate IC**. This design:
- ✅ Saves 1 GPIO pin (uses GPIO 22 instead of 22+23)
- ✅ Digital logic (no ADC needed)
- ✅ Simple, cheap, reliable
- ✅ Instant response (no analog filtering delay)
- ✅ Detects any braking: front OR rear (no distinction needed for brake light)

---

## Circuit Design

### High-Level Logic

```
Front Brake Switch ──────┐
                         ├──→ OR Gate ──→ GPIO 22 ──→ Brake Light Control
Rear Brake Switch ───────┤
                         │
                    (SN74HC32)
```

### Complete Schematic

```
        +3.3V
          │
    ┌─[10kΩ]─────┐
    │             │
    │         ┌───┴───────────────────┐
    │         │ SN74HC32 OR Gate IC   │
    │         │   (pin layout below)  │
    │         └───────────────────────┘
    │               │          │
Front Brake ───┬────┤ 1A       │
Switch         │    ├─OR Gate──┤ 1Y ──┬────→ GPIO 22 (INPUT_PULLUP)
(normally open)│    │          │     │
               │    └──────────┘     │
               │                     │
Rear Brake ────┼────┤ 2A             │
Switch         │    │                │
(normally open)│    ├─ OR Gate ──────┘
               │    │
               │    └──────────┘
               │
              GND
```

---

## IC: SN74HC32 Quad OR Gate

### Pin Configuration

```
       +5V (Pin 14)
        │
    ┌───┴──────────────┐
    │  SN74HC32        │ Quad OR Gate
    │  (14-pin DIP)    │
    │                  │
 1A ┤1            14├─ +Vcc (+5V or +3.3V)
 1B ┤2            13├─ GND
 1Y ┤3            12├─ 4Y
 2A ┤4            11├─ 4B
 2B ┤5            10├─ 4A
 2Y ┤6             9├─ 3Y
GND ┤7             8├─ 3B
    │                  │
    └──────────────────┘
         (14-pin DIP)
```

### Truth Table (Single OR Gate)

| Input A | Input B | Output Y |
|---------|---------|----------|
| 0 (LOW) | 0 (LOW) | 0 (LOW) |
| 0 (LOW) | 1 (HIGH) | 1 (HIGH) |
| 1 (HIGH) | 0 (LOW) | 1 (HIGH) |
| 1 (HIGH) | 1 (HIGH) | 1 (HIGH) |

**In Words**: Output is HIGH if either (or both) inputs are HIGH

---

## Wiring Diagram

### Block Diagram

```
┌─────────────────────────────────────────────────────────┐
│          Motorcycle Brake System                         │
└─────────────────────────────────────────────────────────┘

Front Brake Lever Switch          Rear Brake Pedal Switch
       │                                   │
       ├─ Wire ───────────────────────────┤
       │          (to brake switch side   │
       │           of OR gate)            │
       │                                   │
       │   ┌─────────────────────────┐    │
       │   │  SN74HC32 OR Gate IC    │    │
       │   │                         │    │
       ├──→ 1A            1Y ───────┼───→ GPIO 22
       │   │                  (output)│   │
       │   │  (Front)                 │   │ ECU
       │   │                         │    │
       ├──→ 2A (Rear)                 │   │
       │   │                         │    │
       └───┤ GND        +3.3V ───────┘   │
           │                         │   │
           └─────────────────────────┘   │
                                         │
                                    Brake Light
                                     (GPIO 44)
```

---

## Component List

| Component | Part # | Qty | Cost | Purpose |
|-----------|--------|-----|------|---------|
| OR Gate IC | SN74HC32 | 1 | $0.50 | Combines brake signals |
| Resistor | 10kΩ 1/4W | 1 | $0.05 | Pull-up to +3.3V |
| Capacitor | 100nF | 1 | $0.10 | Debounce/noise filter |
| PCB/Breadboard | - | 1 | $2-10 | Mounting |
| Wire | 22 AWG | ~1m | $0.50 | Connections |

**Total Cost**: ~$4-12 (SN74HC32 is very cheap)

---

## Alternatives to SN74HC32

| IC | Family | Features | Cost | Notes |
|----|--------|----------|------|-------|
| **SN74HC32** | CMOS | Standard OR gate | $0.40-0.80 | ✅ Recommended |
| SN74LS32 | TTL | OR gate | $0.60-1.00 | Works, needs 5V |
| 74HC4072 | CMOS | Dual 4-input OR | $0.40 | Overkill, cheaper |
| CD4071 | CMOS | Quad OR gate | $0.50 | Low-speed OK |
| Discrete | Transistors | DIY OR gate | $0.20 | Complex wiring |

**Best Choice**: SN74HC32 (cheap, reliable, standard logic level)

---

## Power Supply Considerations

### SN74HC32 Operating Voltages

- **Maximum Vcc**: 7V
- **Recommended**: 5V or 3.3V
- **Low Input**: < 1.5V (detected as 0)
- **High Input**: > 1.5V (detected as 1)

### On ESP32 System

```
Option 1: Use +3.3V (from ESP32)
┌──────────┐
│ ESP32    │
│ +3.3V ──→ SN74HC32 Vcc (pin 14)
│ GND ────→ SN74HC32 GND (pin 7)
└──────────┘
```

**Advantage**: Single voltage supply, direct GPIO compatibility
**Disadvantage**: At 3.3V, noise margin is tighter

```
Option 2: Use +5V (from motorcycle battery with regulator)
┌──────────┐          ┌─────────────────┐
│ ESP32    │         │ 5V Regulator    │
│ 12V Bat ─┼────────→ AMS1117 or 7805  │
│ (via reg)│         │ Out: +5V        │
│          │         └─────────────────┘
│ SN74HC32 ←─────────  +5V
└──────────┘
```

**Advantage**: Better noise margin, standard logic voltages
**Disadvantage**: Needs additional regulator (optional - use if available)

**Recommendation**: Use **+3.3V** (simpler, no additional power supply needed). SN74HC32 works fine at 3.3V.

---

## Wiring Steps

### Step 1: Prepare the IC

1. Get SN74HC32 IC
2. Insert into breadboard or PCB (pin 1 on top-left, notch facing up)
3. Add power connections:
   - **Pin 14** (+Vcc): Connect to +3.3V (or +5V)
   - **Pin 7** (GND): Connect to GND

### Step 2: Connect Front Brake

1. Front brake lever switch wire → Resistor 10kΩ to +3.3V
2. Front brake switch → **SN74HC32 pin 1 (1A input)**

### Step 3: Connect Rear Brake

1. Rear brake pedal switch wire → Resistor 10kΩ to +3.3V
2. Rear brake switch → **SN74HC32 pin 4 (2A input)**

### Step 4: Connect Output

1. **SN74HC32 pin 3 (1Y output)** → **GPIO 22** (via 100nF capacitor to GND for debounce)

### Step 5: Common Ground

1. Both brake switches GND → IC GND (pin 7)

---

## Testing Procedure

### Multimeter Test

With multimeter between pin 3 (output) and GND:

| Brake State | Expected Voltage | Notes |
|-------------|-----------------|-------|
| No brake (both open) | 3.3V or HIGH | Output pulled high |
| Front brake pressed | ~0V or LOW | OR gate pulls output low |
| Rear brake pressed | ~0V or LOW | OR gate pulls output low |
| Both pressed | ~0V or LOW | OR gate pulls output low |

### Serial Monitor Test

Add debug function:
```cpp
void print_brake_status() {
  Serial.printf("Brake Pin: %d, Brake Active: %d\n",
                digitalRead(BRAKE_PIN), brake_active);
}
```

Expected output:
```
Brake Pin: 1, Brake Active: 0  (no braking)
Brake Pin: 0, Brake Active: 1  (front brake pressed)
Brake Pin: 0, Brake Active: 1  (rear brake pressed)
Brake Pin: 0, Brake Active: 1  (both pressed)
```

### Functional Test

1. Press front brake lever → brake light activates
2. Press rear brake pedal → brake light activates
3. Press both → brake light activates
4. Release both → brake light deactivates

---

## GPIO Pin Savings

### Before (Old System)
```
GPIO 22: Front Brake (INPUT_PULLUP)
GPIO 23: Rear Brake (INPUT_PULLUP)
─────────────────────────────────
Total GPIO used: 2
```

### After (OR Gate System)
```
GPIO 22: Brake Control Signal (INPUT_PULLUP)
         [outputs from SN74HC32]
─────────────────────────────────
Total GPIO used: 1

Freed: GPIO 23 ✅
```

**Result**: **1 additional GPIO pin available** for future features!

---

## Advantages of OR Gate Approach

| Aspect | ADC Resistor Ladder | OR Logic Gate | Advantage |
|--------|-------------------|---------------|-----------|
| **Cost** | $2-4 (resistors) | $4-12 (IC+board) | Resistor ladder |
| **Complexity** | Medium (ADC programming) | Low (simple digital) | OR Gate ✅ |
| **Power Usage** | Medium | Very low | OR Gate ✅ |
| **Response Time** | ~60ms (ADC filter) | <1µs | OR Gate ✅ |
| **Reliability** | Good | Excellent | OR Gate ✅ |
| **EMI Immunity** | Medium | Excellent | OR Gate ✅ |
| **Brake Distinction** | Yes (front vs rear) | No (any brake) | Depends on need |
| **Noise Sensitivity** | High (ADC noise) | Low (digital) | OR Gate ✅ |

**Best for**: Simple brake light control (no need to distinguish front from rear)

---

## Debouncing

### Why Debounce?

Brake switches have mechanical contacts that bounce (~10-100ms):
- Switch closes → voltage drops to 0V
- Contacts bounce → voltage oscillates 0V ↔ 3.3V multiple times
- Finally settles to 0V

### Hardware Debounce (Recommended)

```
GPIO 22 ←──[100Ω]──┬──→ SN74HC32 Output
                   │
                [100nF]
                   │
                  GND
```

**RC Filter**: Cutoff frequency = 1/(2π×100×100nF) ≈ 16 kHz
Removes switch bounce (~10-100 Hz) while preserving brake signal

### Software Debounce (Optional)

If hardware filter is insufficient:
```cpp
static unsigned long last_brake_change = 0;
bool read_brake_debounced() {
  bool current = !digitalRead(BRAKE_PIN);

  if (current != brake_active) {
    if (millis() - last_brake_change > 20) {  // 20ms debounce
      brake_active = current;
      last_brake_change = millis();
    }
  }
  return brake_active;
}
```

---

## Troubleshooting

### Issue: Brake light always on
**Cause**: Stuck switch or IC pin shorted
**Fix**: Test with multimeter, check for solder bridges

### Issue: Brake light never activates
**Cause**: Switch wiring reversed or IC power not connected
**Fix**: Verify pin 14 (+Vcc), pin 7 (GND), measure voltages

### Issue: Brake light flickers erratically
**Cause**: Switch bounce or loose connection
**Fix**: Add/verify 100nF debounce capacitor, tighten connections

---

## PCB Layout Example

```
                 +3.3V
                   │
              ┌────┴────┐
        ┌────→│  +Vcc   │
        │     │         │ SN74HC32
Front ──┼────→│ 1A  1Y  ├──→ GPIO 22
Brake   │     │         │     (to ECU)
        │     │ 2A      │
        │     └────┬────┘
        │          │
        │    ┌─────┴────┐
        └───→│  GND (7) │
             └──────────┘
                  │
              [100nF]
                  │
                 GND
```

---

## Part Sources

- **SN74HC32**:
  - AliExpress: $0.30-0.50
  - Amazon: $2-4 (pack of 10)
  - Electronics supplier: $0.40-0.80
  - DigiKey: $0.30-0.60

- **Breadboard**: $2-5 (reusable)
- **Resistors/Capacitors**: $0.20 (from assortment)

**Total Cost**: ~$4-7 (including delivery if ordered together)

