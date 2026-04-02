# Web Frontend Setup

Complete guide to using the web-based dashboard alongside the OBD-II interface.

## Overview

The motorcycle ECU provides **two simultaneous interfaces**:

1. **OBD-II Diagnostic Interface** (Port 35000) - For external OBD-II readers
2. **Web Frontend** (Port 80) - For configuration and monitoring via browser

Both services run on the same WiFi AP and don't interfere with each other.

## Architecture

```
┌─────────────────────────────────────┐
│       WiFi AP (SoftAP Mode)         │
│  SSID: ScramblerJhonjansonBCM       │
│  Password: 13374200                 │
│  IP: 192.168.4.1                    │
└──────────────┬──────────────────────┘
               │
       ┌───────┴───────┐
       │               │
   ┌───▼───┐      ┌───▼────┐
   │OBD-II │      │ Web    │
   │Port   │      │Server  │
   │35000  │      │Port 80 │
   └───────┘      └────────┘
   (Diagnostics)  (Dashboard)
```

## Requirements

### Hardware
- ESP32-S3 board (WROOM variant)
- USB cable for programming
- Stable power supply

### Software Dependencies

The following libraries must be installed in your Arduino IDE or PlatformIO:

```
- WebServer (built-in)
- SPIFFS (built-in)
- ArduinoJson (by Benoit Blanchon, version 6.x)
```

**PlatformIO Installation** (`platformio.ini`):
```ini
[env:esp32-s3]
lib_deps =
  bblanchon/ArduinoJson@^6.21.0
```

**Arduino IDE Installation**:
- Sketch → Include Library → Manage Libraries
- Search: "ArduinoJson"
- Install: By Benoit Blanchon (version 6.21.0 or later)

## File Structure

The web frontend consists of three static files that must be uploaded to ESP32 SPIFFS:

```
src/web/
├── index.html      (HTML structure)
├── style.css       (Styling & layout)
└── app.js          (JavaScript logic & API handlers)
```

### File Sizes
- `index.html`: ~10 KB
- `style.css`: ~8 KB
- `app.js`: ~8 KB
- **Total**: ~26 KB (easily fits in SPIFFS)

## Upload Files to SPIFFS

### Method 1: PlatformIO (Recommended)

Create a `data/` directory in your project root with the web files:

```bash
mkdir -p data
cp src/web/index.html data/
cp src/web/style.css data/
cp src/web/app.js data/
```

Then upload to SPIFFS:

```bash
platformio run -t uploadfs -e esp32-s3
```

### Method 2: Arduino IDE with LittleFS Uploader

1. Download LittleFS Upload Tool from GitHub:
   https://github.com/me-no-dev/arduino-esp32fs-plugin/releases

2. Extract to Arduino plugins directory:
   ```
   ~/Arduino/tools/ESP32FS/tool/esp32fs.jar
   ```

3. Restart Arduino IDE

4. Create `data/` directory in sketch folder:
   ```
   YourSketchFolder/data/index.html
   YourSketchFolder/data/style.css
   YourSketchFolder/data/app.js
   ```

5. Tools → ESP32 Sketch Data Upload

### Method 3: Web Server Upload (Manual)

If you already have firmware running, you can upload files via a simple web endpoint:

1. Access: `http://192.168.4.1:8080/upload` (requires additional handler)
2. Select files and upload
3. System reboots automatically

## Access the Dashboard

### From Desktop/Laptop

1. Connect to WiFi: **ScramblerJhonjansonBCM** (password: **13374200**)
2. Open browser: `http://192.168.4.1/`
3. Dashboard loads with real-time sensor data

### From Smartphone

1. Connect to WiFi: **ScramblerJhonjansonBCM** (password: **13374200**)
2. Open browser: `http://192.168.4.1/`
3. Responsive design adapts to mobile screen size

### Direct IP Access

```
http://192.168.4.1/       (Dashboard)
http://192.168.4.1:80/    (Explicit port)
```

## Dashboard Features

### Real-Time Metrics Section
- **Speed**: Current motorcycle speed (km/h)
- **RPM**: Engine revolutions per minute
- **Roll Angle**: Lean angle from IMU (degrees)
- **Acceleration**: Current G-force (0.0-2.0G)

