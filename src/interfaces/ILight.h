#ifndef I_LIGHT_H
#define I_LIGHT_H

/**
 * ILight Interface - Abstract Light Control Contract
 *
 * Defines what any light output should provide, independent of hardware
 * (GPIO direct, relay, MOSFET, H-bridge, etc.)
 *
 * Supports both on/off and PWM brightness control
 * Enables easy swapping between different driver implementations
 */
class ILight {
public:
  virtual ~ILight() = default;

  // ========== CONTROL METHODS ==========

  /**
   * Turn light fully on (100% brightness)
   */
  virtual void on() = 0;

  /**
   * Turn light fully off (0% brightness)
   */
  virtual void off() = 0;

  /**
   * Set brightness level via PWM
   * @param pwm 0-255 (0=off, 255=full brightness)
   */
  virtual void setBrightness(uint8_t pwm) = 0;

  /**
   * Toggle light state (on → off, off → on)
   */
  virtual void toggle() = 0;

  // ========== STATUS METHODS ==========

  /**
   * Check if light is currently on
   * @return true if brightness > 0
   */
  virtual bool isOn() const = 0;

  /**
   * Get current brightness level
   * @return 0-255 (0=off, 255=full brightness)
   */
  virtual uint8_t getBrightness() const = 0;

  /**
   * Check if this light supports PWM brightness
   * @return true if can do variable brightness
   */
  virtual bool isPWMCapable() const = 0;

  // ========== TIMING ==========

  /**
   * Update light state
   * Called once per main loop cycle to handle any timing logic
   * (e.g., blinker state transitions, fade animations, etc.)
   */
  virtual void update() = 0;
};

#endif
