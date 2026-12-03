#pragma once
// Encoder counting and whole-revolution windows
// OWNER: (write your name here)
#include <stdint.h>

namespace RevSync {
  void     begin();             // attaches the encoder interrupt
  void     update();
  void     resetWindow();       // next window starts at the next rev boundary
  uint32_t revCount();          // completed revs since resetWindow()
  bool     windowComplete();    // revCount() >= REVS_TO_AVERAGE
  uint32_t lastRevPeriodUs();   // 0 if unknown
  float    rpm();               // 0 if the shaft is not moving
}
