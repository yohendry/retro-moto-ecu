# PlatformIO Build Guide

Complete guide for building and flashing the motorcycle ECU firmware.

## Prerequisites

### Software
- **PlatformIO Core** or **PlatformIO IDE** (VS Code extension)
- **ESP32 tools** (automatically installed by PlatformIO)

### Hardware
- ESP32-S3 WROOM board
- USB Type-C cable
- USB driver (usually automatic)

## Installation

### Option 1: PlatformIO IDE (Recommended)

**VS Code Extension Method**:
1. Install VS Code: https://code.visualstudio.com
2. Install PlatformIO extension (search in Extensions)
3. Restart VS Code
4. Open project folder: File → Open Folder → select `retro-moto-ecu`
5. PlatformIO auto-detects ESP32-S3 environment

### Option 2: PlatformIO Core (CLI)

```bash
# Install PlatformIO Core
pip install platformio

# Verify installation
platformio --version
```

## Project Structure

```
retro-moto-ecu/
├── platformio.ini          ← Build configuration (DO NOT EDIT)
├── partitions.csv          ← SPIFFS partition table (DO NOT EDIT)
├── data/                   ← Web files for SPIFFS upload
│   ├── index.html
│   ├── style.css
│   └── app.js
├── src/
│   ├── web/                ← Source web files
│   │   ├── index.html
│   │   ├── style.css
│   │   └── app.js
│   ├── interfaces/         ← Abstract interfaces
│   ├── drivers/            ← Hardware drivers
│   └── services/           ← Business logic services
├── main.cpp                ← Application entry point
└── docs/                   ← Documentation
```

## Building

### Step 1: Compile Firmware

**PlatformIO IDE**:
```
Click: PlatformIO: Build
(Or: Ctrl/Cmd + Alt + B)
```

**PlatformIO CLI**:
```bash
cd /path/to/retro-moto-ecu
platformio run -e esp32-s3
```

**Expected Output**:
```
Building .pio/build/esp32-s3/firmware.elf
...
Memory Usage: [=====   ] 48.5%
RAM:   [==        ] 18.3%
Flash: [========= ] 87.2%
============ [SUCCESS] ============
```

### Step 2: Verify No Errors

✅ **Success indicators**:
- "SUCCESS" message appears
- No red error lines in output
- Binary size < 1.3 MB (flash limit for esp32-s3)
- RAM estimate < 500 KB

❌ **Common errors**:

**Error: "cannot find -larduinojson"**
```
Solution: Library not installed
Run: platformio lib install "bblanchon/ArduinoJson@^6.21.0"
```

**Error: "partition table not found"**
```
Solution: partitions.csv missing
Verify file exists: ls partitions.csv
Should be in project root, not in src/
```

**Error: "data directory not found for uploadfs"**
```
Solution: Create data/ directory and copy web files
mkdir -p data
cp src/web/* data/
```

## Flashing

### Step 1: Connect Hardware

1. Plug ESP32-S3 into USB port
2. Check device appears: `platformio device list`

### Step 2: Flash Firmware

**PlatformIO IDE**:
```
Click: PlatformIO: Upload
(Or: Ctrl/Cmd + Alt + U)
```

**PlatformIO CLI**:
```bash
platformio run -t upload -e esp32-s3
```

**Expected Output**:
```
Connecting........._____._____
Chip is ESP32-S3 (revision 0)
Features: WiFi, BLE, Embedded Flash
Uploading .pio/build/esp32-s3/firmware.bin
...
Wrote 500000 bytes at 0x00010000 in 12.5 seconds
=== [SUCCESS] ===
```

### Step 3: Upload SPIFFS Files

**PlatformIO IDE**:
```
Click: PlatformIO: Upload File System Image
(Or: Cmd-Shift-P → "Upload FS")
```

**PlatformIO CLI**:
```bash
platformio run -t uploadfs -e esp32-s3
```

