# Your Motorcycle - Input Circuits

Complete design for all 9 inputs using resistor ladders and switches.

---

## INPUT 1: Light Mode Selector (3-Position Switch)

**Purpose:** Read low beam, high beam, or off position

### Resistor Ladder Design

```
3.3V Pull-up ─────[10kΩ]─────┬──→ GPIO (0-3.3V)
                              │
                    ┌─────────┼─────────┐
                    │         │         │
                  [1kΩ]    [2.2kΩ]   [4.7kΩ]
                    │         │         │
                  OFF        LOW       HIGH
                    │         │         │
                Switch 1  Switch 2  Switch 3
                    │         │         │
                    └─────────┼─────────┘
                              │
                             GND
```

### Voltage Readings (when switch activated)

| Mode | Resistor | Voltage | ADC Count | GPIO Reading |
|------|----------|---------|-----------|--------------|
| OFF | 1kΩ | 0.30V | 74 | LOW (no selection) |
| LOW | 2.2kΩ | 0.68V | 168 | Low beam mode |
| HIGH | 4.7kΩ | 1.43V | 354 | High beam mode |

### Components

| Component | Value | Qty | Cost | Purpose |
|-----------|-------|-----|------|---------|
| R_pullup | 10kΩ | 1 | $0.01 | Pull-up to 3.3V |
| R_off | 1kΩ | 1 | $0.01 | OFF position |
| R_low | 2.2kΩ | 1 | $0.01 | LOW position |
| R_high | 4.7kΩ | 1 | $0.01 | HIGH position |
| C_filter | 100nF | 1 | $0.05 | Noise filtering |
| D_protect | 1N4148 | 1 | $0.02 | Protection (optional) |
| **Total** | — | — | **$0.11** | — |

### Wiring

```
3.3V ──[10kΩ]──┬──→ GPIO ADC Pin
               │
           ┌───┼───┐
           │   │   │
        [1k] [2.2k] [4.7k]
           │   │   │
        ├──┤ ├──┤ ├──┤
        │  │ │  │ │  │
        └──┤ └──┤ └──┤
           │    │    │
     OFF  LOW  HIGH
       │   │   │
       └───┼───┘
           │
         GND

Filter & Protection:
         ┌──[100nF]──┐
         │           │
       GPIO         GND
```

### Code to Read Light Mode

```cpp
#define LIGHT_MODE_ADC 3  // ADC pin for light mode

int light_mode = 0;  // 0=OFF, 1=LOW, 2=HIGH

void read_light_mode() {
  int adc_raw = analogRead(LIGHT_MODE_ADC);

  if (adc_raw >= 50 && adc_raw <= 100) {
    light_mode = 0;  // OFF
  } else if (adc_raw >= 150 && adc_raw <= 200) {
    light_mode = 1;  // LOW beam
  } else if (adc_raw >= 330 && adc_raw <= 380) {
    light_mode = 2;  // HIGH beam
  }
}
```

---

## INPUT 2: Gear Sensor (7-Position Resistor Ladder)

**Already implemented in GearDetectionService**

See: `docs/GEAR_SENSOR.md` for complete details

| Gear | Resistor | Voltage | ADC |
|------|----------|---------|-----|
| N | 1kΩ | 0.30V | 74-126 |
| 1 | 3.3kΩ | 0.78V | 239-291 |
| 2 | 6.8kΩ | 1.26V | 389-442 |
| 3 | 12kΩ | 1.74V | 533-612 |
| 4 | 10kΩ | 1.65V | 485-530 |
| 5 | 20kΩ | 2.20V | 649-705 |
| 6 | 220kΩ | 3.18V | 978-1131 |

---

## INPUT 3-8: Digital Switch Inputs (Simple GPIO Reads)

**6 Switch Inputs** - Each is a simple pull-to-ground or 3.3V logic

```
       Switch (Momentary)
              │
              ├──→ GPIO (Input)
              │
             GND
```

### Switches

