# Motorcycle ECU System Architecture & Wiring Diagram

## Overall System Block Diagram

```
┌────────────────────────────────────────────────────────────────────────────────┐
│                        MOTORCYCLE ELECTRICAL SYSTEM                            │
└────────────────────────────────────────────────────────────────────────────────┘
                                      │
                    ┌─────────────────┼─────────────────┐
                    │                 │                 │
                    ▼                 ▼                 ▼
            ┌──────────────┐  ┌──────────────┐  ┌──────────────┐
            │   12V Power  │  │   Switches   │  │   Sensors    │
            │   (Battery)  │  │ & Controls   │  │ & Signals    │
            └──────┬───────┘  └──────┬───────┘  └──────┬───────┘
                   │                 │                 │
                   │    ┌────────────┴─────────────────┤
                   │    │                              │
                   ▼    ▼                              ▼
         ┌──────────────────────────────────────────────────────┐
         │     POWER DISTRIBUTION & VOLTAGE REGULATION          │
         │                                                       │
         │  12V Input ────→ [Fuse] ────→ [VR 12V→5V] ────┐    │
         │                                                 │    │
         │                            ┌──────[LDO 5V→3.3V]─┐  │
         │                            │                    │  │
         │  GND Rail (Common Return)  │   ┌─────────────┐  │  │
         │  ◄────────────────────────┐│   │  Capacitors │  │  │
         │                           ││   │  & Filters  │  │  │
         │                           ││   └─────────────┘  │  │
         │                           └┼────────────────────┘  │
         └──────────┬────────────────┬┴──────────────────────┘
                    │                │
                    │   ┌────────────┤
                    │   │   3.3V     │    5V
                    ▼   ▼            ▼
         ┌────────────────────────────────────────────────────────┐
         │            ESP32-S3 MICROCONTROLLER                    │
         │          ┌───────────────────────────┐                │
         │          │   Dual Core 240MHz MCU    │                │
         │          │   WiFi 6 / BLE 5          │                │
         │          │   4MB Flash, 2MB SRAM     │                │
         │          └───────────────────────────┘                │
         │                                                        │
         │  GPIO Ports:                                           │
         │  ├─ Inputs (Switches, Sensors)                        │
         │  ├─ Outputs (Lights, Control Relays)                 │
         │  ├─ I2C Bus 0 (IMU on GPIO 28/29)                    │
         │  ├─ I2C Bus 1 (GPS on GPIO 8/9) ✅ FIXED             │
         │  ├─ ADC (Gear detection on GPIO 1)                   │
         │  └─ UART (Serial debug on GPIO 3/42)                 │
         └────┬─────────────┬──────────────┬────────────────────┘
              │             │              │
    ┌─────────┼─────────────┼──────────────┼────────────────┐
    │         │             │              │                │
    ▼         ▼             ▼              ▼                ▼
   I2C0    I2C1(Wire1)    GPIO Inputs   GPIO Outputs    ADC Input
   (Wire)   (Fixed)       Digital In    Digital/PWM     Analog In
    │         │            │              │                │
    │         │            │              │                │
┌───┴───┐  ┌──┴───┐    ┌────┴────┐   ┌────┴─────┐    ┌────┴────┐
│ IMU   │  │ GPS  │    │ Switches│   │  Relays  │    │ Gear    │
│ BMI160│  │Module│    │ Sensors │   │ & Lights │    │ Ladder  │
└───────┘  └──────┘    └─────────┘   └──────────┘    └─────────┘
```

---

## Detailed Component Layout

### Power Distribution Section

