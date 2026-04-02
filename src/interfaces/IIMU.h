#ifndef I_IMU_H
#define I_IMU_H

/**
 * IMU Interface - Abstract motion sensor capability
 * Provides access to acceleration, gyro, and calculated angles
 * Abstracts BMI160 hardware from fault detection logic
 */
class IIMU {
public:
  virtual ~IIMU() = default;

  // ========== ANGLE CALCULATIONS ==========
  // Derived from accelerometer and gyro integration
  virtual float getRollAngle() const = 0;      // Left-right tilt (degrees)
  virtual float getPitchAngle() const = 0;     // Forward-backward tilt (degrees)
  virtual float getYawAngle() const = 0;       // Rotation around vertical (degrees)

  // ========== ACCELEROMETER ==========
  // Linear acceleration (m/s²)
  virtual float getAccelX() const = 0;         // Forward/backward
  virtual float getAccelY() const = 0;         // Left/right
  virtual float getAccelZ() const = 0;         // Up/down

  // ========== GYROSCOPE ==========
  // Angular velocity (degrees/second)
  virtual float getGyroX() const = 0;          // Roll rate
  virtual float getGyroY() const = 0;          // Pitch rate
  virtual float getGyroZ() const = 0;          // Yaw rate

  // ========== CONTROL ==========
  // Call this to read fresh data from hardware
  virtual void update() = 0;
};

#endif
