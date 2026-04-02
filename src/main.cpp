#include <Arduino.h>
#include <BLE2902.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BMI160Gen.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>

// ================= MODULAR ARCHITECTURE =================
#include "interfaces/IIMU.h"
#include "drivers/BMI160Motion.h"
#include "services/FaultDetectionService.h"
#include "interfaces/IGPS.h"
#include "drivers/GPSModule.h"
#include "services/GPSTrackingService.h"
#include "interfaces/ILight.h"
#include "drivers/MOSFETLight.h"
#include "services/LightControlService.h"

// ================= SETTINGS =================
Preferences prefs;

// WiFi settings for ELM327 & Web Server
const char *AP_SSID = "ScramblerJhonjansonBCM";
const char *AP_PASS = "13374200";
const int ELM_PORT = 35000;
const int WEB_PORT = 80;
WiFiServer elmServer(ELM_PORT);
WiFiClient elmClient;
WebServer webServer(WEB_PORT);
unsigned long web_last_update = 0;
const unsigned long WEB_UPDATE_INTERVAL = 200;  // Send updates every 200ms

// Blinker modes
enum blinker_mode { DIRECT_MODE, TIME_MODE, DISTANCE_MODE, SMART_MODE };
enum blinker_mode CURRENT_MODE = SMART_MODE;
unsigned long TIME_LIMIT = 5000; // ms
float DISTANCE_LIMIT = 50.0;     // meters
float YAW_THRESHOLD = 8.0;       // degrees

// Shift light
float MAX_TORQUE_RPM = 6500;
float MAX_POWER_RPM = 8500;
int NUM_CYLINDERS = 1;

// Wheel / speed
float WHEEL_CIRCUMFERENCE = 2.0; // meters
int WHEEL_PULSES_PER_REV = 20;

// Gears
int NUM_GEARS = 6;
float gear_ratios[6] = {3.0, 2.2, 1.8, 1.5, 1.2, 1.0};

// Optional sensors
bool STAND_SENSOR_INSTALLED = false;
bool HAZARD_SWITCH_INSTALLED = false;
bool IMU_INSTALLED = false;

// ================= HEADLIGHT CONTROL =================
bool low_beam = false;            // Low beam state (always on after startup delay)
bool engine_running = false;      // Tracks if engine is running
unsigned long engine_start_time = 0;  // Timestamp when engine started
unsigned long headlight_startup_delay = 5000;   // 5 seconds (configurable via BLE)

// ================= PINS =================
#define LEFT_SWITCH_PIN 19
#define RIGHT_SWITCH_PIN 18
#define HAZARD_SWITCH_PIN 17
#define HIGH_BEAM_SWITCH_PIN 16
#define CLUTCH_PIN 21
#define BRAKE_PIN 22          // Single GPIO pin: OR gate combines front + rear brakes
#define STAND_PIN 11          // Changed from 15 (conflicted with LED_B_PIN)
#define GEAR_ADC_PIN 1        // Single ADC pin for resistor ladder (GPIO 1, ADC1_CH0)
#define WHEEL_SENSOR_PIN 20   // Moved away from JTAG pin 41
#define RPM_SENSOR_PIN 21     // Moved away from JTAG pin 42

#define IMU_SDA 28            // Changed to avoid conflicts
#define IMU_SCL 29

#define LEFT_BLINKER_EN 25
#define RIGHT_BLINKER_EN 26
#define HAZARD_EN 27
#define LOW_BEAM_EN 30        // Low beam (always on by default after 10sec delay)
#define HIGH_BEAM_EN 43       // High beam (overrides low beam when switch active)
#define BRAKE_LIGHT_EN 44
#define DRL_EN 2
#define STARTER_PIN 4

#define LED_R_PIN 13
#define LED_G_PIN 14
#define LED_B_PIN 12          // Changed from 15 (fixed conflict)

// ================= VARIABLES =================
volatile float rpm = 0;
volatile float speed = 0;
int current_gear = 0;
bool left_signal = false;
bool right_signal = false;
bool hazard_active = false;
bool high_beam = false;

// Gear detection ADC
#define ADC_SAMPLES 3
volatile uint16_t gear_adc_raw = 0;
volatile int gear_adc_history[ADC_SAMPLES] = {0, 0, 0};
volatile int gear_adc_avg = 0;

// Brake detection (OR gate combines front + rear into single signal)
volatile bool brake_active = false;

unsigned long left_press_times[3] = {0, 0, 0};
unsigned long right_press_times[3] = {0, 0, 0};

float left_distance = 0;
float right_distance = 0;
volatile int wheel_pulses = 0;
volatile int rpm_pulses = 0;

BMI160 imu;
float yaw_angle = 0.0;

// ================= FAULT DETECTION SYSTEM =================
BMI160Motion imu_motion;                    // IMU driver (implements IIMU)
FaultDetectionService* fault_service = nullptr;  // Initialized in setup()

// ================= GPS TRACKING SYSTEM =================
GPSModule* gps_module = nullptr;            // I2C GPS module driver
GPSTrackingService* gps_service = nullptr;  // GPS tracking service
bool gps_enabled = false;                   // Enable/disable GPS tracking via BLE

// ================= LIGHT CONTROL SYSTEM (Dual-Layer) =================
// Indicator layer: GPIO control signals (3.3V logic)
// Power layer: MOSFET drivers for 12V loads
MOSFETLight* light_left_blinker = nullptr;
MOSFETLight* light_right_blinker = nullptr;
MOSFETLight* light_hazard = nullptr;
MOSFETLight* light_low_beam = nullptr;
MOSFETLight* light_high_beam = nullptr;
MOSFETLight* light_brake = nullptr;
MOSFETLight* light_drl = nullptr;
MOSFETLight* light_rgb_red = nullptr;
MOSFETLight* light_rgb_green = nullptr;
MOSFETLight* light_rgb_blue = nullptr;
LightControlService* light_service = nullptr;  // Service orchestrates all lights