```
┌─────────────────────────────────────────────────────────────┐
│              POWER MANAGEMENT SUBSYSTEM                     │
├─────────────────────────────────────────────────────────────┤
│                                                              │
│  Motorcycle Battery (12V nominal, 11-14.5V operating)       │
│       ││     Capacity: ~5-10 Ah (50-100 Wh)                 │
│       ││     Chemistry: Lead-acid or Li-ion                 │
│       ││                                                     │
│       └──→ [Main Fuse 20A] ─→ Protection                    │
│                             └─→ Prevents short-circuit      │
│                                                              │
│       Branch 1: Logic Power                                 │
│       ├─→ [Voltage Regulator: 12V→5V @ 2A]                  │
│       │   (e.g., LM7805 or buck converter)                 │
│       │   ├─→ [LDO: 5V→3.3V @ 500mA]                       │
│       │   │   (e.g., AMS1117-3.3)                          │
│       │   │   ├─→ ESP32-S3 (3.3V @ 0.3-0.5A)               │
│       │   │   ├─→ Sensors (3.3V @ 20-50mA)                 │
│       │   │   └─→ I2C pull-ups (3.3V @ 5-10mA)             │
│       │   │                                                 │
│       │   └─→ [Filtering Capacitors]                        │
│       │       ├─→ 100µF bulk (12V)                         │
│       │       ├─→ 10µF ceramic (5V)                        │
│       │       └─→ 10µF ceramic (3.3V)                      │
│       │                                                     │
│       Branch 2: High-Current Power (Lights, Motor)         │
│       ├─→ [Relay Bank]                                      │
│       │   ├─→ Starter motor relay (12V @ 100mA coil)       │
│       │   ├─→ Headlight relay (12V @ 50mA coil)            │
│       │   ├─→ Blinker relays (12V @ 30mA coil each)        │
│       │   └─→ Brake light relay (12V @ 20mA coil)          │
│       │                                                     │
│       │   [Fuse Distribution]                              │
│       │   ├─→ Starter: 15A fuse                            │
│       │   ├─→ Headlights: 20A fuse                         │
│       │   ├─→ Blinkers: 10A fuse                           │
│       │   └─→ Brake light: 10A fuse                        │
│       │                                                     │
│       └─→ [Ground Return] ─→ All devices → Battery -       │
│                                                              │
└─────────────────────────────────────────────────────────────┘
```

---

### Input Subsystem (Switch Inputs)

```
┌──────────────────────────────────────────────────────────────┐
│              INPUT SUBSYSTEM (SWITCH/SENSOR)                 │
├──────────────────────────────────────────────────────────────┤
│                                                               │
│  HANDLEBAR SWITCHES (all active LOW):                        │
│  ├─ Left Turn Signal           ──→ GPIO 19                   │
│  ├─ Right Turn Signal          ──→ GPIO 18                   │
│  ├─ High Beam Button           ──→ GPIO 16                   │
│  └─ Clutch Lever              ──→ GPIO 21 ✓                 │
│                                                               │
│  CHASSIS / BODY SWITCHES:                                    │
│  ├─ Kickstand Switch           ──→ GPIO 11                   │
│  ├─ Hazard Switch (Dashboard)  ──→ GPIO 17                   │
│  ├─ Brake Switch               ──→ GPIO 22 ✓                 │
│  │  (Combines front + rear via OR gate)                      │
│  │                                                            │
│  │  OR Gate Circuit:                                         │
│  │  ├─ Front brake switch      ─→ Input A                    │
│  │  ├─ Rear brake switch       ─→ Input B                    │
│  │  └─ Output                  ─→ GPIO 22                    │
│  │                                                            │
│  PULSE SENSORS (active HIGH):                                │
│  ├─ Wheel Speed (Hall effect)  ──→ GPIO 20                   │
│  │  └─ 20 pulses per revolution                              │
│  │  └─ Level shifted 5V→3.3V                                 │
│  │                                                            │
│  └─ RPM Sensor (Ignition pulse) ──→ GPIO XX (needs fixing!)  │
│     └─ 2 pulses per revolution                               │
│     └─ Level shifted 5V→3.3V                                 │
│                                                               │
│  ANALOG SENSOR (Gear Detection):                             │
│  └─ Resistor Ladder ADC        ──→ GPIO 1                    │
│     └─ 7 positions (N + 6 gears)                             │
│     └─ 0-3.3V analog input                                   │
│     └─ 10-bit ADC (0-1023)                                   │
│                                                               │
│  SIGNAL CONDITIONING FOR EACH INPUT:                         │
│  ┌─→ [100Ω Series Resistor] ─→ Protection from spikes       │
│  ├─→ [100nF Capacitor to GND] ─→ Noise filtering            │
│  └─→ [GPIO Pull-Up] ─→ 3.3V with ~10kΩ internal             │
│                                                               │
└──────────────────────────────────────────────────────────────┘
```

