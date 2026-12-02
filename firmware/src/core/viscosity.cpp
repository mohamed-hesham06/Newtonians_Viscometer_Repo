// ============================================================================
// viscosity.cpp
//
// THEORY (concentric cylinders, inner cylinder rotating, outer fixed, laminar flow):
//
//   T = 4 * pi * mu * L * omega * Ri^2 * Ro^2 / (Ro^2 - Ri^2)      (Margules equation)
//
// Solving for viscosity:
//
//   mu = T * (1/Ri^2 - 1/Ro^2) / (4 * pi * L * omega)
//      = G * T / omega          where G = (1/Ri^2 - 1/Ro^2) / (4 * pi * L)
//
// Real devices deviate from this (fluid under the spindle, meniscus, gap tolerance),
// so each spindle has a calibration constant K found with a reference fluid:
//
//   mu_measured = K * G * T / omega
//
// Symbols: T = torque [N*m], omega = angular speed [rad/s], L = immersed length [m],
//          Ri = spindle radius [m], Ro = beaker radius [m], mu = dynamic viscosity [Pa*s]
// ============================================================================

#include "viscosity.h"
#include <math.h>

// ----- Unit conversion constants --------------------------------------------
static constexpr float PI_F         = 3.14159265f;
static constexpr float MM_TO_M      = 1.0e-3f;                  // mm   -> m
static constexpr float NMM_TO_NM    = 1.0e-3f;                  // N*mm -> N*m
static constexpr float PAS_TO_CP    = 1000.0f;                  // Pa*s -> cP
static constexpr float RPM_TO_RADPS = 2.0f * PI_F / 60.0f;      // rpm  -> rad/s
static constexpr float G_TO_KG      = 1.0e-3f;   // g    -> kg
static constexpr float ML_TO_M3     = 1.0e-6f;   // mL   -> m^3
static constexpr float GCC_TO_KGM3  = 1000.0f;   // g/cc -> kg/m^3
static constexpr float CP_TO_PAS    = 1.0e-3f;   // cP   -> Pa*s
static constexpr float CST_TO_M2PS  = 1.0e-6f;   // cSt  -> m^2/s

// ---------------------------------------------------------------------------
const SpindleGeometry& geometryFor(Spindle s) {
  // Clamp so a corrupted value can never index outside the table
  uint8_t i = static_cast<uint8_t>(s);
  if (i > 2) i = 2;
  return SPINDLES[i];
}

// ---------------------------------------------------------------------------
float computeDensity(float massG, float fillVolumeMl) {
  // Guard: zero/negative volume or negative mass cannot give a real density
  if (fillVolumeMl <= 0.0f || massG < 0.0f) return NAN;

  // 1 mL = 1 cc, so g/mL = g/cc directly
  return massG / fillVolumeMl;
}

// ---------------------------------------------------------------------------
float theoreticalGeometryFactor(Spindle s) {
  const SpindleGeometry& g = geometryFor(s);

  // Convert geometry from mm to m so everything stays in SI
  const float Ri = g.spindleRadiusMm  * MM_TO_M;
  const float Ro = g.beakerRadiusMm   * MM_TO_M;
  const float L  = g.immersedLengthMm * MM_TO_M;

  // G = (1/Ri^2 - 1/Ro^2) / (4*pi*L)
  return (1.0f / (Ri * Ri) - 1.0f / (Ro * Ro)) / (4.0f * PI_F * L);
}

// ---------------------------------------------------------------------------
float computeDynamicCP(float torqueNmm, float rpm, Spindle s) {
  // Guard: no rotation or no torque -> viscosity undefined (avoids divide by zero)
  if (torqueNmm <= 0.0f || rpm <= 0.0f) return NAN;

  // Convert measured values to SI
  const float torqueNm = torqueNmm * NMM_TO_NM;   // N*mm -> N*m
  const float omega    = rpm * RPM_TO_RADPS;      // rpm  -> rad/s

  // mu [Pa*s] = K * G * T / omega   (K and geometry of the chosen spindle)
  const float muPas = geometryFor(s).kCal * theoreticalGeometryFactor(s) * torqueNm / omega;

  // Pa*s -> cP for the display
  return muPas * PAS_TO_CP;
}

// ---------------------------------------------------------------------------
float computeKinematicCST(float dynamicCP, float densityGcc) {
  // Guard: NAN input or non-physical density
  if (isnan(dynamicCP) || densityGcc <= 0.0f) return NAN;

  // nu = mu / rho. With mu in cP and rho in g/cc the result is directly in cSt
  return dynamicCP / densityGcc;
}

// ---------------------------------------------------------------------------
float viscosityUncertaintyCP(float muCP, float torqueNmm, float sigmaTorqueNmm,
                             float rpm, float sigmaRpm, Spindle s) {
  // Guard: need valid viscosity and non-zero torque/speed to form relative errors
  if (isnan(muCP) || torqueNmm <= 0.0f || rpm <= 0.0f) return NAN;

  // Relative (fractional) uncertainty of each input
  const float relT = sigmaTorqueNmm / torqueNmm;      // torque, from sensor fusion
  const float relW = sigmaRpm / rpm;                  // speed
  const float relK = geometryFor(s).kRelUncertainty;  // calibration constant of this spindle

  // Product/quotient rule: relative errors add in quadrature
  const float relMu = sqrtf(relT * relT + relW * relW + relK * relK);

  // Convert back to an absolute uncertainty in cP
  return muCP * relMu;
}
// ---------------------------------------------------------------------------
// SI converters (pure unit conversions, no validity checks)
// ---------------------------------------------------------------------------
float massGToKg(float massG)                  { return massG * G_TO_KG; }
float volumeMlToM3(float volumeMl)            { return volumeMl * ML_TO_M3; }
float densityGccToKgm3(float densityGcc)      { return densityGcc * GCC_TO_KGM3; }
float torqueNmmToNm(float torqueNmm)          { return torqueNmm * NMM_TO_NM; }
float rpmToRadps(float rpm)                   { return rpm * RPM_TO_RADPS; }
float lengthMmToM(float lengthMm)             { return lengthMm * MM_TO_M; }
float dynamicCPToPas(float dynamicCP)         { return dynamicCP * CP_TO_PAS; }
float kinematicCSTToM2ps(float kinematicCST)  { return kinematicCST * CST_TO_M2PS; }