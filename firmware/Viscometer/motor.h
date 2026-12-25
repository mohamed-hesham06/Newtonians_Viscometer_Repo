// Module: motor          Owner: lead
#pragma once
#include <stdint.h>

// L298N driver: IN1/IN2 set the direction, EN carries the PWM.
// Step 4d: open-loop duty, closed-loop target RPM, and automatic stall cut-off.
void    motorBegin();                   // configure pins, motor off
void    motorUpdate();                  // run closed-loop PI + stall protection; call every loop()
void    motorSetDuty(uint8_t duty);     // open-loop override: 0 = off; 1..255 = PWM duty
void    motorSetTargetRpm(float rpm);   // closed-loop target speed (<= 0 turns motor off)
void    motorOff();                     // cut power at once: EN low, IN1 = IN2 = low
uint8_t motorDuty();                    // duty currently applied (0 = off)
float   motorTargetRpm();               // active target rpm (0.0 when off or open-loop)
bool    motorStalled();                 // true if last run was cut off due to stall