---

### Output Subsystem (Lighting & Control)

```
┌──────────────────────────────────────────────────────────────┐
│           OUTPUT SUBSYSTEM (LIGHTS & RELAYS)                 │
├──────────────────────────────────────────────────────────────┤
│                                                               │
│  GPIO OUTPUT PINS → RELAY DRIVERS → HIGH-CURRENT LOADS       │
│                                                               │
│  BLINKER/HAZARD LIGHTS:                                      │
│  ├─ GPIO 25 (PWM) ──→ [Relay Driver] ──→ Left Blinker       │
│  ├─ GPIO 26 (PWM) ──→ [Relay Driver] ──→ Right Blinker      │
│  └─ GPIO 27 (Digital) ──→ [Relay Driver] ──→ Hazard (both)  │
│     └─ Frequency: 1 Hz (on 500ms, off 500ms)                │
│     └─ ~3-5A per blinker @ 12V                              │
│                                                               │
│  HEADLIGHTS:                                                 │
│  ├─ GPIO 30 (Digital) ──→ [Relay Driver] ──→ Low Beam       │
│  │  └─ Auto on 5 sec after engine start                     │
│  │  └─ Never turns off (safety feature)                     │
│  │  └─ ~5-10A @ 12V (H4 55W bulb)                           │
│  │                                                            │
│  ├─ GPIO 43 (Digital) ──→ [Relay Driver] ──→ High Beam      │
│  │  └─ Controlled by GPIO 16 (high beam switch)             │
│  │  └─ Overrides/supplements low beam                       │
│  │  └─ ~5-10A @ 12V (H4 55W bulb)                           │
│  │                                                            │
│  BRAKE LIGHT:                                                │
│  └─ GPIO 44 (Digital) ──→ [Relay Driver] ──→ Brake Light    │
│     └─ Triggered by GPIO 22 (brake switch)                  │
│     └─ ~3A @ 12V (LED or incandescent)                      │
│                                                               │
│  DAYTIME RUNNING LIGHT (DRL):                                │
│  └─ GPIO 2 (Digital) ──→ [Relay Driver] ──→ DRL             │
│     └─ Always on when engine running                        │
│     └─ Disableable via BLE config                           │
│     └─ ~1-3A @ 12V (LED preferred)                          │
│                                                               │
│  STATUS LED (RGB):                                           │
│  ├─ GPIO 13 (PWM) ──→ [330Ω] ──→ Red LED ──→ GND            │
│  │  └─ Fault indicator (fall/crash detected)                │
│  │  └─ 20mA max @ 5V (PWM brightness control)               │
│  │                                                            │
│  ├─ GPIO 14 (PWM) ──→ [330Ω] ──→ Green LED ──→ GND          │
│  │  └─ Normal operation indicator                           │
│  │  └─ 20mA max @ 5V                                        │
│  │                                                            │
│  └─ GPIO 12 (PWM) ──→ [330Ω] ──→ Blue LED ──→ GND           │
│     └─ Custom status/debug indicator                        │
│     └─ 20mA max @ 5V                                        │
│                                                               │
│  STARTER MOTOR CONTROL:                                      │
│  └─ GPIO 4 (Digital) ──→ [Transistor Driver] ──→ Relay      │
│     ├─ Relay Driver: 2N2222 NPN transistor                  │
│     │  └─ Base: through 470Ω resistor from GPIO 4           │
│     │  └─ Collector: 12V relay coil                         │
│     │  └─ Emitter: GND                                      │
│     ├─ Relay: 12V SPDT, 100mA coil                          │
│     │  └─ Contact rating: 30A (for starter motor)           │
│     ├─ Flyback Protection: 1N4007 diode across relay coil   │
│     └─ Fuse: 15A between battery and relay                  │
│        └─ Starter crank timeout: 2-3 seconds                │
│                                                               │
│  RELAY DRIVER CIRCUIT (for each light relay):                │
│  ├─ Input: GPIO (3.3V logic level)                          │
│  ├─ Driver: NPN transistor (2N2222 or BC547)                │
│  │  ├─ Base: through 1kΩ resistor from GPIO                 │
│  │  ├─ Collector: 12V relay coil                            │
│  │  └─ Emitter: GND                                         │
│  ├─ Relay: 12V coil, ~30-50mA                               │
│  │  └─ Contacts: Single-pole or multi-pole                  │
│  ├─ Flyback: 1N4007 diode across coil (reverse polarity)    │
│  └─ Fuse: In 12V input line before relay                    │
│                                                               │
└──────────────────────────────────────────────────────────────┘
```

