#pragma once
// HX711 load cell for weighing fluid (non-blocking)
// OWNER: (write your name here)

namespace Scale {
  void  begin();
  void  update();        // reads only when the HX711 has data ready
  void  tare();          // starts a tare, does not block
  bool  tareDone();
  bool  hasReading();    // false until a fresh averaged value exists
  float readGrams();     // last averaged value
}
