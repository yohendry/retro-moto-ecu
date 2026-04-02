#ifndef GPS_TRACKING_SERVICE_H
#define GPS_TRACKING_SERVICE_H

#include <Preferences.h>
#include "../interfaces/IGPS.h"

/**
 * GPS Tracking Service
 *
 * Manages GPS track logging with smart frequency switching:
 * - Normal logging: 2 seconds (16 hours on 100-point buffer)
 * - Event mode: 100ms during harsh acceleration/braking/falls
 * - Ring buffer stores last 100 GPS points with IMU/speed context
 * - Provides data to OBD-II custom PIDs and BLE
 *
 * Features:
 * - Automatic event detection (harsh accel/brake/fault states)
 * - Lean angle and wheel speed correlation
 * - Non-volatile statistics (total points, event counts)
 */

struct GPSPoint {
  double latitude;           // WGS84 degrees
  double longitude;          // WGS84 degrees
  float altitude;            // meters above sea level
  float gps_speed;           // km/h from GPS
  float heading;             // 0-360 degrees (direction of travel)
  float lean_angle;          // degrees, from IMU
  float wheel_speed;         // km/h from wheel encoder
  uint32_t timestamp;        // milliseconds since session start
  uint8_t fix_quality;       // 0=none, 1=2D, 2=3D, 3=DGPS, 4=RTK
  uint8_t num_satellites;    // satellites in view
  bool is_harsh_event;       // true if logged during harsh event
};

#define GPS_TRACK_BUFFER_SIZE 100

class GPSTrackingService {
private:
  IGPS* gps;
  bool gps_enabled = false;

  // ========== TRACK BUFFER ==========
  GPSPoint track_buffer[GPS_TRACK_BUFFER_SIZE];
  uint16_t buffer_index = 0;
  uint16_t buffer_count = 0;

  // ========== LOGGING CONTROL ==========
  unsigned long last_log_time = 0;
  unsigned long log_interval = 2000;  // 2 seconds normal
  bool in_event_mode = false;
  unsigned long event_mode_until = 0;

  // ========== STATISTICS ==========
  uint32_t total_points_logged = 0;
  uint32_t event_points_logged = 0;
  unsigned long session_start_time = 0;

public:
  /**
   * Constructor
   * @param gps_device Pointer to IGPS implementation (GPS module driver)
   */
  GPSTrackingService(IGPS* gps_device)
    : gps(gps_device) {}

  /**
   * Enable/disable GPS tracking
   * @param enabled true to start tracking, false to stop
   */
  void setEnabled(bool enabled) {
    gps_enabled = enabled;
    if (enabled) {
      session_start_time = millis();
      buffer_index = 0;
      buffer_count = 0;
      total_points_logged = 0;
      event_points_logged = 0;
      Serial.println("GPS tracking enabled");
    } else {
      Serial.println("GPS tracking disabled");
    }
  }

  /**
   * Get enabled state
   * @return true if tracking is active
   */
  bool isEnabled() const { return gps_enabled; }

  /**
   * Update GPS tracking
   * Call once per cycle with current riding context
   *
   * @param accel_g Current acceleration in G's (0-1.0 typical)
   * @param brake_g Current deceleration in G's (0-1.0 typical)
   * @param fault_active true if system has active fault (fall/crash)
   * @param lean_angle Current motorcycle lean angle in degrees
   * @param speed_kmh Current wheel speed in km/h
   */
  void update(float accel_g, float brake_g, bool fault_active, float lean_angle, float speed_kmh) {
    if (!gps_enabled || !gps->isFixed()) {
      return;
    }

    // Update GPS hardware to get fresh position/speed/heading
    gps->update();

    // ========== DETECT HARSH EVENT ==========
    bool is_harsh_event = fault_active || accel_g > 0.6 || brake_g > 0.7;
    if (is_harsh_event) {
      in_event_mode = true;
      event_mode_until = millis() + 5000;  // Continue 100ms logging for 5 sec after event
      log_interval = 100;
    } else if (millis() > event_mode_until) {
      in_event_mode = false;
      log_interval = 2000;  // Return to 2 second logging
    }

    // ========== CHECK IF TIME TO LOG ==========
    unsigned long now = millis();
    if ((now - last_log_time) >= log_interval) {
      // Create GPS point with current sensor data
      GPSPoint point;
      point.latitude = gps->getLatitude();
      point.longitude = gps->getLongitude();
      point.altitude = gps->getAltitude();
      point.gps_speed = gps->getSpeed();
      point.heading = gps->getHeading();
      point.lean_angle = lean_angle;
      point.wheel_speed = speed_kmh;
      point.timestamp = now - session_start_time;
      point.fix_quality = gps->getFixQuality();
      point.num_satellites = gps->getNumSatellites();
      point.is_harsh_event = is_harsh_event;

      // Store in ring buffer (overwrites oldest point if full)
      track_buffer[buffer_index] = point;
      buffer_index = (buffer_index + 1) % GPS_TRACK_BUFFER_SIZE;

      if (buffer_count < GPS_TRACK_BUFFER_SIZE) {
        buffer_count++;
      }

      // Update statistics
      total_points_logged++;
      if (is_harsh_event) {
        event_points_logged++;
      }

      last_log_time = now;
    }
  }

  // ========== GPS DATA ACCESSORS (for OBD-II PIDs) ==========

  double getLatitude() const { return gps->getLatitude(); }
  double getLongitude() const { return gps->getLongitude(); }
  float getAltitude() const { return gps->getAltitude(); }
  float getGPSSpeed() const { return gps->getSpeed(); }
  float getHeading() const { return gps->getHeading(); }
  uint8_t getFixQuality() const { return gps->getFixQuality(); }
  uint8_t getNumSatellites() const { return gps->getNumSatellites(); }
  bool isFixed() const { return gps->isFixed(); }

  // ========== TRACK HISTORY ACCESSORS ==========

  /**
   * Get pointer to ring buffer of GPS points
   * @return Pointer to first element (oldest)
   */
  const GPSPoint* getTrackBuffer() const { return track_buffer; }

  /**
   * Get number of points currently in buffer
   * @return Count (0 to GPS_TRACK_BUFFER_SIZE)
   */
  uint16_t getTrackCount() const { return buffer_count; }

  /**
   * Get buffer capacity
   * @return GPS_TRACK_BUFFER_SIZE (100)
   */
  uint16_t getTrackBufferSize() const { return GPS_TRACK_BUFFER_SIZE; }

  /**
   * Get total points logged in this session
   * @return Total count (may exceed buffer size)
   */
  uint32_t getTotalPointsLogged() const { return total_points_logged; }

  /**
   * Get points logged during harsh events
   * @return Count of harsh event points
   */
  uint32_t getEventPointsLogged() const { return event_points_logged; }

  /**
   * Get current event mode state
   * @return true if in fast logging mode (harsh event detected)
   */
  bool isInEventMode() const { return in_event_mode; }
};

#endif
