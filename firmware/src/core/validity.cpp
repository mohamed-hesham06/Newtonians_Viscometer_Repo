// ============================================================================
// validity.cpp
//
// WHY EACH CHECK EXISTS (use this in the report, requirement 2.5):
//  - Torque window : too low -> sensor noise dominates; too high -> saturation.
//  - RPM range     : outside the calibrated speed range the model is unverified.
//  - Taylor number : above critical, Taylor vortices add extra torque, so the
//                    laminar Couette equation OVERESTIMATES viscosity.
//  - Sensor chi    : current and load cell disagree -> friction, bubble, loose mount.
//  - Temp drift    : viscosity changes with temperature; viscous heating or a warm
//                    room makes one reading meaningless.
// ============================================================================

#include "validity.h"
#include <math.h>

static constexpr float PI_F = 3.14159265f;

// Clamp the enum to a valid table index (a corrupted value can never read outside)
static uint8_t idx(Spindle s) {
  uint8_t i = static_cast<uint8_t>(s);
  return (i > 2) ? 2 : i;
}

// ---------------------------------------------------------------------------
float taylorNumber(float rpm, float kinematicCST, Spindle s) {
  if (rpm <= 0.0f || kinematicCST <= 0.0f || isnan(kinematicCST)) return NAN;

  const SpindleGeometry& g = geometryFor(s);
  const float Ri    = lengthMmToM(g.spindleRadiusMm);
  const float d     = lengthMmToM(g.beakerRadiusMm - g.spindleRadiusMm);  // gap [m]
  const float omega = rpmToRadps(rpm);                                    // [rad/s]
  const float nu    = kinematicCSTToM2ps(kinematicCST);                   // [m^2/s]

  return (omega * Ri * d / nu) * sqrtf(d / Ri);
}

// ---------------------------------------------------------------------------
float gapReynolds(float rpm, float kinematicCST, Spindle s) {
  if (rpm <= 0.0f || kinematicCST <= 0.0f || isnan(kinematicCST)) return NAN;

  const SpindleGeometry& g = geometryFor(s);
  const float Ri    = lengthMmToM(g.spindleRadiusMm);
  const float d     = lengthMmToM(g.beakerRadiusMm - g.spindleRadiusMm);
  const float omega = rpmToRadps(rpm);
  const float nu    = kinematicCSTToM2ps(kinematicCST);

  return omega * Ri * d / nu;
}

// ---------------------------------------------------------------------------
float maxRpmForTaylor(float kinematicCST, Spindle s) {
  if (kinematicCST <= 0.0f || isnan(kinematicCST)) return NAN;

  const SpindleGeometry& g = geometryFor(s);
  const float Ri = lengthMmToM(g.spindleRadiusMm);
  const float d  = lengthMmToM(g.beakerRadiusMm - g.spindleRadiusMm);
  const float nu = kinematicCSTToM2ps(kinematicCST);

  // Ta is proportional to omega, so solve Ta = TAYLOR_SAFETY * TAYLOR_CRITICAL for omega
  const float taLimit  = TAYLOR_SAFETY * TAYLOR_CRITICAL;
  const float omegaMax = taLimit * nu / (Ri * d * sqrtf(d / Ri));

  return omegaMax * 60.0f / (2.0f * PI_F);   // rad/s -> rpm
}

// ---------------------------------------------------------------------------
bool rpmSafeForSpindle(float rpm, Spindle s) {
  // Worst case = thinnest fluid this spindle is designed for
  const float rpmMax = maxRpmForTaylor(NU_MIN_CST[idx(s)], s);
  return !isnan(rpmMax) && rpm <= rpmMax;
}

// ---------------------------------------------------------------------------
Quality checkValidity(const Measurement& m) {
  const SpindleLimits& lim = SPINDLE_LIMITS[idx(m.spindle)];

  // 1. Results must exist (NAN means a guard in viscosity.cpp tripped)
  if (isnan(m.dynamicCP) || isnan(m.kinematicCST)) return Quality::OUT_OF_RANGE;

  // 2. Torque inside the usable window
  if (m.torqueFusedNmm < lim.torqueMinNmm || m.torqueFusedNmm > lim.torqueMaxNmm)
    return Quality::OUT_OF_RANGE;

  // 3. Speed inside the calibrated range
  if (m.rpm < lim.rpmMin || m.rpm > lim.rpmMax) return Quality::OUT_OF_RANGE;

  // 4. Flow regime
  //    a) design check: preset speed is safe for the thinnest fluid of this mode
  if (!rpmSafeForSpindle(m.rpm, m.spindle)) return Quality::TURBULENT;
  //    b) backup check with the measured viscosity (catches a wrong spindle)
  const float ta = taylorNumber(m.rpm, m.kinematicCST, m.spindle);
  if (isnan(ta) || ta > TAYLOR_SAFETY * TAYLOR_CRITICAL) return Quality::TURBULENT;

  // 5. Both torque sensors must be present and agree
  if (m.torqueSources < 2 || m.chi > CHI_MAX) return Quality::SENSOR_DISAGREE;

  // 6. Temperature must be steady during the run
  if (fabsf(m.tempEndC - m.tempStartC) > TEMP_DRIFT_MAX_C) return Quality::TEMP_DRIFT;

  return Quality::OK;
}