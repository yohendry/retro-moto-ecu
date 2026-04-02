# Gear Sensor Resistor Ladder - Tinkercad Circuit

Complete step-by-step guide to build the 7-position gear sensor in Tinkercad.

## Step 1: Create New Circuit

1. Go to https://www.tinkercad.com
2. Log in (or create account - free)
3. Click **Create** → **New Circuit**
4. You'll see a blank circuit board with a toolbar on the left

## Step 2: Add Components

### Add ESP32
1. Click **Search components** (magnifying glass)
2. Type: **ESP32**
3. Select **ESP32 microcontroller** (the one with many pins)
4. Click to place it in the center of the breadboard

### Add Breadboard (if needed)
- Tinkercad usually includes a breadboard. If not, search for **Solderless Breadboard**

### Add 1× Power Supply (3.3V)
1. Search: **Power supply**
2. Select **Fixed voltage supply**
3. Set to **3.3V** (double-click the component to change voltage)
4. Place to the left of ESP32

### Add Resistors (8 total)

**Pull-up Resistor (10kΩ)**
1. Search: **Resistor**
2. Select **Resistor**
3. Double-click → Change value to **10k**
4. Place on breadboard

**Ladder Resistors (7 resistors)**
5. Search: **Resistor**
6. Select **Resistor** → Place on breadboard
7. Double-click → Change to **1k** (Neutral)
8. Repeat 6 more times with values:
   - **3.3k** (Gear 1)
   - **6.8k** (Gear 2)
   - **12k** (Gear 3)
   - **10k** (Gear 4)
   - **20k** (Gear 5)
   - **220k** (Gear 6)

### Add Switches (7 total)
1. Search: **Switch**
2. Select **Basic switch** (or pushbutton)
3. Place below each resistor
4. Repeat 7 times (one for each gear)

### Add Voltmeter
1. Search: **Voltmeter**
2. Select **Voltmeter**
3. Place in upper right area

### Add Multimeter (optional, for better readings)
1. Search: **Multimeter**
2. Select **Multimeter**
3. Place on right side (can measure voltage when placed across junction)

## Step 3: Wire the Circuit

### Color Convention
- **Red** = 3.3V (positive power)
- **Black** = GND (ground)
- **Yellow** = Signal (ADC junction)

### Wire Power Supply to Pull-up
1. From 3.3V rail → Top lead of 10kΩ resistor (red wire)
2. From GND → Connect to breadboard ground rail (black wire)

### Wire Pull-up to Junction
1. Bottom lead of 10kΩ resistor creates the **JUNCTION**
   - This is your ADC measurement point
   - Connect this to:
     - Voltmeter positive lead (yellow)
     - All 7 ladder resistor top leads (yellow)
     - ESP32 GPIO 35 (yellow) - this is the ADC input

### Wire Ladder Resistors
**For each of the 7 ladder resistors:**
1. Top lead → JUNCTION (all connected together)
2. Bottom lead → Top pin of corresponding switch

**Mapping:**
- 1kΩ bottom → Switch 1 top (Neutral)
- 3.3kΩ bottom → Switch 2 top (Gear 1)
- 6.8kΩ bottom → Switch 3 top (Gear 2)
- 12kΩ bottom → Switch 4 top (Gear 3)
- 10kΩ bottom → Switch 5 top (Gear 4)
- 20kΩ bottom → Switch 6 top (Gear 5)
- 220kΩ bottom → Switch 7 top (Gear 6)

### Wire Switches to Ground
**For each of the 7 switches:**
1. Bottom pin → GND (black wire)

### Wire Voltmeter
1. Red lead (+) → JUNCTION
2. Black lead (-) → GND

### Wire ADC Input to Junction
1. ESP32 GPIO 35 → JUNCTION (yellow wire)
   - This is where the ESP32 reads the voltage with its ADC

## Step 4: Label Components (Optional but Helpful)

Double-click each component to add labels:
- Resistors: "10k PU", "1k N", "3.3k G1", "6.8k G2", etc.
- Switches: "N", "G1", "G2", "G3", "G4", "G5", "G6"
- Voltmeter: "ADC Voltage"

## Step 5: Test the Circuit

### With Multimeter
1. Click the **Multimeter** tool
2. Set to **DC Voltage (V)**
3. Click the red probe on the JUNCTION point
4. Click the black probe on GND
5. **Toggle one switch at a time**
6. **Observe voltage readings**:
   - N (1kΩ) → **0.30V**
   - G1 (3.3kΩ) → **0.78V**
   - G2 (6.8kΩ) → **1.26V**
   - G3 (12kΩ) → **1.74V**
   - G4 (10kΩ) → **1.65V**
   - G5 (20kΩ) → **2.20V**
   - G6 (220kΩ) → **3.18V**

### With Voltmeter Component
1. The voltmeter display should automatically update when you toggle switches
2. Read the voltage directly from the display

## Complete Circuit Diagram

```
        +3.3V
          │
        [10k Pull-up]
          │
    ┌─────┴─────┬──────┬──────┬──────┬──────┬──────┬──────┐
    │            │      │      │      │      │      │      │
  [1k]        [3.3k] [6.8k] [12k] [22k] [47k] [220k]  Voltmeter+
    │            │      │      │      │      │      │      │
   [N]          [G1]   [G2]   [G3]   [G4]   [G5]   [G6]     │
    │            │      │      │      │      │      │      │
    └────────────┴──────┴──────┴──────┴──────┴──────┴──────┘
                           │
                          GND
                   (Voltmeter-)

    ESP32 GPIO 35 ──→ Junction
```

## Tinkercad Tips

1. **Zoom in/out**: Scroll wheel or pinch on trackpad
2. **Pan**: Click and drag middle mouse button
3. **Rotate components**: Right-click → Rotate or use rotation handles
4. **Delete**: Select component → Press Delete
5. **Undo**: Ctrl+Z (Cmd+Z on Mac)
6. **Show/Hide component values**: Click component → Check "Show Value"
7. **Change wire colors**: Click wire → Select color from menu

## Troubleshooting

### Voltmeter Shows 0V
- Check if junction point has all connections
- Verify 10kΩ pull-up is connected to 3.3V
- Confirm one switch is toggled ON

### Voltmeter Shows 3.3V
- No switch is ON (all resistors disconnected)
- Toggle a switch to complete the circuit

### Wires Won't Connect
- Drag wire from pin to pin exactly
- Make sure pins are aligned on breadboard rows
- Use breadboard holes for intermediate connections

### Wrong Voltage Readings
- Check resistor values (double-click to verify)
- Confirm all resistors are 1% tolerance (standard carbon film)
- Verify junction connections are solid

## Next Steps

1. ✅ Build circuit in Tinkercad
2. ✅ Test voltage readings
3. 📝 Add Arduino code simulation (Tinkercad supports this)
4. 📋 Document findings
5. 🔧 Order real components using GEAR_SENSOR_BOM.md

## Save Your Circuit

- Click **Share** to save as public link
- Click **Download** to export as .circ file
- Take screenshot for documentation

---

**Version**: 1.0
**Platform**: Tinkercad (https://www.tinkercad.com)
**Last Updated**: 2026-04-02