**Expected Output**:
```
Building SPIFFS image from 'data' directory...
mkspiffs -c data -s 0x1F0000 -p 256 -b 4096 .pio/build/esp32-s3/spiffs.bin
Writing SPIFFS to address 0x00410000
...
=== [SUCCESS] ===
```

## Verification

### Serial Monitor

**View firmware startup messages**:

```bash
platformio device monitor -e esp32-s3
```

**Expected output on startup**:
```
[Start of serial output]
Light control service (dual-layer MOSFET system) initialized
Fault detection system initialized with warning light
GPS tracking service initialized
Web server started on port 80
[WiFi AP started: ScramblerJhonjansonBCM]
```

Press Ctrl+C to exit monitor.

### Test Web Access

1. Connect device to WiFi: **ScramblerJhonjansonBCM**
2. Open: `http://192.168.4.1/`
3. Should see dashboard with metrics

### Test OBD-II

```bash
nc 192.168.4.1 35000
19
# Should respond with diagnostic trouble codes
```

## Troubleshooting

### Board Not Detected

**Problem**: `platformio device list` shows nothing

**Solutions**:
1. Check USB cable is data-capable (not power-only)
2. Install CH340 USB driver (if using generic ESP32-S3)
3. Try different USB port
4. Restart computer

### Upload Fails Mid-Process

**Problem**: "espcomm_upload_mem" error or "Timed out"

**Solutions**:
1. Disconnect USB, wait 5 seconds, reconnect
2. Hold BOOT button during upload (if no auto-reset)
3. Reduce upload speed in `platformio.ini`:
   ```ini
   upload_speed = 115200  # Instead of 921600
   ```

### Web Files Not Loading

**Problem**: Browser shows 404 when accessing `/`

**Solutions**:
1. Verify SPIFFS uploaded: Check Serial monitor for "SPIFFS mounted"
2. Verify files in data/ directory: `ls -la data/`
3. Re-upload SPIFFS: `platformio run -t uploadfs`
4. Check SPIFFS partition size in `partitions.csv` (should be 0x1F0000)

### Memory Issues

**Problem**: "Out of memory" errors during compile

**Solutions**:
1. Close other IDE tabs and programs
2. Use simpler board configuration (remove debug flags)
3. Clear build cache: `platformio run -t clean`

## Configuration

### USB Port Selection

If you have multiple USB devices, specify the port:

**Edit `platformio.ini`**:
```ini
; macOS/Linux (find with: ls /dev/tty.* | grep usbserial)
upload_port = /dev/tty.usbserial-1420

; Windows (find with: COM port in Device Manager)
upload_port = COM3

; Linux (find with: ls /dev/ttyUSB* or /dev/ttyACM*)
upload_port = /dev/ttyUSB0
```

### Build Optimization

For faster builds, edit `platformio.ini`:
```ini
build_flags =
    -Os                 ; Optimize for size (faster compile)
    -DNDEBUG            ; Disable debug output
```

## Advanced

### Full Clean Build

```bash
platformio run -t clean
platformio run -e esp32-s3
```

### Verbose Output

```bash
platformio run -e esp32-s3 -v
```

### Monitor with Filters

```bash
platformio device monitor -e esp32-s3 \
  --filter=esp32_exception_decoder \
  --filter=time \
  --filter=log2file
```

## Security Notes

- Default AP password: `13374200` (change after setup)
- Default OBD-II port: `35000` (no authentication)
- Consider enabling WPA2 password protection for production use

## Next Steps

After successful flash:
1. ✅ Firmware uploaded
2. ✅ SPIFFS files uploaded
3. ✅ Web server running on port 80
4. ✅ OBD-II available on port 35000
5. 🔄 See [WEB_FRONTEND.md](docs/WEB_FRONTEND.md) for dashboard usage
6. 🔄 See [QUICK_START.md](QUICK_START.md) for hardware verification

## Support

Common issues and solutions in [TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md)

---

**Version**: 1.0
**Last Updated**: 2026-04-02