### Fault Detection Section
- **Fault Status**: Green = normal, Red = active fault
- **Active Codes**: Displays P1601 (fall) and/or P1602 (crash)
- **Event Counters**: Total fall and crash detections
- **Clear Faults**: Manual reset button

### Configuration Fieldsets

#### Fault Detection Thresholds
- **Fall Threshold** (0-90°): Lean angle to trigger fall detection
- **Crash Threshold** (0.1-2.0G): Deceleration to trigger crash detection

#### Lighting Control
- **Headlight Startup Delay** (0-30s): Delay before low beam activates
- **Blinker Mode** (0-3):
  - 0 = Direct (hold to activate)
  - 1 = Time mode (auto-cancel after TIME_LIMIT)
  - 2 = Distance mode (auto-cancel after DISTANCE_LIMIT)
  - 3 = Smart mode (IMU yaw + distance)
- **Time Limit** (1000-60000ms): Signal duration in TIME_MODE
- **Distance Limit** (10-200m): Distance for DISTANCE_MODE/SMART_MODE

#### Motorcycle Setup
- **Wheel Circumference** (1.0-3.0m): For speed calculation
- **Number of Cylinders** (1, 2, 4, 6): For shift light logic

### Odometer & Trips
- **Total Distance**: Accumulated odometer reading (km)
- **Trip A**: Trip counter with reset button
- **Trip B**: Separate trip counter with reset button

### System Information
- **Firmware Version**: Current firmware build
- **WiFi Signal**: Number of connected clients
- **Uptime**: Time since system startup

## API Endpoints

### GET /api/sensors
Returns current sensor readings in JSON format:

```json
{
  "speed": 45.5,
  "rpm": 3200,
  "roll": 15.3,
  "accel": 0.8,
  "faultStatus": 0,
  "fallCount": 0,
  "crashCount": 2,
  "odometer": 1234.5,
  "tripA": 45.2,
  "tripB": 23.1,
  "firmwareVersion": "v1.0",
  "wifiSignal": 2,
  "uptime": 3600
}
```

**Update Frequency**: Every 200ms

### POST /api/command
Send configuration commands as JSON:

```json
{
  "key": "COMMAND_NAME",
  "value": 123.45
}
```

**Response**:
```json
{
  "success": true
}
```

**Supported Commands**:
- `FALL_THRESHOLD` (degrees)
- `CRASH_THRESHOLD` (G-force)
- `HEADLIGHT_DELAY` (seconds)
- `BLINKER_MODE` (0-3)
- `TIME_LIMIT` (milliseconds)
- `DISTANCE_LIMIT` (meters)
- `YAW_THRESHOLD` (degrees/second)
- `WHEEL_CIRCUMFERENCE` (meters)
- `NUM_CYLINDERS` (1, 2, 4, 6)
- `TRIP_RESET_A` (1)
- `TRIP_RESET_B` (1)
- `CLEAR_FAULT` (1=all, 2=crash only, 4=fall only)
- `GPS_ENABLED` (0 or 1)

### GET /api/config
Returns current configuration:

```json
{
  "fall_threshold": 70.0,
  "crash_threshold": 0.8,
  "headlight_delay": 5.0,
  "blinker_mode": 3,
  "time_limit": 5000,
  "distance_limit": 50.0,
  "yaw_threshold": 8.0,
  "wheel_circumference": 2.0,
  "num_cylinders": 1
}
```

## JavaScript Communication

The dashboard communicates with the ECU via:

1. **Polling** (500ms interval): Fetch `/api/sensors` for updates
2. **REST API**: POST to `/api/command` for configuration changes
3. **Auto-refresh**: Configuration form loads from `/api/config` on startup

### Future Enhancement: WebSocket

For reduced latency and bandwidth, WebSocket support can be added:

```cpp
#include <AsyncWebServer.h>  // Requires AsyncTCP library
```

This would enable:
- Real-time bi-directional communication
- Reduced polling overhead
- Browser push notifications for faults

## Troubleshooting

### Dashboard doesn't load

**Problem**: Browser shows "ERR_NAME_NOT_RESOLVED" or "Connection refused"