---

### Communication Subsystem (I2C)

```
┌──────────────────────────────────────────────────────────────┐
│           COMMUNICATION SUBSYSTEM (I2C BUSES)                │
├──────────────────────────────────────────────────────────────┤
│                                                               │
│  I2C BUS 0 (Wire) - IMU SENSOR                               │
│  ├─ SDA (Data): GPIO 28 ──→ [4.7kΩ Pull-Up] ──→ BMI160 SDA  │
│  │              Line Voltage: Open-Drain, pulled to 3.3V    │
│  │              Capacitance: ~100nF to GND                  │
│  │              Protection: 100Ω series resistor            │
│  │                                                           │
│  ├─ SCL (Clock): GPIO 29 ──→ [4.7kΩ Pull-Up] ──→ BMI160 SCL │
│  │              Line Voltage: Open-Drain, pulled to 3.3V    │
│  │              Capacitance: ~100nF to GND                  │
│  │              Protection: 100Ω series resistor            │
│  │                                                           │
│  ├─ Speed: 100 kHz (standard mode)                          │
│  ├─ Slave Address: 0x69 (BMI160 default)                    │
│  ├─ Power: 3.3V (from LDO output)                           │
│  │                                                           │
│  ├─ Device: BMI160 6-Axis IMU                               │
│  │  ├─ Accelerometer: ±16G range                            │
│  │  ├─ Gyroscope: ±2000°/s range                            │
│  │  ├─ Update Rate: 1Hz to 1kHz configurable                │
│  │  ├─ Used for:                                            │
│  │  │  ├─ Fall detection (roll angle > 70°)                │
│  │  │  ├─ Crash detection (accel spike > 0.8G)             │
│  │  │  ├─ Lean angle calculation                           │
│  │  │  └─ GPS context data (speed verification)            │
│  │  └─ Data Rate: ~20ms per update (50 Hz)                 │
│  │                                                           │
│  I2C BUS 1 (Wire1) - GPS MODULE ✅ FIXED                     │
│  ├─ SDA (Data): GPIO 8 ──→ [4.7kΩ Pull-Up] ──→ GPS SDA      │
│  │              (Changed from GPIO 21 - CONFLICT RESOLVED)  │
│  │              Line Voltage: Open-Drain, pulled to 3.3V    │
│  │              Capacitance: ~100nF to GND                  │
│  │              Protection: 100Ω series resistor            │
│  │                                                           │
│  ├─ SCL (Clock): GPIO 9 ──→ [4.7kΩ Pull-Up] ──→ GPS SCL     │
│  │              (Changed from GPIO 22 - CONFLICT RESOLVED)  │
│  │              Line Voltage: Open-Drain, pulled to 3.3V    │
│  │              Capacitance: ~100nF to GND                  │
│  │              Protection: 100Ω series resistor            │
│  │                                                           │
│  ├─ Speed: 100 kHz (standard mode)                          │
│  ├─ Slave Address: 0x10 (Qwiic GPS default)                 │
│  ├─ Power: 3.3V (from LDO output)                           │
│  │                                                           │
│  ├─ Device: Qwiic GPS Module (NEO-M9N, ZED-F9P, etc)        │
│  │  ├─ Output: Latitude, Longitude, Altitude               │
│  │  ├─ Speed: GPS speed in km/h                            │
│  │  ├─ Heading: Direction 0-360°                           │
│  │  ├─ Fix Quality: 0-4 scale                              │
│  │  ├─ Satellites: Number in view                          │
│  │  ├─ Update Rate: 1 Hz nominal                           │
│  │  ├─ Used for:                                            │
│  │  │  ├─ Track recording (with IMU lean angle)             │
│  │  │  ├─ Speed validation (vs wheel encoder)               │
│  │  │  ├─ Navigation/mapping                                │
│  │  │  └─ Historical route playback                         │
│  │  └─ Data Rate: ~1 sec per update (1 Hz)                 │
│  │                                                           │
│  I2C TOPOLOGY:                                               │
│  ┌─────────────────────────────────────────┐                │
│  │   Pull-Up Voltage (3.3V)                │                │
│  │   ├─→ [4.7kΩ] ────┬─── SDA (Wire)     │                │
│  │   ├─→ [4.7kΩ] ────┼─── SCL (Wire)     │                │
│  │   └─────────────────┤                   │                │
│  │                     │                   │                │
│  │   ESP32-S3          ├─→ BMI160 (0x69)  │                │
│  │   ├─ GPIO 28 ─┐     │                   │                │
│  │   ├─ GPIO 29 ─┤     ├─→ (Future slaves) │                │
│  │   │            │     │                   │                │
│  │   ├─ GPIO 8 ──┼─────┤                   │                │
│  │   ├─ GPIO 9 ──┼─┐   │                   │                │
│  │   │            │ └─→ GPS (0x10)         │                │
│  │   └──────────────┤                       │                │
│  │         GND ─────┴─→ GND (all devices) │                │
│  └─────────────────────────────────────────┘                │
│                                                               │
└──────────────────────────────────────────────────────────────┘
```

