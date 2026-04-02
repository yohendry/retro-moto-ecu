# OBD-II Diagnostic Trouble Codes (DTC) Reference

## Overview

Your motorcycle ECU now stores and reports **Diagnostic Trouble Codes (DTCs)** compatible with standard OBD-II readers. When a fall or crash is detected, the codes are logged to NVS and can be retrieved by any OBD-II scanner via the standard DTC query commands.

---

## Supported Diagnostic Trouble Codes

### Custom Manufacturer-Specific Codes (P1xxx Range)

| DTC Code | Decimal | Description | Trigger | SAE Classification |
|----------|---------|-------------|---------|-------------------|
| **P1601** | 0x1601 | **Fall/Tip-Over Detected** | Roll angle > 70° | Chassis/Safety |
| **P1602** | 0x1602 | **Crash/Impact Detected** | Deceleration > 0.8G | Chassis/Safety |

**Note**: P1xxx codes are manufacturer-specific (not SAE-defined) and won't clear automatically. They persist until manually cleared via Service 0x14 or BLE command.

---

## OBD-II Service Commands

### Service 0x19: Read Diagnostic Trouble Codes

**Request Format**:
```
19
```

**Response Format**:
```
59 <count> [<DTC_H> <DTC_L>] ...
```

**Example Responses**:

**No faults**:
```
Request:  19
Response: 59 00
```

**Fall detected**:
```
Request:  19
Response: 59 01 16 01
          └─ P1601 (Fall detected)
```

**Crash detected**:
```
Request:  19
Response: 59 01 16 02
          └─ P1602 (Crash detected)
```

**Both fall and crash**:
```
Request:  19
Response: 59 02 16 01 16 02
          └─────────────┬─────────
          P1601 (fall) + P1602 (crash)
```

---

### Service 0x14: Clear Diagnostic Trouble Codes

**Request Format**:
```
14
```

**Response Format**:
```
54
```

**Behavior**:
- Clears all stored DTCs from NVS
- Clears fault status (turns off warning light)
- Equivalent to BLE command: `CLEAR_FAULT=1`

**Example**:
```
Request:  14
Response: 54
         (All codes cleared, warning light off)
```

---

## Using with OBD-II Readers

### WiFi ELM327 Adapter (via Port 35000)

**Connect to ECU WiFi**:
```
SSID: ScramblerJhonjansonBCM
Password: 13374200
Port: 35000
```

**Query DTCs with Terminal**:
```bash
$ nc 192.168.4.1 35000
19                    # Send: Read DTC command
59 01 16 01           # Receive: 1 DTC found (P1601 - Fall detected)
```

**Clear DTCs with Terminal**:
```bash
$ nc 192.168.4.1 35000
14                    # Send: Clear DTC command
54                    # Receive: DTCs cleared
```

### Mobile App (e.g., Torque, OBD Fusion)

**Setup**:
1. Download OBD-II reader app (Android/iOS)
2. Configure WiFi ELM327:
   - IP: 192.168.4.1
   - Port: 35000
3. Connect to ECU's WiFi: "ScramblerJhonjansonBCM"
4. Open app and select vehicle profile

**View DTCs**:
- Select "Diagnostics" → "Read Fault Codes"
- Should display:
  - **P1601** if fall detected
  - **P1602** if crash detected
  - Both if both events occurred

**Clear DTCs**:
- Select "Diagnostics" → "Clear Fault Codes"
- Confirm (DTCs cleared from NVS)

---

## DTC Storage in NVS

DTCs are stored in the "ECU" namespace of NVS (non-volatile storage):

| Key | Type | Meaning |
|-----|------|---------|
| `DTC_FALL` | uint8 | 1 = P1601 active, 0 = cleared |
| `DTC_CRASH` | uint8 | 1 = P1602 active, 0 = cleared |

**Persistence**:
- DTCs persist across power cycles
- Only cleared via Service 0x14 or `CLEAR_FAULT` BLE command
- Not automatically cleared (manual intervention required)

---

## Integration with Fault Detection

### When Fall Detected

```cpp
FaultDetectionService::detect_fall()
  ├─ Roll angle > 70°
  ├─ Set FAULT_FALL flag
  ├─ Store P1601 DTC in NVS (DTC_FALL = 1)
  ├─ Turn on red warning light
  └─ Log event to FALL_COUNT
```

### When Crash Detected

```cpp
FaultDetectionService::detect_crash()
  ├─ Deceleration spike > 0.8G
  ├─ Set FAULT_CRASH flag
  ├─ Store P1602 DTC in NVS (DTC_CRASH = 1)
  ├─ Turn on red warning light
  └─ Log event to CRASH_COUNT
```

### When Fault Cleared (Manual)

**Via BLE**:
```
CLEAR_FAULT=1         # Clear all faults
```

**Via OBD-II**:
```
14                    # Service 0x14: Clear DTC
```

**Both actions**:
- Clear fault flags in memory
- Clear DTC entries from NVS
- Turn off warning light
- Increment FAULT_CLEARS counter

---

## DTC Code Interpretation

### P1601 - Fall/Tip-Over Detected

**Trigger**: Motorcycle tilted > 70° from vertical
**Cause**: Tip-over, controlled lean, or extreme cornering
**Action**:
- Red LED turns on
- DTC stored in NVS
- Event counter incremented
- Manual reset required

**Typical Scenario**:
1. Rider tips bike slowly at gas station
2. Roll angle exceeds 70°
3. P1601 code generated
4. Red LED turns on as warning
5. Rider sends `CLEAR_FAULT=1` via BLE
6. Code clears, LED turns off

### P1602 - Crash/Impact Detected

