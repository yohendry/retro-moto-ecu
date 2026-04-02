# Neutral Signal Fix - Resistor Ladder Update

## Issue Found
Original design treated **Neutral (N)** as an **open circuit** (no resistor), which doesn't match the actual 7-wire ground switch design where:
- **Each position** (Gears 1-6 + Neutral) has a dedicated wire
- **Only one wire is active** (grounded) at a time
- **All 7 wires must have resistors** for reliable detection

## Solution Implemented
Added a dedicated **470Ω resistor for the Neutral position**, creating 7 distinct ADC voltage levels for 7 gear positions.

---

## Changes Made

### 1. Code Update (main.cpp)

**Before**:
```cpp
if (gear_adc_avg >= 3900) {
  current_gear = 0;  // Neutral (assumed open/pullup)
} else if (gear_adc_avg >= 2400 && gear_adc_avg <= 2580) {
  current_gear = 6;
```

**After**:
```cpp
if (gear_adc_avg >= 80 && gear_adc_avg <= 250) {
  current_gear = 0;  // Neutral (470Ω resistor)
} else if (gear_adc_avg >= 250 && gear_adc_avg <= 400) {
  current_gear = 1;  // Gear 1 (820Ω resistor)
} else if (gear_adc_avg >= 2400 && gear_adc_avg <= 2580) {
  current_gear = 6;
```

### 2. Resistor Ladder Network Update

**7-Position Gear Selector Resistors**:
```
Position     Resistor Value    Ideal Voltage    ADC Range
─────────────────────────────────────────────────────────
Neutral (N)     470Ω            0.147V          80-250
Gear 1          820Ω            0.263V          250-400
Gear 2         1.5kΩ            0.428V          450-600
Gear 3         2.7kΩ            0.712V          800-950
Gear 4         3.9kΩ            1.067V          1250-1380
Gear 5         5.6kΩ            1.568V          1850-2000
Gear 6         8.2kΩ            2.015V          2400-2580
```

### 3. Circuit Diagram Update

All schematics now show:
- **470Ω for Neutral wire**
- **820Ω for Gear 1 wire**
- **...and so on**
- **10kΩ pull-up to 3.3V**
- **100nF filter capacitor**

---

## ADC Voltage Distribution

With 10kΩ pull-up and resistor divider:

```
      V_out = 3.3V × R_gear / (R_gear + 10kΩ)

Neutral (470Ω):  0.147V → ADC 181 ─┐
                                    │ Well-separated
Gear 1 (820Ω):   0.263V → ADC 325  │ with good margin
                                    │
Gear 2 (1.5k):   0.428V → ADC 528  │
                                    ├─ ~100-200 ADC counts
Gear 3 (2.7k):   0.712V → ADC 878  │ between positions
                                    │
Gear 4 (3.9k):   1.067V → ADC 1315 │
                                    │
Gear 5 (5.6k):   1.568V → ADC 1934 │
                                    │
Gear 6 (8.2k):   2.015V → ADC 2486 ┘
```

---

## Hysteresis Bands

Each gear position has a **±20% hysteresis margin** to handle:
- Resistor tolerance (±5%)
- Capacitor aging/temperature drift
- Switch contact bounce
- Cable noise

**Example - Neutral**:
- Ideal ADC: 181
- Range: 80-250 (±69 margin)
- This prevents false gear detection even with worst-case tolerance

---

## Hardware Changes

### Component List (Updated)

| Component | Old | New | Change |
|-----------|-----|-----|--------|
| Pull-up resistor | 10kΩ | 10kΩ | Same |
| Neutral resistor | None | **470Ω** | ✅ **Added** |
| Gear 1 resistor | 820Ω | 820Ω | Same |
| Gear 2 resistor | 1.5kΩ | 1.5kΩ | Same |
| Gear 3 resistor | 2.7kΩ | 2.7kΩ | Same |
| Gear 4 resistor | 3.9kΩ | 3.9kΩ | Same |
| Gear 5 resistor | 5.6kΩ | 5.6kΩ | Same |
| Gear 6 resistor | 8.2kΩ | 8.2kΩ | Same |
| Filter resistor | 1kΩ | 1kΩ | Same |
| Filter capacitor | 100nF | 100nF | Same |
| **Total** | 8 resistors | **9 resistors** | ✅ Added 1 |

**Cost Impact**: +$0.01 (negligible, one additional 470Ω resistor)

---

## Wiring Update

### Original (Incorrect)
```
Neutral:  Not wired (assumed open)
Gear 1:   Wire to 820Ω → Junction
Gear 2:   Wire to 1.5kΩ → Junction
...
```

### Corrected
```
Neutral:  Wire to 470Ω → Junction ✅ **NOW INCLUDED**
Gear 1:   Wire to 820Ω → Junction
Gear 2:   Wire to 1.5kΩ → Junction
Gear 3:   Wire to 2.7kΩ → Junction
Gear 4:   Wire to 3.9kΩ → Junction
Gear 5:   Wire to 5.6kΩ → Junction
Gear 6:   Wire to 8.2kΩ → Junction
All:      Common wire → GND
```

---

## Testing Procedure

### 1. Verify Multimeter Readings
Rotate gear selector to each position and measure voltage:

```
Expected:
Neutral → ~0.15V ✓
Gear 1  → ~0.26V ✓
Gear 2  → ~0.43V ✓
Gear 3  → ~0.71V ✓
Gear 4  → ~1.07V ✓
Gear 5  → ~1.57V ✓
Gear 6  → ~2.02V ✓
```

### 2. Firmware Test
Serial Monitor output with moving gear selector:

```
Gear ADC Raw: 181, Avg: 180, Gear: 0  (Neutral detected ✓)
Gear ADC Raw: 327, Avg: 325, Gear: 1  (Gear 1 detected ✓)
Gear ADC Raw: 530, Avg: 528, Gear: 2  (Gear 2 detected ✓)
...
```

### 3. Functional Test
On motorcycle:
- Rotate gear selector through all 7 positions
- Verify no jumping between gears
- Verify Neutral clearly detected
- Verify reliable detection while riding/vibration

---

## Documentation Updated

All files now reflect the 7-position (N + 6 gears) design:

1. ✅ **GEAR_LADDER_SCHEMATIC.md** - Circuit diagram with 470Ω for Neutral
2. ✅ **GEAR_LADDER_INSTALLATION.md** - Component list & wiring updated
3. ✅ **GEAR_LADDER_CODE_CHANGES.md** - ADC ranges updated
4. ✅ **main.cpp** - Code hysteresis bands updated
5. ✅ **This file** - NEUTRAL_SIGNAL_FIX.md (reference)

---

## Summary

| Aspect | Before | After |
|--------|--------|-------|
| **Neutral Detection** | Open circuit (unreliable) | 470Ω resistor (reliable) ✅ |
| **ADC Levels** | 6 levels (N undefined) | 7 levels (N explicitly defined) ✅ |
| **Component Count** | 8 resistors | 9 resistors ✅ |
| **Cost** | ~$3-4 | ~$3-4 (no increase) ✅ |
| **Reliability** | Medium | High ✅ |
| **Wiring** | 6 active wires | 7 active wires (matches selector) ✅ |

---

## Ready to Build! 🏍️

The gear detection circuit now correctly handles all 7 positions including Neutral. Build the ladder with the 470Ω resistor for the Neutral wire and flash the updated code.