---

## Interconnection Summary

```
                    ┌─────────────────────┐
                    │   Motorcycle Body   │
                    └──────────┬──────────┘
                               │
        ┌──────────────────────┼──────────────────────┐
        │                      │                      │
        ▼                      ▼                      ▼
    ┌─────────┐            ┌─────────┐          ┌─────────┐
    │ Switches│            │ Sensors │          │ Actuators
    │ 7 total │            │ 3 types │          │ 8 relays
    └────┬────┘            └────┬────┘          └────┬────┘
         │                      │                    │
         │ [Signal Cond] [Cond] │  [Motor Driver]   │
         │ 100Ω, 100nF │       │                    │
         │            ▼        ▼                    ▼
         │       ┌─────────────────────────┐    [12V Relays]
         │       │                         │    [H-Bridge]
         │       │   ESP32-S3 ECU          │    [Transistors]
         │       │   ┌─────────────────┐   │        │
         │       │   │  GPIO Pins      │   │        │
         │   ┌───┤   │  I2C Buses      │   ├────────┘
         │   │   │   │  ADC Inputs     │   │
         │   │   │   │  UART Debug     │   │
         │   │   │   └─────────────────┘   │
         │   │   │                         │
         │   │   │  ┌───────────────────┐  │
         │   │   │  │  Firmware/Logic   │  │
         │   │   │  │  - Lighting ctrl  │  │
         │   │   │  │  - GPS tracking   │  │
         │   │   │  │  - Fault detect   │  │
         │   │   │  │  - OBD-II/BLE     │  │
         │   │   │  └───────────────────┘  │
         │   │   │                         │
         │   │   └─────────────────────────┘
         │   │
         │   └─→ WiFi/BLE Antenna
         │       └─→ OBD-II Diagnostic
         │       └─→ Mobile App Control
         │
         └─→ 3.3V Sensor Power
         └─→ 12V Relay Power
         └─→ Common GND Return
```

---

## GPIO Summary with Fixes Applied

