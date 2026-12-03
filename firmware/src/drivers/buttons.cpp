#include "buttons.h"
#include <Arduino.h>
#include "config.h"
#include "pins.h"

// Wiring: each button connects its pin to GND (internal pull-ups, pressed = LOW).

namespace {
  volatile bool abortFlag = false;
  ButtonEvent pending = ButtonEvent::NONE;

  struct Debouncer {
    uint8_t pin;
    bool stable;                 // debounced level
    bool lastRaw;
    unsigned long changedMs;

    void begin() {
      pinMode(pin, INPUT_PULLUP);
      stable = lastRaw = digitalRead(pin);
      changedMs = millis();
    }

    // true exactly once per debounced press
    bool pressed() {
      const bool raw = digitalRead(pin);
      const unsigned long now = millis();
      if (raw != lastRaw) {
        lastRaw = raw;
        changedMs = now;
      }
      if (raw != stable && now - changedMs >= BUTTON_DEBOUNCE_MS) {
        stable = raw;
        return stable == LOW;
      }
      return false;
    }
  };

  Debouncer nextBtn   = {PIN_BTN_NEXT, HIGH, HIGH, 0};
  Debouncer selectBtn = {PIN_BTN_SELECT, HIGH, HIGH, 0};

  // Latch on the first edge: a stop request must not wait for debouncing.
  void onAbort() { abortFlag = true; }
}

namespace Buttons {

void begin() {
  nextBtn.begin();
  selectBtn.begin();
  pinMode(PIN_BTN_ABORT, INPUT_PULLUP);
  abortFlag = (digitalRead(PIN_BTN_ABORT) == LOW);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN_ABORT), onAbort, FALLING);
}

void update() {
  if (nextBtn.pressed())   pending = ButtonEvent::NEXT;
  if (selectBtn.pressed()) pending = ButtonEvent::SELECT;
  if (digitalRead(PIN_BTN_ABORT) == LOW) abortFlag = true;
}

ButtonEvent takeEvent() {
  const ButtonEvent e = pending;
  pending = ButtonEvent::NONE;
  return e;
}

bool abortRequested() { return abortFlag; }  // single byte, atomic on AVR

void clearAbort() {
  noInterrupts();
  if (digitalRead(PIN_BTN_ABORT) == HIGH) abortFlag = false;
  interrupts();
  pending = ButtonEvent::NONE;
}

}  // namespace Buttons
