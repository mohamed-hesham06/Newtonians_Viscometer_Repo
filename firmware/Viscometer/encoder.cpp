// Module: encoder        Owner: lead
#include "encoder.h"
#include "config.h"
#include <Arduino.h>

namespace {

volatile uint32_t edgeCount     = 0;
volatile uint32_t lastEdgeUs    = 0;
volatile uint32_t lastPeriodUs  = 0;
volatile uint32_t rejectedCount = 0;
volatile uint32_t lowStartUs    = 0;
volatile bool     sawLow        = false;
volatile bool     markArmed     = false;
volatile bool     markTaken     = false;
volatile uint32_t markEdgeCount = 0;
volatile uint32_t markEdgeUs    = 0;

uint32_t revZeroEdges = 0;
uint32_t lastSeenEdge = 0;
float    filteredRpm  = 0.0f;
uint32_t periods[ENC_MEDIAN_N];        // last edge periods, for the median
uint8_t  periodCount  = 0;
uint8_t  periodIndex  = 0;

uint32_t medianPeriod() {
  uint32_t v[ENC_MEDIAN_N];
  for (uint8_t i = 0; i < periodCount; i++) {          // insertion sort of a copy
    uint32_t x = periods[i];
    int8_t j = i - 1;
    while (j >= 0 && v[j] > x) { v[j + 1] = v[j]; j--; }
    v[j + 1] = x;
  }
  return v[periodCount / 2];
}

void onEdge() {
  uint32_t now = micros();
  if (digitalRead(PIN_ENCODER) == LOW) {   // falling edge: remember when LOW began
    lowStartUs = now;
    sawLow     = true;
    return;
  }
  // Rising edge: a real slot follows a solid LOW; a noise spike does not
  if (!sawLow || (uint32_t)(now - lowStartUs) < ENC_MIN_LOW_US) {
    rejectedCount++;
    return;
  }
  sawLow = false;
  if (edgeCount != 0) {
    uint32_t dt = (uint32_t)(now - lastEdgeUs);
    if (dt < ENC_MIN_EDGE_US) {
      rejectedCount++;
      return;
    }
    lastPeriodUs = dt;
  }
  lastEdgeUs = now;
  edgeCount++;
  if (markArmed) {
    markEdgeCount = edgeCount;
    markEdgeUs    = now;
    markArmed     = false;
    markTaken     = true;
  }
}

}  // namespace

void encoderBegin() {
  pinMode(PIN_ENCODER, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER), onEdge, CHANGE);
}

void encoderUpdate() {
  noInterrupts();
  uint32_t c      = edgeCount;
  uint32_t lastUs = lastEdgeUs;
  uint32_t perUs  = lastPeriodUs;
  interrupts();

  if (c < 2 || perUs == 0 || (uint32_t)(micros() - lastUs) > ENC_TIMEOUT_US) {
    filteredRpm  = 0.0f;
    lastSeenEdge = c;
    periodCount  = 0;
    periodIndex  = 0;
    return;
  }

  if (c != lastSeenEdge) {
    lastSeenEdge = c;
    if (perUs > ENC_TIMEOUT_US) return;     // gap left over from a stop, not a speed
    periods[periodIndex] = perUs;
    periodIndex = (periodIndex + 1) % ENC_MEDIAN_N;
    if (periodCount < ENC_MEDIAN_N) periodCount++;
    float rpm = 60.0e6f / ((float)TICKS_PER_REV * (float)medianPeriod());
    if (filteredRpm <= 0.0f) {
      filteredRpm = rpm;
    } else {
      filteredRpm += ENC_RPM_ALPHA * (rpm - filteredRpm);
    }
  }
}

uint32_t encoderEdges() {
  noInterrupts();
  uint32_t c = edgeCount;
  interrupts();
  return c;
}

uint32_t encoderRejected() {
  noInterrupts();
  uint32_t c = rejectedCount;
  interrupts();
  return c;
}

float encoderRpm() {
  return filteredRpm;
}

void encoderResetRevs() {
  revZeroEdges = encoderEdges();
}

uint32_t encoderRevCount() {
  return (encoderEdges() - revZeroEdges) / TICKS_PER_REV;
}

void encoderMarkWindow() {
  noInterrupts();
  markTaken = false;
  markArmed = true;
  interrupts();
}

bool encoderWindow(uint32_t& intervals, uint32_t& spanUs) {
  noInterrupts();
  bool     taken = markTaken;
  uint32_t c     = edgeCount;
  uint32_t t     = lastEdgeUs;
  uint32_t mc    = markEdgeCount;
  uint32_t mt    = markEdgeUs;
  interrupts();
  if (!taken) {
    intervals = 0;
    spanUs    = 0;
    return false;
  }
  intervals = c - mc;
  spanUs    = t - mt;
  return true;
}

float encoderRpmFromSpan(uint32_t intervals, uint32_t spanUs) {
  if (intervals == 0 || spanUs == 0) return 0.0f;
  return (60.0e6f * (float)intervals) / ((float)TICKS_PER_REV * (float)spanUs);
}