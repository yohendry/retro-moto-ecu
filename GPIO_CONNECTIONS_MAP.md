# ESP32-S3 GPIO Connections Map - Detailed Wiring

## Complete Connections Reference

### CONNECTION DIAGRAM - Pin by Pin

```
ESP32-S3 GPIO MAP (Physical Connections)

        POWER RAILS                    SWITCH INPUTS                  PULSE INPUTS
        ─────────────                  ──────────────                 ─────────────
        3.3V  ──┬──────┐              GPIO16 ──┬──────┐              GPIO20 ──┬──────┐
                │ +3.3V│              (High Beam) │Switch│              (Wheel) │Sensor│
        GND   ──┼──────┤              GPIO19 ──┼──────┤              GPIO21 ──┼──────┤
                │ GND  │              (L Blink)  │to GND│              (RPM) ⚠️│Pulse │
                └──────┘              GPIO18 ──┼──────┤                       └──────┘
                                      (R Blink)  │      │
        I2C BUSES                     GPIO17 ──┼──────┤              ADC INPUT
        ──────────                    (Hazard)   │      │              ─────────
        Wire0 (IMU)                   GPIO11 ──┼──────┤              GPIO1 ──┬──────┐
        SDA: GPIO28 ──┬──────┐        (Stand)    │      │              (Gear) │ Ladder
        SCL: GPIO29 ──┼──────┤        GPIO21 ──┼──────┤                    │ ADC  │
                      │I2C    │        (Clutch) ⚠️│      │              (0-3.3V)
        Wire1 (GPS) ⚠️         │        GPIO22 ──┼──────┤              Range  │
        SDA: GPIO21 ──┼──────┤        (Brake)   │      │              ~52mV  │
        SCL: GPIO22 ──┴──────┘                  └──────┘              per step
```

---

## Detailed Wire Connections

### INPUT CONNECTIONS (From Motorcycle to ESP32)

#### SWITCH INPUTS (All with 10kΩ pull-up to 3.3V, active LOW)

```
Left Blinker Switch (Handlebar)
├─ Pin: Handlebar Switch contact
├─ Wiring: Twist pair cable (shielded)
├─ Resistor: 100Ω inline protection
├─ Connect to: GPIO 19 (LEFT_SWITCH_PIN)
└─ When active: GPIO reads LOW (0V via switch to GND)

Right Blinker Switch (Handlebar)
├─ Pin: Handlebar Switch contact
├─ Wiring: Twist pair cable (shielded)
├─ Resistor: 100Ω inline protection
├─ Connect to: GPIO 18 (RIGHT_SWITCH_PIN)
└─ When active: GPIO reads LOW

High Beam Switch (Handlebar)
├─ Pin: Handlebar Switch contact
├─ Wiring: Shielded cable, away from power
├─ Resistor: 100Ω inline protection
├─ Connect to: GPIO 16 (HIGH_BEAM_SWITCH_PIN)
└─ When active: GPIO reads LOW

Hazard Switch (Dashboard)
├─ Pin: Dashboard switch
├─ Wiring: Shielded pair
├─ Resistor: 100Ω inline protection
├─ Connect to: GPIO 17 (HAZARD_SWITCH_PIN)
└─ When active: GPIO reads LOW

Kickstand Switch (Bike Body)
├─ Pin: Mechanical switch on kickstand
├─ Wiring: Any cable (non-critical)
├─ Resistor: 100Ω inline protection
├─ Connect to: GPIO 11 (STAND_PIN)
└─ When down: GPIO reads LOW

Clutch Lever Sensor (Handlebar) ⚠️ CONFLICT
├─ Pin: Clutch lever position switch
├─ Wiring: Twisted pair, shielded
├─ Resistor: 100Ω inline protection
├─ Connect to: GPIO 21 (CLUTCH_PIN)
├─ When pulled: GPIO reads LOW
└─ ⚠️ NOTE: GPIO 21 also assigned to GPS SDA - CANNOT USE BOTH!

Brake Switch Input (Chassis) ⚠️ CONFLICT & OR GATE
├─ Source: OR gate output (combines front + rear brake sensors)
├─ Wiring: Single shielded cable from OR gate output
├─ Resistor: 100Ω inline protection
├─ Connect to: GPIO 22 (BRAKE_PIN)
├─ When braking: GPIO reads LOW
└─ ⚠️ NOTE: GPIO 22 also assigned to GPS SCL - CANNOT USE BOTH!

Brake Sensor Circuit (Before OR Gate):
├─ Front Brake (Lever switch):
│  └─ Normally Open contact → wire to OR gate input A
├─ Rear Brake (Pedal switch):
│  └─ Normally Open contact → wire to OR gate input B
└─ OR Gate (74HC32 or similar):
   ├─ Input A: Front brake
   ├─ Input B: Rear brake
   └─ Output: To GPIO 22
```

