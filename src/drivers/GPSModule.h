#ifndef GPS_MODULE_H
#define GPS_MODULE_H

#include <Wire.h>
#include "../interfaces/IGPS.h"

/**
 * GPSModule - I2C GPS Module Implementation
 *
 * Supports I2C GPS modules (Qwiic GPS NEO-M9N, u-blox ZED-F9P, etc.)
 * Communicates via I2C on GPIO 21/22 (Wire1 bus)
 *
 * Features:
 * - I2C communication on separate bus from IMU
 * - Moving average filtering for smooth speed values
 * - Fix quality tracking (0=no fix, 1=2D, 2=3D, 3=DGPS, 4=RTK)
 */
class GPSModule : public IGPS {
private:
  TwoWire* i2c_bus;              // Wire1 for GPIO 21/22
  uint8_t i2c_address;

  // ========== GPS DATA ==========
  double latitude = 0.0;         // -90 to +90 degrees
  double longitude = 0.0;        // -180 to +180 degrees
  float altitude = 0.0;          // meters above sea level
  float speed_kmh = 0.0;         // km/h from GPS
  float heading = 0.0;           // 0-360 degrees (direction of travel)
  uint8_t fix_quality = 0;       // 0=none, 1=2D, 2=3D, 3=DGPS, 4=RTK
  uint8_t num_satellites = 0;    // number of satellites in view
  bool is_fixed = false;         // true if valid 3D fix

  // ========== FILTERING ==========
  static const int SPEED_HISTORY_SIZE = 3;
  float speed_history[SPEED_HISTORY_SIZE] = {0, 0, 0};
  int speed_history_index = 0;

public:
  /**
   * Constructor
   * @param wire_bus Pointer to TwoWire bus (typically Wire1 for GPIO 21/22)
   * @param addr I2C address of GPS module (typical: 0x10 for Qwiic GPS)
   */
  GPSModule(TwoWire* wire_bus, uint8_t addr)
    : i2c_bus(wire_bus), i2c_address(addr) {}

  /**
   * Initialize GPS module
   * @return true if module detected on I2C bus
   */
  bool begin() {
    // Attempt to detect GPS module at configured I2C address
    i2c_bus->beginTransmission(i2c_address);
    uint8_t error = i2c_bus->endTransmission();

    if (error == 0) {
      Serial.printf("GPS module detected at I2C address 0x%02X\n", i2c_address);

      // TODO: Module-specific initialization
      // - Set update rate to 1Hz
      // - Enable NMEA RMC and GGA sentences
      // - Configure output format (varies by module)

      return true;
    } else {
      Serial.printf("GPS module NOT found at 0x%02X (error %d)\n", i2c_address, error);
      return false;
    }
  }

  /**
   * Read fresh data from GPS hardware
   * Parses I2C response and updates position/movement/fix data
   * Should be called once per cycle (~20ms)
   */
  void update() override {
    // Initiate I2C read from GPS module
    i2c_bus->beginTransmission(i2c_address);
    i2c_bus->write(0x00);  // Register address (varies by module - often 0x00)
    i2c_bus->endTransmission();

    // Request GPS data (typical GPS sentence is 30-50 bytes)
    i2c_bus->requestFrom(i2c_address, 50);

    if (i2c_bus->available() >= 30) {
      // TODO: Parse I2C response
      // Typical format depends on GPS module:
      // - Some modules send NMEA sentences via I2C
      // - Others provide binary format
      // - Protocol varies: NEO-M9N vs ZED-F9P vs others
      //
      // Common NMEA sentences to parse:
      // - $GPRMC: Recommended Minimum Navigation Information
      //   - Contains: lat, lon, speed, heading, fix status
      // - $GPGGA: Global Positioning System Fix Data
      //   - Contains: lat, lon, altitude, fix quality, num satellites

      // For now, maintain current values
      // Real implementation will parse I2C data here

      // Mark as fixed if we have satellite data
      is_fixed = (num_satellites > 3 && fix_quality > 0);
    }
  }

  // ========== IMPLEMENT IGPS INTERFACE ==========

  double getLatitude() const override {
    return latitude;
  }

  double getLongitude() const override {
    return longitude;
  }

  float getAltitude() const override {
    return altitude;
  }

  /**
   * Get filtered speed (3-sample moving average)
   * Reduces noise from GPS speed variations
   */
  float getSpeed() const override {
    float sum = 0;
    for (int i = 0; i < SPEED_HISTORY_SIZE; i++) {
      sum += speed_history[i];
    }
    return sum / SPEED_HISTORY_SIZE;
  }

  float getHeading() const override {
    return heading;
  }

  uint8_t getFixQuality() const override {
    return fix_quality;
  }

  uint8_t getNumSatellites() const override {
    return num_satellites;
  }

  bool isFixed() const override {
    return is_fixed;
  }

private:
  /**
   * Update speed history with new value (called by update())
   */
  void updateSpeedHistory(float new_speed) {
    speed_history[speed_history_index] = new_speed;
    speed_history_index = (speed_history_index + 1) % SPEED_HISTORY_SIZE;
  }
};

#endif
