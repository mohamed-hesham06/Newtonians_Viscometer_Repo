// Module: motor          Owner: lead
#include "motor.h"
#include "encoder.h"
#include "config.h"
#include <Arduino.h>

namespace {
uint8_t  appliedDuty   = 0;
bool     closedLoop    = false;
bool     stalledFlag   = false;
float    targetSpeed   = 0.0f;
float    integralTerm  = 0.0f;
uint32_t lastCtrlMs    = 0;
uint32_t startMs       = 0;

uint8_t clampDuty(float val) {
  if (val < (float)MOTOR_MIN_DUTY) return MOTOR_MIN_DUTY;
  if (val > 255.0f) return 255;
  return (uint8_t)(val + 0.5f);
}

void applyHardwareDuty(uint8_t duty) {
  if (duty == 0) {
    digitalWrite(PIN_MOTOR_EN,  LOW);
    digitalWrite(PIN_MOTOR_IN1, LOW);
    digitalWrite(PIN_MOTOR_IN2, LOW);
    appliedDuty = 0;
    return;
  }
  digitalWrite(PIN_MOTOR_IN1, MOTOR_REVERSE ? LOW  : HIGH);
  digitalWrite(PIN_MOTOR_IN2, MOTOR_REVERSE ? HIGH : LOW);
  analogWrite(PIN_MOTOR_EN, duty);
  appliedDuty = duty;
}
}  // namespace

void motorBegin() {
  pinMode(PIN_MOTOR_EN,  OUTPUT);
  pinMode(PIN_MOTOR_IN1, OUTPUT);
  pinMode(PIN_MOTOR_IN2, OUTPUT);
  motorOff();
}

void motorSetDuty(uint8_t duty) {
  if (duty == 0) {
    motorOff();
    return;
  }
  if (appliedDuty == 0) {
    startMs = millis();
  }
  stalledFlag = false;
  closedLoop  = false;
  targetSpeed = 0.0f;
  applyHardwareDuty(duty);
}

void motorSetTargetRpm(float rpm) {
  if (rpm <= 0.0f) {
    motorOff();
    return;
  }
  if (rpm > MOTOR_MAX_RPM) {
    rpm = MOTOR_MAX_RPM;
  }

  bool wasStopped = (appliedDuty == 0);
  stalledFlag = false;
  targetSpeed = rpm;
  closedLoop  = true;

  float ff = (rpm / MOTOR_MAX_RPM) * 255.0f;
  if (ff < (float)MOTOR_MIN_DUTY) ff = (float)MOTOR_MIN_DUTY;
  if (ff > 255.0f) ff = 255.0f;

  if (wasStopped) {
    integralTerm = ff;
    startMs      = millis();
    lastCtrlMs   = startMs;
    applyHardwareDuty(MOTOR_KICK_DUTY > (uint8_t)ff ? MOTOR_KICK_DUTY : (uint8_t)ff);
  }
}

void motorUpdate() {
  if (appliedDuty == 0) {
    return;
  }

  uint32_t now = millis();

  // Stall protection: after spin-up grace window, cut power if encoder reports 0 rpm
  if (MOTOR_STALL_CHECK && (now - startMs) >= MOTOR_STALL_GRACE_MS && encoderRpm() <= 0.0f) {
    stalledFlag = true;
    motorOff();
    return;
  }

  if (!closedLoop || targetSpeed <= 0.0f) {
    return;
  }

  if (now - lastCtrlMs < MOTOR_CTRL_INTERVAL_MS) {
    return;
  }
  float dt = (float)(now - lastCtrlMs) * 0.001f;
  lastCtrlMs = now;

  // Hold kick-start briefly from rest until shaft begins turning
  if ((now - startMs) < MOTOR_KICK_MS && encoderRpm() < (targetSpeed * 0.5f)) {
    return;
  }

  float measured = encoderRpm();
  float error    = targetSpeed - measured;

  // One bad reading must not throw the duty far off
  float limit = MOTOR_ERR_LIMIT_FRAC * targetSpeed;
  if (error >  limit) error =  limit;
  if (error < -limit) error = -limit;

  integralTerm += MOTOR_KI * error * dt;
  if (integralTerm < (float)MOTOR_MIN_DUTY) integralTerm = (float)MOTOR_MIN_DUTY;
  if (integralTerm > 255.0f) integralTerm = 255.0f;

  float output = integralTerm + (MOTOR_KP * error);
  applyHardwareDuty(clampDuty(output));
}

void motorOff() {
  closedLoop   = false;
  targetSpeed  = 0.0f;
  integralTerm = 0.0f;
  applyHardwareDuty(0);
}

uint8_t motorDuty()      { return appliedDuty; }
float   motorTargetRpm() { return targetSpeed; }
bool    motorStalled()   { return stalledFlag; }