#pragma once
// ALL tunable numbers live here. No magic numbers inside functions.

// ---- Pins (fill in) ----
// #define PIN_HX711_DT   0
// #define PIN_HX711_SCK  0
// #define PIN_DS18B20    0

// ---- Measurement ----
constexpr int   REVS_TO_AVERAGE   = 3;
constexpr float CHI_MAX           = 3.0f;      // sensor disagreement threshold
constexpr unsigned long STABLE_TIMEOUT_MS = 60000;

// ---- Torque model (from calibration) ----
// constexpr float KT_NMM_PER_A = 0;
// I0(rpm) friction table, sigma coefficients, etc.

// ---- Fluid presets: speed per fluid type ----
// water, glycerin, oil

// ===== Spindle geometries (all PLACEHOLDERS until the mechanical team decides) =====
// L: low viscosity fluids (water, alcohol)
constexpr float SPINDLE_RADIUS_L  = 10.0f;  // Ri [mm]
constexpr float BEAKER_RADIUS_L   = 25.0f;  // Ro [mm]
constexpr float IMMERSED_LENGTH_L = 50.0f;  // L  [mm]
// M: medium viscosity fluids (oil)
constexpr float SPINDLE_RADIUS_M  = 10.0f;
constexpr float BEAKER_RADIUS_M   = 25.0f;
constexpr float IMMERSED_LENGTH_M = 50.0f;
// H: high viscosity fluids (glycerin, honey)
constexpr float SPINDLE_RADIUS_H  = 10.0f;
constexpr float BEAKER_RADIUS_H   = 25.0f;
constexpr float IMMERSED_LENGTH_H = 50.0f;

// ===== Calibration, per spindle =====
// K corrects the theory for end effects, immersion error, gap tolerance.
// Start at 1.0, then K = (known viscosity) / (viscosity computed with K = 1),
// using a reference fluid suited to EACH spindle.
constexpr float K_CAL_L = 1.0f,  K_REL_UNC_L = 0.02f;   // 1-sigma relative uncertainty
constexpr float K_CAL_M = 1.0f,  K_REL_UNC_M = 0.02f;
constexpr float K_CAL_H = 1.0f,  K_REL_UNC_H = 0.02f;

struct SpindleGeometry {
  float spindleRadiusMm;   // Ri
  float beakerRadiusMm;    // Ro
  float immersedLengthMm;  // L
  float kCal;              // calibration constant
  float kRelUncertainty;   // 1-sigma relative uncertainty of kCal
};

// Index order must match enum class Spindle in types.h: L, M, H
constexpr SpindleGeometry SPINDLES[3] = {
  { SPINDLE_RADIUS_L, BEAKER_RADIUS_L, IMMERSED_LENGTH_L, K_CAL_L, K_REL_UNC_L },
  { SPINDLE_RADIUS_M, BEAKER_RADIUS_M, IMMERSED_LENGTH_M, K_CAL_M, K_REL_UNC_M },
  { SPINDLE_RADIUS_H, BEAKER_RADIUS_H, IMMERSED_LENGTH_H, K_CAL_H, K_REL_UNC_H },
};

// ===== Fluid sample =====
constexpr float FILL_VOLUME_ML = 100.0f;  // fixed volume poured into the beaker (PLACEHOLDER)

// ===== Validity limits =====
// Taylor number: Ta = (omega * Ri * d / nu) * sqrt(d / Ri),  d = Ro - Ri
// Flow is laminar Couette below the critical value. ~41.3 is the classic narrow-gap
// value (rotating inner cylinder, fixed outer). CHECK against your research for
// your actual gap ratio Ri/Ro, ideally per spindle.
constexpr float TAYLOR_CRITICAL  = 41.3f;
constexpr float TAYLOR_SAFETY    = 0.8f;   // flag at 80% of critical, for margin
constexpr float TEMP_DRIFT_MAX_C = 1.0f;   // max |T_end - T_start| during a run [degC]

// Thinnest fluid each spindle is designed for [cSt]. This is the WORST CASE for
// the Taylor number (Ta ~ 1/nu), so if the preset rpm is safe for this fluid,
// it is safe for every thicker fluid in that mode.   L, M, H  (PLACEHOLDERS)
constexpr float NU_MIN_CST[3] = { 0.7f, 20.0f, 100.0f };

// Usable window per spindle (PLACEHOLDERS: set from sensor full scale and testing)
struct SpindleLimits {
  float torqueMinNmm;   // below this, sensor noise dominates (about 10% of full scale)
  float torqueMaxNmm;   // above this, sensor/motor saturates
  float rpmMin;
  float rpmMax;
};

// Index order must match enum class Spindle: L, M, H
constexpr SpindleLimits SPINDLE_LIMITS[3] = {
  // Tmin  Tmax   rpmMin rpmMax
  { 0.5f,  50.0f,  10.0f, 200.0f },   // L
  { 0.5f,  50.0f,  10.0f, 100.0f },   // M
  { 0.5f,  50.0f,   5.0f,  60.0f },   // H
};