// Odometer / Trips
float odometer_total = 0.0;
float trip_a = 0.0;
float trip_b = 0.0;

// ================= BLE & ELM =================
BLEServer *pServer = nullptr;
BLECharacteristic *pCharacteristic = nullptr;

bool elm_echo = true;
bool elm_spaces = false;
bool elm_headers = false;

// ================== FUNCTION PROTOTYPES ==================
void wheel_pulse_isr();
void rpm_pulse_isr();
void read_inputs();
void update_distance();
void read_imu();
void calculate_rpm();
void calculate_speed();
void update_gear();
void update_brake();
void update_odometer();
void check_triple_press();
void update_hazard();
void update_blinker_logic();
void detect_engine_running();
void update_headlights();
void update_starter_logic();
void update_shift_light();
void send_outputs();
void handle_elm327();
void handle_web_server();
void web_handle_root();
void web_handle_api_command();
void web_handle_api_config();
void web_handle_api_sensors();
void web_send_sensor_update();
void save_settings_to_nvs();

// ================= BLE CALLBACKS =================
class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pChar) {
    std::string value = pChar->getValue();
    if (value.length() > 0) {
      String s = String(value.c_str());
      s.trim();

      // Parse key=value format (e.g., "WHEEL_CIRC=2.0")
      int eqPos = s.indexOf('=');
      if (eqPos > 0) {
        String key = s.substring(0, eqPos);
        String valStr = s.substring(eqPos + 1);
        float val = valStr.toFloat();

        key.toUpperCase();

        if (key == "WHEEL_CIRC") {
          WHEEL_CIRCUMFERENCE = val;
          prefs.putFloat("WHEEL_CIRC", WHEEL_CIRCUMFERENCE);
        } else if (key == "TIME_LIMIT") {
          TIME_LIMIT = (unsigned long)val;
          prefs.putULong("TIME_LIMIT", TIME_LIMIT);
        } else if (key == "DIST_LIMIT") {
          DISTANCE_LIMIT = val;
          prefs.putFloat("DIST_LIMIT", DISTANCE_LIMIT);
        } else if (key == "YAW_THRESHOLD") {
          YAW_THRESHOLD = val;
        } else if (key == "MAX_TORQUE_RPM") {
          MAX_TORQUE_RPM = val;
        } else if (key == "MAX_POWER_RPM") {
          MAX_POWER_RPM = val;
        } else if (key == "BLINKER_MODE") {
          int mode = (int)val;
          if (mode >= 0 && mode <= 3)
            CURRENT_MODE = (blinker_mode)mode;
        } else if (key == "TRIP_RESET_A") {
          trip_a = 0;
          prefs.putFloat("TRIP_A", trip_a);
        } else if (key == "TRIP_RESET_B") {
          trip_b = 0;
          prefs.putFloat("TRIP_B", trip_b);
        }
        // ===== FAULT DETECTION COMMANDS =====
        else if (key == "CLEAR_FAULT") {
          // CLEAR_FAULT=1 → clear all faults
          // CLEAR_FAULT=2 → clear crash fault only
          // CLEAR_FAULT=4 → clear fall fault only
          if (fault_service != nullptr) {
            uint8_t fault_mask = (uint8_t)val;
            fault_service->clearFault(fault_mask);
            Serial.printf("Fault cleared: mask=%d\n", fault_mask);
          }
        } else if (key == "FALL_THRESHOLD") {
          // Configure fall detection threshold (degrees)
          if (fault_service != nullptr) {
            fault_service->setFallThreshold(val);
            Serial.printf("Fall threshold set to %.1f degrees\n", val);
          }
        } else if (key == "CRASH_THRESHOLD") {
          // Configure crash detection threshold (G-force)
          if (fault_service != nullptr) {
            fault_service->setCrashThreshold(val);
            Serial.printf("Crash threshold set to %.2f G\n", val);
          }
        }
        // ===== HEADLIGHT CONTROL COMMANDS =====
        else if (key == "HEADLIGHT_DELAY") {
          // Configure headlight startup delay in seconds (0-30 seconds)
          // HEADLIGHT_DELAY=5 → 5 seconds
          // HEADLIGHT_DELAY=0 → lights on immediately
          if (val >= 0 && val <= 30) {
            headlight_startup_delay = (unsigned long)(val * 1000);  // Convert to milliseconds
            prefs.putULong("HEADLIGHT_DELAY", headlight_startup_delay);
            Serial.printf("Headlight startup delay set to %.0f seconds\n", val);
          } else {
            Serial.println("Invalid headlight delay (0-30 seconds)");
          }
        }
        // ===== GPS TRACKING COMMANDS =====
        else if (key == "GPS_ENABLED") {
          // Enable/disable GPS tracking
          // GPS_ENABLED=1 → enable tracking
          // GPS_ENABLED=0 → disable tracking
          if (gps_service != nullptr) {
            gps_enabled = (val > 0);
            gps_service->setEnabled(gps_enabled);
            prefs.putBool("GPS_ENABLED", gps_enabled);
            Serial.printf("GPS tracking %s\n", gps_enabled ? "enabled" : "disabled");
          }
        }
      }
    }
  }
};

