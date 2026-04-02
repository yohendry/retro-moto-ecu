# ECU Code Architecture - Modular Design with Abstract Layers

## Overview

Modularize the motorcycle ECU firmware using abstract interfaces and service layers:
- ✅ Easy to swap hardware (GPIO ↔ I2C ↔ CAN)
- ✅ Testable code (can mock implementations)
- ✅ Loose coupling between components
- ✅ Reusable services
- ✅ Similar to IMU abstraction pattern

---

## Architecture Diagram

```
┌─────────────────────────────────────────────────────┐
│          APPLICATION LAYER (main.cpp)               │
│  - Loop orchestration                               │
│  - High-level logic                                 │
└──────────────────┬──────────────────────────────────┘
                   │
                   ├─ Uses ────┐
                               │
┌─────────────────────────────────────────────────────┐
│         SERVICE LAYER (sensors, lights, inputs)     │
│  - LightingService                                  │
│  - InputService                                     │
│  - SensorService                                    │
└──────────────────┬──────────────────────────────────┘
                   │
                   ├─ Uses ────┐
                               │
┌─────────────────────────────────────────────────────┐
│      ABSTRACTION LAYER (interfaces)                 │
│  - ILight (interface)                               │
│  - ISwitch (interface)                              │
│  - ISensor (interface)                              │
└──────────────────┬──────────────────────────────────┘
                   │
                   ├─ Implements ─┐
                                  │
┌──────────────────────────────────────────────────────┐
│      IMPLEMENTATION LAYER (hardware drivers)         │
│  - GPIOLight (GPIO-based relay)                      │
│  - GPIOSwitch (GPIO-based input)                     │
│  - ADCSensor (ADC-based sensor)                      │
│  - CANLight (future CAN-based control)              │
└──────────────────────────────────────────────────────┘
```

---

## Layer 1: Abstraction (Interfaces)

### File: `interfaces/ILight.h`

```cpp
#ifndef I_LIGHT_H
#define I_LIGHT_H

class ILight {
public:
  virtual ~ILight() = default;

  // Set light on/off
  virtual void setOn(bool on) = 0;

  // Get current state
  virtual bool isOn() const = 0;

  // Set brightness (0-255)
  virtual void setBrightness(uint8_t brightness) {}

  // Get brightness
  virtual uint8_t getBrightness() const { return 0; }
};

#endif
```

### File: `interfaces/ISwitch.h`

```cpp
#ifndef I_SWITCH_H
#define I_SWITCH_H

class ISwitch {
public:
  virtual ~ISwitch() = default;

  // Read switch state
  virtual bool isPressed() = 0;

  // Get debounced state
  virtual bool isDebouncedPressed() = 0;

  // Reset debounce timer
  virtual void resetDebounce() = 0;
};

#endif
```

### File: `interfaces/ISensor.h`

```cpp
#ifndef I_SENSOR_H
#define I_SENSOR_H

class ISensor {
public:
  virtual ~ISensor() = default;

  // Read raw value
  virtual int readRaw() = 0;

  // Read filtered value (with moving average)
  virtual int readFiltered() = 0;

  // Get sensor name
  virtual const char* getName() const = 0;
};

#endif
```

---

## Layer 2: Implementations (Hardware Drivers)

### File: `drivers/GPIOLight.h`

```cpp
#ifndef GPIO_LIGHT_H
#define GPIO_LIGHT_H

#include "interfaces/ILight.h"

class GPIOLight : public ILight {
private:
  int pin;
  bool current_state;
  uint8_t brightness;

public:
  explicit GPIOLight(int gpio_pin) : pin(gpio_pin), current_state(false), brightness(0) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }

  void setOn(bool on) override {
    current_state = on;
    digitalWrite(pin, on ? HIGH : LOW);
  }

  bool isOn() const override {
    return current_state;
  }

  void setBrightness(uint8_t value) override {
    brightness = value;
    analogWrite(pin, value);
  }

  uint8_t getBrightness() const override {
    return brightness;
  }
};

#endif
```

### File: `drivers/GPIOSwitch.h`

