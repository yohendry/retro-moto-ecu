# Hardware Setup & Schematics

Complete guide to ESP32-S3 motorcycle ECU hardware.

## Minimum Requirements

| Component | Purpose | Cost |
|-----------|---------|------|
| **ESP32-S3-WROOM** | Main microcontroller | $15 |
| **BMI160 IMU** | Fall/crash detection | $20 |
| **10× 2N7000 MOSFETs** | Light drivers | $5 |
| **Passive components** (Resistors, capacitors, diodes) | Protection | $10 |
| **Power supply** (5V/3.3V buck converter) | Logic power | $5 |
| **Wiring** (18 AWG or larger) | Connections | $10 |
| **PCB or breadboard** | Assembly | $10 |
| **Total** | | ~$75 |

## ESP32-S3 Pinout

| Function | GPIO | Type | Notes |
|----------|------|------|-------|
| **Input Sensors** | | | |
| Left Blinker Switch | 19 | INPUT_PULLUP | Motorcycle left turn switch |
| Right Blinker Switch | 18 | INPUT_PULLUP | Motorcycle right turn switch |
| Hazard Switch | 17 | INPUT_PULLUP | Hazard button (optional) |
| High Beam Switch | 16 | INPUT_PULLUP | High beam switch |
| Clutch Lever | 21 | INPUT_PULLUP | Clutch engagement sensor |
| Brake Signal | 22 | INPUT_PULLUP | OR-gated brake sensors |
| Stand Sensor | 11 | INPUT_PULLUP | Kickstand down (optional) |
| Wheel Sensor | 20 | INPUT (pulse) | Speed measurement |
| RPM Sensor | 21 | INPUT (pulse) | Engine RPM measurement |
| Gear ADC | 1 | ADC_INPUT | Gear detection (resistor ladder) |
| **Output - Lights** | | | |
| Left Blinker | 25 | PWM_OUTPUT | Blinker control (MOSFET gate) |
| Right Blinker | 26 | PWM_OUTPUT | Blinker control (MOSFET gate) |
| Hazard | 27 | PWM_OUTPUT | Hazard light control |
| Low Beam | 30 | DIGITAL_OUTPUT | Headlight control |
| High Beam | 43 | DIGITAL_OUTPUT | High beam control |
| Brake Light | 44 | DIGITAL_OUTPUT | Brake light control |
| DRL | 2 | DIGITAL_OUTPUT | Daytime running light |
| RGB Red LED | 13 | PWM_OUTPUT | Status LED red channel |
| RGB Green LED | 14 | PWM_OUTPUT | Status LED green channel |
| RGB Blue LED | 12 | PWM_OUTPUT | Status LED blue channel |
| **Output - Starter** | | | |
| Starter Enable | 4 | DIGITAL_OUTPUT | Starter motor relay control |
| **I2C - IMU** | | | |
| IMU SDA | 28 | I2C_SDA | BMI160 I2C data |
| IMU SCL | 29 | I2C_SCL | BMI160 I2C clock |
| **I2C - GPS (Optional)** | | | |
| GPS SDA | 21 | I2C_SDA | GPS I2C data |
| GPS SCL | 22 | I2C_SCL | GPS I2C clock |
| **Power** | | | |
| 3.3V | - | POWER | Logic power (all chips) |
| 5V | - | POWER | Analog sensors, LED power |
| GND | - | GND | Ground (common return) |

## MOSFET Gate Drive Circuit

Each light output uses this protected circuit:

```
┌─ Indicator Layer (3.3V) ────────────────────┐
│                                             │
│  GPIO (3.3V) ──[R_gate: 100Ω]─→ Gate (+)   │
│                                      │      │
│                                 [R_pd: 10kΩ] (to source)
│                                      │      │
│  Drain ────→ 12V Load                │      │
│  Source ────→ GND  ◄──────────────────      │
│  (+ flyback diode for relays)               │
│                                             │
└─ Power Layer (12V) ────────────────────────┘
```

### Component Selection

**Gate Resistor (100Ω)**:
- Limits gate charging current to ~33mA (safe for ESP32)
- Formula: R = (GPIO_voltage - MOSFET_Vth) / I_max = 3.3V / 0.033A ≈ 100Ω

**Pull-down Resistor (10kΩ)**:
- Ensures MOSFET gate is LOW at startup (MOSFET OFF)
- Pulls gate to source potential when GPIO is high-impedance

**Flyback Diode (1N4007)**:
- Protects MOSFET from inductive spikes (relay coils)
- Cathode (stripe) points toward Source (GND)
- Not needed for LED loads, necessary for relay/solenoid loads

