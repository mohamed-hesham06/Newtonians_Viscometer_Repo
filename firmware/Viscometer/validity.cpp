#include "validity.h"
#include "config.h"
#include "viscosity.h"
#include <math.h>

float reynoldsNumber(float rpm, const Spindle& s, float kinematicCSt) {
  if (!(kinematicCSt > 0.0f)) return NAN;
  float nu = kinematicCSt * 1.0e-6f;                  // cSt -> m^2/s
  float d  = s.r2_m - s.r1_m;
  return rpmToOmega(rpm) * s.r1_m * d / nu;
}

float taylorNumber(float rpm, const Spindle& s, float kinematicCSt) {
  float d = s.r2_m - s.r1_m;
  return reynoldsNumber(rpm, s, kinematicCSt) * sqrtf(d / s.r1_m);
}

bool rpmInWindow(float rpm, const Spindle& s) {
  float lo = s.minRpm * (1.0f - RPM_TOL_FRACTION);
  float hi = s.maxRpm * (1.0f + RPM_TOL_FRACTION);
  if (hi > MOTOR_MAX_RPM) hi = MOTOR_MAX_RPM;
  return rpm >= lo && rpm <= hi;
}

bool vortexRisk(float rpm, const Spindle& s, float kinematicCSt) {
  return taylorNumber(rpm, s, kinematicCSt) > VORTEX_FRACTION * s.taCrit;
}

bool tempDriftOk(float tempStartC, float tempEndC, const Spindle& s) {
  return fabsf(tempEndC - tempStartC) <= s.maxDriftC;
}

bool linearityOk(float torque1Nm, float rpm1, float torque2Nm, float rpm2) {
  if (rpm1 <= 0.0f || rpm2 <= 0.0f) return false;
  float r1 = torque1Nm / rpm1;
  float r2 = torque2Nm / rpm2;
  if (r1 <= 0.0f) return false;
  return fabsf(r2 - r1) / r1 <= LINEARITY_TOL;
}

Quality assessMeasurement(const Measurement& m) {
  const Spindle& s = FIXED_SPINDLE;
  if (!rpmInWindow(m.rpm, s))                        return Quality::OUT_OF_RANGE;
  if (!(m.netMa >= MIN_NET_CURRENT_MA))              return Quality::LOW_SIGNAL;
  if (vortexRisk(m.rpm, s, m.kinematicCST))          return Quality::TURBULENT;
  if (!tempDriftOk(m.tempStartC, m.tempEndC, s))     return Quality::UNSTABLE;
  return Quality::OK;
}
