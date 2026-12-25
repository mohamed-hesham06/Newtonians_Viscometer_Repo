// Module: lcd_ui           Owner: lead
#pragma once
#include "state_machine.h"

// 16x4 I2C LCD screens. Only reads the state machine; never controls hardware.
void lcdUiBegin();                          // call once, after Wire is started
void lcdUiUpdate(StateMachine& sm);         // call every loop()
