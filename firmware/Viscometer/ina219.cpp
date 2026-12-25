// Module: ina219         Owner: lead
#include "ina219.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>
#include <math.h>

namespace {
constexpr uint8_t REG_CONFIG = 0x00;
constexpr uint8_t REG_SHUNT  = 0x01;
constexpr uint8_t REG_BUS    = 0x02;

// 32V bus range, +/-320mV shunt PGA (/8), 128-sample averaging (68 ms) to smooth PWM ripple, continuous mode
constexpr uint16_t CFG_32V_320MV_CONT = 0x3FFF;

float    busVolts     = NAN;
float    filteredMa   = NAN;
uint32_t lastValidMs  = 0;
uint32_t lastPollMs   = 0;
bool     configured   = false;

bool writeReg16(uint8_t reg, uint16_t val) {
  Wire.beginTransmission(INA219_I2C_ADDR);
  Wire.write(reg);
  Wire.write((uint8_t)(val >> 8));
  Wire.write((uint8_t)(val & 0xFF));
  return Wire.endTransmission() == 0;
}

bool readReg16(uint8_t reg, uint16_t& outVal) {
  Wire.beginTransmission(INA219_I2C_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom(INA219_I2C_ADDR, (uint8_t)2) != 2) {
    return false;
  }
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();
  outVal = ((uint16_t)hi << 8) | lo;
  return true;
}
}  // namespace

bool ina219Begin() {
  Wire.begin();
  Wire.setClock(100000UL);             // the LCD backpack (PCF8574) is a 100 kHz part
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(3000, true);     // motor noise must not hang the bus forever
#endif
  configured = writeReg16(REG_CONFIG, CFG_32V_320MV_CONT);
  return configured;
}

void ina219Update() {
  uint32_t now = millis();
  if (now - lastPollMs < 20) {  // 50 Hz poll rate
    return;
  }
  lastPollMs = now;

  if (!configured) {
    configured = writeReg16(REG_CONFIG, CFG_32V_320MV_CONT);
    if (!configured) return;
  }

  uint16_t rawShunt = 0;
  uint16_t rawBus   = 0;
  if (!readReg16(REG_SHUNT, rawShunt) || !readReg16(REG_BUS, rawBus)) {
    configured = false;
    return;
  }

  // Shunt LSB = 10 uV = 1e-5 V; I_mA = (V_shunt / R_shunt) * 1000
  int16_t signedShunt = (int16_t)rawShunt;
  float   instMa      = ((float)signedShunt * 0.01f) / INA219_SHUNT_OHMS;

  // Bus bits [15:3], LSB = 4 mV
  busVolts = (float)(rawBus >> 3) * 0.004f;

  if (isnan(filteredMa)) {
    filteredMa = instMa;
  } else {
    filteredMa += INA219_EMA_ALPHA * (instMa - filteredMa);
  }
  lastValidMs = now;
}

bool ina219Ready() {
  return !isnan(filteredMa) && ((millis() - lastValidMs) <= INA219_TIMEOUT_MS);
}

float ina219BusV() {
  return ina219Ready() ? busVolts : NAN;
}

float ina219CurrentMa() {
  return ina219Ready() ? filteredMa : NAN;
}