---

#### PULSE SENSOR INPUTS (Square wave, 5V → 3.3V level shift)

```
Wheel Speed Sensor (Hub mounted)
├─ Type: Hall effect sensor or reed switch
├─ Signal: Square wave, ~20 pulses per revolution
├─ Voltage: 5V typical (requires level shifter)
├─ Frequency: ~50 Hz at 50 km/h
├─ Level Shifter Circuit:
│  ├─ 5V signal → 1kΩ resistor → 3.3V GPIO
│  ├─ 1kΩ + 2kΩ voltage divider
│  └─ Diode clamp to 3.3V (optional)
├─ Connect to: GPIO 20 (WHEEL_SENSOR_PIN)
├─ Interrupt: Rising edge
└─ Used for: Speed calculation (WHEEL_CIRCUMFERENCE / WHEEL_PULSES_PER_REV)

RPM Sensor (Ignition coil pulse) ⚠️ DUPLICATE GPIO 21
├─ Type: Inductive pickup or Hall effect
├─ Signal: Square wave from ignition system
├─ Voltage: 5V or 12V (requires level shifting!)
├─ Frequency: ~100-200 Hz at idle, 500+ Hz at high RPM
├─ Level Shifter: REQUIRED (5V/12V → 3.3V)
├─ Connect to: GPIO 21 (RPM_SENSOR_PIN) ⚠️
├─ Interrupt: Rising edge
├─ Used for: Engine RPM calculation
└─ ⚠️ WARNING: GPIO 21 = CLUTCH_PIN (primary use)
│   AND Wire1 SDA (GPS I2C) - MULTIPLE CONFLICTS!
```

---

#### ADC INPUT - Gear Detection Resistor Ladder

```
Gear Position Detection (Motorcycle Gearbox)
├─ Principle: 7-position rotary selector (Neutral + 6 Gears)
│            Each position: different voltage via resistor ladder
│
├─ Component: Mechanical rotary selector on gearbox
│            (moves with shift mechanism)
│
├─ Resistor Ladder Circuit (0-3.3V, ~52mV per step):
│
│            +3.3V
│              │
│            [10kΩ]
│              │
│    ┌─────●────┐  ← Selector Position 1 (Gear 1)  ~0.47V
│    │   [5kΩ]  │
│    │     │    │
│    ├─────●────┐  ← Selector Position 2 (Gear 2)  ~0.94V
│    │   [5kΩ]  │
│    │     │    │
│    ├─────●────┐  ← Selector Position 3 (Gear 3)  ~1.41V
│    │   [5kΩ]  │
│    │     │    │
│    ├─────●────┐  ← Selector Position 4 (Gear 4)  ~1.88V
│    │   [5kΩ]  │
│    │     │    │
│    ├─────●────┐  ← Selector Position 5 (Gear 5)  ~2.35V
│    │   [5kΩ]  │
│    │     │    │
│    ├─────●────┐  ← Selector Position 6 (Gear 6)  ~2.82V
│    │   [5kΩ]  │
│    │     │    │
│    ├─────●────┐  ← Selector Position Neutral     ~1.65V (between 2 & 3)
│    │         │
│    ├─ GPIO 1 (ADC1_CH0) → to ESP32
│    │
│   GND
│
├─ Capacitor Filter: 100nF across GPIO1 to GND (noise filtering)
├─ Connect to: GPIO 1 (GEAR_ADC_PIN) via ADC1_CH0
├─ Sampling: 10-bit ADC (0-1023 for 0-3.3V) = ~3.2mV resolution
├─ Filtering: 3-sample moving average in code
└─ Used for: Determine current gear (1-6 or N)
```

---

### OUTPUT CONNECTIONS (From ESP32 to Motorcycle)

#### LIGHTING OUTPUTS (PWM/Digital, via high-side switches/relays)

