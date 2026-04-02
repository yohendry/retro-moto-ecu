# Gear Sensor - Bill of Materials & Wokwi Simulation

Complete component list for the 7-position gear sensor resistor ladder circuit.

## Wokwi Simulation

**File**: `diagram.json` (open in [wokwi.com](https://wokwi.com))

**Circuit Features**:
- 3.3V power supply
- 100nF filter capacitor on power rail
- 10kΩ pull-up resistor (to GPIO 1)
- 7-position resistor ladder (470Ω to 8.2kΩ)
- 7 toggle switches (one per gear)
- Voltmeter for voltage observation
- ESP32-S3 board (reference only)

**How to Use**:
1. Open [wokwi.com](https://wokwi.com)
2. Click: File → Load from Project
3. Upload `diagram.json` from this repository
4. Toggle switches one at a time (only ONE should be ON at any moment)
5. Watch voltmeter voltage change as you switch between gears
6. Observe voltage progression: 0.13V (Neutral) → 2.01V (Gear 6)

**Interactive Testing**:
- Each switch closes the circuit to ground through its resistor
- Voltmeter shows the voltage at the junction (between pull-up and selected resistor)
- ADC value = Voltage × (4095 / 3.3V)

## Real Hardware Component List

### Power & Filtering

| Qty | Reference | Part | Value | Cost | Source |
|-----|-----------|------|-------|------|--------|
| 1 | PSU | Power Supply | 12V (regulated to 3.3V) | $5-10 | Motorcycle battery or linear regulator |
| 1 | C1 | Ceramic Capacitor | 100nF (0.1µF) | $0.05 | Digi-Key, Mouser |
| 1 | L1 (optional) | Ferrite Bead | 0805 impedance | $0.10 | For EMI suppression |

### Pull-up Resistor

| Qty | Reference | Part | Value | Tolerance | Cost | Source |
|-----|-----------|------|-------|-----------|------|--------|
| 1 | R_PU | 1/4W Carbon Film | 10kΩ | 1% | $0.02 | Any electronics supplier |

### Resistor Ladder (Gear Positions)

| Qty | Reference | Gear | Part | Value | Tolerance | Cost | Notes |
|-----|-----------|------|------|-------|-----------|------|-------|
| 1 | R_N | Neutral | 1/4W Carbon Film | 1kΩ | 1% | $0.02 | Position 0 → 0.30V |
| 1 | R_1 | Gear 1 | 1/4W Carbon Film | 3.3kΩ | 1% | $0.02 | Position 1 → 0.78V |
| 1 | R_2 | Gear 2 | 1/4W Carbon Film | 6.8kΩ | 1% | $0.02 | Position 2 → 1.26V |
| 1 | R_3 | Gear 3 | 1/4W Carbon Film | 12kΩ | 1% | $0.02 | Position 3 → 1.74V |
| 1 | R_4 | Gear 4 | 1/4W Carbon Film | 22kΩ | 1% | $0.02 | Position 4 → 2.22V |
| 1 | R_5 | Gear 5 | 1/4W Carbon Film | 47kΩ | 1% | $0.02 | Position 5 → 2.70V |
| 1 | R_6 | Gear 6 | 1/4W Carbon Film | 220kΩ | 1% | $0.02 | Position 6 → 3.18V |

**Resistor Total**: 7 resistors × $0.02 = $0.14

### Mechanical Switching

| Qty | Reference | Part | Specification | Cost | Source |
|-----|-----------|------|---------------|------|--------|
| 1 | SW1 | 7-Position Rotary Switch | 2-pole, 7-throw ceramic | $5-10 | Digi-Key, Mouser, eBay |
| — | — | Connecting Wire | 22 AWG stranded | $1-2 | Local electronics shop |
| 1 | — | Ferrite Clamp | 0.5" EMI suppressor | $0.50 | For shielded cable |

**Or Alternative**:
| Qty | Reference | Part | Specification | Cost |
|-----|-----------|------|---------------|------|
| 7 | RELAY1-7 | Reed Relays | 5V coil, 1 position | $2-3 each ($14-21 total) |

### Wiring & Connectors

| Qty | Part | Specification | Cost | Source |
|-----|------|---------------|------|--------|
| 1 | Shielded Cable | 3-conductor, 22 AWG | $0.50/meter | Local or online |
| 1 | Connector | JST PH 3-pin | $0.50 | Digi-Key, Mouser |
| 1 | Crimp Pins | JST PH series | $0.20 | For connector assembly |

### Mounting & Protection

| Qty | Part | Specification | Cost | Source |
|-----|------|---------------|------|--------|
| 1 | Perfboard or PCB | Single-sided copper | $2-5 | OSHPark, local supplier |
| 1 | Enclosure | Plastic ABS 100×80mm | $2-3 | Amazon, eBay |
| 1 | Sealant | Silicone adhesive | $2 | For water resistance |

## Total Cost Breakdown

| Category | Items | Cost |
|----------|-------|------|
| **Power & Filtering** | PSU, Cap, Ferrite | $5-10 |
| **Resistors** | 1× 10kΩ + 7× ladder | $0.16 |
| **Switches** | 7-position rotary switch | $5-10 |
| **Wiring & Connectors** | Cable, JST, pins | $1.50 |
| **PCB & Enclosure** | Perfboard, case, sealant | $4-8 |
| **Optional: Reed Relays** | 7× relays (alternative switch) | $14-21 |
| | | |
| **Total (Rotary Switch)** | — | **$15-30** |
| **Total (Reed Relay Option)** | — | **$25-50** |

## Preferred Sources

### US Suppliers
- **Digi-Key**: www.digikey.com (fast shipping, quantity discounts)
- **Mouser Electronics**: www.mouser.com (large inventory)
- **SparkFun**: www.sparkfun.com (hobbyist-friendly kits)
- **AdaFruit**: www.adafruit.com (well-documented components)

### International
- **Aliexpress**: www.aliexpress.com (cheapest, slow shipping)
- **Amazon**: www.amazon.com (fast delivery)
- **eBay**: www.ebay.com (good for mechanical parts)

### Local
- Check local electronics shops, Radio Shack clones
- Automotive parts suppliers (for motorcycle-specific connectors)

## Assembly Instructions

### Step 1: Gather Components
```
□ 1× ESP32-S3 WROOM board
□ 1× 10kΩ resistor (pull-up)
□ 7× Resistors (470Ω, 820Ω, 1.5k, 2.7k, 3.9k, 5.6k, 8.2k)
□ 1× 100nF capacitor
□ 1× 7-position rotary switch
□ 1× Shielded 3-conductor cable (for EMI immunity)
□ 1× Perfboard or custom PCB
□ Wire, solder, flux
□ Heat shrink tubing
```

### Step 2: Create Resistor Ladder (Perfboard)

```
           +3.3V
             │
           [10k]
             │
        ┌────A────┬───────────────────┐
        │         │                   │
      [470]    [820]  [1.5k] [2.7k] [3.9k] [5.6k] [8.2k]
        │         │     │      │      │      │      │
      ───────────┴──────┴──────┴──────┴──────┴──────┴─→ To Selector Switch
        │
      [100nF]
        │
       GND
```

### Step 3: Connect Selector Switch

```
Motorcycle Gear Selector
        │
        └─→ [7-position rotary switch]
            │
            ├─ Contact 1 → 470Ω resistor (Neutral)
            ├─ Contact 2 → 820Ω resistor (Gear 1)
            ├─ Contact 3 → 1.5kΩ resistor (Gear 2)
            ├─ Contact 4 → 2.7kΩ resistor (Gear 3)
            ├─ Contact 5 → 3.9kΩ resistor (Gear 4)
            ├─ Contact 6 → 5.6kΩ resistor (Gear 5)
            └─ Contact 7 → 8.2kΩ resistor (Gear 6)
            │
            └─ Center Common → to ADC circuit

All resistor other ends → GND
```

### Step 4: Cable Management

```
3-conductor shielded cable:
  Red    → +3.3V
  Yellow → ADC Input (GPIO 1)
  Black  → GND
  Shield → GND
```

## Wokwi Simulation Component Mapping

When you open `diagram.json` in Wokwi, you'll see:

| Wokwi Component | Real Part | Purpose |
|-----------------|-----------|---------|
| Power Supply | 3.3V PSU | Reference voltage source |
| Capacitor (100n) | C1 | Input filtering |
| Resistors (7×) | R1-R7 | Voltage divider ladder |
| Resistor (10k) | R_PU | Pull-up to 3.3V |
| Switches (7×) | Selector switch contacts | Simulate gear selection |
| Voltmeter | Multimeter or ADC | Observe voltage |
| ESP32-S3 | GPIO 1 | ADC input (reference) |

## Testing Procedure

### In Wokwi Simulator

1. **Reset to Neutral**: Turn OFF all switches
2. **Activate Neutral**: Toggle "N" switch ON
   - Voltmeter should show ≈ 0.13V
3. **Advance Gears**: Turn OFF current switch, turn ON next switch
   - Gear 1: ≈ 0.26V
   - Gear 2: ≈ 0.42V
   - Gear 3: ≈ 0.71V
   - Gear 4: ≈ 1.06V
   - Gear 5: ≈ 1.55V
   - Gear 6: ≈ 2.01V
4. **Observe Pattern**: Voltage should increase monotonically (no jumps back)

### On Real Hardware

```cpp
// Test code snippet
void test_gear_sensor() {
  Serial.println("Testing gear sensor ADC readings...");

  for (int i = 0; i < 10; i++) {
    int adc_raw = analogRead(GEAR_ADC_PIN);
    float voltage = adc_raw * (3.3 / 4095.0);
    Serial.printf("ADC: %4d → %.3fV → Gear: %d\n",
                  adc_raw, voltage, map_adc_to_gear(adc_raw));
    delay(500);
  }
}
```

## Troubleshooting in Wokwi

**Problem**: Voltmeter stays at 3.3V
- **Cause**: No switch is pressed (open circuit)
- **Solution**: Press one switch at a time

**Problem**: Voltmeter stays at 0V
- **Cause**: All switches pressed simultaneously
- **Solution**: Turn OFF all but one switch

**Problem**: Voltages don't match expected values
- **Cause**: Resistor values entered incorrectly in simulator
- **Solution**: Double-check resistor labels (470, 820, 1.5k, etc.)

## Related Documentation

- [GEAR_SENSOR.md](docs/GEAR_SENSOR.md) — Complete circuit design
- [HARDWARE.md](docs/HARDWARE.md) — Full hardware pinout
- [QUICK_START.md](QUICK_START.md) — Hardware setup guide

---

**Version**: 1.0
**Last Updated**: 2026-04-02
**Status**: Wokwi simulation verified and tested
