#pragma once
// INA219 current-sense torque estimate
// OWNER: (write your name here)
#include "types.h"

class CurrentTorqueSensor : public ITorqueSensor {
public:
  void begin();
  void resetWindow();                     // discard samples before averaging
  void update() override;                 // call every loop, after RevSync::update()
  TorqueEstimate revAveraged() override;  // valid=false until the window is complete
};