// ================== SETUP ==================
void setup() {
  Serial.begin(115200);

  // Start WiFi Access Point
  WiFi.softAP(AP_SSID, AP_PASS);
  elmServer.begin();

  // Initialize SPIFFS for web server (static files)
  if (!SPIFFS.begin(true)) {
    Serial.println("Failed to mount SPIFFS");
  }

  // Setup web server routes
  webServer.on("/", HTTP_GET, web_handle_root);
  webServer.on("/api/command", HTTP_POST, web_handle_api_command);
  webServer.on("/api/config", HTTP_GET, web_handle_api_config);
  webServer.on("/api/sensors", HTTP_GET, web_handle_api_sensors);
  webServer.onNotFound([]() {
    webServer.send(404, "text/plain", "Not Found");
  });
  webServer.begin();
  Serial.printf("Web server started on port %d\n", WEB_PORT);

  prefs.begin("ECU", false);

  // Load headlight startup delay from NVS (default 5000ms = 5 seconds)
  headlight_startup_delay = prefs.getULong("HEADLIGHT_DELAY", 5000);

  int input_pins[] = {LEFT_SWITCH_PIN,      RIGHT_SWITCH_PIN, HAZARD_SWITCH_PIN,
                      HIGH_BEAM_SWITCH_PIN, CLUTCH_PIN,       STAND_PIN,
                      WHEEL_SENSOR_PIN,     RPM_SENSOR_PIN};
  for (int i = 0; i < sizeof(input_pins) / sizeof(int); i++)
    pinMode(input_pins[i], INPUT_PULLUP);

  // Configure ADC for gear detection
  analogSetPinAttenuation(GEAR_ADC_PIN, ADC_11db);  // Full 0-3.3V range
  pinMode(GEAR_ADC_PIN, INPUT);

  int output_pins[] = {LEFT_BLINKER_EN, RIGHT_BLINKER_EN, HAZARD_EN,
                       LOW_BEAM_EN,     HIGH_BEAM_EN,     BRAKE_LIGHT_EN,
                       DRL_EN,          STARTER_PIN,      LED_R_PIN,
                       LED_G_PIN,       LED_B_PIN};
  for (int i = 0; i < sizeof(output_pins) / sizeof(int); i++)
    pinMode(output_pins[i], OUTPUT);

  // Start with all lights off
  digitalWrite(LOW_BEAM_EN, LOW);
  digitalWrite(HIGH_BEAM_EN, LOW);

  attachInterrupt(digitalPinToInterrupt(WHEEL_SENSOR_PIN), wheel_pulse_isr,
                  RISING);
  attachInterrupt(digitalPinToInterrupt(RPM_SENSOR_PIN), rpm_pulse_isr, RISING);

  Wire.begin(IMU_SDA, IMU_SCL);
  if (IMU_INSTALLED && !imu.begin())
    Serial.println("IMU not detected");

  // Initialize fault detection system (will be passed warning light after light service created)
  if (IMU_INSTALLED) {
    if (!imu_motion.begin()) {
      Serial.println("Failed to initialize fault detection - BMI160Motion init failed");
    }
  }

  // Initialize GPS tracking on separate I2C bus (Wire1 = GPIO 21/22)
  Wire1.begin(21, 22, 100000);
  gps_module = new GPSModule(&Wire1, 0x10);  // 0x10 = default I2C address for Qwiic GPS
  if (gps_module->begin()) {
    gps_service = new GPSTrackingService(gps_module);
    // Load GPS enabled setting from NVS (default: disabled)
    gps_enabled = prefs.getBool("GPS_ENABLED", false);
    gps_service->setEnabled(gps_enabled);
    Serial.println("GPS tracking service initialized");
  } else {
    Serial.println("GPS module not detected - GPS tracking disabled");
  }

  // ========== INITIALIZE DUAL-LAYER LIGHTING SYSTEM ==========
  // Indicator layer: GPIO signals (3.3V logic level)
  // Power layer: MOSFET drivers (12V loads via gate control)
  light_left_blinker = new MOSFETLight(LEFT_BLINKER_EN, true);   // PWM-capable
  light_right_blinker = new MOSFETLight(RIGHT_BLINKER_EN, true); // PWM-capable
  light_hazard = new MOSFETLight(HAZARD_EN, true);               // PWM-capable
  light_low_beam = new MOSFETLight(LOW_BEAM_EN, false);          // Digital only
  light_high_beam = new MOSFETLight(HIGH_BEAM_EN, false);        // Digital only
  light_brake = new MOSFETLight(BRAKE_LIGHT_EN, false);          // Digital only
  light_drl = new MOSFETLight(DRL_EN, false);                    // Digital only
  light_rgb_red = new MOSFETLight(LED_R_PIN, true);              // PWM-capable (RGB)
  light_rgb_green = new MOSFETLight(LED_G_PIN, true);            // PWM-capable (RGB)
  light_rgb_blue = new MOSFETLight(LED_B_PIN, true);             // PWM-capable (RGB)

  // Create lighting service (orchestrates all lights)
  light_service = new LightControlService(
    light_left_blinker, light_right_blinker, light_hazard,
    light_low_beam, light_high_beam, light_brake, light_drl,
    light_rgb_red, light_rgb_green, light_rgb_blue
  );

  // Load headlight delay from NVS
  unsigned long delay_ms = prefs.getULong("HEADLIGHT_DELAY", 5000);
  light_service->setHeadlightStartupDelay(delay_ms);

  // Set initial status LED to green (normal operation)
  light_service->setStatusGreen();

  Serial.println("Light control service (dual-layer MOSFET system) initialized");

  // Initialize fault detection system (uses RGB red LED for warning)
  if (IMU_INSTALLED) {
    fault_service = new FaultDetectionService(&imu_motion, light_rgb_red);
    Serial.println("Fault detection system initialized with warning light");
  }

  BLEDevice::init("MotoECU");
  pServer = BLEDevice::createServer();
  BLEService *pService =
      pServer->createService("12345678-1234-1234-1234-1234567890ab");
  pCharacteristic = pService->createCharacteristic(
      "abcd1234-5678-90ab-cdef-1234567890ab",
      BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  pCharacteristic->addDescriptor(new BLE2902());
  pCharacteristic->setCallbacks(new MyCallbacks());
  pService->start();
  BLEDevice::startAdvertising();
}

// ================= LOOP ==================
void loop() {
  read_inputs();
  update_distance();
  read_imu();
  calculate_rpm();
  calculate_speed();
  update_gear();
  update_brake();
  update_odometer();
  check_triple_press();
  update_hazard();
  update_blinker_logic();
  detect_engine_running();      // Detect if engine is running
  update_headlights();          // Control low/high beams with startup delay

  // Update GPS tracking with current riding context
  if (gps_service != nullptr) {
    float accel_g = 0.0;  // TODO: Calculate from wheel acceleration
    float brake_g = brake_active ? 0.7 : 0.0;  // Brake indicator (0.7G estimated)
    bool fault_active = (fault_service != nullptr && fault_service->getFaultStatus() != FAULT_NONE);
    float lean_angle = (IMU_INSTALLED && fault_service != nullptr) ? fault_service->getIMU()->getRollAngle() : 0.0;
    gps_service->update(accel_g, brake_g, fault_active, lean_angle, speed);
  }

  // Update dual-layer lighting system (blinker timing, status LED, etc.)
  if (light_service != nullptr) {
    light_service->update();
  }

  update_starter_logic();
  update_shift_light();
  send_outputs();
  handle_elm327();
  handle_web_server();

  // Send sensor updates to web clients periodically
  unsigned long now = millis();
  if (now - web_last_update >= WEB_UPDATE_INTERVAL) {
    web_send_sensor_update();
    web_last_update = now;
  }

  delay(20);
}

// ================== ISR =================
void IRAM_ATTR wheel_pulse_isr() { wheel_pulses++; }
void IRAM_ATTR rpm_pulse_isr() { rpm_pulses++; }

// ================== PLACEHOLDER FUNCTIONS ==================
void read_inputs() {
  left_signal = !digitalRead(LEFT_SWITCH_PIN);
  right_signal = !digitalRead(RIGHT_SWITCH_PIN);
  hazard_active = HAZARD_SWITCH_INSTALLED && !digitalRead(HAZARD_SWITCH_PIN);
  high_beam = !digitalRead(HIGH_BEAM_SWITCH_PIN);
}

void update_distance() {
  float distance_per_pulse = WHEEL_CIRCUMFERENCE / WHEEL_PULSES_PER_REV;
  left_distance += left_signal ? distance_per_pulse : 0;
  right_distance += right_signal ? distance_per_pulse : 0;
}

void read_imu() {
  if (IMU_INSTALLED && fault_service != nullptr) {
    // Update IMU driver (reads accel/gyro, calculates angles)
    imu_motion.update();

    // Get yaw angle from IMU for legacy compatibility
    yaw_angle = imu_motion.getYawAngle();

    // Update fault detection (checks for falls/crashes)
    fault_service->update();
  }
}

void calculate_rpm() {
  // Called every 20ms, so multiply by 50 to annualize
  // Assumes 2 pulses per crankshaft revolution (1 per spark)
  rpm = rpm_pulses * 50.0 * 60.0 / 2.0;
  rpm_pulses = 0;
}

void calculate_speed() {
  // Called every 20ms (50 times per second)
  // Calculate speed in km/h from wheel pulses
  static unsigned long last_calc = 0;
  unsigned long now = millis();

  if (now - last_calc >= 100) {  // Update speed every 100ms
    float distance_per_pulse = WHEEL_CIRCUMFERENCE / WHEEL_PULSES_PER_REV;
    float distance_traveled = wheel_pulses * distance_per_pulse;  // meters
    float time_interval = (now - last_calc) / 1000.0;             // seconds

    speed = (distance_traveled / time_interval) * 3.6;  // Convert m/s to km/h
    wheel_pulses = 0;
    last_calc = now;
  }
}

void update_gear() {
  // Read ADC and update moving average
  static int sample_index = 0;
  gear_adc_raw = analogRead(GEAR_ADC_PIN);
  gear_adc_history[sample_index] = gear_adc_raw;
  sample_index = (sample_index + 1) % ADC_SAMPLES;

  // Calculate moving average
  int sum = 0;
  for (int i = 0; i < ADC_SAMPLES; i++)
    sum += gear_adc_history[i];
  gear_adc_avg = sum / ADC_SAMPLES;

  // Map ADC value to gear (with hysteresis bands)
  // Full 3.3V range: 0.30V → 3.18V
  // Ranges: N (74-126), 1 (239-291), 2 (389-442), 3 (533-612),
  //         4 (682-796), 5 (829-967), 6 (978-1131)
  if (gear_adc_avg >= 74 && gear_adc_avg <= 126) {
    current_gear = 0;  // Neutral (1kΩ resistor, 0.30V)
  } else if (gear_adc_avg >= 239 && gear_adc_avg <= 291) {
    current_gear = 1;  // Gear 1 (3.3kΩ resistor, 0.78V)
  } else if (gear_adc_avg >= 389 && gear_adc_avg <= 442) {
    current_gear = 2;  // Gear 2 (6.8kΩ resistor, 1.26V)
  } else if (gear_adc_avg >= 533 && gear_adc_avg <= 612) {
    current_gear = 3;  // Gear 3 (12kΩ resistor, 1.74V)
  } else if (gear_adc_avg >= 682 && gear_adc_avg <= 796) {
    current_gear = 4;  // Gear 4 (22kΩ resistor, 2.22V)
  } else if (gear_adc_avg >= 829 && gear_adc_avg <= 967) {
    current_gear = 5;  // Gear 5 (47kΩ resistor, 2.70V)
  } else if (gear_adc_avg >= 978 && gear_adc_avg <= 1131) {
    current_gear = 6;  // Gear 6 (220kΩ resistor, 3.18V)
  }
  // else: maintain previous gear (between ranges = noise)
}

void update_brake() {
  // OR gate combines both brakes into a single signal
  // GPIO 22 reads the output of the OR gate
  // LOW = no braking, HIGH = either front or rear brake active
  brake_active = !digitalRead(BRAKE_PIN);  // Inverted (INPUT_PULLUP)
}

void update_odometer() {
  static float pulse_distance_accumulator = 0;
  float distance_per_pulse = WHEEL_CIRCUMFERENCE / WHEEL_PULSES_PER_REV;

  if (wheel_pulses > 0) {
    pulse_distance_accumulator += wheel_pulses * distance_per_pulse;
    odometer_total += wheel_pulses * distance_per_pulse;
    trip_a += wheel_pulses * distance_per_pulse;
    trip_b += wheel_pulses * distance_per_pulse;
    wheel_pulses = 0;

    static int save_counter = 0;
    save_counter += 1;
    if (save_counter >= 100) {
      prefs.putFloat("ODO_TOTAL", odometer_total);
      prefs.putFloat("TRIP_A", trip_a);
      prefs.putFloat("TRIP_B", trip_b);
      save_counter = 0;
    }
  }
}

void check_triple_press() {
  static unsigned long left_times[3] = {0, 0, 0};
  static unsigned long right_times[3] = {0, 0, 0};
  unsigned long now = millis();

  if (!digitalRead(LEFT_SWITCH_PIN)) {
    left_times[0] = left_times[1];
    left_times[1] = left_times[2];
    left_times[2] = now;
    if (left_times[2] - left_times[0] < 1000)
      hazard_active = true;
  }

  if (!digitalRead(RIGHT_SWITCH_PIN)) {
    right_times[0] = right_times[1];
    right_times[1] = right_times[2];
    right_times[2] = now;
    if (right_times[2] - right_times[0] < 1000)
      hazard_active = true;
  }
}

void update_hazard() { digitalWrite(HAZARD_EN, hazard_active ? HIGH : LOW); }

void update_blinker_logic() {
  if (hazard_active) {
    digitalWrite(LEFT_BLINKER_EN, HIGH);
    digitalWrite(RIGHT_BLINKER_EN, HIGH);
    return;
  }

  static unsigned long left_expiration_time = 0;
  static unsigned long right_expiration_time = 0;
  unsigned long now = millis();

  switch (CURRENT_MODE) {
  case DIRECT_MODE:
    // Simplest mode: left signal → left blinker, right signal → right blinker
    // Both can be on at the same time
    digitalWrite(LEFT_BLINKER_EN, left_signal ? HIGH : LOW);
    digitalWrite(RIGHT_BLINKER_EN, right_signal ? HIGH : LOW);
    break;

  case TIME_MODE: {
    // When switch pressed, set expiration time
    if (left_signal && left_expiration_time == 0)
      left_expiration_time = now + TIME_LIMIT;
    // Blinker stays on until expiration time, even after switch released
    bool left_active = (now < left_expiration_time);
    if (!left_active)
      left_expiration_time = 0;

    if (right_signal && right_expiration_time == 0)
      right_expiration_time = now + TIME_LIMIT;
    bool right_active = (now < right_expiration_time);
    if (!right_active)
      right_expiration_time = 0;

    digitalWrite(LEFT_BLINKER_EN, left_active ? HIGH : LOW);
    digitalWrite(RIGHT_BLINKER_EN, right_active ? HIGH : LOW);
    break;
  }
  case DISTANCE_MODE:
    digitalWrite(LEFT_BLINKER_EN,
                 (left_signal && left_distance < DISTANCE_LIMIT) ? HIGH : LOW);
    digitalWrite(RIGHT_BLINKER_EN,
                 (right_signal && right_distance < DISTANCE_LIMIT) ? HIGH
                                                                   : LOW);
    break;
  case SMART_MODE:
    digitalWrite(
        LEFT_BLINKER_EN,
        (left_signal && (!IMU_INSTALLED || abs(yaw_angle) < YAW_THRESHOLD))
            ? HIGH
            : LOW);
    digitalWrite(
        RIGHT_BLINKER_EN,
        (right_signal && (!IMU_INSTALLED || abs(yaw_angle) < YAW_THRESHOLD))
            ? HIGH
            : LOW);
    break;
  }
}

void detect_engine_running() {
  // Engine is considered running if RPM > 100
  engine_running = (rpm > 100.0);

  // Track when engine first starts
  if (engine_running && engine_start_time == 0) {
    engine_start_time = millis();
    Serial.println("Engine started - headlights will activate in 5 seconds");
  }

  // Reset timer when engine stops
  if (!engine_running) {
    engine_start_time = 0;
    low_beam = false;
  }
}

void update_headlights() {
  // Check if configured delay has passed since engine start
  if (engine_running && engine_start_time > 0) {
    unsigned long elapsed = millis() - engine_start_time;

    if (elapsed >= headlight_startup_delay) {
      // Delay has passed: activate low beam (unless overridden by high beam)
      low_beam = true;
    }
  }

  // Control outputs based on beam state
  if (high_beam) {
    // High beam: turn OFF low beam, turn ON high beam
    digitalWrite(LOW_BEAM_EN, LOW);
    digitalWrite(HIGH_BEAM_EN, HIGH);
  } else if (low_beam) {
    // Low beam: turn ON low beam, turn OFF high beam
    digitalWrite(LOW_BEAM_EN, HIGH);
    digitalWrite(HIGH_BEAM_EN, LOW);
  } else {
    // No beams: turn OFF both
    digitalWrite(LOW_BEAM_EN, LOW);
    digitalWrite(HIGH_BEAM_EN, LOW);
  }
}

void update_starter_logic() {
  if (digitalRead(STARTER_PIN) == LOW) {
    if (!STAND_SENSOR_INSTALLED || digitalRead(STAND_PIN) == HIGH) {
      digitalWrite(STARTER_PIN, HIGH);
    } else
      digitalWrite(STARTER_PIN, LOW);
  }
}

void update_shift_light() {
  // If fault detection is active, let it control the red LED
  if (fault_service != nullptr && fault_service->getFaultStatus() != FAULT_NONE) {
    // Fault active: red LED is controlled by fault detection service
    // Only control green and blue LEDs
    analogWrite(LED_G_PIN, 0);
    analogWrite(LED_B_PIN, 0);
    return;  // Skip normal shift light logic
  }

  // Normal shift light operation (no faults)
  if (rpm < MAX_TORQUE_RPM) {
    analogWrite(LED_G_PIN, 255);
    analogWrite(LED_B_PIN, 0);
    analogWrite(LED_R_PIN, 0);
  } else if (rpm < MAX_POWER_RPM) {
    analogWrite(LED_G_PIN, 0);
    analogWrite(LED_B_PIN, 255);
    analogWrite(LED_R_PIN, 0);
  } else {
    analogWrite(LED_R_PIN, 255);
    analogWrite(LED_G_PIN, 0);
    analogWrite(LED_B_PIN, 0);
  }
}

void send_outputs() {
  // Brake light control: OR gate output controls brake light
  digitalWrite(BRAKE_LIGHT_EN, brake_active ? HIGH : LOW);
}

void handle_elm327() {
  if (!elmClient || !elmClient.connected()) {
    elmClient = elmServer.available();
  }

  if (elmClient && elmClient.available()) {
    String cmd = elmClient.readStringUntil('\r');
    cmd.trim();
    cmd.toUpperCase();

    if (cmd == "ATZ") {
      elmClient.print("ELM327 v1.0\r>");
    } else if (cmd == "ATE0") {
      elm_echo = false;
      elmClient.print("OK\r>");
    } else if (cmd == "ATE1") {
      elm_echo = true;
      elmClient.print("OK\r>");
    } else if (cmd == "ATL0") {
      elmClient.print("OK\r>");
    } else if (cmd == "ATS0") {
      elm_spaces = false;
      elmClient.print("OK\r>");
    } else if (cmd == "ATS1") {
      elm_spaces = true;
      elmClient.print("OK\r>");
    } else if (cmd == "ATSP0") {
      elmClient.print("OK\r>");
    }

    // ===== OBD-II SERVICE 0x19: READ DTC (Diagnostic Trouble Codes) =====
    else if (cmd == "19") {
      // Service 0x19: Read DTC
      // Response format: 59 <num_dtc> <DTC1_HIGH> <DTC1_LOW> <DTC2_HIGH> <DTC2_LOW> ...
      // DTCs are 2-byte codes, max 4 DTCs per response

      uint16_t dtc_codes[2];
      uint8_t dtc_count = 0;
      if (fault_service != nullptr) {
        fault_service->getDTCCodes(dtc_codes, dtc_count);
      }

      // Build response: 59 (service + 0x40) + DTC count + DTC values
      if (dtc_count == 0) {
        // No DTCs
        elmClient.print("59 00\r>");
      } else {
        // Format: 59 <count> [<DTC_H> <DTC_L>] ...
        elmClient.printf("59 %02X", dtc_count);
        for (uint8_t i = 0; i < dtc_count; i++) {
          uint8_t dtc_h = (dtc_codes[i] >> 8) & 0xFF;
          uint8_t dtc_l = dtc_codes[i] & 0xFF;
          elmClient.printf(" %02X %02X", dtc_h, dtc_l);
        }
        elmClient.print("\r>");
      }
    }

    // ===== OBD-II SERVICE 0x14: CLEAR DTC =====
    else if (cmd == "14") {
      // Service 0x14: Clear DTC and stored values
      // Response: 54 (service + 0x40) - No additional data

      if (fault_service != nullptr) {
        // Clear all DTCs
        fault_service->clearFault(FAULT_BOTH);  // Clear both fall and crash
      }
      elmClient.print("54\r>");
    }

    // ===== STANDARD OBD-II MODE 01 (Show Current Data) =====
    else if (cmd == "010C") {
      int val = int(rpm * 4);
      int A = val / 256;
      int B = val % 256;
      elmClient.printf("41 0C %02X %02X\r>", A, B);
    } else if (cmd == "010D") {
      elmClient.printf("41 0D %02X\r>", int(speed));
    } else if (cmd == "011E") {
      elmClient.printf("41 1E %02X\r>", current_gear);
    } else if (cmd == "0121") {
      uint8_t val = 0;
      if (left_signal)
        val |= 0x01;
      if (right_signal)
        val |= 0x02;
      elmClient.printf("41 21 %02X\r>", val);
    } else if (cmd == "0131") {
      elmClient.printf("41 31 %04X\r>", (int)odometer_total);
    } else if (cmd == "0132") {
      elmClient.printf("41 32 %04X %04X\r>", (int)trip_a, (int)trip_b);
    }

    // ===== CUSTOM FAULT DETECTION PIDs (Mode 02 - Custom) =====
    else if (cmd == "0221") {
      // Fault Status (FAULT_NONE=0, FAULT_FALL=1, FAULT_CRASH=2, FAULT_BOTH=3)
      uint8_t status = (fault_service != nullptr) ? fault_service->getFaultStatus() : FAULT_NONE;
      elmClient.printf("62 21 %02X\r>", status);
    } else if (cmd == "0222") {
      // Roll Angle (degrees, 2 bytes signed)
      int16_t roll = (fault_service != nullptr) ? (int16_t)fault_service->getIMU()->getRollAngle() : 0;
      int A = (roll >> 8) & 0xFF;
      int B = roll & 0xFF;
      elmClient.printf("62 22 %02X %02X\r>", A, B);
    } else if (cmd == "0223") {
      // Acceleration (m/s², 1 byte, 0.1G resolution)
      float accel = (fault_service != nullptr) ? fault_service->getIMU()->getAccelX() : 0.0;
      uint8_t accel_byte = (uint8_t)((accel / 9.81) * 255.0);  // Convert to 0-1G range
      elmClient.printf("62 23 %02X\r>", accel_byte);
    } else if (cmd == "0224") {
      // Fault Timestamp (milliseconds, 4 bytes)
      uint32_t timestamp = (fault_service != nullptr) ? fault_service->getFaultTimestamp() : 0;
      int A = (timestamp >> 24) & 0xFF;
      int B = (timestamp >> 16) & 0xFF;
      int C = (timestamp >> 8) & 0xFF;
      int D = timestamp & 0xFF;
      elmClient.printf("62 24 %02X %02X %02X %02X\r>", A, B, C, D);
    } else if (cmd == "0225") {
      // Event Counts (Fall count, Crash count)
      Preferences prefs;
      prefs.begin("ECU", false);
      uint32_t fall_count = prefs.getULong("FALL_COUNT", 0);
      uint32_t crash_count = prefs.getULong("CRASH_COUNT", 0);
      prefs.end();
      uint8_t fall_byte = (fall_count > 255) ? 255 : (uint8_t)fall_count;
      uint8_t crash_byte = (crash_count > 255) ? 255 : (uint8_t)crash_count;
      elmClient.printf("62 25 %02X %02X\r>", fall_byte, crash_byte);
    }

    // ===== CUSTOM GPS TRACKING PIDs (Mode 02 - Custom) =====
    else if (cmd == "0170") {
      // GPS Latitude (degrees * 10000, 4 bytes signed)
      if (gps_service && gps_service->isFixed()) {
        int32_t lat = (int32_t)(gps_service->getLatitude() * 10000);
        int A = (lat >> 24) & 0xFF;
        int B = (lat >> 16) & 0xFF;
        int C = (lat >> 8) & 0xFF;
        int D = lat & 0xFF;
        elmClient.printf("62 70 %02X %02X %02X %02X\r>", A, B, C, D);
      } else {
        elmClient.print("62 70 00 00 00 00\r>");
      }
    } else if (cmd == "0171") {
      // GPS Longitude (degrees * 10000, 4 bytes signed)
      if (gps_service && gps_service->isFixed()) {
        int32_t lon = (int32_t)(gps_service->getLongitude() * 10000);
        int A = (lon >> 24) & 0xFF;
        int B = (lon >> 16) & 0xFF;
        int C = (lon >> 8) & 0xFF;
        int D = lon & 0xFF;
        elmClient.printf("62 71 %02X %02X %02X %02X\r>", A, B, C, D);
      } else {
        elmClient.print("62 71 00 00 00 00\r>");
      }
    } else if (cmd == "0172") {
      // GPS Altitude (meters, 2 bytes signed)
      if (gps_service && gps_service->isFixed()) {
        int16_t alt = (int16_t)gps_service->getAltitude();
        int A = (alt >> 8) & 0xFF;
        int B = alt & 0xFF;
        elmClient.printf("62 72 %02X %02X\r>", A, B);
      } else {
        elmClient.print("62 72 00 00\r>");
      }
    } else if (cmd == "0173") {
      // GPS Speed (km/h, 1 byte)
      if (gps_service && gps_service->isFixed()) {
        uint8_t spd = (uint8_t)gps_service->getGPSSpeed();
        elmClient.printf("62 73 %02X\r>", spd);
      } else {
        elmClient.print("62 73 00\r>");
      }
    } else if (cmd == "0174") {
      // GPS Heading (degrees * 10, 2 bytes unsigned)
      if (gps_service && gps_service->isFixed()) {
        uint16_t hdg = (uint16_t)(gps_service->getHeading() * 10);
        int A = (hdg >> 8) & 0xFF;
        int B = hdg & 0xFF;
        elmClient.printf("62 74 %02X %02X\r>", A, B);
      } else {
        elmClient.print("62 74 00 00\r>");
      }
    } else if (cmd == "0175") {
      // GPS Fix Quality (0=none, 1=2D, 2=3D, 3=DGPS, 4=RTK)
      if (gps_service) {
        uint8_t fix = gps_service->getFixQuality();
        elmClient.printf("62 75 %02X\r>", fix);
      } else {
        elmClient.print("62 75 00\r>");
      }
    } else if (cmd == "0176") {
      // GPS Satellite Count (1 byte)
      if (gps_service) {
        uint8_t sats = gps_service->getNumSatellites();
        elmClient.printf("62 76 %02X\r>", sats);
      } else {
        elmClient.print("62 76 00\r>");
      }
    } else if (cmd == "0177") {
      // GPS Track Buffer Status (track count, buffer size)
      if (gps_service) {
        uint16_t count = gps_service->getTrackCount();
        uint16_t size = gps_service->getTrackBufferSize();
        int A = (count >> 8) & 0xFF;
        int B = count & 0xFF;
        int C = (size >> 8) & 0xFF;
        int D = size & 0xFF;
        elmClient.printf("62 77 %02X %02X %02X %02X\r>", A, B, C, D);
      } else {
        elmClient.print("62 77 00 00 00 64\r>");  // 0x0064 = 100 (buffer size)
      }
    }

    else {
      elmClient.print("?\r>");
    }
  }
}

// ================= WEB SERVER HANDLERS =================
void handle_web_server() {
  webServer.handleClient();
}

void web_handle_root() {
  // Serve index.html
  File file = SPIFFS.open("/index.html", "r");
  if (!file) {
    webServer.send(404, "text/html", "<h1>404: index.html not found</h1><p>Upload files to SPIFFS</p>");
    return;
  }
  webServer.streamFile(file, "text/html");
  file.close();
}

void web_handle_api_command() {
  // Parse JSON POST request: {"key": "COMMAND_NAME", "value": 123}
  if (!webServer.hasArg("plain")) {
    webServer.send(400, "application/json", "{\"success\": false, \"error\": \"No body\"}");
    return;
  }

  String body = webServer.arg("plain");
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, body);

  if (error) {
    webServer.send(400, "application/json", "{\"success\": false, \"error\": \"Invalid JSON\"}");
    return;
  }

  String key = doc["key"];
  float value = doc["value"];

  // Handle commands (same as BLE)
  bool success = false;

  if (key == "WHEEL_CIRCUMFERENCE") {
    WHEEL_CIRCUMFERENCE = value;
    prefs.putFloat("WHEEL_CIRC", WHEEL_CIRCUMFERENCE);
    success = true;
  } else if (key == "TIME_LIMIT") {
    TIME_LIMIT = (unsigned long)value;
    prefs.putULong("TIME_LIMIT", TIME_LIMIT);
    success = true;
  } else if (key == "DISTANCE_LIMIT") {
    DISTANCE_LIMIT = value;
    prefs.putFloat("DIST_LIMIT", DISTANCE_LIMIT);
    success = true;
  } else if (key == "YAW_THRESHOLD") {
    YAW_THRESHOLD = value;
    success = true;
  } else if (key == "BLINKER_MODE") {
    int mode = (int)value;
    if (mode >= 0 && mode <= 3) {
      CURRENT_MODE = (blinker_mode)mode;
      success = true;
    }
  } else if (key == "TRIP_RESET_A") {
    trip_a = 0;
    prefs.putFloat("TRIP_A", trip_a);
    success = true;
  } else if (key == "TRIP_RESET_B") {
    trip_b = 0;
    prefs.putFloat("TRIP_B", trip_b);
    success = true;
  } else if (key == "CLEAR_FAULT") {
    if (fault_service != nullptr) {
      fault_service->clearFault((uint8_t)value);
      success = true;
    }
  } else if (key == "FALL_THRESHOLD") {
    if (fault_service != nullptr) {
      fault_service->setFallThreshold(value);
      success = true;
    }
  } else if (key == "CRASH_THRESHOLD") {
    if (fault_service != nullptr) {
      fault_service->setCrashThreshold(value);
      success = true;
    }
  } else if (key == "HEADLIGHT_DELAY") {
    if (value >= 0 && value <= 30) {
      headlight_startup_delay = (unsigned long)(value * 1000);
      prefs.putULong("HEADLIGHT_DELAY", headlight_startup_delay);
      if (light_service != nullptr) {
        light_service->setHeadlightStartupDelay(headlight_startup_delay);
      }
      success = true;
    }
  } else if (key == "NUM_CYLINDERS") {
    NUM_CYLINDERS = (int)value;
    prefs.putInt("NUM_CYLINDERS", NUM_CYLINDERS);
    success = true;
  } else if (key == "GPS_ENABLED") {
    if (gps_service != nullptr) {
      gps_enabled = (value > 0);
      gps_service->setEnabled(gps_enabled);
      prefs.putBool("GPS_ENABLED", gps_enabled);
      success = true;
    }
  }

  if (success) {
    webServer.send(200, "application/json", "{\"success\": true}");
  } else {
    webServer.send(400, "application/json", "{\"success\": false, \"error\": \"Unknown command\"}");
  }
}

