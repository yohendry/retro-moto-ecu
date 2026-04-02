# OBD-II Interface

Standard diagnostic codes and custom PIDs for motorcycle diagnostics.

## Quick Connect

```
WiFi: ScramblerJhonjansonBCM
Port: 35000 (TCP)
Protocol: ELM327 compatible
```

**Terminal test**:
```bash
nc 192.168.4.1 35000
19              # Read fault codes
59 01 16 01     # Response: P1601 (fall detected)
```

## Diagnostic Trouble Codes (DTCs)

### P1601 - Fall/Tip-Over Detected

- **Trigger**: Roll angle > 70°
- **Meaning**: Motorcycle tipped or leaned excessively
- **Action**: Red LED activates, manual reset required
- **Clear**: Via Service 0x14 or BLE `CLEAR_FAULT=1`

### P1602 - Crash/Impact Detected

- **Trigger**: Deceleration > 0.8G
- **Meaning**: Sudden impact or emergency stop detected
- **Action**: Red LED activates, manual reset required
- **Clear**: Via Service 0x14 or BLE `CLEAR_FAULT=1`

## Standard OBD-II Services

### Service 0x19 - Read Diagnostic Trouble Codes

**Query** all active and stored fault codes.

**Request**: `19`

**Response Format**: `59 <count> [<DTC_H> <DTC_L>] ...`

**Examples**:

No faults:
```
Request:  19
Response: 59 00
```

Fall detected:
```
Request:  19
Response: 59 01 16 01
          └─ P1601 (0x1601 = fall)
```

Both fall and crash:
```
Request:  19
Response: 59 02 16 01 16 02
          └─ P1601 (fall) + P1602 (crash)
```

### Service 0x14 - Clear Diagnostic Trouble Codes

**Clear** all stored fault codes and reset warning light.

**Request**: `14`

**Response**: `54` (success)

**Effect**:
- Clears all fault flags in memory
- Clears all DTC codes from NVS
- Turns off red warning LED
- Resets fault counters NOT incremented

## Custom Data PIDs

Query real-time sensor data (not standard OBD-II).

### 0221 - Fault Status

**Request**: `0221`

**Response**: `62 21 XX` (custom mode response)

**Data Format**: 1 byte
```
0x00 = No fault (FAULT_NONE)
0x01 = Fall detected (FAULT_FALL)
0x02 = Crash detected (FAULT_CRASH)
0x03 = Both fall and crash (FAULT_BOTH)
```

**Example**:
```
Request:  0221
Response: 62 21 01    # Fall active
```

### 0222 - Roll Angle

**Request**: `0222`

**Response**: `62 22 XX XX` (2 bytes, big-endian signed)

**Data Format**: Degrees from -180° to +180°

**Example**:
```
Request:  0222
Response: 62 22 00 46    # +70° (0x0046)
          62 22 FF B6    # -74° (0xFFB6)
```

### 0223 - Acceleration

**Request**: `0223`

**Response**: `62 23 XX` (1 byte, 0-1G range)

**Data Format**: Current forward acceleration (0-255 scaled to 0-1G)
```
0x00 = 0.0G
0x80 = 0.5G
0xFF = 1.0G
```

**Example**:
```
Request:  0223
Response: 62 23 80    # ~0.5G
```

### 0224 - Fault Timestamp

**Request**: `0224`

**Response**: `62 24 XX XX XX XX` (4 bytes, big-endian)

**Data Format**: Milliseconds since device boot when fault occurred

**Example**:
```
Request:  0224
Response: 62 24 00 00 30 39    # 12345 ms (~12 seconds after boot)
```

### 0225 - Event Counts

**Request**: `0225`

**Response**: `62 25 XX XX` (2 bytes)

**Data Format**: Byte 1 = fall count, Byte 2 = crash count
```
Byte 0 = Number of falls detected (0-255)
Byte 1 = Number of crashes detected (0-255)
```

