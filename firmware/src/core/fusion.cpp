// ============================================================================
// fusion.cpp
//
// WHY INVERSE-VARIANCE WEIGHTING (use in the report):
//  Torque is quasi-constant at steady state, so a Kalman filter adds complexity
//  without benefit. For two independent unbiased estimates the minimum-variance
//  linear combination weights each by 1/sigma^2. Because the sigmas depend on
//  torque (torque_model.cpp), the load cell dominates at low torque and the
//  current sensor gains weight at high torque, automatically.
//
// WHY chi MATTERS:
//  Fusion only helps when the errors are independent. If the two sensors differ
//  by more than their combined uncertainty (chi large), something is wrong
//  (bearing friction, loose mount, bubble, wrong spindle), and the fused value
//  must not be trusted. validity.cpp turns a large chi into SENSOR_DISAGREE.
// ============================================================================

#include "fusion.h"
#include <math.h>

// An estimate may be fused only if it is healthy and its numbers make sense
static bool usable(const TorqueEstimate& e) {
  return e.valid && isfinite(e.nmm) && isfinite(e.sigma) && e.sigma > 0.0f;
}

// Never let a sigma reach 0: it would give that sensor infinite weight
static float safeSigma(float sigma) {
  return (sigma < SIGMA_MIN_NMM) ? SIGMA_MIN_NMM : sigma;
}

// ---------------------------------------------------------------------------
FusedTorque fuse(const TorqueEstimate& a, const TorqueEstimate& b, float chiMax) {
  FusedTorque f{};
  const bool aOk = usable(a);
  const bool bOk = usable(b);

  if (aOk && bOk) {
    const float sa = safeSigma(a.sigma);
    const float sb = safeSigma(b.sigma);

    // Inverse-variance weights
    const float wa = 1.0f / (sa * sa);
    const float wb = 1.0f / (sb * sb);

    f.nmm   = (wa * a.nmm + wb * b.nmm) / (wa + wb);
    f.sigma = sqrtf(1.0f / (wa + wb));

    // Disagreement in units of the combined uncertainty
    f.chi        = fabsf(a.nmm - b.nmm) / sqrtf(sa * sa + sb * sb);
    f.consistent = f.chi < chiMax;
    f.sourcesUsed = 2;

  } else if (aOk || bOk) {
    // Only one healthy sensor: pass it through, but we cannot cross-check it
    const TorqueEstimate& s = aOk ? a : b;
    f.nmm        = s.nmm;
    f.sigma      = safeSigma(s.sigma);
    f.chi        = 0.0f;
    f.consistent = false;
    f.sourcesUsed = 1;

  } else {
    // No usable sensor: NAN (not 0) so nobody mistakes it for a real torque
    f.nmm        = NAN;
    f.sigma      = NAN;
    f.chi        = NAN;
    f.consistent = false;
    f.sourcesUsed = 0;
  }
  return f;
}