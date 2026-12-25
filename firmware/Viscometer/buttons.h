// Module: buttons          Owner: lead
#pragma once
#include <stdint.h>

// Two active-low switches (to GND, internal pull-up): the knob push switch
// and the abort button. Turning the knob is handled in knob.h.
// buttonsUpdate() must run every loop; it never blocks.
// Each ...Pressed() returns true ONCE per physical press, then false.
void buttonsBegin();
void buttonsUpdate();
bool buttonsStartPressed();
bool buttonsAbortPressed();   // latched until read, never expires
