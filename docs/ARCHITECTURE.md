# System Architecture

## 4-Layer Modular Design

The ECU follows a **clean architecture** with clear separation of concerns:

```
┌──────────────────────────────────────────────────────┐
│ Application Layer: main.cpp                          │
│ - Instantiates all services & hardware               │
│ - Manages main loop (20ms cycle)                     │
│ - Handles WiFi ELM327 & BLE callbacks                │
└──────────────────────────────┬───────────────────────┘
                               │
┌──────────────────────────────────────────────────────┐
│ Service Layer: High-level business logic             │
│ - LightControlService (10 lights, timing, colors)    │
│ - FaultDetectionService (fall/crash monitoring)      │
│ - GPSTrackingService (location logging)              │
└──────────────────────────────┬───────────────────────┘
                               │
┌──────────────────────────────────────────────────────┐
│ Interface Layer: Abstract contracts                  │
│ - ILight (on/off/setBrightness/etc.)                 │
│ - IIMU (getRollAngle/getAccel/etc.)                  │
│ - IGPS (getLatitude/getLongitude/etc.)               │
└──────────────────────────────┬───────────────────────┘
                               │
┌──────────────────────────────────────────────────────┐
│ Driver Layer: Hardware implementations               │
│ - MOSFETLight (GPIO → 12V converter)                 │
│ - BMI160Motion (BMI160 IMU sensor)                   │
│ - GPSModule (Qwiic GPS module)                       │
│ - IndicatorLightAdapters (ground vs 12V support)     │
└──────────────────────────────────────────────────────┘
```

## Why This Design?

### 1. **Testability**
- Mock interfaces for unit tests (no real hardware needed)
- Services can be tested in isolation
- Example: Test FaultDetectionService with stub IIMU

### 2. **Modularity**
- Swap hardware: Replace BMI160Motion with another IMU
- Reuse components: LightControlService works with any ILight
- Add features: New services use existing interfaces

### 3. **Maintainability**
- Clear responsibility: Each layer has one job
- Easy to find code: Know what you're looking for? Go to that layer
- Minimal coupling: Layers talk through interfaces, not internals

### 4. **Extensibility**
- Add new sensors: Create IXXX interface + driver
- Add new services: Use existing interfaces
- No need to touch working code

## Layer Descriptions

### Application Layer (main.cpp)

**Responsibilities**:
- Initialize hardware and services
- Main loop orchestration (20ms cycles)
- ELM327 OBD-II command handler
- BLE command parsing and routing
- High-level logic (e.g., "start engine" → notify all services)

**Does NOT**:
- Handle low-level GPIO
- Calculate angles or sensor fusion
- Manage lighting timing (that's the service's job)

### Service Layer

#### LightControlService
- Manages 10 independent lighting outputs
- Implements blinker timing (1 Hz, 500ms on/off)
- Manages RGB color (green=normal, red=fault, blue=custom)
- Headlight startup delay logic

#### FaultDetectionService
- Monitors IMU for falls (roll > 70°)
- Monitors IMU for crashes (accel spike > 0.8G)
- Controls warning light (uses ILight interface)
- Logs events to NVS with counters
- Accepts threshold configuration via BLE

#### GPSTrackingService
- Logs GPS coordinates with context (speed, accel, fault status)
- Manages track buffer (limited by NVS size)
- Provides location data for OBD-II PIDs

### Interface Layer

**Purpose**: Define contracts that drivers must implement.

```cpp
// ILight: Any light (indicator, blinker, headlight, status LED)
class ILight {
  virtual void on() = 0;
  virtual void off() = 0;
  virtual void setBrightness(uint8_t pwm) = 0;
  virtual bool isOn() const = 0;
  virtual uint8_t getBrightness() const = 0;
  virtual void update() = 0;  // Called each cycle
};

// IIMU: Any motion sensor
class IIMU {
  virtual float getRollAngle() const = 0;
  virtual float getAccelX() const = 0;
  virtual void update() = 0;  // Read from hardware
};

// IGPS: Any positioning system
class IGPS {
  virtual double getLatitude() const = 0;
  virtual double getLongitude() const = 0;
  virtual bool isFixed() const = 0;
};
```