```
GPIO USAGE (TOTAL: 45 pins, ~20 assigned)

Inputs:  GPIO 1, 11, 16, 17, 18, 19, 20, 21, 22 (9 pins)
Outputs: GPIO 2, 4, 12, 13, 14, 25, 26, 27, 30, 43, 44 (11 pins)
I2C0:    GPIO 28, 29 (2 pins)
I2C1:    GPIO 8, 9 (2 pins) ✅ CHANGED FROM 21/22

Total Used: 20 pins
Available:  25 pins (for expansion, debugging, etc.)

⚠️ CRITICAL FIX APPLIED:
  Old: Wire1.begin(21, 22) → Conflicted with CLUTCH & BRAKE
  New: Wire1.begin(8, 9)   → No conflicts, clean operation
```

---

## System Data Flow

```
SENSOR DATA FLOW:
Sensors (IMU, GPS, Wheels)
    ↓
[Update functions read raw data]
    ↓
[Processing (filtering, calibration)]
    ↓
[Service layer aggregation]
    ↓
[Main loop integration]
    ↓
├─→ Real-time control (lighting, relays)
├─→ OBD-II custom PIDs (diagnostics)
├─→ BLE configuration commands
└─→ NVS persistent storage (statistics)

CONTROL FLOW:
User Input (BLE, switch, sensor)
    ↓
[Main loop processes]
    ↓
[Service layer decides]
    ↓
[GPIO outputs update]
    ↓
[Relay drivers energize]
    ↓
[Motorcycle actuators respond]
    ↓
[Feedback via status LED & BLE]
```

---

## Files Provided

| Document | Purpose | Content |
|----------|---------|---------|
| **PINOUT_SCHEMATIC.md** | Detailed reference | Complete GPIO table, issues, solutions |
| **SCHEMATIC_ASCII.txt** | Visual diagrams | ASCII circuit diagrams, block layouts |
| **GPIO_CONNECTIONS_MAP.md** | Wiring reference | Wire-by-wire connections, testing |
| **PINOUT_QUICK_REFERENCE.md** | Quick lookup | Summary tables, quick fixes, checklist |
| **SYSTEM_ARCHITECTURE_DIAGRAM.md** | This file | Block diagrams, data flow, interconnections |

---

## Implementation Order

1. **Review all schematics** (understand the system)
2. **Fix critical GPIO conflict** (Wire1 pins 8/9 not 21/22)
3. **Gather components** (resistors, capacitors, relays, etc.)
4. **Assemble power distribution** (voltage regulators, fuses, capacitors)
5. **Build sensor conditioning circuits** (pull-ups, protection, filters)
6. **Wire all I2C devices** (IMU, GPS with correct pull-ups)
7. **Wire all I/O connections** (switches, lights, relays)
8. **Test each subsystem independently** (power, I2C, GPIO)
9. **Integration testing** (full system end-to-end)
10. **Road testing** (safe location, controlled conditions)

---

## Key Design Decisions

✅ **Separate I2C buses** (IMU on Wire, GPS on Wire1)
  → Avoids address conflicts
  → Isolates critical sensors
  → Allows independent timing

✅ **Relay-based outputs** (GPIO → relay → 12V load)
  → Protects GPIO from high current
  → Simple, reliable switching
  → Easy troubleshooting

✅ **Input protection** (100Ω + 100nF on all GPIO)
  → Protects from voltage spikes
  → Filters electrical noise
  → Standard design practice

✅ **Ring buffer for GPS** (100-point history)
  → Memory-efficient (limited RAM)
  → Fast access for data playback
  → Wrap-around older data

✅ **Smart logging frequency** (2Hz normal, 10Hz during events)
  → Balances detail with storage
  → High-res during interesting events
  → Low-res during normal cruising

---

## Next Steps

1. ✅ Understand system architecture (read this document)
2. ✅ Review all wiring diagrams (GPIO_CONNECTIONS_MAP.md)
3. ⏳ Decide on additional GPIO uses (RPM sensor location, etc.)
4. ⏳ Design PCB layout with correct pin assignments
5. ⏳ Order all components
6. ⏳ Assemble and test hardware
7. ⏳ Integration testing with firmware
