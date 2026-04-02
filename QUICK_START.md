# Quick Start - 30 Minutes to Working ECU

Get your motorcycle ECU up and running in 30 minutes.

## Prerequisites

- **ESP32-S3 board** (WROOM variant)
- **BMI160 IMU** (for fall/crash detection)
- **USB cable** (for flashing)
- **Multimeter** (for testing)
- **PlatformIO** or **Arduino IDE**

## Step 1: Flash Firmware (5 min)

```bash
# Using PlatformIO
platformio run -t upload -e esp32-s3

# Or using Arduino IDE
# Tools → Board → esp32 → ESP32-S3-WROOM
# Sketch → Upload
```

**Expected**: Serial output appears, no errors.

## Step 2: Connect Hardware (10 min)

### Minimum Setup (Fault Detection Only)

```
BMI160 IMU (I2C) ──→ ESP32-S3
  SDA  ──────→ GPIO 28
  SCL  ──────→ GPIO 29
  GND  ──────→ GND
  3.3V ──────→ 3.3V
```

### Full Setup (All Features)

```
Dashboard Indicators ──→ MOSFET Drivers (external flasher handles blinking)
  Left Blinker  ──→ GPIO 25
  Right Blinker ──→ GPIO 26
  Hazard        ──→ GPIO 27
  Low Beam      ──→ GPIO 30
  High Beam     ──→ GPIO 43
  Brake Light   ──→ GPIO 44
  DRL           ──→ GPIO 2

RGB Status LED (Warning Light)
  Red   ──→ GPIO 13
  Green ──→ GPIO 14
  Blue  ──→ GPIO 12

(Optional) GPS Module ──→ I2C
  SDA ──→ GPIO 21
  SCL ──→ GPIO 22
```

**Full pinout**: See [docs/HARDWARE.md](docs/HARDWARE.md)

## Step 3: Verify Connectivity (5 min)

### Check Serial Output

Open Serial monitor (115200 baud):

```
[Expected output]
...
Light control service (dual-layer MOSFET system) initialized
Fault detection system initialized with warning light
[WiFi AP started]
```

### Test WiFi Connection

```bash
# On your laptop/phone
WiFi Network: ScramblerJhonjansonBCM
Password:     13374200
IP:           192.168.4.1
Port:         35000 (for OBD-II)
```

## Step 4: Test Fall Detection (5 min)

### Hardware Test

1. **Engine running** (or just powered on)
2. **Slowly tip bike** to > 70° roll angle
3. **Red LED** should turn ON
4. **Query status**:
   ```bash
   nc 192.168.4.1 35000
   19                    # Read fault codes
   59 01 16 01           # Response: P1601 (fall detected)
   ```
5. **Clear fault**:
   ```bash
   14                    # Clear fault codes
   54                    # Response: Success
   ```

### Software Test (No Hardware)

```
BLE Command: CLEAR_FAULT=1    # Clears any fault state
BLE Command: FALL_THRESHOLD=30  # Lower threshold for testing
(Now tip bike only 30° to trigger)
```

## Step 5: Configure for Your Bike (5 min)

### Determine Indicator Light Type

**Key Question**: Does your bike have **ground switch** or **12V switch** indicators?

**5-minute test**:
1. Turn key OFF → measure voltage at dashboard indicator connector
2. Turn key ON  → measure voltage again
3. **12V → 0V** = Ground Switch (75% of bikes) → Use `GroundSwitchIndicator`
4. **0V → 12V** = 12V Switch (25% of bikes) → Use `TwelveVoltSwitchIndicator`

See [docs/LIGHTING.md#indicator-type-detection](docs/LIGHTING.md#indicator-type-detection) for details.

### Set Key Parameters (via BLE)

```
HEADLIGHT_DELAY=5       # Lights on 5 seconds after engine start
FALL_THRESHOLD=70       # Motorcycle tilted > 70° triggers fall
CRASH_THRESHOLD=0.8     # Deceleration > 0.8G triggers crash
BLINKER_MODE=1          # 0=direct, 1=time, 2=distance, 3=smart
TIME_LIMIT=5000         # Blinker signal stays on for 5 seconds
```

## Verification Checklist

- [ ] Serial output shows "initialized" (no errors)
- [ ] WiFi network visible (ScramblerJhonjansonBCM)
- [ ] Can connect to WiFi from phone/laptop
- [ ] Red LED works (can toggle with BLE or fault)
- [ ] OBD-II connects: `nc 192.168.4.1 35000`
- [ ] Can query fault codes: Send `19` → See `59 01 16 01`
- [ ] Can clear faults: Send `14` → See `54`
- [ ] BLE commands accepted (check Serial)

## Next Steps

### If All Tests Passed ✅

**Go to**: [docs/LIGHTING.md](docs/LIGHTING.md) to set up indicator lights properly.

### If Tests Failed ❌

**Go to**: [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md)

## Common Quick Fixes

| Issue | Solution |
|-------|----------|
| Serial shows "IMU not detected" | Set `IMU_INSTALLED = false` if BMI160 not connected |
| WiFi not visible | Check `AP_SSID` and `AP_PASS` in main.cpp |
| Red LED stays on | Send BLE: `CLEAR_FAULT=1` |
| OBD-II connection fails | Check port 35000 is open, verify WiFi SSID |
| BLE commands not working | Reset connection, try again |

## Full Documentation

Once you're running, explore:

- [Lighting System](docs/LIGHTING.md) - Control blinkers, headlights, RGB status
- [Fault Detection](docs/FAULT_DETECTION.md) - Configure fall/crash detection
- [BLE Commands](docs/BLE_COMMANDS.md) - All available commands
- [OBD-II Interface](docs/OBD2.md) - All diagnostic PIDs
- [Architecture](docs/ARCHITECTURE.md) - How the system is designed
- [Hardware](docs/HARDWARE.md) - Pinout and schematics
- [Troubleshooting](docs/TROUBLESHOOTING.md) - Common issues

---

**Estimated Time**: 30 minutes
**Status**: Should now have a working ECU! 🎉
