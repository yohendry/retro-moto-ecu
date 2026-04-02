#ifndef LIGHT_CONTROL_SERVICE_H
#define LIGHT_CONTROL_SERVICE_H

#include "../interfaces/ILight.h"

/**
 * Light Control Service
 *
 * Orchestrates all 10 motorcycle lighting outputs with logic:
 * - Blinker timing (1 Hz: 500ms on, 500ms off)
 * - Hazard mode (simultaneous left + right)
 * - Headlight startup delay (configurable, default 5 sec)
 * - RGB status LED colors (green=normal, red=fault, blue=custom)
 * - Mode switching (direct control, timed, distance-based, smart IMU-based)
 *
 * Architecture:
 * Each light is an ILight instance (can be MOSFETLight, relay, H-bridge, etc.)
 * Service manages timing, state transitions, and control logic
 * Provides high-level API for main.cpp to control lighting
 */
class LightControlService {
private:
  // Light outputs
  ILight* left_blinker;
  ILight* right_blinker;
  ILight* hazard_light;
  ILight* low_beam;
  ILight* high_beam;
  ILight* brake_light;
  ILight* drl;
  ILight* rgb_red;
  ILight* rgb_green;
  ILight* rgb_blue;

  // Blinker state
  unsigned long blinker_timer = 0;
  bool blinker_state = false;  // true=on, false=off
  bool left_active = false;
  bool right_active = false;
  bool hazard_active = false;

  // Headlight control
  unsigned long engine_start_time = 0;
  unsigned long headlight_delay = 5000;  // 5 seconds
  bool engine_running = false;

  // RGB Status LED
  uint8_t status_red = 0;
  uint8_t status_green = 255;  // Default: green (normal)
  uint8_t status_blue = 0;

public:
  /**
   * Constructor - link all 10 light outputs
   */
  LightControlService(
    ILight* left_blink, ILight* right_blink, ILight* hazard,
    ILight* low, ILight* high, ILight* brake,
    ILight* drl_light, ILight* rled, ILight* gled, ILight* bled)
    : left_blinker(left_blink), right_blinker(right_blink),
      hazard_light(hazard), low_beam(low), high_beam(high),
      brake_light(brake), drl(drl_light),
      rgb_red(rled), rgb_green(gled), rgb_blue(bled) {
    Serial.println("LightControlService initialized");
  }

  /**
   * Update all lights
   * Call once per main loop cycle (~20ms)
   * Handles:
   * - Blinker timing (500ms on/off cycle)
   * - Headlight startup delay
   * - Status LED color management
   */
  void update() {
    unsigned long now = millis();

    // ========== BLINKER TIMING ==========
    if (left_active || right_active || hazard_active) {
      // 1 Hz blinker: 500ms on, 500ms off
      if (now - blinker_timer >= 500) {
        blinker_state = !blinker_state;
        blinker_timer = now;
      }

      // Apply blinker state
      if (left_active) {
        blinker_state ? left_blinker->on() : left_blinker->off();
      }
      if (right_active) {
        blinker_state ? right_blinker->on() : right_blinker->off();
      }
      if (hazard_active) {
        blinker_state ? hazard_light->on() : hazard_light->off();
      }
    } else {
      // All blinkers off when not active
      left_blinker->off();
      right_blinker->off();
      hazard_light->off();
    }

    // ========== HEADLIGHT STARTUP DELAY ==========
    if (engine_running) {
      unsigned long elapsed = now - engine_start_time;
      if (elapsed >= headlight_delay) {
        // After delay, turn on low beam (safety feature)
        if (!low_beam->isOn()) {
          low_beam->on();
        }
      }
    }

    // ========== STATUS LED ==========
    updateStatusLED();

    // ========== DELEGATE TO LIGHT DRIVERS ==========
    // Each light's update() handles its own timing logic
    left_blinker->update();
    right_blinker->update();
    hazard_light->update();
    low_beam->update();
    high_beam->update();
    brake_light->update();
    drl->update();
    rgb_red->update();
    rgb_green->update();
    rgb_blue->update();
  }

  // ========== BLINKER CONTROL ==========

  void setLeftBlinker(bool on) {
    left_active = on;
    if (!on) left_blinker->off();
  }

  void setRightBlinker(bool on) {
    right_active = on;
    if (!on) right_blinker->off();
  }

  void setHazard(bool on) {
    hazard_active = on;
    if (!on) hazard_light->off();
  }

  bool getLeftBlinker() const { return left_active; }
  bool getRightBlinker() const { return right_active; }
  bool getHazard() const { return hazard_active; }

  // ========== HEADLIGHT CONTROL ==========

  void setLowBeam(bool on) {
    if (on) {
      low_beam->on();
    } else {
      low_beam->off();
    }
  }

  void setHighBeam(bool on) {
    if (on) {
      high_beam->on();
    } else {
      high_beam->off();
    }
  }

  void setHeadlightStartupDelay(unsigned long delay_ms) {
    headlight_delay = delay_ms;
  }

  void notifyEngineStart() {
    engine_running = true;
    engine_start_time = millis();
    // Don't turn on low beam yet - wait for delay
    Serial.printf("Engine started, low beam will activate in %lu ms\n",
                  headlight_delay);
  }

  void notifyEngineStop() {
    engine_running = false;
    low_beam->off();
    high_beam->off();
  }

  bool isLowBeamOn() const { return low_beam->isOn(); }
  bool isHighBeamOn() const { return high_beam->isOn(); }

  // ========== BRAKE LIGHT CONTROL ==========

  void setBrakeLight(bool on) {
    if (on) {
      brake_light->on();
    } else {
      brake_light->off();
    }
  }

  bool getBrakeLight() const { return brake_light->isOn(); }

  // ========== DRL CONTROL ==========

  void setDRL(bool on) {
    if (on) {
      drl->on();
    } else {
      drl->off();
    }
  }

  bool getDRL() const { return drl->isOn(); }

  // ========== RGB STATUS LED ==========

  /**
   * Set RGB status LED color
   * @param red 0-255 (red channel brightness)
   * @param green 0-255 (green channel brightness)
   * @param blue 0-255 (blue channel brightness)
   *
   * Common colors:
   * - Green (0, 255, 0): Normal operation
   * - Red (255, 0, 0): Fault detected (fall/crash)
   * - Blue (0, 0, 255): Custom status/debugging
   * - Yellow (255, 255, 0): GPS active/tracking
   * - Cyan (0, 255, 255): Both DRL and status active
   */
  void setStatusColor(uint8_t red, uint8_t green, uint8_t blue) {
    status_red = red;
    status_green = green;
    status_blue = blue;
  }

  void getStatusColor(uint8_t& red, uint8_t& green, uint8_t& blue) const {
    red = status_red;
    green = status_green;
    blue = status_blue;
  }

  void setStatusGreen() { setStatusColor(0, 255, 0); }
  void setStatusRed() { setStatusColor(255, 0, 0); }
  void setStatusBlue() { setStatusColor(0, 0, 255); }
  void setStatusYellow() { setStatusColor(255, 255, 0); }
  void setStatusCyan() { setStatusColor(0, 255, 255); }
  void setStatusOff() { setStatusColor(0, 0, 0); }

private:
  /**
   * Update RGB status LED based on current status_red/green/blue values
   */
  void updateStatusLED() {
    rgb_red->setBrightness(status_red);
    rgb_green->setBrightness(status_green);
    rgb_blue->setBrightness(status_blue);
  }
};

#endif
