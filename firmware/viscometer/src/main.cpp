#include <Arduino.h>
#include "types.h"
#include "config.h"
// #include "app/state_machine.h" ... etc.

void setup() {
  Serial.begin(115200);
  // init drivers, state machine, display
}

void loop() {
  // buttons.update();
  // if (buttons.abortPressed()) { motor.stop(); sm.abort(); }
  // sm.update();
  // display.render(sm.state(), session.data());
  // NEVER use delay() here.
}
