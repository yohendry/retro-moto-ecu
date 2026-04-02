#ifndef MOSFET_LIGHT_H
#define MOSFET_LIGHT_H

#include "../interfaces/ILight.h"

/**
 * MOSFETLight - N-Channel MOSFET Driver for 12V Loads
 *
 * Controls motorcycle lights via MOSFET gate drive circuit:
 *
 *  GPIO Output (3.3V)
 *      ↓
 *  [100Ω Gate Resistor] ← Protects GPIO
 *      ↓
 *  MOSFET Gate ← [10kΩ Pull-Down to GND]
 *      ↓
 *  N-Channel MOSFET (2N7000, IRF540, etc.)
 *      ↓
 *  12V Load (Light, Relay) ← [1N4007 Flyback Diode for inductive loads]
 *      ↓
 *  GND (Battery Negative)
 *
 * Features:
 * - Direct GPIO to MOSFET gate drive (no intermediate relay)
 * - Optional PWM brightness control for variable loads (blinkers, RGB)
 * - Startup initialization (gate pulled low, MOSFET OFF)
 * - Current limiting via 100Ω gate resistor protects ESP32
 * - Pull-down resistor ensures OFF state at startup
 */
class MOSFETLight : public ILight {
private:
  uint8_t gpio_pin;           // GPIO pin controlling MOSFET gate
  uint8_t current_pwm = 0;    // Current brightness level (0-255)
  bool is_pwm_capable;        // true if pin supports PWM (analog outputs)
  bool is_on_state = false;   // Current on/off state

public:
  /**
   * Constructor
   * @param pin GPIO pin connected to MOSFET gate (via 100Ω resistor)
   * @param pwm true if pin supports PWM (GPIO 2, 4, 12-14, 25-27, 30, 43-44 all support)
   */
  MOSFETLight(uint8_t pin, bool pwm = true)
    : gpio_pin(pin), is_pwm_capable(pwm) {
    // Configure GPIO as output
    pinMode(gpio_pin, OUTPUT);

    // Ensure MOSFET is OFF at startup
    // (10kΩ pull-down at gate holds it low, but we explicitly set it)
    digitalWrite(gpio_pin, LOW);
    current_pwm = 0;
    is_on_state = false;

    Serial.printf("MOSFETLight initialized on GPIO %d (PWM: %s)\n",
                  gpio_pin, is_pwm_capable ? "yes" : "no");
  }

  /**
   * Turn light fully on (set to 255)
   */
  void on() override {
    setBrightness(255);
  }

  /**
   * Turn light fully off (set to 0)
   */
  void off() override {
    setBrightness(0);
  }

  /**
   * Set brightness via PWM (0-255)
   *
   * - PWM=0: MOSFET OFF, gate LOW, load disconnected
   * - PWM=127: MOSFET ~50% ON (blinkers can dim)
   * - PWM=255: MOSFET fully ON, gate HIGH, load at full 12V
   *
   * @param pwm 0-255 brightness level
   */
  void setBrightness(uint8_t pwm) override {
    current_pwm = pwm;
    is_on_state = (pwm > 0);

    if (is_pwm_capable) {
      // Use PWM for brightness control (smooth transitions)
      analogWrite(gpio_pin, pwm);
    } else {
      // Digital only: threshold at 127 (ON if > 127, OFF if <= 127)
      digitalWrite(gpio_pin, pwm > 127 ? HIGH : LOW);
    }
  }

  /**
   * Toggle light between on and off
   */
  void toggle() override {
    if (is_on_state) {
      off();
    } else {
      on();
    }
  }

  /**
   * Check if light is currently on
   * @return true if brightness > 0
   */
  bool isOn() const override {
    return is_on_state;
  }

  /**
   * Get current brightness
   * @return 0-255 (0=off, 255=full)
   */
  uint8_t getBrightness() const override {
    return current_pwm;
  }

  /**
   * Check if PWM-capable
   * @return true if this GPIO supports variable brightness
   */
  bool isPWMCapable() const override {
    return is_pwm_capable;
  }

  /**
   * Update light state
   * Called each main loop cycle
   * Currently a no-op (immediate GPIO response)
   * Future: could support fade animations, scheduled timing, etc.
   */
  void update() override {
    // MOSFET response is instantaneous, no timing logic needed here
    // Could add fade-in/fade-out animation logic here if needed
  }

  /**
   * Get GPIO pin number (for debugging)
   * @return GPIO pin assigned to this light
   */
  uint8_t getGPIOPin() const {
    return gpio_pin;
  }
};

#endif
