// Module: temp           Owner: lead
#include "temp.h"
#include "config.h"
#include <Arduino.h>
#include <OneWire.h>
#include <math.h>

namespace {
OneWire  ds(PIN_DS18B20);
float    latestTempC   = NAN;
uint32_t convStartMs   = 0;
uint32_t lastValidMs   = 0;
bool     converting    = false;
bool     sawFirstValid = false;

void startConversion() {
  if (!ds.reset()) {
    converting = false;
    return;
  }
  ds.skip();          // Skip ROM (single DS18B20 on D10)
  ds.write(0x44, 0);  // Convert T (external 5V power, not parasite)
  convStartMs = millis();
  converting  = true;
}

bool readScratchpadC(float& outC) {
  if (!ds.reset()) {
    return false;
  }
  ds.skip();
  ds.write(0xBE);     // Read Scratchpad

  uint8_t data[9];
  for (uint8_t i = 0; i < 9; i++) {
    data[i] = ds.read();
  }

  // A shorted or floating data line reads all zeros, and that passes the CRC.
  // A real DS18B20 always has the low 5 bits of its config byte set.
  if ((data[4] & 0x1F) != 0x1F) {
    return false;
  }

  if (OneWire::crc8(data, 8) != data[8]) {
    return false;
  }

  int16_t raw = (int16_t)(((uint16_t)data[1] << 8) | data[0]);

  // Raw 0x0550 (85.0 C) is the DS18B20 power-on reset register value before first conversion
  if (!sawFirstValid && raw == 0x0550) {
    return false;
  }

  float c = (float)raw * 0.0625f;
  if (c < TEMP_MIN_VALID_C || c > TEMP_MAX_VALID_C) {
    return false;
  }

  outC = c;
  return true;
}
}  // namespace

void tempBegin() {
  startConversion();
}

void tempUpdate() {
  uint32_t now = millis();

  if (!converting) {
    // Retry starting a conversion every 250 ms if sensor was disconnected
    if (now - convStartMs >= 250) {
      convStartMs = now;
      startConversion();
    }
    return;
  }

  if (now - convStartMs < TEMP_CONV_MS) {
    return;
  }

  float c = NAN;
  if (readScratchpadC(c)) {
    latestTempC   = c;
    lastValidMs   = now;
    sawFirstValid = true;
  }

  startConversion();
}

bool tempReady() {
  return sawFirstValid && !isnan(latestTempC) && ((millis() - lastValidMs) <= TEMP_TIMEOUT_MS);
}

float tempC() {
  return tempReady() ? latestTempC : NAN;
}