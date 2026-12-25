// Module: scale          Owner: lead
#include "scale.h"
#include "calibration.h"
#include "config.h"
#include <Arduino.h>
#include <math.h>

namespace {
int32_t  latestRaw     = 0;
int32_t  tareOffset    = 0;
int32_t  bootOffset    = 0;        // first tare after power-on (empty platform)
bool     haveBoot      = false;
float    slopeGPerCnt  = SCALE_CAL_K_G_PER_CNT;
uint32_t lastSampleMs  = 0;
bool     hasSample     = false;

bool     taring        = false;
uint8_t  tareCount     = 0;
int64_t  tareAccum     = 0;

int32_t readHx711ChannelA128() {
  uint32_t raw = 0;
  noInterrupts();  // prevent ISR (>60 us) from putting HX711 into power-down
  for (uint8_t i = 0; i < 24; i++) {
    digitalWrite(PIN_HX711_MASS_SCK, HIGH);
    delayMicroseconds(1);
    raw = (raw << 1) | (uint32_t)digitalRead(PIN_HX711_MASS_DT);
    digitalWrite(PIN_HX711_MASS_SCK, LOW);
    delayMicroseconds(1);
  }
  // 25th pulse = Channel A, gain 128
  digitalWrite(PIN_HX711_MASS_SCK, HIGH);
  delayMicroseconds(1);
  digitalWrite(PIN_HX711_MASS_SCK, LOW);
  delayMicroseconds(1);
  interrupts();

  if (raw & 0x800000UL) {
    raw |= 0xFF000000UL;
  }
  return (int32_t)raw;
}
}  // namespace

void scaleBegin() {
  pinMode(PIN_HX711_MASS_DT,  INPUT);
  pinMode(PIN_HX711_MASS_SCK, OUTPUT);
  digitalWrite(PIN_HX711_MASS_SCK, LOW);
  slopeGPerCnt = SCALE_CAL_K_G_PER_CNT;
  scaleStartTare();
}

void scaleUseBootZero() {
  if (haveBoot) { tareOffset = bootOffset; taring = false; }
}

void scaleStartTare() {
  taring    = true;
  tareCount = 0;
  tareAccum = 0;
}

bool scaleTaring() { return taring; }

void scaleUpdate() {
  if (digitalRead(PIN_HX711_MASS_DT) != LOW) {
    return;
  }

  latestRaw    = readHx711ChannelA128();
  lastSampleMs = millis();
  hasSample    = true;

  if (taring) {
    tareAccum += latestRaw;
    tareCount++;
    if (tareCount >= SCALE_TARE_SAMPLES) {
      tareOffset = (int32_t)(tareAccum / (int64_t)tareCount);
      taring     = false;
      if (!haveBoot) { bootOffset = tareOffset; haveBoot = true; }
    }
  }
}

bool scaleReady() {
  return hasSample && ((millis() - lastSampleMs) <= SCALE_TIMEOUT_MS);
}

int32_t scaleRaw()    { return latestRaw; }
int32_t scaleOffset() { return tareOffset; }
int32_t scaleNetRaw() { return latestRaw - tareOffset; }

void scaleSetSlope(float k) {
  slopeGPerCnt = k;
}

bool scaleCalibrate(const float* raw, const float* massG, int n) {
  LoadCellCal cal;
  if (!fitLoadCell(raw, massG, n, cal) || cal.k == 0.0f) {
    return false;
  }
  slopeGPerCnt = cal.k;
  return true;
}

float scaleMassG() {
  if (!scaleReady() || taring || slopeGPerCnt == 0.0f) {
    return NAN;
  }
  return slopeGPerCnt * (float)(latestRaw - tareOffset);
}