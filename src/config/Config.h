#pragma once

// ================= WIFI & NETWORK =================
const char *AP_SSID = "ScramblerJhonjansonBCM";
const char *AP_PASS = "13374200";
const int ELM_PORT = 35000;           // OBD-II diagnostic interface
const int WEB_PORT = 80;              // Web dashboard
const unsigned long WEB_UPDATE_INTERVAL = 200;  // Send updates every 200ms

// ================= BLINKER MODES & BEHAVIOR (DEFAULTS) =================
enum blinker_mode { DIRECT_MODE, TIME_MODE, DISTANCE_MODE, SMART_MODE };
const blinker_mode DEFAULT_BLINKER_MODE = SMART_MODE;

// Mode thresholds (runtime-configurable via BLE, initialize in main.cpp)
const unsigned long DEFAULT_TIME_LIMIT = 5000;      // ms (for TIME_MODE)
const float DEFAULT_DISTANCE_LIMIT = 50.0;          // meters (for DISTANCE_MODE)
const float DEFAULT_YAW_THRESHOLD = 8.0;            // degrees (for turn detection)

// ================= SHIFT LIGHT (RPM-based indicator, DEFAULTS) =================
const float DEFAULT_MAX_TORQUE_RPM = 6500;          // Max torque point
const float DEFAULT_MAX_POWER_RPM = 8500;           // Max power point
const int NUM_CYLINDERS = 1;                        // Single cylinder (constant)

// ================= WHEEL & SPEED CALCULATION (DEFAULTS) =================
const float DEFAULT_WHEEL_CIRCUMFERENCE = 2.0;      // meters
const int WHEEL_PULSES_PER_REV = 20;                // Pulses per revolution (constant)

// ================= GEAR CONFIGURATION (CONSTANTS) =================
const int NUM_GEARS = 6;                    // Number of forward gears (+ neutral)
const float gear_ratios[NUM_GEARS] = {
  3.0,    // Gear 1: highest ratio (most engine braking)
  2.2,    // Gear 2
  1.8,    // Gear 3
  1.5,    // Gear 4
  1.2,    // Gear 5
  1.0     // Gear 6: lowest ratio (direct drive)
};

// ================= SENSOR INSTALLATION FLAGS (CONSTANTS) =================
const bool STAND_SENSOR_INSTALLED = false;
const bool HAZARD_SWITCH_INSTALLED = false;
const bool IMU_INSTALLED = false;            // BMI160 IMU for fall/crash detection

// ================= HEADLIGHT BEHAVIOR (DEFAULT) =================
const unsigned long DEFAULT_HEADLIGHT_STARTUP_DELAY = 5000;  // 5 seconds (configurable via BLE)

// ================= ADC CONFIGURATION (CONSTANT) =================
const adc_attenuation_t ADC_ATTENUATION = ADC_11db;  // Full 0-3.3V range on all ADC pins
