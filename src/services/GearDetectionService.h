#pragma once

#include <Arduino.h>

class GearDetectionService {
private:
  static const int ADC_SAMPLES = 3;
  static const int GEAR_ADC_PIN = 1;  // GPIO 1 (ADC1_CH0)

  uint16_t gear_adc_raw = 0;
  int gear_adc_history[ADC_SAMPLES] = {0, 0, 0};
  int gear_adc_avg = 0;
  int current_gear = 0;
  int sample_index = 0;

  // ADC detection ranges (with hysteresis bands)
  // Full 3.3V range: 0.30V → 3.18V
  struct GearRange {
    int adc_min;
    int adc_max;
    const char* name;
    float voltage;
  };

  const GearRange gear_ranges[7] = {
    {74, 126, "Neutral", 0.30},      // 1kΩ
    {239, 291, "Gear 1", 0.78},      // 3.3kΩ
    {389, 442, "Gear 2", 1.26},      // 6.8kΩ
    {533, 612, "Gear 3", 1.74},      // 12kΩ
    {485, 530, "Gear 4", 1.65},      // 10kΩ
    {649, 705, "Gear 5", 2.20},      // 20kΩ
    {978, 1131, "Gear 6", 3.18}      // 220kΩ
  };

public:
  GearDetectionService() {}

  void update() {
    // Read ADC and update moving average
    gear_adc_raw = analogRead(GEAR_ADC_PIN);
    gear_adc_history[sample_index] = gear_adc_raw;
    sample_index = (sample_index + 1) % ADC_SAMPLES;

    // Calculate moving average
    int sum = 0;
    for (int i = 0; i < ADC_SAMPLES; i++)
      sum += gear_adc_history[i];
    gear_adc_avg = sum / ADC_SAMPLES;

    // Map ADC value to gear (with hysteresis bands)
    detectGear();
  }

  int getCurrentGear() const {
    return current_gear;
  }

  uint16_t getRawADC() const {
    return gear_adc_raw;
  }

  int getAverageADC() const {
    return gear_adc_avg;
  }

  const char* getCurrentGearName() const {
    if (current_gear >= 0 && current_gear <= 6) {
      return gear_ranges[current_gear].name;
    }
    return "Unknown";
  }

  float getCurrentGearVoltage() const {
    if (current_gear >= 0 && current_gear <= 6) {
      return gear_ranges[current_gear].voltage;
    }
    return 0.0;
  }

private:
  void detectGear() {
    // Check each gear range in order
    for (int i = 0; i < 7; i++) {
      if (gear_adc_avg >= gear_ranges[i].adc_min &&
          gear_adc_avg <= gear_ranges[i].adc_max) {
        current_gear = i;
        return;
      }
    }
    // else: maintain previous gear (between ranges = noise filtering)
  }
};
