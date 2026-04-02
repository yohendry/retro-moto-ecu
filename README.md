# Retro Moto ECU - Advanced Motorcycle Engine Control Unit

**Open-source motorcycle ECU on ESP32-S3** with intelligent lighting, fall/crash detection, OBD-II diagnostics, and GPS tracking.

## 🚀 Quick Links

**New to this project?**
- [QUICK_START.md](QUICK_START.md) - Get running in 30 minutes

**Documentation by Feature:**
- [Lighting System](docs/LIGHTING.md) - 10 outputs, indicators, RGB status
- [Fault Detection](docs/FAULT_DETECTION.md) - Fall & crash monitoring
- [OBD-II Interface](docs/OBD2.md) - Diagnostic codes (P1601, P1602)
- [BLE Commands](docs/BLE_COMMANDS.md) - Configuration via Bluetooth

**Technical:**
- [Architecture](docs/ARCHITECTURE.md) - 4-layer modular design
- [Hardware Setup](docs/HARDWARE.md) - Schematics & pinout
- [Troubleshooting](docs/TROUBLESHOOTING.md) - Common issues & fixes

---

## ✨ Features

| Feature | Details |
|---------|---------|
| **Smart Lighting** | 10 independent outputs, 4 blinker modes, RGB status LED |
| **Fall Detection** | Roll angle > 70°, red warning light, NVS logging |
| **Crash Detection** | Deceleration > 0.8G, automatic event logging |
| **OBD-II Codes** | P1601 (fall), P1602 (crash), standard diagnostic interface |
| **WiFi ELM327** | Real-time diagnostics on port 35000 |
| **GPS Tracking** | Optional module, track logging with context |
| **BLE Config** | Live threshold adjustment, command-based control |
| **NVS Persistence** | Settings survive power loss |

---

## 📋 5-Minute Setup

```bash
# 1. Flash firmware
platformio run -t upload -e esp32-s3

# 2. Connect IMU (optional for fault detection)
# GPIO 28 (SDA) ← BMI160 SDA
# GPIO 29 (SCL) ← BMI160 SCL

# 3. Connect to WiFi
WiFi: ScramblerJhonjansonBCM | Password: 13374200

# 4. Test
# Tip bike > 70° → Red LED lights up
# Query: nc 192.168.4.1 35000 → send "19" → see fault codes
# Clear: Send BLE "CLEAR_FAULT=1"
```

See [QUICK_START.md](QUICK_START.md) for detailed walkthrough.

---

## 🏗️ Architecture

```
┌─────────────────────────────────────────────┐
│  Application (main.cpp)                     │
│  Orchestrates services & ELM327/BLE         │
├─────────────────────────────────────────────┤
│  Services                                   │
│  LightControl | FaultDetection | GPS        │
├─────────────────────────────────────────────┤
│  Interfaces (ILight, IIMU, IGPS)            │
│  Clean abstraction layer                    │
├─────────────────────────────────────────────┤
│  Drivers                                    │
│  MOSFETLight | BMI160Motion | GPSModule     │
└─────────────────────────────────────────────┘
```

**Why modular?** Swap hardware easily, unit test logic, reuse components.

---

## 🔌 Hardware Essentials

| Component | Purpose |
|-----------|---------|
| **ESP32-S3** | Main controller (WiFi, BLE, I2C) |
| **BMI160 IMU** | Fall/crash detection (optional) |
| **10× MOSFET Gates** | Control 12V loads (lights, starter) |
| **Dashboard Indicators** | Ground switch or 12V switch support |

**Full schematic**: [docs/HARDWARE.md](docs/HARDWARE.md)

---

## 📱 BLE Commands (Examples)

```
HEADLIGHT_DELAY=5          # Lights on 5 sec after start

CLEAR_FAULT=1              # Clear all fault codes
FALL_THRESHOLD=75          # Adjust fall sensitivity
CRASH_THRESHOLD=1.0        # Adjust crash sensitivity

BLINKER_MODE=3             # Smart mode (0=direct, 1=timed, 2=distance, 3=smart)
TIME_LIMIT=5000            # Auto-cancel after 5 seconds
DISTANCE_LIMIT=50          # Auto-cancel after 50 meters
```

**Full command list**: [docs/BLE_COMMANDS.md](docs/BLE_COMMANDS.md)

---

## 🔧 OBD-II Diagnostics

**Connect**: `nc 192.168.4.1 35000` (WiFi ELM327)

**Read Fault Codes** (Service 0x19):
```
Request:  19
Response: 59 02 16 01 16 02
          └─ P1601 (fall) + P1602 (crash)
```

**Clear Fault Codes** (Service 0x14):
```
Request:  14
Response: 54             # Success
```

**Real-Time Sensor Data** (Custom PIDs):
- `0221` → Fault status (0-3)
- `0222` → Roll angle (degrees)
- `0223` → Acceleration (0-1G)
- `0224` → Fault timestamp
- `0225` → Event counters (fall/crash)

**Full PID reference**: [docs/OBD2.md](docs/OBD2.md)

---

## 📦 What's Included

```
src/
├── interfaces/           ← Clean abstractions
│   ├── ILight.h         (lighting interface)
│   ├── IIMU.h           (sensor interface)
│   └── IGPS.h           (location interface)
├── drivers/             ← Hardware implementations
│   ├── MOSFETLight.h    (GPIO → 12V converter)
│   ├── BMI160Motion.h   (IMU driver)
│   ├── GPSModule.h      (GPS driver)
│   └── IndicatorLightAdapters.h  (ground vs 12V)
├── services/            ← Business logic
│   ├── LightControlService.h
│   ├── FaultDetectionService.h
│   └── GPSTrackingService.h
└── main.cpp            ← Application entry

docs/
├── ARCHITECTURE.md      ← Design overview
├── HARDWARE.md          ← Schematics & wiring
├── LIGHTING.md          ← Light circuits & adapters
├── FAULT_DETECTION.md   ← Fall/crash system
├── OBD2.md              ← Diagnostic codes
├── BLE_COMMANDS.md      ← Command reference
└── TROUBLESHOOTING.md   ← Issues & fixes
```

---

## 🧪 Testing Checklist

- [ ] WiFi AP broadcasts (SSID visible)
- [ ] BMI160 detects motion (roll angle changes)
- [ ] Fall triggers at >70° (red LED turns on)
- [ ] Crash triggers on hard braking (>0.8G)
- [ ] OBD-II shows P1601/P1602 codes
- [ ] BLE commands accepted
- [ ] Settings persist after reboot
- [ ] All 10 lights work independently

**Issues?** → [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md)

---

## ⚡ Power Notes

| Mode | Current | Notes |
|------|---------|-------|
| Idle (WiFi AP) | 200mA @ 5V | ~1W |
| Full load | 10A @ 12V + 200mA @ 5V | ~120W |

---

## 📄 License

MIT - Free for personal and commercial use.

---

## 🙋 Questions?

1. Check [QUICK_START.md](QUICK_START.md)
2. Check relevant [docs/](docs/) folder
3. Review [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md)
4. Check Serial monitor for error messages

---

**Status**: ✅ Production-ready (v1.0)
**Last Updated**: April 2026

