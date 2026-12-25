// Module: hardware_real    Owner: lead
#include "hardware_real.h"
#include "buttons.h"
#include "knob.h"
#include "config.h"
#include "motor.h"
#include "encoder.h"
#include "scale.h"
#include "temp.h"
#include "ina219.h"
#include <Arduino.h>
#include <math.h>

namespace {
// "speed,target,rpm,duty,rejected,temp_C" while the motor runs, for tuning
void logSpeed() {
  static uint32_t lastMs = 0;
  if (MOTOR_LOG_MS == 0 || motorDuty() == 0 || millis() - lastMs < MOTOR_LOG_MS) return;
  lastMs = millis();
  Serial.print(F("speed,"));
  Serial.print(motorTargetRpm(), 0);   Serial.print(',');
  Serial.print(encoderRpm(), 1);       Serial.print(',');
  Serial.print(motorDuty());           Serial.print(',');
  Serial.print(encoderRejected());     Serial.print(',');
  Serial.println(tempC(), 2);
}
}  // namespace

void RealHardware::begin() {
  motorBegin();         // configures motor pins and cuts power first
  buttonsBegin();
  knobBegin();
  encoderBegin();
  encoderResetRevs();
  scaleBegin();
  tempBegin();
  ina219Begin();
}

void RealHardware::update() {
  buttonsUpdate();
  encoderUpdate();
  motorUpdate();
  scaleUpdate();
  tempUpdate();
  ina219Update();
  logSpeed();
}

uint32_t RealHardware::nowMs() { return millis(); }

// ---- User input ----
bool   RealHardware::startPressed() { return buttonsStartPressed(); }
bool   RealHardware::abortPressed() { return buttonsAbortPressed(); }
int8_t RealHardware::knobSteps()    { return knobTakeSteps(); }

// ---- Sensors ----
void     RealHardware::tareScale()     { scaleStartTare(); }
void     RealHardware::useStoredZero() { scaleUseBootZero(); }
bool     RealHardware::tareDone()      { return !scaleTaring(); }
float    RealHardware::readMassG()     { return scaleMassG(); }
float    RealHardware::readTempC()     { return tempC(); }
float    RealHardware::readRpm()       { return encoderRpm(); }
uint32_t RealHardware::revCount()      { return encoderRevCount(); }
float    RealHardware::readCurrentMa() { return ina219CurrentMa(); }

// ---- Motor ----
void RealHardware::motorStart(float rpm) {
  encoderResetRevs();
  motorSetTargetRpm(rpm);
}

void RealHardware::motorStop() {
  motorOff();
}