```cpp
#ifndef GPIO_SWITCH_H
#define GPIO_SWITCH_H

#include "interfaces/ISwitch.h"

class GPIOSwitch : public ISwitch {
private:
  int pin;
  unsigned long last_change_time;
  bool debounce_state;
  static const unsigned long DEBOUNCE_DELAY = 20;  // ms

public:
  explicit GPIOSwitch(int gpio_pin) : pin(gpio_pin), last_change_time(0), debounce_state(false) {
    pinMode(pin, INPUT_PULLUP);
  }

  bool isPressed() override {
    return !digitalRead(pin);  // INPUT_PULLUP: LOW = pressed
  }

  bool isDebouncedPressed() override {
    bool current = isPressed();

    if (current != debounce_state) {
      if (millis() - last_change_time > DEBOUNCE_DELAY) {
        debounce_state = current;
        last_change_time = millis();
      }
    }
    return debounce_state;
  }

  void resetDebounce() override {
    debounce_state = false;
    last_change_time = 0;
  }
};

#endif
```

### File: `drivers/ADCSensor.h`

```cpp
#ifndef ADC_SENSOR_H
#define ADC_SENSOR_H

#include "interfaces/ISensor.h"

class ADCSensor : public ISensor {
private:
  int pin;
  int raw_value;
  int filtered_value;
  int history[3];
  int history_index;
  const char* name;
  static const int SAMPLES = 3;

public:
  ADCSensor(int adc_pin, const char* sensor_name)
    : pin(adc_pin), raw_value(0), filtered_value(0), history_index(0), name(sensor_name) {
    pinMode(pin, INPUT);
    analogSetPinAttenuation(pin, ADC_11db);

    for (int i = 0; i < SAMPLES; i++) {
      history[i] = 0;
    }
  }

  int readRaw() override {
    raw_value = analogRead(pin);
    return raw_value;
  }

  int readFiltered() override {
    // Update history with new sample
    history[history_index] = readRaw();
    history_index = (history_index + 1) % SAMPLES;

    // Calculate moving average
    int sum = 0;
    for (int i = 0; i < SAMPLES; i++) {
      sum += history[i];
    }
    filtered_value = sum / SAMPLES;

    return filtered_value;
  }

  const char* getName() const override {
    return name;
  }
};

#endif
```

---

## Layer 3: Services

### File: `services/LightingService.h`

```cpp
#ifndef LIGHTING_SERVICE_H
#define LIGHTING_SERVICE_H

#include "interfaces/ILight.h"

class LightingService {
private:
  ILight* low_beam;
  ILight* high_beam;
  ILight* drl;
  ILight* fog_light;
  bool drl_enabled;

public:
  LightingService(ILight* low, ILight* high, ILight* drl_light, ILight* fog)
    : low_beam(low), high_beam(high), drl(drl_light), fog_light(fog), drl_enabled(true) {}

  void setHighBeamMode(bool enabled) {
    if (enabled) {
      low_beam->setOn(false);
      high_beam->setOn(true);
    } else {
      low_beam->setOn(true);
      high_beam->setOn(false);
    }
  }

  void setFogLights(bool enabled) {
    fog_light->setOn(enabled);
  }

  void setDRLEnabled(bool enabled) {
    drl_enabled = enabled;
    if (!enabled) {
      drl->setOn(false);
    }
  }

  void updateDRL() {
    // DRL always on (unless disabled)
    if (drl_enabled) {
      drl->setOn(true);
    }
  }

  void update() {
    updateDRL();
  }
};

#endif
```

### File: `services/InputService.h`

```cpp
#ifndef INPUT_SERVICE_H
#define INPUT_SERVICE_H

#include "interfaces/ISwitch.h"

class InputService {
private:
  ISwitch* high_beam_switch;
  ISwitch* fog_light_switch;

  bool high_beam_state;
  bool fog_light_state;

public:
  InputService(ISwitch* high_switch, ISwitch* fog_switch)
    : high_beam_switch(high_switch), fog_light_switch(fog_switch),
      high_beam_state(false), fog_light_state(false) {}

  void update() {
    high_beam_state = high_beam_switch->isDebouncedPressed();
    fog_light_state = fog_light_switch->isDebouncedPressed();
  }

  bool getHighBeamActive() const { return high_beam_state; }
  bool getFogLightRequested() const { return fog_light_state; }
};

#endif
```

### File: `services/SensorService.h`

```cpp
#ifndef SENSOR_SERVICE_H
#define SENSOR_SERVICE_H

#include "interfaces/ISensor.h"

class SensorService {
private:
  ISensor* gear_sensor;
  ISensor* brake_sensor;

  int current_gear;
  bool brake_active;

public:
  SensorService(ISensor* gear, ISensor* brake)
    : gear_sensor(gear), brake_sensor(brake), current_gear(0), brake_active(false) {}

  void update() {
    // Read sensors
    int gear_adc = gear_sensor->readFiltered();
    int brake_adc = brake_sensor->readFiltered();

    // Map to gear position
    if (gear_adc >= 3900) current_gear = 0;
    else if (gear_adc >= 80 && gear_adc <= 250) current_gear = 0;   // Neutral
    else if (gear_adc >= 250 && gear_adc <= 400) current_gear = 1;
    else if (gear_adc >= 450 && gear_adc <= 600) current_gear = 2;
    // ... rest of gear mapping

    // Map brake state
    brake_active = (brake_adc < 2000);  // Example threshold
  }

  int getCurrentGear() const { return current_gear; }
  bool isBrakeActive() const { return brake_active; }
};

#endif
```

