#include "viscosity.h"
#include <math.h>

static const float PI_F = 3.14159265f;

float geometryConst(const Spindle& s) {
  float inv1 = 1.0f / (s.r1_m * s.r1_m);
  float inv2 = 1.0f / (s.r2_m * s.r2_m);
  return (inv1 - inv2) / (4.0f * PI_F * s.len_m);
}

float rpmToOmega(float rpm) {
  return rpm * 2.0f * PI_F / 60.0f;
}

float dynamicCP(float torqueNm, float rpm, const Spindle& s) {
  if (!(rpm > 0.0f) || isnan(torqueNm)) return NAN;
  float mu_Pas = geometryConst(s) * torqueNm / rpmToOmega(rpm);   // mu = G*T/omega
  return mu_Pas * 1000.0f;                                         // Pa.s -> cP
}

float densityGcc(float massG, float volumeMl) {
  if (volumeMl <= 0.0f) return NAN;          // volume not written yet
  return massG / volumeMl;
}

float kinematicCST(float dynCP, float densityGcc) {
  if (!(densityGcc > 0.0f)) return NAN;
  return dynCP / densityGcc;                                       // cSt = cP / (g/cm^3)
}

// Vogel equation for pure water, about 0..100 C
float waterViscosityCP(float tempC) {
  return exp(-3.7188f + 578.919f / (-137.546f + tempC + 273.15f));
}
