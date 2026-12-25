#include "calibration.h"
#include "config.h"

float calTorqueNm(float massKg, float pulleyRadiusM) {
  return massKg * GRAVITY * pulleyRadiusM;
}

// Least squares on mean-centred data: float has only about 7 digits, and the
// uncentred form (n*sxx - sx*sx) cancels badly with large HX711 readings.
bool fitLoadCell(const float* reading, const float* torqueNm, int n, LoadCellCal& out) {
  if (n < 2) return false;
  float mx = 0, my = 0;
  for (int i = 0; i < n; i++) { mx += reading[i]; my += torqueNm[i]; }
  mx /= n;
  my /= n;
  float sxx = 0, sxy = 0;
  for (int i = 0; i < n; i++) {
    float dx = reading[i] - mx;
    sxx += dx * dx;
    sxy += dx * (torqueNm[i] - my);
  }
  if (sxx == 0.0f) return false;
  out.k  = sxy / sxx;
  out.t0 = my - out.k * mx;
  return true;
}

float readingToTorque(const LoadCellCal& cal, float reading) {
  return cal.k * reading + cal.t0;
}

float frictionTorqueNm(const float* rpmTable, const float* torqueTable, int n, float rpm) {
  if (n <= 0) return 0.0f;
  if (rpm <= rpmTable[0])     return torqueTable[0];
  if (rpm >= rpmTable[n - 1]) return torqueTable[n - 1];
  for (int i = 1; i < n; i++) {
    if (rpm <= rpmTable[i]) {
      float f = (rpm - rpmTable[i - 1]) / (rpmTable[i] - rpmTable[i - 1]);
      return torqueTable[i - 1] + f * (torqueTable[i] - torqueTable[i - 1]);
    }
  }
  return torqueTable[n - 1];
}

float refCorrection(float muRefCP, float muMeasCP) {
  if (muMeasCP <= 0.0f) return 1.0f;
  return muRefCP / muMeasCP;
}