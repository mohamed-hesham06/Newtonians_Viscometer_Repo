#pragma once

struct LoadCellCal {   // torque [N*m] = k * reading + t0
  float k;
  float t0;
};

float calTorqueNm(float massKg, float pulleyRadiusM);                       // m*g*r
bool  fitLoadCell(const float* reading, const float* torqueNm, int n, LoadCellCal& out);
float readingToTorque(const LoadCellCal& cal, float reading);
float frictionTorqueNm(const float* rpmTable, const float* torqueTable, int n, float rpm);
float refCorrection(float muRefCP, float muMeasCP);                         // C_ref