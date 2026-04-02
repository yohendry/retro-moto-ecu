#pragma once

// ================= INPUT PINS =================
// Control switches
#define LEFT_SWITCH_PIN 19
#define RIGHT_SWITCH_PIN 18
#define HAZARD_SWITCH_PIN 17
#define HIGH_BEAM_SWITCH_PIN 16

// Brake and clutch
#define CLUTCH_PIN 21
#define BRAKE_PIN 22          // Single GPIO pin: OR gate combines front + rear brakes

// Sensors
#define STAND_PIN 11          // Kickstand sensor
#define GEAR_ADC_PIN 1        // ADC1_CH0 for gear position (resistor ladder)
#define WHEEL_SENSOR_PIN 20   // Wheel speed sensor
#define RPM_SENSOR_PIN 21     // RPM sensor (same as CLUTCH_PIN in comment, verify if intentional)

// IMU (I2C)
#define IMU_SDA 28
#define IMU_SCL 29

// ================= OUTPUT PINS =================
// Lighting control (MOSFET enable pins)
#define LEFT_BLINKER_EN 25
#define RIGHT_BLINKER_EN 26
#define HAZARD_EN 27
#define LOW_BEAM_EN 30        // Low beam (always on by default after 10sec delay)
#define HIGH_BEAM_EN 43       // High beam (overrides low beam when switch active)
#define BRAKE_LIGHT_EN 44
#define DRL_EN 2              // Daytime running lights

// Starter control
#define STARTER_PIN 4

// RGB Status LED
#define LED_R_PIN 13          // Red channel
#define LED_G_PIN 14          // Green channel
#define LED_B_PIN 12          // Blue channel
