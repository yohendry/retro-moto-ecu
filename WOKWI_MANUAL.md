# Wokwi Manual Circuit Build - Gear Sensor Ladder

If the JSON doesn't load, build the circuit manually in Wokwi using these steps.

## Step 1: Create New Project
1. Go to https://wokwi.com
2. Click **Create Project**
3. Select **ESP32**

## Step 2: Add Components

### Top Rail (Power)
1. **Resistor (10kΩ)** - Pull-up
   - Place at top
   - One lead to 3.3V (red)
   - Other lead becomes the junction point

### Middle Row - 7 Resistors in Parallel
2. **Resistor (1kΩ)** - Neutral
3. **Resistor (3.3kΩ)** - Gear 1
4. **Resistor (6.8kΩ)** - Gear 2
5. **Resistor (12kΩ)** - Gear 3
6. **Resistor (10kΩ)** - Gear 4
7. **Resistor (20kΩ)** - Gear 5
8. **Resistor (220kΩ)** - Gear 6

**Connection**: All these resistors' TOP lead → Junction (from 10kΩ pull-up)

### Bottom Row - 7 Switches
9. **Switch** - Label "N" (Neutral)
10. **Switch** - Label "1" (Gear 1)
11. **Switch** - Label "2" (Gear 2)
12. **Switch** - Label "3" (Gear 3)
13. **Switch** - Label "4" (Gear 4)
14. **Switch** - Label "5" (Gear 5)
15. **Switch** - Label "6" (Gear 6)

**Connection**: Each resistor's BOTTOM lead → Its corresponding switch's top pin

### Measurement
16. **Voltmeter**
    - Positive (+) → Junction (from 10kΩ pull-up)
    - Negative (-) → GND

## Step 3: Wire All Components

### From 3.3V Rail
- 10kΩ resistor pin 1 → **3.3V** (red wire)

### Junction Node (10kΩ resistor pin 2)
- Voltmeter positive → Junction (yellow)
- All 7 ladder resistor top leads → Junction (yellow)
- ESP32 GPIO 35 (ADC) → Junction (yellow)

### Switches to GND
- Each switch bottom pin → **GND** (black)

### Resistors to Switches
- 1kΩ bottom → Switch N top
- 3.3kΩ bottom → Switch 1 top
- 6.8kΩ bottom → Switch 2 top
- 12kΩ bottom → Switch 3 top
- 10kΩ bottom → Switch 4 top
- 20kΩ bottom → Switch 5 top
- 220kΩ bottom → Switch 6 top

### Voltmeter
- Voltmeter negative → **GND** (black)

## Step 4: Test

1. Click **Start Simulation**
2. Toggle one switch at a time (only one ON at a time)
3. **Observe voltmeter**:
   - N (1kΩ) → **0.30V**
   - G1 (3.3kΩ) → **0.78V**
   - G2 (6.8kΩ) → **1.26V**
   - G3 (12kΩ) → **1.74V**
   - G4 (10kΩ) → **1.65V**
   - G5 (20kΩ) → **2.20V**
   - G6 (220kΩ) → **3.18V**

## Quick Reference Diagram

```
        3.3V
         │
       [10k Pull-up]
         │
    ┌────┴────┬────────┬────────┬────────┬────────┬────────┬────────┐
    │          │        │        │        │        │        │        │
  [1k]      [3.3k]   [6.8k]   [12k]   [22k]   [47k]   [220k]   Voltmeter+
    │          │        │        │        │        │        │        │
   [N]       [G1]      [G2]     [G3]     [G4]     [G5]     [G6]      │
    │          │        │        │        │        │        │        │
    └──────────┴────────┴────────┴────────┴────────┴────────┴────────┘
                                  │
                                 GND
                        (Voltmeter-)

    GPIO 35 (ADC) ──→ Junction
```

## Component Locations in Wokwi

- **Resistor**: Basic → Resistor
- **Switch**: Input → Switch (SPDT)
- **Voltmeter**: Measurement → Voltmeter
- **ESP32**: Boards → ESP32 DevKit C v4

## Tips

- Use **zoom** to see all components
- **Double-click** components to edit values/labels
- Use **grid snap** to align components neatly
- Color-code wires: Red=Power, Black=GND, Yellow=Signal

---

If you build it manually, save as JSON by clicking **Export** in Wokwi for future use.
