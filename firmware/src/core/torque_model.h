#pragma once
// ============================================================================
// torque_model.h  (core layer: PURE MATH, no hardware)
//
// Turns raw sensor values into torque estimates WITH uncertainties, ready for
// fuse() in fusion.h.
//
// OWNER: Mohamed Zein
//
// Units: torque [N*mm], current [A], speed [rpm].
//
// All coefficients live in config.h and come from the calibration campaign:
//   - Kt and I0(rpm) from the current calibration (load cell used as reference)
//   - sigma coefficients from the residuals of that calibration
// ============================================================================

#include "types.h"
#include "config.h"

// No-load (friction) current at a given speed [A].
// Linear interpolation of the I0 table in config.h. Outside the table the
// first/last value is used (clamped, never extrapolated).
float noLoadCurrentA(float rpm);

// Torque from motor current [N*mm]:  T = Kt * (I - I0(rpm)).
// Can be slightly negative for tiny loads (noise); no clamping here, so the
// caller or validity can see it.
float currentToTorqueNmm(float currentA, float rpm);

// 1-sigma uncertainty of the load-cell torque [N*mm]:
//   sqrt(s0^2 + (kL*T)^2): constant noise floor plus a proportional term.
// Never smaller than SIGMA_MIN_NMM.
float sigmaLoadCell(float torqueNmm);

// 1-sigma uncertainty of the current-based torque [N*mm]:
//   sqrt(sf^2 + (kI*T)^2): large friction uncertainty at low torque,
//   relatively smaller at high torque. Never smaller than SIGMA_MIN_NMM.
float sigmaCurrent(float torqueNmm);

// Builds a complete TorqueEstimate (value + sigma + valid flag) for fuse().
//   t_us: timestamp supplied by the driver (pure code does not read the clock)
// valid = false if the input is NAN or infinite.
TorqueEstimate makeCurrentEstimate(float currentA, float rpm, uint32_t t_us);
TorqueEstimate makeLoadCellEstimate(float torqueNmm, uint32_t t_us);