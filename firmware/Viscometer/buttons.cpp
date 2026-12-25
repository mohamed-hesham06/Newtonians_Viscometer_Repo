// Module: buttons          Owner: lead
#include "buttons.h"
#include "config.h"
#include <Arduino.h>

namespace {

struct Button {
  uint8_t  pin;
  bool     expires;     // false for ABORT
  bool     raw;         // last raw reading (true = pressed)
  bool     stable;      // debounced state (true = pressed)
  bool     pending;     // press event waiting to be read
  uint32_t changedMs;   // when raw last changed
  uint32_t pressMs;     // when the debounced press was accepted
};

Button btnStart = { PIN_KNOB_SW,   true,  false, false, false, 0, 0 };
Button btnAbort = { PIN_BTN_ABORT, false, false, false, false, 0, 0 };

bool readPressed(const Button& b) { return digitalRead(b.pin) == LOW; }

void beginOne(Button& b, uint32_t now) {
  pinMode(b.pin, INPUT_PULLUP);
  // A button already held at boot is not a press: it must be released first.
  b.raw       = readPressed(b);
  b.stable    = b.raw;
  b.pending   = false;
  b.changedMs = now;
  b.pressMs   = now;
}

void updateOne(Button& b, uint32_t now) {
  bool r = readPressed(b);
  if (r != b.raw) {
    b.raw = r;
    b.changedMs = now;                 // any change restarts the debounce timer
  } else if (r != b.stable && (now - b.changedMs) >= DEBOUNCE_MS) {
    b.stable = r;                      // same reading for DEBOUNCE_MS: accept it
    if (r) {                           // press edge only; release makes no event
      b.pending = true;
      b.pressMs = now;
    }
  }
  if (b.pending && b.expires && (now - b.pressMs) > BUTTON_EVENT_TTL_MS) {
    b.pending = false;                 // stale press: nobody wanted it
  }
}

bool take(Button& b) {
  bool p = b.pending;
  b.pending = false;
  return p;
}

}  // namespace

void buttonsBegin() {
  uint32_t now = millis();
  beginOne(btnStart, now);
  beginOne(btnAbort, now);
}

void buttonsUpdate() {
  uint32_t now = millis();
  updateOne(btnStart, now);
  updateOne(btnAbort, now);
}

bool buttonsStartPressed() { return take(btnStart); }
bool buttonsAbortPressed() { return take(btnAbort); }