| GPIO | Input | Voltage When Active | Notes |
|------|-------|---------------------|-------|
| 19 | Left Turn | LOW (0V) or HIGH (3.3V) | Configure INPUT_PULLUP |
| 18 | Right Turn | LOW (0V) or HIGH (3.3V) | Configure INPUT_PULLUP |
| 16 | H-Beam | LOW (0V) or HIGH (3.3V) | Configure INPUT_PULLUP |
| 17 | Horn | LOW (0V) or HIGH (3.3V) | Configure INPUT_PULLUP |
| 11 | Acc1 | LOW (0V) or HIGH (3.3V) | Configure INPUT_PULLUP |
| 9 | Acc2 | LOW (0V) or HIGH (3.3V) | Configure INPUT_PULLUP |

### Code

```cpp
#define LEFT_TURN_PIN 19
#define RIGHT_TURN_PIN 18
#define HBEAM_PIN 16
#define HORN_PIN 17
#define ACC1_PIN 11
#define ACC2_PIN 9

void setup() {
  pinMode(LEFT_TURN_PIN, INPUT_PULLUP);
  pinMode(RIGHT_TURN_PIN, INPUT_PULLUP);
  pinMode(HBEAM_PIN, INPUT_PULLUP);
  pinMode(HORN_PIN, INPUT_PULLUP);
  pinMode(ACC1_PIN, INPUT_PULLUP);
  pinMode(ACC2_PIN, INPUT_PULLUP);
}

void read_switches() {
  bool left_active = !digitalRead(LEFT_TURN_PIN);    // LOW = active
  bool right_active = !digitalRead(RIGHT_TURN_PIN);
  bool hbeam_active = !digitalRead(HBEAM_PIN);
  bool horn_active = !digitalRead(HORN_PIN);
  bool acc1_active = !digitalRead(ACC1_PIN);
  bool acc2_active = !digitalRead(ACC2_PIN);
}
```

---

## INPUT 9: Brake Input (2-Wire OR Logic with Diodes)

**Purpose:** Combine front + rear brake switches into single input

### Circuit: Diode OR Gate

```
Front Brake ──[1N4148]──┐
                        ├──→ GPIO 22 (Brake Input)
Rear Brake  ──[1N4148]──┤
                        │
                    [10kΩ Pull-up]
                        │
                       GND
```

### How It Works

- When **front OR rear brake** is pressed (pulled to GND)
- Current flows through the 1N4148 diode to GPIO
- GPIO reads LOW when either brake is active
- GPIO reads HIGH when no brake is applied

### Wiring Details

**Front Brake wire:**
- One end to front brake switch (12V when pressed, GND when released)
- Through [1N4148] diode (cathode toward GPIO)
- To GPIO 22

**Rear Brake wire:**
- One end to rear brake switch (12V when pressed, GND when released)
- Through [1N4148] diode (cathode toward GPIO)
- To GPIO 22

**Pull-up:**
- 10kΩ resistor from GPIO 22 to 3.3V
- Ensures HIGH when no brake pressed

### Code

```cpp
#define BRAKE_PIN 22

void setup() {
  pinMode(BRAKE_PIN, INPUT_PULLUP);
}

void read_brakes() {
  bool brake_active = !digitalRead(BRAKE_PIN);

  if (brake_active) {
    // Either front or rear brake is pressed
    digitalWrite(44, HIGH);  // Turn on brake light
  } else {
    // No brake pressed
    digitalWrite(44, LOW);   // Turn off brake light
  }
}
```

---

## Complete Input Summary

| Input | Type | GPIO | Voltage | Method |
|-------|------|------|---------|--------|
| Light Mode | Resistor Ladder (3-pos) | 3 (ADC) | 0.30V - 1.43V | analogRead() + threshold |
| Gear Sensor | Resistor Ladder (7-pos) | 1 (ADC) | 0.30V - 3.18V | GearDetectionService |
| Left Turn | Digital Switch | 19 | 0V or 3.3V | digitalRead() |
| Right Turn | Digital Switch | 18 | 0V or 3.3V | digitalRead() |
| H-Beam | Digital Switch | 16 | 0V or 3.3V | digitalRead() |
| Horn | Digital Switch | 17 | 0V or 3.3V | digitalRead() |
| Acc1 | Digital Switch | 11 | 0V or 3.3V | digitalRead() |
| Acc2 | Digital Switch | 9 | 0V or 3.3V | digitalRead() |
| Brake (Front + Rear) | Diode OR Gate | 22 | LOW when pressed | digitalRead() |

