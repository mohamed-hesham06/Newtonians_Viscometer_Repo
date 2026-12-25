// Module: knob             Owner: lead
#include "knob.h"
#include "config.h"
#include <Arduino.h>

namespace {

volatile int8_t  quarterSteps = 0;
volatile uint8_t prevState    = 0;

uint8_t readState() {
  return (uint8_t)((digitalRead(PIN_KNOB_CLK) << 1) | digitalRead(PIN_KNOB_DT));
}

}  // namespace

// Quadrature decoding by table: only valid one-bit transitions count, so
// contact bounce adds and subtracts the same step and cancels out.
ISR(PCINT1_vect) {
  static const int8_t TABLE[16] = { 0, -1, 1, 0,  1, 0, 0, -1,
                                   -1, 0, 0, 1,  0, 1, -1, 0 };
  uint8_t state = readState();
  int8_t  step  = TABLE[(prevState << 2) | state];
  prevState = state;
  if (step > 0 && quarterSteps <  100) quarterSteps++;
  if (step < 0 && quarterSteps > -100) quarterSteps--;
}

void knobBegin() {
  pinMode(PIN_KNOB_CLK, INPUT_PULLUP);
  pinMode(PIN_KNOB_DT,  INPUT_PULLUP);
  prevState = readState();
  *digitalPinToPCMSK(PIN_KNOB_CLK) |= _BV(digitalPinToPCMSKbit(PIN_KNOB_CLK));
  *digitalPinToPCMSK(PIN_KNOB_DT)  |= _BV(digitalPinToPCMSKbit(PIN_KNOB_DT));
  PCIFR  = _BV(digitalPinToPCICRbit(PIN_KNOB_CLK));   // clear any old flag
  *digitalPinToPCICR(PIN_KNOB_CLK) |= _BV(digitalPinToPCICRbit(PIN_KNOB_CLK));
}

int8_t knobTakeSteps() {
  noInterrupts();
  int8_t detents = quarterSteps / (int8_t)KNOB_STEPS_PER_DETENT;
  quarterSteps  -= detents * (int8_t)KNOB_STEPS_PER_DETENT;  // keep the remainder
  interrupts();
  return KNOB_REVERSE ? -detents : detents;
}
