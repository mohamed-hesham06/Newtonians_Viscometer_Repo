// Module: ina219         Owner: lead
#pragma once
#include <stdint.h>

// Non-blocking INA219 driver over Wire (A4/A5). Reads shunt/bus registers directly.
bool  ina219Begin();       // configure 32V / 320mV continuous mode; returns false if NACK
void  ina219Update();      // poll I2C registers and update EMA current; call once per loop()
bool  ina219Ready();       // true if valid read received within INA219_TIMEOUT_MS
float ina219BusV();        // motor supply voltage at VIN- in Volts (NAN if not ready)
float ina219CurrentMa();   // filtered supply current in mA (NAN if not ready)