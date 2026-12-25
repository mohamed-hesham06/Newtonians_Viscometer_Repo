// Module: scale          Owner: lead
#pragma once
#include <stdint.h>

// Non-blocking HX711 #2 driver for sample mass (PIN_HX711_MASS_DT / SCK).
void    scaleBegin();                                         // configure pins, start initial tare
void    scaleUpdate();                                        // poll DT; call once per loop()
void    scaleUseBootZero();                                   // back to the empty-platform zero from power-on
void    scaleStartTare();                                     // begin non-blocking tare over SCALE_TARE_SAMPLES
bool    scaleTaring();                                        // true while collecting tare samples
bool    scaleReady();                                         // true if valid sample received within SCALE_TIMEOUT_MS

int32_t scaleRaw();                                           // latest signed 24-bit raw count
int32_t scaleOffset();                                        // active tare offset in raw counts
int32_t scaleNetRaw();                                        // scaleRaw() - scaleOffset()
void    scaleSetSlope(float k);                               // set grams-per-count calibration factor
bool    scaleCalibrate(const float* raw, const float* massG, int n); // fit slope via fitLoadCell()
float   scaleMassG();                                         // calibrated mass in grams (NAN if taring/stale/uncal)