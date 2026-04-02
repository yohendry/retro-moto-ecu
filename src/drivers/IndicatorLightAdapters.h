#ifndef INDICATOR_LIGHT_ADAPTERS_H
#define INDICATOR_LIGHT_ADAPTERS_H

#include "../interfaces/ILight.h"

/**
 * IndicatorLightAdapters.h
 * Adapters for different motorcycle dashboard indicator light types
 *
 * Motorcycles have two common indicator light architectures:
 * 1. Ground Switch (Active LOW) - Most common in Japanese bikes
 * 2. 12V Switch (Active HIGH) - Less common, some European/modern bikes
 *
 * These adapters convert between the two types to support both architectures.
 */

/**
 * GroundSwitchIndicator
 * Wraps a MOSFETLight to control ground switch indicator lights (active LOW)
 *
 * Circuit behavior:
 * - GPIO LOW (0V) → MOSFET OFF → Light connected to +12V → LIGHT ON
 * - GPIO HIGH (3.3V) → MOSFET ON → Light pulled to GND → LIGHT OFF
 *
 * Logic is INVERTED:
 * - on() calls wrapped_light->off() (GPIO LOW)
 * - off() calls wrapped_light->on() (GPIO HIGH)
 *
 * Usage:
 *   MOSFETLight raw_light(GPIO_PIN);
 *   ILight* indicator = new GroundSwitchIndicator(&raw_light);
 *   indicator->on();  // Light turns on (GPIO goes LOW)
 */
class GroundSwitchIndicator : public ILight {
private:
  ILight* mosfet_light;

public:
  GroundSwitchIndicator(ILight* wrapped_light) : mosfet_light(wrapped_light) {}

  /**
   * Turn indicator on
   * For ground switch: GPIO LOW → MOSFET OFF → Light ON
   */
  void on() override {
    mosfet_light->off();  // INVERTED!
  }

  /**
   * Turn indicator off
   * For ground switch: GPIO HIGH → MOSFET ON → Light OFF
   */
  void off() override {
    mosfet_light->on();  // INVERTED!
  }

  /**
   * Set brightness with inverted logic
   * 0 = full on, 255 = full off (inverted scale)
   */
  void setBrightness(uint8_t pwm) override {
    // Invert the PWM value: 0→255, 255→0
    uint8_t inverted_pwm = 255 - pwm;
    mosfet_light->setBrightness(inverted_pwm);
  }

  void toggle() override {
    mosfet_light->toggle();  // Toggle logic is the same
  }

  bool isOn() const override {
    return !mosfet_light->isOn();  // INVERTED!
  }

  uint8_t getBrightness() const override {
    // Return inverted brightness
    return 255 - mosfet_light->getBrightness();
  }

  bool isPWMCapable() const override {
    return mosfet_light->isPWMCapable();
  }

  void update() override {
    mosfet_light->update();
  }
};

/**
 * TwelveVoltSwitchIndicator
 * Wraps a MOSFETLight for 12V switch indicator lights (active HIGH)
 *
 * Circuit behavior:
 * - GPIO LOW (0V) → MOSFET OFF → Light open circuit → LIGHT OFF
 * - GPIO HIGH (3.3V) → MOSFET ON → Light connected to +12V → LIGHT ON
 *
 * Logic is NORMAL (no inversion):
 * - on() calls wrapped_light->on() (GPIO HIGH)
 * - off() calls wrapped_light->off() (GPIO LOW)
 *
 * Usage:
 *   MOSFETLight raw_light(GPIO_PIN);
 *   ILight* indicator = new TwelveVoltSwitchIndicator(&raw_light);
 *   indicator->on();  // Light turns on (GPIO goes HIGH)
 */
class TwelveVoltSwitchIndicator : public ILight {
private:
  ILight* mosfet_light;

public:
  TwelveVoltSwitchIndicator(ILight* wrapped_light) : mosfet_light(wrapped_light) {}

  /**
   * Turn indicator on
   * For 12V switch: GPIO HIGH → MOSFET ON → Light ON
   */
  void on() override {
    mosfet_light->on();  // NORMAL (not inverted)
  }

  /**
   * Turn indicator off
   * For 12V switch: GPIO LOW → MOSFET OFF → Light OFF
   */
  void off() override {
    mosfet_light->off();  // NORMAL (not inverted)
  }

  /**
   * Set brightness with normal logic
   * 0 = off, 255 = full brightness
   */
  void setBrightness(uint8_t pwm) override {
    mosfet_light->setBrightness(pwm);  // NORMAL (no inversion)
  }

  void toggle() override {
    mosfet_light->toggle();
  }

  bool isOn() const override {
    return mosfet_light->isOn();  // NORMAL (not inverted)
  }

  uint8_t getBrightness() const override {
    return mosfet_light->getBrightness();  // NORMAL
  }

  bool isPWMCapable() const override {
    return mosfet_light->isPWMCapable();
  }

  void update() override {
    mosfet_light->update();
  }
};

#endif
