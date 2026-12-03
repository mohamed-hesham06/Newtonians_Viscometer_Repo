#pragma once
// Motor control with closed-loop speed
// OWNER: (write your name here)
#include <stdint.h>

namespace Motor {
  void  begin();               // outputs off
  void  start(float rpm);      // set the output-shaft target speed
  void  stop();                // immediate, safe to call at any time
  void  update();              // speed loop, call every loop
  bool  isRunning();
  bool  isStalled();           // commanded to run but no encoder motion
  float getRpm();              // measured output-shaft speed
  float getDuty();             // 0..1, for supply-side current correction
}
