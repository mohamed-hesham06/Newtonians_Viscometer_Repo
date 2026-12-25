// Module: hardware_real    Owner: lead
#pragma once
#include "hardware.h"

// The real Hardware. It only forwards to the hardware modules.
// Methods whose module does not exist yet are stubs (see hardware_real.cpp):
// they return NAN / 0 and never drive the motor.
class RealHardware : public Hardware {
 public:
  void begin();    // call once from setup()
  void update();   // call once per loop(), BEFORE StateMachine::update()

  uint32_t nowMs() override;

  bool   startPressed() override;
  bool   abortPressed() override;
  int8_t knobSteps()    override;

  void     tareScale()    override;
  bool     tareDone()     override;
  void     useStoredZero() override;
  float    readMassG()    override;
  float    readTempC()    override;
  float    readRpm()      override;
  uint32_t revCount()     override;

  float readCurrentMa() override;

  void motorStart(float rpm) override;
  void motorStop()           override;
};