---

## GPIO Pin Reference

```
INPUTS:
  ADC Pins:
    GPIO  1  ← Gear Sensor (7-position resistor ladder)
    GPIO  3  ← Light Mode (3-position resistor ladder)

  Digital Switch Pins (INPUT_PULLUP):
    GPIO 19  ← Left Turn
    GPIO 18  ← Right Turn
    GPIO 16  ← H-Beam
    GPIO 17  ← Horn
    GPIO 11  ← Acc1
    GPIO  9  ← Acc2
    GPIO 22  ← Brake (diode OR from front + rear)
```

---

## Bill of Materials

### Light Mode Selector (3-position)
| Component | Value | Qty | Cost |
|-----------|-------|-----|------|
| R_pullup | 10kΩ | 1 | $0.01 |
| R_off | 1kΩ | 1 | $0.01 |
| R_low | 2.2kΩ | 1 | $0.01 |
| R_high | 4.7kΩ | 1 | $0.01 |
| C_filter | 100nF | 1 | $0.05 |
| D_protect | 1N4148 | 1 | $0.02 |
| **Total** | — | — | **$0.11** |

### Gear Sensor (7-position)
See `GEAR_SENSOR.md` - Already designed

### Digital Switches (6 inputs)
No components needed - direct GPIO connections

### Brake OR Logic (2-wire)
| Component | Value | Qty | Cost |
|-----------|-------|-----|------|
| R_pullup | 10kΩ | 1 | $0.01 |
| D1 | 1N4148 | 2 | $0.04 |
| C_filter | 100nF | 1 | $0.05 |
| **Total** | — | — | **$0.10** |

### **TOTAL INPUT COST: ~$0.40** (excluding gear sensor which is separate)

---

## Testing Checklist

✅ **Light Mode Selector:**
- [ ] Measure voltage with multimeter:
  - OFF position: ~0.30V
  - LOW position: ~0.68V
  - HIGH position: ~1.43V

✅ **Digital Switches:**
- [ ] Each pin reads HIGH when switch open
- [ ] Each pin reads LOW when switch pressed

✅ **Brake OR Gate:**
- [ ] GPIO 22 reads HIGH with no brake
- [ ] GPIO 22 reads LOW when either brake pressed
- [ ] Works with front brake alone
- [ ] Works with rear brake alone
- [ ] Works with both brakes pressed

---

## Wiring Diagram (All Inputs)

```
3.3V ──[10kΩ]──┬────→ GPIO 3 (Light Mode ADC)
               │
           ┌───┼───────────┐
           │   │           │
        [1k][2.2k]      [4.7k]
           │   │           │
        OFF  LOW         HIGH
           │   │           │
           └───┴───→ GND

3.3V ──[10kΩ]──→ GPIO 1 (Gear Sensor ADC)
               (connected to resistor ladder)

GPIO 19 ← Left Turn (digital, pull-down to GND)
GPIO 18 ← Right Turn (digital, pull-down to GND)
GPIO 16 ← H-Beam (digital, pull-down to GND)
GPIO 17 ← Horn (digital, pull-down to GND)
GPIO 11 ← Acc1 (digital, pull-down to GND)
GPIO  9 ← Acc2 (digital, pull-down to GND)

Front Brake ──[1N4148]──┐
                        ├──→ GPIO 22
Rear Brake  ──[1N4148]──┤
                        │
                    [10kΩ]
                        │
                       GND
```

---

## Summary

**Your 9 Inputs:**
1. ✅ Light Mode - 3-position resistor ladder (ADC)
2. ✅ Gear Sensor - 7-position resistor ladder (ADC) - Already designed
3. ✅ Left Turn - Digital switch (GPIO 19)
4. ✅ Right Turn - Digital switch (GPIO 18)
5. ✅ H-Beam - Digital switch (GPIO 16)
6. ✅ Horn - Digital switch (GPIO 17)
7. ✅ Acc1 - Digital switch (GPIO 11)
8. ✅ Acc2 - Digital switch (GPIO 9)
9. ✅ Brake - 2-wire OR gate with diodes (GPIO 22)

**Total Cost: ~$0.40 (not including gear sensor)**

All ready to implement!
