#include "distribution.h"
#include <math.h>

namespace {
// Mean and sample sigma of the values within 'limit' of 'centre'
uint8_t stats(const int16_t* x, uint8_t n, float centre, float limit, float& mean, float& sigma) {
  float sum = 0.0f;
  uint8_t k = 0;
  for (uint8_t i = 0; i < n; i++)
    if (fabs(decodeReading(x[i]) - centre) <= limit) { sum += decodeReading(x[i]); k++; }
  mean = k ? sum / k : NAN;
  float ss = 0.0f;
  for (uint8_t i = 0; i < n; i++)
    if (fabs(decodeReading(x[i]) - centre) <= limit) {
      float e = decodeReading(x[i]) - mean;
      ss += e * e;
    }
  sigma = (k > 1) ? sqrt(ss / (k - 1)) : 0.0f;
  return k;
}
}  // namespace

int16_t encodeReading(float mA) {
  float v = mA / READING_LSB_MA;
  if (v >  32767.0f) v =  32767.0f;
  if (v < -32767.0f) v = -32767.0f;
  return (int16_t)(v >= 0.0f ? v + 0.5f : v - 0.5f);
}

void analyze(const int16_t* x, uint8_t n, Distribution& d) {
  for (uint8_t i = 0; i < HIST_BINS; i++) d.hist[i] = 0;
  float m, s;
  stats(x, n, 0.0f, 1.0e30f, m, s);                        // all readings
  float limit = (s > 0.0f) ? OUTLIER_SIGMA * s : 1.0e30f;
  float centre = m;
  d.kept = stats(x, n, centre, limit, d.mean, d.sigma);    // without outliers
  d.mode = d.mean;
  d.lo = d.mean;
  d.binWidth = 0.0f;
  if (!(d.sigma > 0.0f)) { d.hist[HIST_BINS / 2] = d.kept; return; }

  d.lo       = d.mean - OUTLIER_SIGMA * d.sigma;
  d.binWidth = 2.0f * OUTLIER_SIGMA * d.sigma / HIST_BINS;
  for (uint8_t i = 0; i < n; i++) {
    float v = decodeReading(x[i]);
    if (fabs(v - centre) > limit) continue;
    int b = (int)((v - d.lo) / d.binWidth);
    if (b < 0) b = 0;
    if (b >= HIST_BINS) b = HIST_BINS - 1;
    d.hist[b]++;
  }

  // Tallest bin; a tie goes to the bin closest to the middle (the mean)
  uint8_t peak = 0;
  for (uint8_t i = 1; i < HIST_BINS; i++) {
    bool closer = abs(2 * i - (HIST_BINS - 1)) < abs(2 * peak - (HIST_BINS - 1));
    if (d.hist[i] > d.hist[peak] || (d.hist[i] == d.hist[peak] && closer)) peak = i;
  }
  float left  = (peak > 0)             ? d.hist[peak - 1] : 0;
  float right = (peak < HIST_BINS - 1) ? d.hist[peak + 1] : 0;
  float den   = left - 2.0f * d.hist[peak] + right;
  float shift = (den < 0.0f) ? 0.5f * (left - right) / den : 0.0f;
  d.mode = d.lo + (peak + 0.5f + shift) * d.binWidth;
}

float normalExpected(const Distribution& d, uint8_t i) {
  if (!(d.sigma > 0.0f)) return 0.0f;
  float z = (d.lo + (i + 0.5f) * d.binWidth - d.mean) / d.sigma;
  return d.kept * d.binWidth / (d.sigma * 2.5066283f) * exp(-0.5f * z * z);
}
