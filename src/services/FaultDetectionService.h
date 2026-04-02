#ifndef FAULT_DETECTION_SERVICE_H
#define FAULT_DETECTION_SERVICE_H

#include <Preferences.h>
#include "../interfaces/IIMU.h"
#include "../interfaces/ILight.h"

/**
 * Fault Detection Service
 * Monitors IMU data for falls and crashes
 * Activates warning light and logs events to NVS
 * Provides manual reset via BLE
 *
 * Fault Codes:
 * 0x00 = FAULT_NONE    (no active faults)
 * 0x01 = FAULT_FALL    (roll angle > threshold)
 * 0x02 = FAULT_CRASH   (deceleration > threshold)
 * 0x03 = FAULT_BOTH    (both fall and crash detected)
 */

// Fault type constants
#define FAULT_NONE   0x00
#define FAULT_FALL   0x01
#define FAULT_CRASH  0x02
#define FAULT_BOTH   0x03

class FaultDetectionService {
private:
  IIMU* imu;
  ILight* warning_light;  // Use ILight interface instead of raw GPIO

  // Fault state
  uint8_t current_fault = FAULT_NONE;
  unsigned long fault_timestamp = 0;

  // Thresholds (configurable)
  float fall_roll_threshold = 70.0;           // degrees
  float crash_accel_threshold = 0.8;          // G (9.81 m/s² = 1G)

  // Previous acceleration for delta calculation
  float prev_accel_x = 0.0;

  // Hysteresis: prevent flickering between states
  uint8_t hysteresis_counter = 0;
  static const uint8_t HYSTERESIS_SAMPLES = 3;  // Require 3 consecutive readings

public:
  /**
   * Constructor
   * @param imu_sensor - Pointer to initialized IIMU implementation
   * @param warning_led - ILight implementation for warning light (e.g., RGB red LED)
   */
  FaultDetectionService(IIMU* imu_sensor, ILight* warning_led)
      : imu(imu_sensor), warning_light(warning_led) {
    // Warning light will be controlled via ILight interface
  }

  /**
   * Update fault detection
   * Call once per cycle (~20ms)
   * - Checks for falls and crashes
   * - Updates warning light
   * - Logs events to NVS
   */
  void update() {
    detect_fall();
    detect_crash();
    update_warning_light();
  }

  // ========== ACCESSORS ==========

  uint8_t getFaultStatus() const {
    return current_fault;
  }

  unsigned long getFaultTimestamp() const {
    return fault_timestamp;
  }

  float getFallThreshold() const {
    return fall_roll_threshold;
  }

  float getCrashThreshold() const {
    return crash_accel_threshold;
  }

  // ========== CONFIGURATION (via BLE) ==========

  void setFallThreshold(float degrees) {
    if (degrees > 0 && degrees < 90) {
      fall_roll_threshold = degrees;
    }
  }

  void setCrashThreshold(float g_force) {
    if (g_force > 0 && g_force < 2.0) {
      crash_accel_threshold = g_force;
    }
  }

  // ========== FAULT RESET ==========

  /**
   * Clear faults manually (BLE command)
   * @param fault_mask - Which faults to clear (FAULT_FALL, FAULT_CRASH, or FAULT_BOTH)
   */
  void clearFault(uint8_t fault_mask) {
    current_fault &= ~fault_mask;

    if (current_fault == FAULT_NONE) {
      // Turn off warning light when all faults cleared
      warning_light->off();
    }

    // Log the clear action
    log_fault_clear_to_nvs(fault_mask);
  }

private:
  /**
   * Detect motorcycle fall (tip-over)
   * Fall = roll angle exceeds threshold (motorcycle tilted too far)
   */
  void detect_fall() {
    float roll = imu->getRollAngle();

    if (abs(roll) > fall_roll_threshold) {
      // Fall detected
      if (!(current_fault & FAULT_FALL)) {
        // New fault: set timestamp and log
        current_fault |= FAULT_FALL;
        fault_timestamp = millis();
        log_fault_to_nvs(FAULT_FALL);
      }
    } else {
      // No fall condition
      // Note: Fall persists until manually cleared via BLE
    }
  }

  /**
   * Detect crash (sudden deceleration)
   * Crash = forward acceleration decreases rapidly
   */
  void detect_crash() {
    float accel = imu->getAccelX();

    // Calculate deceleration (rate of change)
    float accel_delta = prev_accel_x - accel;
    prev_accel_x = accel;

    // Threshold: 0.8G = 0.8 * 9.81 m/s²
    float crash_threshold_ms2 = crash_accel_threshold * 9.81;

    if (accel_delta > crash_threshold_ms2) {
      // Crash detected
      if (!(current_fault & FAULT_CRASH)) {
        // New fault: set timestamp and log
        current_fault |= FAULT_CRASH;
        fault_timestamp = millis();
        log_fault_to_nvs(FAULT_CRASH);
      }
    } else {
      // No crash condition
      // Note: Crash persists until manually cleared via BLE
    }
  }

  /**
   * Control warning light based on fault state
   */
  void update_warning_light() {
    if (current_fault != FAULT_NONE) {
      // Active fault: set LED to full brightness (PWM 255)
      warning_light->setBrightness(255);
    }
    // Light stays on until cleared via BLE or fault state changes
  }

  /**
   * Log fault event to NVS
   * Stores: fault type, timestamp, increments counter
   */
  void log_fault_to_nvs(uint8_t fault_type) {
    Preferences prefs;
    prefs.begin("ECU", false);

    // Update current fault status
    prefs.putUChar("FAULT_STATUS", current_fault);

    // Log timestamp
    prefs.putULong("FAULT_TIME", fault_timestamp);

    // Increment event counters
    if (fault_type == FAULT_FALL) {
      uint32_t fall_count = prefs.getULong("FALL_COUNT", 0);
      prefs.putULong("FALL_COUNT", fall_count + 1);
    } else if (fault_type == FAULT_CRASH) {
      uint32_t crash_count = prefs.getULong("CRASH_COUNT", 0);
      prefs.putULong("CRASH_COUNT", crash_count + 1);
    }

    prefs.end();
  }

  /**
   * Log fault clear event to NVS
   */
  void log_fault_clear_to_nvs(uint8_t fault_mask) {
    Preferences prefs;
    prefs.begin("ECU", false);

    // Update fault status
    prefs.putUChar("FAULT_STATUS", current_fault);

    // Increment clear counter for tracking
    uint32_t clear_count = prefs.getULong("FAULT_CLEARS", 0);
    prefs.putULong("FAULT_CLEARS", clear_count + 1);

    prefs.end();
  }
};

#endif