---

## Layer 4: Main Application

### File: `main.cpp` (Simplified with Services)

```cpp
#include <Arduino.h>
#include "drivers/GPIOLight.h"
#include "drivers/GPIOSwitch.h"
#include "drivers/ADCSensor.h"
#include "services/LightingService.h"
#include "services/InputService.h"
#include "services/SensorService.h"

// ==================== HARDWARE INITIALIZATION ====================
// Lights (drivers)
GPIOLight low_beam_light(30);
GPIOLight high_beam_light(43);
GPIOLight drl_light(2);
GPIOLight fog_light(45);

// Switches (drivers)
GPIOSwitch high_beam_switch(16);
GPIOSwitch fog_light_switch(31);

// Sensors (drivers)
ADCSensor gear_sensor(1, "Gear");
ADCSensor brake_sensor(22, "Brake");

// ==================== SERVICES ====================
LightingService lighting_service(&low_beam_light, &high_beam_light, &drl_light, &fog_light);
InputService input_service(&high_beam_switch, &fog_light_switch);
SensorService sensor_service(&gear_sensor, &brake_sensor);

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);

  // Services are ready to use (initialized in constructor)
}

// ==================== MAIN LOOP ====================
void loop() {
  // Update all services
  input_service.update();
  sensor_service.update();
  lighting_service.update();

  // Control lights based on inputs
  lighting_service.setHighBeamMode(input_service.getHighBeamActive());
  lighting_service.setFogLights(input_service.getFogLightRequested());

  // Debug output
  print_status();

  delay(20);
}

// ==================== DEBUG ====================
void print_status() {
  Serial.printf("Gear: %d, Brake: %d, HighBeam: %d, Fog: %d\n",
                sensor_service.getCurrentGear(),
                sensor_service.isBrakeActive(),
                input_service.getHighBeamActive(),
                input_service.getFogLightRequested());
}
```

---

## Benefits of This Architecture

| Benefit | Why |
|---------|-----|
| **Easy Swapping** | Change GPIOLight to CANLight without touching services |
| **Testable** | Can mock ILight, ISwitch for unit tests |
| **Reusable** | Services can be used in different projects |
| **Maintainable** | Changes in one layer don't affect others |
| **Clear Separation** | Each layer has one responsibility |
| **Scalable** | Easy to add new components (lights, switches) |

---

## Example: Swapping Hardware

### Before (tightly coupled):
```cpp
// Hard to change - mixed logic and hardware
digitalWrite(LOW_BEAM_PIN, HIGH);
```

### After (abstraction):
```cpp
// Easy to swap implementations
ILight* low_beam = new GPIOLight(30);    // Can swap with CANLight
low_beam->setOn(true);
```

---

## Future Extensions

### Add CAN-Based Light (Future)

```cpp
class CANLight : public ILight {
private:
  uint32_t can_id;
  bool state;

public:
  CANLight(uint32_t id) : can_id(id), state(false) {}

  void setOn(bool on) override {
    state = on;
    // Send CAN message to light module
    send_can_message(can_id, state ? 1 : 0);
  }

  bool isOn() const override { return state; }
};
```

### Usage (No changes to main code):
```cpp
// In setup():
ILight* low_beam = new CANLight(0x100);  // Just swap the implementation!
```

---

## File Structure

```
src/
├── main.cpp                 (Application layer)
├── interfaces/
│   ├── ILight.h
│   ├── ISwitch.h
│   └── ISensor.h
├── drivers/
│   ├── GPIOLight.h
│   ├── GPIOSwitch.h
│   ├── ADCSensor.h
│   └── CANLight.h          (future)
└── services/
    ├── LightingService.h
    ├── InputService.h
    └── SensorService.h
```

---

## Summary

✅ **Modular architecture** with clear layers
✅ **Abstract interfaces** for flexibility
✅ **Services** for business logic
✅ **Easy to test** and maintain
✅ **Easy to swap hardware** implementations
✅ **Scales well** as project grows

This is professional, enterprise-grade architecture! 🏗️

