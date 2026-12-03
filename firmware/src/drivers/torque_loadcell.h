#pragma once
// Reaction load-cell torque estimate (HX711)
// OWNER: (write your name here)
#include "types.h"

class LoadCellTorqueSensor : public ITorqueSensor {
public:
  void begin();
  void tare();                            // motor stopped; does not block
  bool tareDone() const;
  void resetWindow();                     // discard samples before averaging
  void update() override;                 // call every loop, after RevSync::update()
  TorqueEstimate revAveraged() override;  // valid=false until the window is complete
};