```
LED Blinker Control Outputs:
├─ GPIO 25 (LEFT_BLINKER_EN):
│  ├─ Connected to: Relay or FET for left blinker circuit
│  ├─ Mode: PWM or ON/OFF control
│  ├─ Frequency: 20 kHz PWM possible
│  ├─ Current drive: 12V relay, ~30mA @ 5V
│  └─ Circuit: GPIO → 470Ω resistor → relay coil/FET → GND
│
├─ GPIO 26 (RIGHT_BLINKER_EN):
│  └─ Same as LEFT_BLINKER_EN (mirror circuit)
│
└─ GPIO 27 (HAZARD_EN):
   └─ Controls both left & right blinkers simultaneously
      (logical OR of individual controls)

Headlight Control Outputs:
├─ GPIO 30 (LOW_BEAM_EN):
│  ├─ Connected to: Low beam headlight relay
│  ├─ Power: 12V through relay contact
│  ├─ Control: Automatic after 5-second engine startup delay
│  ├─ Overridden: Never off (safety feature)
│  └─ Circuit: GPIO 30 → 1kΩ resistor → 12V relay coil → GND
│
├─ GPIO 43 (HIGH_BEAM_EN):
│  ├─ Connected to: High beam headlight relay
│  ├─ Power: 12V through relay contact
│  ├─ Controlled by: High beam switch (GPIO 16)
│  ├─ Override: High beam only when requested
│  └─ Circuit: GPIO 43 → 1kΩ resistor → 12V relay → GND
│
└─ GPIO 44 (BRAKE_LIGHT_EN):
   ├─ Connected to: Brake light circuit
   ├─ Power: 12V through relay/FET
   ├─ Triggered: GPIO 22 (brake switch) goes LOW
   ├─ Manual override: Can be controlled via code
   └─ Circuit: GPIO 44 → 1kΩ resistor → relay/FET → GND

Additional Lighting:
└─ GPIO 2 (DRL_EN):
   ├─ Daytime Running Light (DRL) control
   ├─ Always on when engine running (safety)
   ├─ Disableable via BLE configuration
   └─ Circuit: GPIO 2 → 1kΩ resistor → relay → GND
```

---

#### STATUS LED - RGB Indicator

```
RGB Status LED Circuit:
├─ Type: Common-cathode RGB LED
├─ Power: +5V or +3.3V (with current-limiting resistors)
├─ Cathodes: Connected together to GND
│
├─ Red Channel (Fault Indicator):
│  ├─ GPIO 13 (LED_R_PIN) → 330Ω resistor → Red LED anode
│  ├─ Control: FaultDetectionService sets brightness
│  ├─ Active: Red indicates fall/crash detected
│  └─ PWM: 0-255 brightness
│
├─ Green Channel (Normal Operation):
│  ├─ GPIO 14 (LED_G_PIN) → 330Ω resistor → Green LED anode
│  ├─ Control: Normal status indication
│  ├─ Active: Green during normal operation
│  └─ PWM: 0-255 brightness
│
└─ Blue Channel (Custom Status):
   ├─ GPIO 12 (LED_B_PIN) → 330Ω resistor → Blue LED anode
   ├─ Control: Custom application status
   ├─ Active: For special states or debugging
   └─ PWM: 0-255 brightness

LED Mounting:
├─ Location: Dashboard or handlebar area
├─ Visibility: Visible to rider in day and night
└─ Brightness: 330-470Ω resistors provide appropriate brightness
```

---

#### CONTROL OUTPUT - Starter Motor

```
Starter Motor Relay Control:
├─ GPIO 4 (STARTER_PIN):
│  ├─ Type: Digital output (ON/OFF, no PWM)
│  ├─ Function: Trigger starter motor relay
│  ├─ Logic: HIGH = Crank engine, LOW = No crank
│  ├─ Duration: Typical 1-2 second pulse
│  ├─ Protection: Flyback diode on relay coil
│  ├─ Fuse: 15A inline fuse before relay
│  │
│  └─ Circuit:
│     ESP32 GPIO4 (3.3V)
│        │
│        [470Ω resistor] ← Protection
│        │
│        Base of NPN transistor (2N2222 or similar)
│        │
│        Collector → 12V Relay Coil → GND
│        │
│        Emitter → GND (through base resistor)
│        │
│        (Flyback diode across relay coil: 1N4007)
│
└─ Starter Motor Control Sequence:
   1. User activates starter (BLE or hardware)
   2. GPIO 4 set HIGH (100mA relay current)
   3. Relay energized, starter motor cranks
   4. After timeout (2 sec), GPIO 4 goes LOW
   5. Relay de-energizes, starter stops
```

---

### I2C COMMUNICATION CONNECTIONS

#### I2C BUS 0 (Wire) - IMU Sensor

