# Single-Pin Gear Detection - Resistor Ladder

## Circuit Design

### Schematic
```
                                    +3.3V
                                      |
                                   [10kΩ]  R_pullup
                                      |
    ┌─────────────────────────────────+───────┬─[1kΩ]─┬──> ADC PIN (GPIO 1)
    │                                          │       │
    │                        Gear Position:    │      [100nF] Filter Cap
    │                                          │       │
    │  ┌─────────────────────────────────────┐ └───────┴──> GND
    │  │     GEAR SELECTOR SWITCH            │
    │  │    (7-position rotary or lever)     │
    │  └─────────────────────────────────────┘
    │
    ├─ Neutral ─[470Ω]──┐
    │                    │
    ├─ Gear 1 ──[820Ω]──┤
    │                    │
    ├─ Gear 2 ──[1.5kΩ]─┤
    │                    │
    ├─ Gear 3 ──[2.7kΩ]─┤
    │                    ├──> to ADC pin via ladder
    ├─ Gear 4 ──[3.9kΩ]─┤
    │                    │
    ├─ Gear 5 ──[5.6kΩ]─┤
    │                    │
    ├─ Gear 6 ──[8.2kΩ]─┤
    │                    │
    └─ GND (common) ────┘
```

---

## Detailed Circuit with Filter

```
     +3.3V
       │
     ┌─┴─[10kΩ Pull-up]─────┬──────┬────────┬──> ADC Input (GPIO 1)
     │                      │      │        │
     │                    [1kΩ]  [100nF]   │
     │                      │      │        │
     │         Gear Ladder  │      │        │
     │         (any 1 path  └──────┴────────┘
     │          closed)           │
     │                            │
     │                           GND
     │
  Gear Selector
  (7-position)
     │
     ├─ [N]    ────[470Ω]──┐
     │                     │
     ├─ [1]    ────[820Ω]──┤
     │                     │
     ├─ [2]    ────[1.5k]──┤
     │                     │
     ├─ [3]    ────[2.7k]──┤
     │                     ├──────► to +3.3V node (via pull-up)
     ├─ [4]    ────[3.9k]──┤
     │                     │
     ├─ [5]    ────[5.6k]──┤
     │                     │
     ├─ [6]    ────[8.2k]──┘
     │
     └─ [GND]  (common to all gear switches)
```

---

## Expected ADC Values

| Gear | Resistance | Voltage | ADC (12-bit) | ADC Range |
|------|------------|---------|--------------|-----------|
| Neutral (N) | 470Ω | 0.147V | 181 | 80-250 |
| Gear 1 | 820Ω | 0.263V | 325 | 250-400 |
| Gear 2 | 1.5kΩ | 0.428V | 528 | 450-600 |
| Gear 3 | 2.7kΩ | 0.712V | 878 | 800-950 |
| Gear 4 | 3.9kΩ | 1.067V | 1315 | 1250-1380 |
| Gear 5 | 5.6kΩ | 1.568V | 1934 | 1850-2000 |
| Gear 6 | 8.2kΩ | 2.015V | 2486 | 2400-2580 |

---

## Filter Design (RC Low-Pass)

**Purpose**: Remove electrical noise and bouncing from gear switch transitions

**Components**:
- **R**: 1kΩ (series resistor)
- **C**: 100nF (0.1µF ceramic capacitor)
- **Cutoff frequency**: f_c = 1/(2π*R*C) = 1/(2π*1000*100nF) ≈ **1.6 kHz**

**Benefits**:
- Smooths ADC readings
- Eliminates switch bounce noise (typical bounce freq 1-10 kHz)
- Negligible effect on gear change detection speed
- Capacitor should be close to ADC pin (short leads)

**Capacitor Placement**: Connect directly from ADC pin to GND, close to ESP32 module

---

## Component List

| Component | Value | Qty | Notes |
|-----------|-------|-----|-------|
| R_pullup | 10kΩ | 1 | 1/4W resistor (any tolerance OK) |
| R_N (Neutral) | 470Ω | 1 | 1/4W |
| R1 (Gear 1) | 820Ω | 1 | 1/4W |
| R2 (Gear 2) | 1.5kΩ | 1 | 1/4W |
| R3 (Gear 3) | 2.7kΩ | 1 | 1/4W |
| R4 (Gear 4) | 3.9kΩ | 1 | 1/4W |
| R5 (Gear 5) | 5.6kΩ | 1 | 1/4W |
| R6 (Gear 6) | 8.2kΩ | 1 | 1/4W |
| C_filter | 100nF | 1 | Ceramic capacitor (5-20V rating) |
| R_filter | 1kΩ | 1 | 1/4W |

**Total**: ~$3-4 worth of resistors + capacitor (much cheaper than 7 GPIO pins!)

---

## PCB Layout Recommendations

```
            ┌─────────────────────────┐
            │    ESP32-S3 Module      │
            │                         │
     +3.3V  │                    GPIO1│──┐
        │   │                    (ADC)│  │
        │   └─────────────────────────┘  │
        │                                 │
    [10kΩ]                            [1kΩ]
        │                                 │
        ├─────────────────────────────────┤
        │                                 │
        │     RESISTOR LADDER NETWORK    [100nF]
        │                                 │
        ├─[820]──┐                        │
        ├─[1.5k]─┼─ (to Gear Switch)      │
        ├─[2.7k]─┤                        │
        ├─[3.9k]─┤                       GND
        ├─[5.6k]─┤
        ├─[8.2k]─┘
        │
       GND
```

**Key Points**:
1. Keep **filter capacitor close to ADC pin** (short traces)
2. Use **ground plane** if possible
3. Keep **gear switch wiring away from power lines**
4. Use **shielded cable** for long gear switch runs (>30cm)

---

## Calibration & Tolerance

**Resistor Tolerance**: Using standard 5% resistors is fine
- ADC ranges in table have margin for tolerance
- If you use 1% resistors, values are more precise

**ADC Calibration**:
- ESP32 ADC is non-linear; consider using `analogReadMilliVolts()` instead of raw ADC counts
- Takes reading every 50ms, uses 3-sample moving average
- Hysteresis prevents flicker between adjacent gears

---

## Testing Checklist

- [ ] Multimeter test: Measure voltage at ADC pin for each gear position
- [ ] Verify voltages match table ±0.1V
- [ ] Serial monitor: Print ADC values while rotating gear selector
- [ ] Verify no flickering between adjacent gears
- [ ] Test gear changes while accelerating (vibration test)
- [ ] Test at cold temperature (resistor tolerance check)

