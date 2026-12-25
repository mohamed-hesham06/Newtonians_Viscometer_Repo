#pragma once
#include <stdint.h>
#include "config.h"

// Statistics of one run of readings: outlier removal, histogram, mode.
struct Distribution {
  float   mean;              // mean of the kept readings
  float   sigma;             // sample standard deviation of the kept readings
  float   mode;              // most common value (histogram peak, parabola-refined)
  float   lo, binWidth;      // histogram covers lo .. lo + HIST_BINS * binWidth
  uint8_t hist[HIST_BINS];
  uint8_t kept;
};

// Readings are stored as int16 to save RAM (see READING_LSB_MA)
int16_t encodeReading(float mA);
inline float decodeReading(int16_t r) { return r * READING_LSB_MA; }

void  analyze(const int16_t* x, uint8_t n, Distribution& out);
// Count a normal curve with this mean and sigma would put in bin i
float normalExpected(const Distribution& d, uint8_t i);
