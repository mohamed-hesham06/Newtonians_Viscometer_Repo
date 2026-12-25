#pragma once
#include "types.h"

float geometryConst(const Spindle& s);                           // G [1/m^3]
float rpmToOmega(float rpm);                                     // rpm -> rad/s
float dynamicCP(float torqueNm, float rpm, const Spindle& s);    // cP, 0 if rpm <= 0
float densityGcc(float massG, float volumeMl);                   // g/cm^3, 0 if volume <= 0
float kinematicCST(float dynCP, float densityGcc);               // cSt, 0 if density <= 0
float waterViscosityCP(float tempC);                             // theoretical value for water