```
Wire (I2C Bus 0) - BMI160 IMU Connection:

ESP32-S3              Resistor Network        BMI160 IMU
───────────           ─────────────────       ──────────

GPIO 28 ──┬─────────→ [4.7kΩ Pull-up]  ────→ SDA (I2C)
(SDA)  │          │         +3.3V         Address: 0x69
       │          │
       │ [100Ω Protect]     ┌────────────────────┐
       │          │         │                    │
       └──┬───────┤──────→  │  BMI160            │
          │       │         │  6-Axis IMU        │
          │       │         │  Accelerometer     │
          │    [0.1µF Cap]  │  Gyroscope        │
          │       │         │                    │
GPIO 29 ──┼──────→ [4.7kΩ Pull-up]  ────→ SCL (I2C)
(SCL)  │       │         +3.3V
       │       │
       │ [100Ω Protect]
       │       │
       └──┬────┤──────→   GND
          │    │
       [0.1µF Cap]

Configuration:
├─ Clock Speed: 100 kHz (standard mode)
├─ Address: 0x69 (factory default)
├─ Power: 3.3V from ESP32
├─ Communication: Every 20ms in main loop
└─ Data: Accel (±16G) + Gyro (±2000°/s)

Data Usage:
├─ Roll Angle: Calculated from accel X/Y/Z
├─ Pitch Angle: Calculated from accel values
├─ Yaw Angle: Integrated from gyro Z
├─ Fall Detection: Roll > 70° threshold
└─ Crash Detection: Deceleration > 0.8G
```

---

#### I2C BUS 1 (Wire1) - GPS Module ⚠️ CONFLICT ALERT

```
⚠️ CRITICAL ISSUE: GPIO 21/22 assigned to 3 different functions!

CURRENT (WRONG):
Wire1 (I2C Bus 1) - GPS Connection:
ESP32-S3              Resistor Network         GPS Module
───────────           ─────────────────        ──────────

GPIO 21 ──┬───────→ [4.7kΩ Pull-up]  ────→ SDA (I2C)
(SDA)   │          +3.3V              Address: 0x10
        │ BUT ALSO = CLUTCH_PIN!  ❌
        │
        │ [100Ω Protect]     ┌──────────────────────┐
        │          │         │                      │
        └─┬────────┤────→    │  Qwiic GPS Module   │
          │        │         │  (NEO-M9N, ZED-F9P) │
          │     [0.1µF Cap]  │                      │
          │        │         │  I2C Address: 0x10  │
GPIO 22 ──┼───────→ [4.7kΩ Pull-up]  ────→ SCL (I2C)
(SCL)   │          +3.3V
        │ BUT ALSO = BRAKE_PIN!  ❌
        │
        │ [100Ω Protect]
        │        │
        └──┬─────┤────→   GND
           │     │
        [0.1µF Cap]


✅ RECOMMENDED SOLUTION:
Move GPS I2C to GPIO 8/9:

GPIO 8  ──┬───────→ [4.7kΩ Pull-up]  ────→ SDA (I2C)
(SDA)   │          +3.3V
        │ [100Ω Protect]
        │          │
        └─┬────────┤────→   GPS SDA
          │        │
          │     [0.1µF Cap]
          │        │
GPIO 9  ──┼───────→ [4.7kΩ Pull-up]  ────→ SCL (I2C)
(SCL)   │          +3.3V
        │ [100Ω Protect]
        │        │
        └──┬─────┤────→   GPS SCL
           │     │
        [0.1µF Cap]

Configuration (after fix):
├─ Clock Speed: 100 kHz
├─ Address: 0x10 (Qwiic GPS default)
├─ Power: 3.3V from ESP32
├─ Communication: Every 20ms update() call
└─ Data: Latitude, Longitude, Altitude, Speed, Heading

Code Change Required:
FROM: Wire1.begin(21, 22, 100000);  // ❌ CONFLICTS
TO:   Wire1.begin(8, 9, 100000);    // ✅ FIXED

Data Usage:
├─ Position: Latitude, Longitude (WGS84)
├─ Altitude: Meters above sea level
├─ Speed: GPS speed in km/h
├─ Heading: Direction 0-360°
├─ Fix Quality: 0-4 scale
└─ Satellites: Number in view
```

---

## Protection Circuits

### Resistor Protection (All Digital Inputs)

```
For every digital input (switches, sensors):

Motorcycle Sensor ──→ [100Ω Series Resistor] ──→ ESP32 GPIO
(can be 12V)          (protects against spikes)      (3.3V max)

Purpose:
├─ Protect GPIO from voltage spikes
├─ Current limiting (max ~40mA per GPIO)
├─ ESD protection
└─ Noise filtering (with capacitor)

Typical Values:
├─ Switches: 100Ω resistor + 100nF cap to GND
├─ Sensors: 100Ω resistor + 100nF cap to GND
├─ I2C lines: 4.7kΩ pull-ups + 100nF caps
└─ Analog (ADC): 100Ω resistor + 100nF cap
```

