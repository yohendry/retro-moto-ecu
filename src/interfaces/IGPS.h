#ifndef I_GPS_H
#define I_GPS_H

/**
 * IGPS Interface - Abstract GPS Module Contract
 * Defines what any GPS module implementation should provide
 * Enables easy swapping between different GPS hardware
 */
class IGPS {
public:
  virtual ~IGPS() = default;

  // ========== POSITION DATA ==========
  /// Latitude in degrees (-90 to +90)
  virtual double getLatitude() const = 0;

  /// Longitude in degrees (-180 to +180)
  virtual double getLongitude() const = 0;

  /// Altitude above sea level in meters
  virtual float getAltitude() const = 0;

  // ========== MOVEMENT DATA ==========
  /// Speed from GPS in km/h
  virtual float getSpeed() const = 0;

  /// Direction of travel in degrees (0-360)
  virtual float getHeading() const = 0;

  // ========== FIX QUALITY ==========
  /// Fix quality: 0=no fix, 1=GPS 2D, 2=GPS 3D, 3=DGPS, 4=RTK Fixed
  virtual uint8_t getFixQuality() const = 0;

  /// Number of satellites in view
  virtual uint8_t getNumSatellites() const = 0;

  /// True if valid GPS fix (3D or better)
  virtual bool isFixed() const = 0;

  // ========== CONTROL ==========
  /// Read fresh data from GPS hardware
  /// Call once per cycle to update all values
  virtual void update() = 0;
};

#endif
