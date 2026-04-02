#ifndef BMI160_MOTION_H
#define BMI160_MOTION_H

#include <BMI160Gen.h>
#include "../interfaces/IIMU.h"

/**
 * BMI160Motion - Concrete IMU implementation
 * Wraps BMI160 library and exposes motion data via IIMU interface
 *
 * Features:
 * - Extracts acceleration and gyro from getMotion6()
 * - Calculates roll/pitch from accelerometer data
 * - Maintains yaw angle from gyro integration
 * - Moving average filtering for stability
 */
class BMI160Motion : public IIMU {
private:
  BMI160 imu;

  // ========== RAW SENSOR DATA ==========
  float accel_x = 0.0, accel_y = 0.0, accel_z = 0.0;  // m/s²
  float gyro_x = 0.0, gyro_y = 0.0, gyro_z = 0.0;     // deg/s
  float prev_accel_x = 0.0;                            // For crash detection

  // ========== CALCULATED ANGLES ==========
  float roll_angle = 0.0;                             // Left-right tilt (deg)
  float pitch_angle = 0.0;                            // Forward-backward tilt (deg)
  float yaw_angle = 0.0;                              // Rotation (deg)

  // ========== FILTERING ==========
  static const int ACCEL_HISTORY_SIZE = 3;
  float accel_x_history[ACCEL_HISTORY_SIZE] = {0};
  float accel_y_history[ACCEL_HISTORY_SIZE] = {0};
  float accel_z_history[ACCEL_HISTORY_SIZE] = {0};
  int history_index = 0;

  // ========== CALIBRATION ==========
  static constexpr float G = 9.81f;                    // Gravity (m/s²)
  static constexpr float IMU_DEG_TO_RAD = 0.0174533f;
  static constexpr float IMU_RAD_TO_DEG = 57.2958f;

public:
  /**
   * Constructor
   * Wire (I2C) must be initialized before creating this object
   */
  BMI160Motion() {}

  /**
   * Initialize IMU hardware
   * @return true if initialization successful
   */
  bool begin() {
    if (!imu.begin())
      return false;
    return true;
  }

  /**
   * Read fresh data from BMI160
   * Extracts accel/gyro, applies filtering, calculates angles
   * Call this once per cycle (typically every 20ms)
   */
  void update() override {
    // Read raw motion data (accel + gyro)
    imu.getMotion6(&accel_x, &accel_y, &accel_z, &gyro_x, &gyro_y, &gyro_z);

    // Update moving average filters
    update_filters();

    // Calculate roll and pitch from accelerometer (gravity vector)
    calculate_angles();

    // Integrate gyro yaw (simple accumulation)
    yaw_angle += gyro_z * 0.02;  // Assume 50Hz update (20ms)
    if (yaw_angle > 360.0) yaw_angle -= 360.0;
    if (yaw_angle < 0.0) yaw_angle += 360.0;
  }

  // ========== PUBLIC ACCESSORS ==========

  float getRollAngle() const override {
    return roll_angle;
  }

  float getPitchAngle() const override {
    return pitch_angle;
  }

  float getYawAngle() const override {
    return yaw_angle;
  }

  float getAccelX() const override {
    return accel_x;
  }

  float getAccelY() const override {
    return accel_y;
  }

  float getAccelZ() const override {
    return accel_z;
  }

  float getGyroX() const override {
    return gyro_x;
  }

  float getGyroY() const override {
    return gyro_y;
  }

  float getGyroZ() const override {
    return gyro_z;
  }

private:
  /**
   * Apply 3-sample moving average filter to acceleration data
   */
  void update_filters() {
    // Store current values in history
    accel_x_history[history_index] = accel_x;
    accel_y_history[history_index] = accel_y;
    accel_z_history[history_index] = accel_z;
    prev_accel_x = accel_x;  // Save for crash detection

    history_index = (history_index + 1) % ACCEL_HISTORY_SIZE;

    // Calculate moving averages
    float sum_x = 0, sum_y = 0, sum_z = 0;
    for (int i = 0; i < ACCEL_HISTORY_SIZE; i++) {
      sum_x += accel_x_history[i];
      sum_y += accel_y_history[i];
      sum_z += accel_z_history[i];
    }

    accel_x = sum_x / ACCEL_HISTORY_SIZE;
    accel_y = sum_y / ACCEL_HISTORY_SIZE;
    accel_z = sum_z / ACCEL_HISTORY_SIZE;
  }

  /**
   * Calculate roll and pitch from accelerometer data
   * Using standard formulas from gravity vector
   *
   * Roll:  angle between Y-Z plane and gravity
   * Pitch: angle between X-Z plane and gravity
   */
  void calculate_angles() {
    // Roll: atan2(accel_y, accel_z)
    // Motorcycle tilts right = positive roll
    roll_angle = atan2(accel_y, accel_z) * IMU_RAD_TO_DEG;

    // Pitch: atan2(-accel_x, sqrt(accel_y² + accel_z²))
    // Forward acceleration = negative pitch
    float yz_magnitude = sqrt(accel_y * accel_y + accel_z * accel_z);
    pitch_angle = atan2(-accel_x, yz_magnitude) * IMU_RAD_TO_DEG;
  }
};

#endif