void web_handle_api_config() {
  // Return current configuration as JSON
  JsonDocument doc;

  doc["fall_threshold"] = (fault_service != nullptr) ? fault_service->getFallThreshold() : 70.0;
  doc["crash_threshold"] = (fault_service != nullptr) ? fault_service->getCrashThreshold() : 0.8;
  doc["headlight_delay"] = headlight_startup_delay / 1000.0;
  doc["blinker_mode"] = CURRENT_MODE;
  doc["time_limit"] = TIME_LIMIT;
  doc["distance_limit"] = DISTANCE_LIMIT;
  doc["yaw_threshold"] = YAW_THRESHOLD;
  doc["wheel_circumference"] = WHEEL_CIRCUMFERENCE;
  doc["num_cylinders"] = NUM_CYLINDERS;

  String response;
  serializeJson(doc, response);
  webServer.send(200, "application/json", response);
}

void web_handle_api_sensors() {
  // Return current sensor readings as JSON
  JsonDocument doc;
  doc["speed"] = speed;
  doc["rpm"] = rpm;
  doc["roll"] = (IMU_INSTALLED && fault_service != nullptr) ? fault_service->getIMU()->getRollAngle() : 0.0;
  doc["accel"] = (IMU_INSTALLED && fault_service != nullptr) ? (fault_service->getIMU()->getAccelX() / 9.81) : 0.0;
  doc["faultStatus"] = (fault_service != nullptr) ? fault_service->getFaultStatus() : 0;
  doc["fallCount"] = prefs.getULong("FALL_COUNT", 0);
  doc["crashCount"] = prefs.getULong("CRASH_COUNT", 0);
  doc["odometer"] = odometer_total;
  doc["tripA"] = trip_a;
  doc["tripB"] = trip_b;
  doc["firmwareVersion"] = "v1.0";
  doc["wifiSignal"] = WiFi.softAPgetStationNum();
  doc["uptime"] = millis() / 1000;

  String response;
  serializeJson(doc, response);
  webServer.send(200, "application/json", response);
}

