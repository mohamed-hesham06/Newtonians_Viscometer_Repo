#pragma once
#include <stdint.h>
// ALL tunable numbers live here. No magic numbers inside functions.
// Pins are in pins.h so that this file stays hardware-free.

// ---- Geometry (calibrate against a reference fluid) ----
// constexpr float SPINDLE_RADIUS_MM = 0;
// constexpr float BEAKER_RADIUS_MM  = 0;
// constexpr float GEOMETRY_CONST    = 0;

// ---- Measurement ----
constexpr int   REVS_TO_AVERAGE   = 3;
constexpr float CHI_MAX           = 3.0f;      // sensor disagreement threshold
constexpr unsigned long STABLE_TIMEOUT_MS = 60000;

// ---- Buttons ----
constexpr unsigned long BUTTON_DEBOUNCE_MS = 30;

// ---- Torque model (from calibration) ----
// constexpr float KT_NMM_PER_A = 0;
// I0(rpm) friction table, sigma coefficients, etc.

// ---- Fluid presets: speed per fluid type ----
// water, glycerin, oil