## MOSFET Selection

### Small Loads (Indicator Lights, LEDs): 2N7000

```
VDS(max):  20V  ✓ (12V bike power is safe)
ID(max):   200mA ✓ (typical indicator: 50mA)
Rds(on):   10Ω   ✓ (minimal heating)
Cost:      ~$0.40
```

**Pin Configuration** (TO-92):
```
     [view from top]
        |
      G | Gate (to GPIO via 100Ω resistor)
      D | Drain (to 12V load)
      S | Source (to GND)
```

### Large Loads (Headlights, Brake): IRF540N

```
VDS(max):  100V ✓ (12V bike power is safe)
ID(max):   33A  ✓ (high-power loads)
Rds(on):   0.044Ω  (minimal heating)
Cost:      ~$3.00
```

**Pin Configuration** (TO-220):
```
     [view from front]
    ┌────┐
  G │ ▓  │ Gate
  D │ ▓  │ Drain
  S │ ▓  │ Source
    └────┘
```

## Power Distribution

```
Motorcycle 12V Battery
    │
    └─[Buck Converter]─→ 5V @ 2A
         (for logic and sensors)
    │
    └─────────────────→ 5V Input (USB-C) for ESP32
         
         │
         ├─ ESP32-S3 → 3.3V (onboard regulator)
         │   ├─ All GPIO
         │   ├─ I2C (SDA/SCL)
         │   └─ Serial (TX/RX)
         │
         └─ BMI160 IMU → 3.3V
         └─ Sensors → 5V/3.3V (ADC inputs)
```

**Current Budget**:
- ESP32-S3: 100-200mA (idle), 300-400mA (WiFi active)
- BMI160 IMU: 5mA (continuous)
- 10 Lights (max): 10A @ 12V (depends on loads)
- **Total logic power**: <500mA @ 5V (~2.5W)
- **Total 12V power**: Up to 10A (depends on lights)

**Power Supply Recommendation**:
- Input: Motorcycle 12V battery
- Output: 5V/3A minimum (for headlights + logic)
- Type: Automotive-grade buck converter (IP67 rated)

## Wiring Checklist

### Before Power On

- [ ] 12V battery disconnected
- [ ] No short circuits between 12V and GND
- [ ] No 3.3V logic on 12V rails
- [ ] MOSFET sources all connected to GND
- [ ] Gate resistors properly installed
- [ ] Flyback diodes installed correctly (cathode toward source)

### After Assembly

- [ ] Power supply: 5V reads correct on multimeter
- [ ] 3.3V rail: Stable on scope
- [ ] All GPIO pins: Can be toggled individually
- [ ] I2C clock/data: ~400kHz, not stuck LOW
- [ ] No excessive current draw (should be <500mA idle)

## Optional Modules

### GPS Module (Qwiic)

```
GPS Module
    │
    ├─ SDA ─→ GPIO 21
    ├─ SCL ─→ GPIO 22
    ├─ GND ─→ GND
    └─ 3.3V ─→ 3.3V
```

**Note**: Uses separate I2C bus from BMI160 (Wire1 vs Wire)

### Additional Sensors

Examples of easy additions:
- **Temperature**: DS18B20 (one-wire)
- **Pressure**: BMP390 (I2C)
- **Humidity**: SHT40 (I2C)
- **Fuel Level**: Analog resistor sender

## Testing & Verification

### Connectivity Test

```cpp
// In setup(), check what initialized successfully
void setup() {
  Serial.begin(115200);
  
  // IMU test
  if (imu_motion.begin()) {
    Serial.println("✓ BMI160 initialized");
  } else {
    Serial.println("✗ BMI160 failed");
  }
  
  // Light test
  light_service->setStatusGreen();
  Serial.println("✓ Lights initialized");
  
  // WiFi test
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("✓ WiFi AP: ");
  Serial.println(AP_SSID);
}
```

### GPIO Output Test

```cpp
// Toggle all outputs to verify connections
void test_all_outputs() {
  int output_pins[] = {25, 26, 27, 30, 43, 44, 2, 13, 14, 12, 4};
  for (int pin : output_pins) {
    digitalWrite(pin, HIGH);
    delay(500);
    digitalWrite(pin, LOW);
    delay(500);
  }
}
```

### I2C Bus Test

```cpp
// Scan I2C bus for connected devices
void scan_i2c() {
  Serial.println("I2C Scan:");
  Wire.begin(28, 29);  // SDA=28, SCL=29
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("Device found at 0x%02X\n", addr);
    }
  }
}
```

---

**Next**: [Lighting System](LIGHTING.md) or [Quick Start](../QUICK_START.md)