**Key Principle**: Interfaces are **small and focused** (5-10 methods max). A service should only depend on what it needs.

### Driver Layer

**MOSFETLight**: Controls a 12V load via ESP32 GPIO + MOSFET gate

```
GPIO Output (3.3V) ──[100Ω]──→ MOSFET Gate
                                    │
                              [10kΩ pull-down to GND]
                                    │
                           MOSFET Drain → 12V load
                           MOSFET Source → GND
```

- Supports PWM (brightness control 0-255)
- Can be wrapped by IndicatorLightAdapters for ground/12V switch

**BMI160Motion**: Reads BMI160 IMU sensor via I2C

```
BMI160 ──[I2C: GPIO 28/29]──→ ESP32-S3
  ↓
getMotion6() → Accel + Gyro (raw)
  ↓
Moving average filter (3-sample)
  ↓
Calculate roll/pitch from accelerometer
  ↓
Integrate yaw from gyroscope
  ↓
Expose via IIMU interface
```

**GPSModule**: Reads Qwiic GPS module

```
GPS Module ──[I2C: GPIO 21/22]──→ ESP32-S3
  ↓
Query position data (lat/lon/alt/speed)
  ↓
Expose via IGPS interface
```

**IndicatorLightAdapters**: Wrap MOSFETLight for different indicator types

```
Ground Switch Adapter (Active LOW)
  ├─ on()  → wrapped_light->off()   (GPIO LOW)
  ├─ off() → wrapped_light->on()    (GPIO HIGH)
  └─ Inverts all logic

12V Switch Adapter (Active HIGH)
  ├─ on()  → wrapped_light->on()    (GPIO HIGH)
  ├─ off() → wrapped_light->off()   (GPIO LOW)
  └─ Normal logic (no inversion)
```

## Data Flow

### Fall Detection Flow

```
BMI160 Sensor
  ↓
BMI160Motion.update() reads accelerometer
  ↓
FaultDetectionService.update() calls imu->getRollAngle()
  ↓
Roll > 70°?
  ├─ YES: Set FAULT_FALL, turn on warning_light
  │       Log P1601 DTC to NVS
  │       Increment FALL_COUNT
  │
  └─ NO:  Do nothing
  ↓
warning_light->setBrightness(255)  (via ILight interface)
  ↓
MOSFETLight.setBrightness(255)  (GPIO → PWM 255)
  ↓
Red LED at full brightness
```

### OBD-II Query Flow

```
ELM327 Client sends "0221" (query fault status)
  ↓
handle_elm327() parses command
  ↓
Call fault_service->getFaultStatus()
  ↓
FaultDetectionService returns current_fault (0-3)
  ↓
Format response "62 21 01" (custom PID response)
  ↓
Send via WiFi to client
```

### BLE Command Flow

```
BLE Client writes "FALL_THRESHOLD=75"
  ↓
MyCallbacks::onWrite() parses key=value
  ↓
Extract key="FALL_THRESHOLD", val=75.0
  ↓
Call fault_service->setFallThreshold(75.0)
  ↓
FaultDetectionService updates fall_roll_threshold
  ↓
Next update() call uses new threshold
```

## Key Design Patterns

### Dependency Injection
Services receive dependencies via constructor, not global state:
```cpp
FaultDetectionService(IIMU* imu, ILight* light)
  : imu(imu), warning_light(light) { }
```
**Benefit**: Easy to test with mocks, dependencies are explicit.

### Interface Segregation
Services depend on minimal interfaces:
```cpp
LightControlService depends on:
  - ILight (not the full MOSFETLight)

FaultDetectionService depends on:
  - IIMU (not the full BMI160Motion)
```
**Benefit**: Can swap implementations without changing the service.

### Composition over Inheritance
Adapters wrap drivers instead of subclassing:
```cpp
GroundSwitchIndicator wraps ILight*
  (not: class GroundSwitchIndicator : public MOSFETLight)
```
**Benefit**: More flexible, avoids deep inheritance trees.

## Main Loop Cycle (20ms)

