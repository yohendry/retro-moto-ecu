# Motorcycle ECU - ESP32-S3 Firmware

This project implements a **custom motorcycle ECU** using an **ESP32-S3**, inspired by the Motogadget M-Unit, with advanced features including smart blinkers, starter safety, and configurable shift light.

It is designed for **aftermarket installation**, controlling signals to a separate relay/fuse box without switching high-current loads directly.

---

## Features

### 1. Smart Blinkers
- Supports four modes:
  - `DIRECT_MODE`: direct pass-through (left signal → left light, both can be on)
  - `TIME_MODE`: turns off after X seconds
  - `DISTANCE_MODE`: turns off after traveling X meters
  - `SMART_MODE`: uses **IMU yaw** and distance to cancel blinkers automatically
- **Hazard lights** optional:
  - Activated via hazard switch (if installed)
  - Or by **triple press** of left/right blinker in <1 sec
  - Hazard cancels with another switch press

### 2. Starter Safety
- Optional **stand sensor** prevents starting when kickstand is down
- Requires **clutch pressed or gear in neutral** to engage starter

### 3. Shift Light LED RGB
- RGB LED indicates optimal gear change:
  - **Green**: RPM within safe operating range
  - **Yellow**: Approaching RPM threshold
  - **Red**: Exceeding RPM limit → shift required
- Configurable motor parameters:
  - `MAX_TORQUE`, `MAX_KW`, `RPM_LIMIT_UP`, `RPM_LIMIT_DOWN`
- Automatically calculates RPM targets per gear

### 4. Fall & Crash Detection (when IMU installed)
- **Fall Detection**: Monitors roll angle (motorcycle tip-over)
  - Triggers when roll exceeds 70° (configurable)
  - Activates red warning light
  - Logs event to NVS with timestamp
  - Requires manual reset via BLE command
- **Crash Detection**: Monitors deceleration (sudden impact)
  - Triggers when deceleration exceeds 0.8G (configurable)
  - Activates red warning light
  - Logs event to NVS with timestamp
  - Both fall and crash can be detected simultaneously
- Warning light takes priority over shift light when fault active
- Custom OBD-II PIDs for diagnostics (0221-0225)

### 5. Configurable Settings
- All important parameters stored in **NVS (non-volatile storage)**
- Update values **on-the-fly** via **BLE** characteristic
- Configurable values (all uppercase snake_case):
  - `MAX_TORQUE`
  - `MAX_KW`
  - `RPM_LIMIT_UP`
  - `RPM_LIMIT_DOWN`
  - `TIME_LIMIT`
  - `DISTANCE_LIMIT`
  - `YAW_THRESHOLD`
  - `NUM_CYLINDERS`
  - `WHEEL_CIRCUMFERENCE`
  - `CLEAR_FAULT` (reset fault state)
  - `FALL_THRESHOLD` (degrees)
  - `CRASH_THRESHOLD` (G-force)

---

## Hardware Requirements

| Component | Description |
|-----------|-------------|
| ESP32-S3-WROOM | Main ECU |
| BMI160 IMU | For SMART_MODE blinkers and crash/fall detection |
| RGB LED | Shift light indicator (PWM controlled) |
| Relays/Fuse box | Handles actual high-current lights and starter |
| Switches | Left/Right/Hazard (optional)/Clutch/Brake/Stand (optional) |
| Resistor Ladder | Single-pin gear detection (7x resistors + 1 capacitor) |
| Wheel & RPM sensors | Speed and RPM measurements |

**Suggested ESP32-S3 pin mapping:**

| Function | Pin |
|----------|-----|
| Left Blinker Switch | 19 |
| Right Blinker Switch | 18 |
| Hazard Switch (optional) | 17 |
| Clutch | 21 |
| Front Brake | 22 |
| Rear Brake | 23 |
| Stand (optional) | 11 |
| Gear Detection (ADC Ladder) | 1 |
| Wheel Sensor | 20 |
| RPM Sensor | 21 |
| IMU SDA/SCL | 28 / 29 |
| Left Blinker Output | 25 |
| Right Blinker Output | 26 |
| Hazard Output | 27 |
| High Beam | 43 |
| Brake Light | 44 |
| DRL | 2 |
| Starter | 4 |
| Shift Light RGB | 13 / 14 / 12 |

---

## Software Setup

1. Install **Arduino IDE** with **ESP32 Board Support** (esp32-s3 variant).
2. Include libraries:
   - `Preferences` (for NVS)
   - `BLEDevice` (for BLE updates)
   - `Wire` (I2C communication)
   - `BMI160Gen` (IMU library)
3. Flash the firmware to ESP32-S3.

---

## BLE Configuration

- Service UUID: `12345678-1234-1234-1234-1234567890ab`
- Characteristic UUID: `abcd1234-5678-90ab-cdef-1234567890ab`
- Example write strings to configure parameters:
```text
MAX_TORQUE=55
MAX_KW=28
RPM_UP=9500
RPM_DOWN=3500
TIME_LIMIT=5000
DISTANCE_LIMIT=60
YAW_THRESHOLD=10
NUM_CYLINDERS=2
WHEEL_CIRCUMFERENCE=2.1
BLINKER_MODE=0                  (0=DIRECT, 1=TIME, 2=DISTANCE, 3=SMART)
TRIP_RESET_A=1
TRIP_RESET_B=1
CLEAR_FAULT=1                   (1=all faults, 2=crash only, 4=fall only)
FALL_THRESHOLD=70               (degrees, 0-90)
CRASH_THRESHOLD=0.8             (G-force, 0-2.0)
```

---

## OBD-II Diagnostics

Custom PIDs for fault detection (WiFi ELM327):

| PID | Name | Command | Response | Notes |
|-----|------|---------|----------|-------|
| 0221 | Fault Status | `0221` | `41 21 XX` | 0=none, 1=fall, 2=crash, 3=both |
| 0222 | Roll Angle | `0222` | `41 22 XX XX` | Degrees (signed 16-bit) |
| 0223 | Acceleration | `0223` | `41 23 XX` | m/s² mapped to 0-255 |
| 0224 | Fault Timestamp | `0224` | `41 24 XX XX XX XX` | Milliseconds (32-bit) |
| 0225 | Event Counts | `0225` | `41 25 XX XX` | Fall count, Crash count |

**Example**: Connect via telnet to ECU WiFi (port 35000) and query fault status:
```
telnet 192.168.4.1 35000
0221
→ 41 21 00  (no fault)
→ 41 21 01  (fall detected)
```

---

## Safety Notes

- This ECU **does not switch high currents directly**. Use a **relay/fuse box** for all lights and starter.
- Optional sensors (stand, hazard) can be left unconnected. Firmware automatically handles missing inputs.
- Always test with power disconnected before wiring high-current components.

---

## License

MIT License — free to use and adapt for personal projects.

