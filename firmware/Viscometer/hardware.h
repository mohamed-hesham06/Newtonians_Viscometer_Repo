#pragma once
#include <stdint.h>
#include <math.h>

class Hardware {
 public:
  virtual uint32_t nowMs() = 0;            // millis() (32-bit, wraps after ~49 days)

  // User input
  virtual bool   startPressed() = 0;     // knob push: true ONCE per press
  virtual bool   abortPressed() = 0;     // abort button: true ONCE per press
  virtual int8_t knobSteps()    = 0;     // detents turned since last call (+ = clockwise)

  // Sensors
  virtual void  tareScale()    = 0;        // zero the mass load cell
  virtual bool  tareDone() { return true; }
  virtual void  useStoredZero() {}         // zero taken at power-on, platform empty
  virtual float readMassG()    = 0;
  virtual float readTempC()    = 0;
  virtual float readCurrentMa() = 0;       // motor supply current (NAN = no INA219)
  virtual float readRpm()      = 0;        // measured by the encoder
  virtual uint32_t revCount()  = 0;        // whole revolutions since motorStart()

  // Motor
  virtual void motorStart(float rpm) = 0;
  virtual void motorStop()           = 0;

};