**Trigger**: Deceleration spike > 0.8G (sudden braking or collision)
**Cause**: Hard braking, collision, slide
**Action**:
- Red LED turns on
- DTC stored in NVS
- Event counter incremented
- Manual reset required

**Typical Scenario**:
1. Rider does emergency stop (hard braking)
2. Deceleration > 0.8G detected
3. P1602 code generated
4. Red LED turns on as warning
5. Rider verifies impact (check bike condition)
6. Rider sends `CLEAR_FAULT=1` via BLE after confirming OK
7. Code clears, LED turns off

---

## Configurable Thresholds via BLE

Adjust DTC trigger points at runtime:

```
FALL_THRESHOLD=75      # More tolerant (75° instead of 70°)
FALL_THRESHOLD=65      # More sensitive (65° instead of 70°)

CRASH_THRESHOLD=1.0    # More tolerant (1.0G instead of 0.8G)
CRASH_THRESHOLD=0.6    # More sensitive (0.6G instead of 0.8G)
```

---

## Testing DTCs

### Test 1: Verify DTC Query (No Faults)

**Equipment**: Terminal or OBD-II app

**Procedure**:
1. Engine running, bike upright
2. Connect: `nc 192.168.4.1 35000`
3. Send: `19`
4. Expected: `59 00` (no DTCs)

### Test 2: Trigger Fall DTC

**Equipment**: Safe location (low speed)

**Procedure**:
1. Engine running, low speed (< 5 km/h)
2. Slowly tip motorcycle to > 70° roll
3. Connect: `nc 192.168.4.1 35000`
4. Send: `19`
5. Expected: `59 01 16 01` (P1601 detected)

### Test 3: Clear DTC via OBD-II

**Equipment**: Terminal

**Procedure**:
1. After Test 2 (fault active)
2. Connect: `nc 192.168.4.1 35000`
3. Send: `14`
4. Expected: `54` (cleared)
5. Send: `19` again
6. Expected: `59 00` (no DTCs)

### Test 4: Clear DTC via BLE

**Equipment**: BLE terminal or mobile app

**Procedure**:
1. After Test 2 (fault active)
2. Send BLE: `CLEAR_FAULT=1`
3. Connect OBD-II: `nc 192.168.4.1 35000`
4. Send: `19`
5. Expected: `59 00` (DTC cleared)

---

## Advanced: Reading DTCs from NVS Directly

**For debugging**, you can read DTC status directly from NVS:

```cpp
Preferences prefs;
prefs.begin("ECU", false);

uint8_t dtc_fall = prefs.getUChar("DTC_FALL", 0);    // 1 = P1601 active
uint8_t dtc_crash = prefs.getUChar("DTC_CRASH", 0);  // 1 = P1602 active

if (dtc_fall) Serial.println("P1601 (Fall) active");
if (dtc_crash) Serial.println("P1602 (Crash) active");

prefs.end();
```

---

## Troubleshooting

### Issue: OBD-II reader shows "No codes found" when I know fault occurred

**Solution**:
- Verify FaultDetectionService is initialized (check Serial: "Fault detection system initialized")
- Verify WiFi connected to correct SSID: "ScramblerJhonjansonBCM"
- Test with terminal: `nc 192.168.4.1 35000` and send `19`
- Check NVS directly for DTC_FALL/DTC_CRASH flags

### Issue: DTC stays even after I cleared it

**Solution**:
- Via OBD-II: Send Service 0x14 command (not just 19)
- Via BLE: Send `CLEAR_FAULT=1` (not just any command)
- Verify response: Should see `54` for Service 0x14 or "Fault cleared" in Serial

### Issue: OBD-II reader doesn't recognize P1601/P1602 codes

**Solution**:
- This is normal - P1xxx are manufacturer-specific (not SAE standard)
- Most readers display them with description "Manufacturer Defined Fault"
- Your system knows what they mean (Fall and Crash)

### Issue: Getting different DTC each time I query

**Solution**:
- This shouldn't happen - DTCs persist until cleared
- Check if fault service is running: Verify `fault_service != nullptr` in main.cpp
- Verify NVS namespace is "ECU" (must match everywhere)

---

## Future Enhancements

### Potential Additional DTCs

As the system expands, these DTCs could be added:

| Code | Description | Trigger |
|------|-------------|---------|
| P0A10 | Gyroscope Range Exceeded | Large rotation rate |
| P1603 | Traction Loss Detected | Wheel spin + lean |
| P1604 | IMU Communication Error | I2C errors, BMI160 offline |
| P1605 | GPS Signal Lost | GPS lock lost during tracking |
| P1606 | Excessive Lean Angle | Roll > 85° (warning) |

### Integration Points

- **ABS Systems**: Share crash detection data
- **Traction Control**: Use DTC for intervention decisions
- **Safety Apps**: Parse DTCs to alert rider via phone
- **Fleet Management**: Aggregate DTC data for analysis

---

## Summary

Your ECU now provides **OBD-II-compliant diagnostic trouble codes**:

✅ **Service 0x19**: Query active fault codes
✅ **Service 0x14**: Clear fault codes
✅ **P1601**: Fall/tip-over detection
✅ **P1602**: Crash/impact detection
✅ **WiFi ELM327**: Port 35000 for standard OBD-II readers
✅ **NVS Persistence**: Codes survive power cycles

**Any standard OBD-II reader can now see your motorcycle's fault status!**

---

## References

- OBD-II Standard: SAE J1979 (Diagnostic Services)
- Service 0x19 (Read DTC): 2-byte DTC codes
- Service 0x14 (Clear DTC): Clears stored codes
- P1xxx: Manufacturer-Specific Codes
- ELM327 WiFi: Port 35000 (TCP)