```cpp
void loop() {
  read_inputs();              // GPIO inputs (switches, sensors)
  update_distance();          // Calculate speed from wheel pulses
  read_imu();                 // Update BMI160, call fault_service.update()
  calculate_rpm();            // Calculate RPM from pulse count
  calculate_speed();          // Calculate speed from distance
  update_gear();              // Read ADC and determine gear
  update_brake();             // Read brake inputs
  update_odometer();          // Add distance to trip counters
  check_triple_press();       // Detect blinker triple-tap for hazard
  update_hazard();            // Control hazard lights
  update_blinker_logic();     // Smart blinker logic (DIRECT/TIME/DISTANCE/SMART)
  detect_engine_running();    // Infer engine state from RPM
  update_headlights();        // Startup delay logic

  // Update GPS with riding context
  if (gps_service) gps_service->update(accel, brake, fault, lean, speed);

  // Update all lights (blinker timing, status LED color)
  if (light_service) light_service->update();

  update_starter_logic();     // Starter safety checks
  update_shift_light();       // RGB LED color based on RPM/gear
  send_outputs();             // Write GPIO outputs to relays/lights
  handle_elm327();            // Process WiFi OBD-II commands

  delay(20);                  // 50Hz main loop frequency
}
```

## Performance Notes

- **CPU Usage**: <5% even at full load
- **Memory**: ~50KB static (drivers + services)
- **Loop Time**: 15-18ms (20ms budget)
- **Responsiveness**: Commands executed within 1 cycle (20ms max latency)

## Extending the System

### Add a New Sensor (e.g., Temperature)

1. Create `interfaces/ITemperature.h`
   ```cpp
   class ITemperature {
     virtual float getTemp() const = 0;
     virtual void update() = 0;
   };
   ```

2. Create `drivers/DS18B20.h` (one-wire temp sensor)
   ```cpp
   class DS18B20 : public ITemperature { ... };
   ```

3. Use in service:
   ```cpp
   class ThermalManagementService {
     ITemperature* temp_sensor;
     void update() {
       if (temp_sensor->getTemp() > 100°C) {
         // Fan on
       }
     }
   };
   ```

4. Initialize in main.cpp and add to loop

### Add a New Feature (e.g., Traction Control)

1. Create `services/TractionControlService.h`
   ```cpp
   class TractionControlService {
     IIMU* imu;
     ILight* rear_brake;
     void update() {
       // Monitor lean + throttle + wheel slip
       // Pulse rear brake if needed
     }
   };
   ```

2. Initialize in main.cpp, call update() in loop

3. Expose via BLE if configuration needed

## Conventions

- **Interfaces**: `I` prefix (ILight, IIMU, IGPS)
- **Drivers**: Implementation name (MOSFETLight, BMI160Motion, GPSModule)
- **Services**: `Service` suffix (LightControlService, FaultDetectionService)
- **Methods**: camelCase, verbs preferred (update, getRollAngle, setBrightness)
- **Constants**: UPPER_CASE (FAULT_FALL, DTC_FALL_DETECTED)
- **Variables**: snake_case (current_fault, prev_accel_x)

## Testing Strategy

### Unit Tests (No Hardware)
```cpp
// Test FaultDetectionService with mock IMU
MockIMU mock_imu;
MockLight mock_light;
FaultDetectionService fault_svc(&mock_imu, &mock_light);

mock_imu.setRollAngle(75);  // > 70° threshold
fault_svc.update();
assert(mock_light.isBright());  // Light should be on
```

### Integration Tests (With Hardware)
```cpp
// Real IMU + Real Light, Service in between
BMI160Motion real_imu;
MOSFETLight real_light(GPIO_RED_LED);
FaultDetectionService fault_svc(&real_imu, &real_light);

// Physically tilt bike
// Assert LED turns on
```

### System Tests (Full ECU)
- All systems running together
- OBD-II reader connected
- BLE commands sent
- Verify end-to-end behavior

---

**Summary**: This architecture makes the ECU **testable**, **modular**, and **easy to extend**. New developers can add features without understanding the entire codebase.
