// Module: encoder        Owner: lead
#pragma once
#include <stdint.h>

// Single-channel slot encoder on PIN_ENCODER (INT0). Only RISING edges are
// counted, so one revolution = TICKS_PER_REV edges. A rising edge is rejected as
// chatter if LOW lasted under ENC_MIN_LOW_US or it is within ENC_MIN_EDGE_US.
void     encoderBegin();      // attach the interrupt
void     encoderUpdate();     // update filtered speed and timeout; call once per loop()
uint32_t encoderEdges();      // accepted edges since boot
uint32_t encoderRejected();   // edges rejected as chatter since boot

// Step 4b: filtered shaft speed and whole-revolution counter
float    encoderRpm();        // filtered output-shaft rpm (0.0 after ENC_TIMEOUT_US)
void     encoderResetRevs();  // zero the whole-revolution counter
uint32_t encoderRevCount();   // whole revolutions since encoderResetRevs()

// Window measurement. encoderMarkWindow() arms it: the NEXT accepted edge
// becomes the window start. encoderWindow() returns false until that edge has
// arrived; then intervals = edges after the start edge, spanUs = time from the
// start edge to the latest edge (both exact edge timestamps).
void  encoderMarkWindow();
bool  encoderWindow(uint32_t& intervals, uint32_t& spanUs);

// rpm of the output shaft from a span of 'intervals' edge intervals. 0 if no data.
float encoderRpmFromSpan(uint32_t intervals, uint32_t spanUs);