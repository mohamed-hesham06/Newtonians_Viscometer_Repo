#pragma once
// ============================================================================
// viscosity.h  (core layer: PURE MATH, no hardware, no Arduino functions)
//
// Converts measured quantities into the values shown on the display:
//   - density             [g/cc]
//   - dynamic viscosity   [cP]
//   - kinematic viscosity [cSt]
//   - uncertainty of the viscosity [cP]
//
// OWNER: Mohamed Zein
//
// Units at the interface (chosen to match the display, not SI):
//   torque -> N*mm,  speed -> rpm,  mass -> g,  volume -> mL (= cc)
//   viscosity -> cP (dynamic), cSt (kinematic)
// All conversion to SI happens INSIDE viscosity.cpp, nowhere else.
//
// Three spindles (L, M, H) are used for different viscosity ranges.
// Each has its own geometry and calibration constant K (see SPINDLES in config.h).
// ============================================================================

#include "types.h"    // enum Spindle
#include "config.h"   // struct SpindleGeometry, SPINDLES[]

// Returns the geometry/calibration record for the chosen spindle.
const SpindleGeometry& geometryFor(Spindle s);

// Density of the fluid sample [g/cc].
//   massG: mass from the scale [g],  fillVolumeMl: volume in the beaker [mL]
// Returns NAN if volume <= 0 or mass < 0.
float computeDensity(float massG, float fillVolumeMl);

// Geometry factor from the Couette (Margules) equation, SI units [1/m^3]:
//   G = (1/Ri^2 - 1/Ro^2) / (4 * pi * L)
// so that mu_theory = G * T / omega  (T in N*m, omega in rad/s, mu in Pa*s).
// Uses Ri, Ro, L of the chosen spindle.
float theoreticalGeometryFactor(Spindle s);

// Dynamic viscosity [cP] = K * G * T / omega, with K of the chosen spindle.
//   torqueNmm: fused torque [N*mm],  rpm: spindle speed [rpm]
// Returns NAN if torque <= 0 or rpm <= 0.
float computeDynamicCP(float torqueNmm, float rpm, Spindle s);

// Kinematic viscosity [cSt] = mu / rho  (cP / (g/cc) = cSt).
// Returns NAN if dynamicCP is NAN or density <= 0.
float computeKinematicCST(float dynamicCP, float densityGcc);

// 1-sigma uncertainty of the dynamic viscosity [cP].
// Relative errors add in quadrature (product/quotient rule):
//   (s_mu/mu)^2 = (s_T/T)^2 + (s_w/w)^2 + (s_K/K)^2
//   sigmaTorqueNmm: from fusion [N*mm],  sigmaRpm: speed uncertainty [rpm]
// s_K/K comes from the chosen spindle's kRelUncertainty.
// Returns NAN if any input is invalid.
float viscosityUncertaintyCP(float muCP, float torqueNmm, float sigmaTorqueNmm,
                             float rpm, float sigmaRpm, Spindle s);