**Solutions**:
1. Verify WiFi connection to **ScramblerJhonjansonBCM**
2. Check IP address: `192.168.4.1` (not `192.168.1.x`)
3. Verify SPIFFS files uploaded: Check Serial monitor for "SPIFFS mounted"
4. Clear browser cache: Ctrl+Shift+Delete, reload page
5. Try incognito/private browsing mode

### Files not found (404 error)

**Problem**: Gets 404 "Not Found" when accessing `/`

**Solutions**:
1. Verify `index.html` exists on SPIFFS:
   ```
   platformio run -t uploadfs
   ```
2. Check SPIFFS partition is defined in `platformio.ini`:
   ```ini
   board_build.partitions = partitions.csv
   ```
3. Increase SPIFFS size if needed (default 1MB usually sufficient)

### Sensor data not updating

**Problem**: Dashboard shows static values, not updating in real-time

**Solutions**:
1. Check Serial monitor for errors
2. Verify `/api/sensors` endpoint is responding:
   ```bash
   curl http://192.168.4.1/api/sensors
   ```
3. Check browser console for JavaScript errors (F12)
4. Verify sensor hardware is connected (IMU, wheel sensor, etc.)

### Commands not saving

**Problem**: Changing settings in form doesn't persist

**Solutions**:
1. Check browser console (F12) for POST errors
2. Verify `/api/command` endpoint is working:
   ```bash
   curl -X POST http://192.168.4.1/api/command \
     -H "Content-Type: application/json" \
     -d '{"key":"WHEEL_CIRCUMFERENCE","value":2.1}'
   ```
3. Check NVS permissions: Verify Preferences library is initialized
4. Restart system and verify settings persisted

### Performance issues

**Problem**: Dashboard is slow or unresponsive

**Solutions**:
1. Reduce polling frequency in `app.js`: Change `POLL_INTERVAL` from 500ms to 1000ms
2. Reduce sensor update rate: Modify `WEB_UPDATE_INTERVAL` in `main.cpp`
3. Check WiFi signal strength (not enough bars?)
4. Reduce number of active clients (dashboard has built-in 4-client limit)
5. Check ESP32 memory: Serial monitor should show available heap > 100KB

## Configuration Persistence

All settings are automatically saved to **NVS (Non-Volatile Storage)**:

- Survives power cycles
- Survives firmware updates (if partition preserved)
- Can be reset via BLE command: `RESET_CONFIG=1` (future)

**Current Settings Saved**:
- FALL_THRESHOLD
- CRASH_THRESHOLD
- HEADLIGHT_DELAY
- BLINKER_MODE
- TIME_LIMIT
- DISTANCE_LIMIT
- WHEEL_CIRCUMFERENCE
- NUM_CYLINDERS
- TRIP_A, TRIP_B
- GPS_ENABLED

## Multi-Client Limitations

The web server supports **up to 4 simultaneous connections**:

- Multiple browsers/devices can access simultaneously
- Updates broadcast to all connected clients
- Excess connections are queued (slight delay)
- Firmware update: Add persistent WebSocket support for unlimited connections

## Browser Compatibility

### Tested & Supported
- Chrome 90+ (Desktop & Mobile)
- Firefox 88+
- Safari 14+
- Edge 90+

### Known Issues
- **IE11**: Not supported (uses ES6 syntax)
- **Older Android**: Update WebView for best results

## Performance Metrics

- **Page Load Time**: ~500ms
- **Sensor Update Latency**: 500ms (polling interval)
- **Command Response Time**: <200ms
- **Memory Usage**: ~50KB JavaScript + HTML/CSS

## Next Steps

1. Upload firmware with web server enabled
2. Upload static files to SPIFFS
3. Connect to WiFi AP
4. Open `http://192.168.4.1/`
5. Configure parameters
6. Monitor real-time sensor data
7. Use OBD-II reader simultaneously (port 35000)

## Related Documentation

- [BLE_COMMANDS.md](BLE_COMMANDS.md) - All available BLE commands
- [OBD2.md](OBD2.md) - Diagnostic codes and PIDs
- [ARCHITECTURE.md](ARCHITECTURE.md) - System design
- [HARDWARE.md](HARDWARE.md) - Pinout and connections

---

**Version**: 1.0
**Last Updated**: 2026-04-02