### Voltage Level Shifting (5V → 3.3V)

```
For RPM and Wheel Speed Sensors (5V output):

5V Sensor Output ──→ [1kΩ] ──┬──→ ESP32 GPIO (3.3V max)
                              │
                           [2kΩ]
                              │
                             GND

Divider Calculation: Vout = 5V × (2kΩ/(1kΩ+2kΩ)) = 3.33V ≈ 3.3V ✓

OR use dedicated level shifter IC (TXB0108, etc.)

Clamp diode (optional):
5V Sensor Output ──→ [1kΩ] ──┬──→ ESP32 GPIO
                              │
                           1N4007 diode
                              │
                             3.3V
```

---

## Power Distribution

```
Motorcycle Battery (12V nominal, 11-14V operating)
        │
        ├──→ [Main Fuse 20A]
        │
        ├──→ [Voltage Regulator 12V → 5V @ 2A]
        │    └──→ [LDO 5V → 3.3V @ 500mA]
        │         └──→ ESP32 Power (3.3V)
        │         └──→ Sensor Power (3.3V)
        │         └──→ I2C Pull-ups (3.3V)
        │
        ├──→ [Relay Power Distribution]
        │    ├─→ Starter motor relay (12V @ 100mA)
        │    ├─→ Headlight relays (12V @ 200mA)
        │    ├─→ Blinker relays (12V @ 100mA)
        │    └─→ Brake light relay (12V @ 50mA)
        │
        └──→ GND (all systems)

Capacitor Bank (near ESP32):
├─ 100µF bulk capacitor (12V input rail)
├─ 10µF electrolytic (5V rail)
├─ 10µF electrolytic (3.3V rail)
├─ 100nF ceramic (each GPIO group)
└─ 100nF ceramic (each I2C bus)
```

---

## Complete Wiring Checklist

- [ ] GPIO 16-19: Switch inputs with 100Ω + 100nF caps
- [ ] GPIO 11: Kickstand switch with 100Ω + 100nF cap
- [ ] GPIO 21 ⚠️: CHOOSE - Clutch OR GPS (NOT BOTH)
- [ ] GPIO 22 ⚠️: CHOOSE - Brake OR GPS (NOT BOTH)
- [ ] GPIO 20: Wheel speed with level shifter (5V→3.3V)
- [ ] GPIO 21 or other: RPM pulse with level shifter
- [ ] GPIO 1 ADC: Gear ladder with 100nF cap filter
- [ ] GPIO 25-27: Blinker/Hazard controls (via relays)
- [ ] GPIO 30, 43-44: Headlight/Brake controls (via relays)
- [ ] GPIO 2: DRL control (via relay)
- [ ] GPIO 4: Starter relay (via transistor)
- [ ] GPIO 12-14: RGB LED with 330Ω resistors
- [ ] GPIO 28-29: IMU I2C with 4.7kΩ pull-ups + 100nF caps
- [ ] GPIO 8-9 or 21-22: GPS I2C (after conflict resolution)
- [ ] All GND: Common point to battery negative
- [ ] All power: Fused at battery, regulated through voltage regulator

---

## Testing Procedure

1. **Voltage Measurements**:
   - Verify 3.3V at ESP32 power pins
   - Verify 12V at relay inputs
   - Verify <3.3V on all GPIO inputs at rest

2. **I2C Communication**:
   - Test IMU on Wire (GPIO 28/29)
   - Test GPS on alternative pins (GPIO 8/9 or other - NOT 21/22)
   - Use I2C scanner to verify addresses: 0x69 (IMU), 0x10 (GPS)

3. **Sensor Input Testing**:
   - Press each switch, verify GPIO goes LOW
   - Spin wheel, verify GPIO 20 pulses
   - Change gears, verify GPIO 1 ADC value changes
   - Engage clutch, verify GPIO 21 (if used) goes LOW

4. **Output Testing**:
   - Set GPIO 25-27 HIGH, verify blinker/hazard relays click
   - Set GPIO 30 HIGH, verify low beam lights
   - Set GPIO 43 HIGH, verify high beam lights
   - Set GPIO 4 HIGH, verify starter relay clicks

5. **Integration Testing**:
   - All lights control via BLE commands
   - All sensors report values via WiFi OBD-II
   - GPS data streaming via custom PIDs
   - Fault detection working (IMU generates falls/crashes)
