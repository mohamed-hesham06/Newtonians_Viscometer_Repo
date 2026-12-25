// Module: knob             Owner: lead
#pragma once
#include <stdint.h>

// HW-040 rotary encoder (CLK/DT on PIN_KNOB_CLK/DT, which must be on A0..A5).
// Read by pin-change interrupt, so no steps are lost while the LCD is busy.
void   knobBegin();
int8_t knobTakeSteps();   // whole detents since the last call (+ = clockwise)