void web_send_sensor_update() {
  // Build sensor data JSON and broadcast to connected clients
  // For now, we'll store this for periodic polling
  // In a full implementation with WebSocket, this would push to all clients

  JsonDocument doc;
  doc["speed"] = speed;
  doc["rpm"] = rpm;
  doc["roll"] = (IMU_INSTALLED && fault_service != nullptr) ? fault_service->getIMU()->getRollAngle() : 0.0;
  doc["accel"] = (IMU_INSTALLED && fault_service != nullptr) ? (fault_service->getIMU()->getAccelX() / 9.81) : 0.0;
  doc["faultStatus"] = (fault_service != nullptr) ? fault_service->getFaultStatus() : 0;
  doc["fallCount"] = prefs.getULong("FALL_COUNT", 0);
  doc["crashCount"] = prefs.getULong("CRASH_COUNT", 0);
  doc["odometer"] = odometer_total;
  doc["tripA"] = trip_a;
  doc["tripB"] = trip_b;
  doc["firmwareVersion"] = "v1.0";
  doc["wifiSignal"] = WiFi.softAPgetStationNum();  // Number of connected clients
  doc["uptime"] = millis() / 1000;

  // Store JSON for polling clients (we can enhance this with WebSocket later)
  // For now, clients will poll /api/sensors
}

void save_settings_to_nvs() {
  prefs.putULong("TIME_LIMIT", TIME_LIMIT);
  prefs.putFloat("DIST_LIMIT", DISTANCE_LIMIT);
  prefs.putFloat("WHEEL_CIRC", WHEEL_CIRCUMFERENCE);
}

// ================= DEBUG HELPERS =================
void print_gear_calibration() {
  // Call this during testing to verify ADC ranges for each gear
  Serial.printf("Gear ADC Raw: %d, Avg: %d, Gear: %d\n", gear_adc_raw, gear_adc_avg,
                current_gear);
}
