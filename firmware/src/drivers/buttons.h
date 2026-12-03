#pragma once
// Debounced button events + abort flag
// OWNER: (write your name here)
#include <stdint.h>

enum class ButtonEvent : uint8_t { NONE, NEXT, SELECT };

namespace Buttons {
  void begin();
  void update();               // call every loop
  ButtonEvent takeEvent();     // returns the pending press once, then NONE
  bool abortRequested();       // latched until clearAbort()
  void clearAbort();           // ignored while the abort button is still held
}
