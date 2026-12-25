#pragma once
#include "types.h"

float reynoldsNumber(float rpm, const Spindle& s, float kinematicCSt);
float taylorNumber(float rpm, const Spindle& s, float kinematicCSt);
bool  rpmInWindow(float rpm, const Spindle& s);
bool  vortexRisk(float rpm, const Spindle& s, float kinematicCSt);
bool  tempDriftOk(float tempStartC, float tempEndC, const Spindle& s);
bool  linearityOk(float torque1Nm, float rpm1, float torque2Nm, float rpm2);
Quality assessMeasurement(const Measurement& m);