**Example**:
```
Request:  0225
Response: 62 25 03 02    # 3 falls, 2 crashes
```

### 0170-0177 - GPS Tracking (Optional)

If GPS module installed:

| PID | Command | Response | Data |
|-----|---------|----------|------|
| 0170 | `0170` | `62 70 XX XX XX XX` | Latitude × 10000 (4 bytes) |
| 0171 | `0171` | `62 71 XX XX XX XX` | Longitude × 10000 (4 bytes) |
| 0172 | `0172` | `62 72 XX XX` | Altitude (2 bytes) |
| 0173 | `0173` | `62 73 XX` | GPS speed (1 byte) |
| 0174 | `0174` | `62 74 XX XX` | Heading × 10 (2 bytes) |
| 0175 | `0175` | `62 75 XX` | Fix quality (1 byte) |
| 0176 | `0176` | `62 76 XX` | Satellite count (1 byte) |
| 0177 | `0177` | `62 77 XX XX XX XX` | Track data (4 bytes) |

## Using with OBD-II Readers

### Via Terminal

```bash
# MacOS/Linux
nc 192.168.4.1 35000

# Or
telnet 192.168.4.1 35000
```

### Via Mobile App

Popular apps: **Torque Pro**, **OBD Fusion**, **DashCommand**

**Setup**:
1. Download app
2. Configure WiFi ELM327: IP 192.168.4.1, Port 35000
3. Connect to "ScramblerJhonjansonBCM" WiFi
4. App detects fault codes automatically

**Reading Codes**:
- Select "Diagnostics" → "Read Fault Codes"
- Displays P1601 (fall) and/or P1602 (crash) if active

**Clearing Codes**:
- Select "Diagnostics" → "Clear Fault Codes"
- Confirms via Service 0x14

## Protocol Details

### Response Format

Standard OBD-II response structure:

```
Response = <Service> <PID> <Data...>
```

**Service Bytes**:
- `41 XX` = Mode 01 response (show current data)
- `59 XX` = Mode 01 sub-function response (read DTCs)
- `54` = Service 0x14 response (clear DTCs)
- `62 XX` = Custom mode 02 response (manufacturer codes)

### Example Decoding

Request: `0221` (Query fault status)
Response: `62 21 01`

Breaking it down:
```
62 = Service 0x19 response (mode 02)
21 = PID 0x21
01 = Data: Fall detected
```

## Troubleshooting

### OBD-II Reader Shows "No Codes Found"

**Check**:
1. Connected to correct WiFi: "ScramblerJhonjansonBCM"
2. Port 35000 accessible (test with terminal: `nc 192.168.4.1 35000`)
3. Fault actually active (trigger fall/crash again)
4. FaultDetectionService initialized (check Serial output)

### Custom PIDs Not Recognized

**Normal behavior**. Custom PIDs (0221-0225, 0170-0177) are manufacturer-specific and may show as "Unknown PID" in generic readers. The data is correct, just not in standard format.

### Getting Wrong Data Values

**Check**:
1. Make sure response format matches (e.g., "62 21" not "41 21")
2. Byte order is big-endian (high byte first)
3. For multi-byte values, concatenate hex properly

**Example**: Response "62 22 00 46"
```
00 46 (hex) = 70 (decimal) degrees
```

## Testing Checklist

- [ ] Can connect to WiFi: ScramblerJhonjansonBCM
- [ ] Can reach port 35000: `nc 192.168.4.1 35000`
- [ ] Service 0x19 works: Send "19" → Get "59 00"
- [ ] Custom PID 0221 works: Send "0221" → Get "62 21 XX"
- [ ] Trigger fall, query codes: See "59 01 16 01"
- [ ] Clear codes: Send "14" → Get "54"
- [ ] After clear: Send "19" → Get "59 00"

---

**Next**: [BLE Commands](BLE_COMMANDS.md) or [Troubleshooting](TROUBLESHOOTING.md)
