#pragma once
// ALL tunable numbers live here. No magic numbers inside functions.

// ---- Pins (fill in) ----
// #define PIN_HX711_DT   0
// #define PIN_HX711_SCK  0
// #define PIN_DS18B20    0

// ---- Geometry (calibrate against a reference fluid) ----
// constexpr float SPINDLE_RADIUS_MM = 0;
// constexpr float BEAKER_RADIUS_MM  = 0;
// constexpr float GEOMETRY_CONST    = 0;

// ---- Measurement ----
constexpr int   REVS_TO_AVERAGE   = 3;
constexpr float CHI_MAX           = 3.0f;      // sensor disagreement threshold
constexpr unsigned long STABLE_TIMEOUT_MS = 60000;

// ---- Torque model (from calibration) ----
// constexpr float KT_NMM_PER_A = 0;
// I0(rpm) friction table, sigma coefficients, etc.

// ---- Fluid presets: speed per fluid type ----
// water, glycerin, oil


// ===== Geometries =====
// low viscosity fluids: water, alcohol, etc. (1-10 mPa·s)
constexpr float SPINDLE_RADIUS_L   = 10.0f;  // Ri: outer radius of the spindle  (PLACEHOLDER, measure it)
constexpr float BEAKER_RADIUS_L    = 25.0f;  // Ro: inner radius of the beaker   (PLACEHOLDER, measure it)
constexpr float IMMERSED_LENGTH_L  = 50.0f;  // L: spindle length under the fluid (PLACEHOLDER, measure it)
// medium viscosity fluids: corn starch, cooking oil, etc. (10-100 mPa·s)
constexpr float SPINDLE_RADIUS_M  = 10.0f;  // Ri: outer radius of the spindle  (PLACEHOLDER, measure it)
constexpr float BEAKER_RADIUS_M   = 25.0f;  // Ro: inner radius of the beaker   (PLACEHOLDER, measure it)
constexpr float IMMERSED_LENGTH_M  = 50.0f;  // L: spindle length under the fluid (PLACEHOLDER, measure it)
//high viscosity fluids: honey, glycerin, etc. (100-1000 mPa·s)
constexpr float SPINDLE_RADIUS_H  = 10.0f;  // Ri: outer radius of the spindle  (PLACEHOLDER, measure it)
constexpr float BEAKER_RADIUS_H   = 25.0f;  // Ro: inner radius of the beaker   (PLACEHOLDER, measure it)
constexpr float IMMERSED_LENGTH_H  = 50.0f;  // L: spindle length under the fluid (PLACEHOLDER, measure it)


// ===== Calibration =====
// K corrects the theoretical equation for end effects, immersion error, gap tolerance.
// Start at 1.0. After calibrating with a reference fluid (e.g. glycerin at known temperature),
// set K = (known viscosity) / (viscosity the device computed with K = 1).
constexpr float K_CAL               = 1.0f;
constexpr float K_REL_UNCERTAINTY   = 0.02f;  // 1-sigma relative uncertainty of K (2%), from calibration repeats

// ===== Fluid sample =====
constexpr float FILL_VOLUME_ML      = 100.0f; // fixed volume of fluid poured into the beaker (PLACEHOLDER)
