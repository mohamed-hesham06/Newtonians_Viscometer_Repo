// =====================================================================
//  MOTOR + ENCODER (DEBOUNCED) + PI + INA219 + I2C CHECK
//  Arduino Nano + L298N
//
//    Encoder LM393 : D2 (INT0), 20 slots
//    L298N         : IN1=D8, IN2=D7, EN(PWM)=D9
//    INA219        : SDA=A4, SCL=A5, VCC=5V, GND (address 0x40)
//                    VIN+ / VIN- in series with the motor
//    I2C check     : type  i2c
//
//  Serial Monitor: 115200 baud, line ending "Newline". Type  help
// =====================================================================
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <Wire.h>

// Structs must stay above all functions for Arduino IDE prototype generation
struct WindowStats { float mean; float sd; float seMean; int mn; int mx; uint16_t count; };
struct ErrorBand   { float wcA; float rssA; };

// ---- Pins ----
const uint8_t PIN_ENCODER   = 2;
const uint8_t PIN_MOTOR_IN1 = 8;
const uint8_t PIN_MOTOR_IN2 = 7;
const uint8_t PIN_MOTOR_EN  = 9;

// ---- Encoder (leaky-integrator debounce + period filter) ----
const uint32_t ENC_POLL_US = 500;   // sample D2 every 0.5 ms
uint8_t  encDebounceN = 14;         // 14 * 0.5 ms = 7 ms (blocks chatter, PWM & ~100 Hz)
                                    //   change live: debounce <1..60>
uint16_t ticksPerRev  = 20;
uint32_t minEdgeUs    = 25000;      // min accepted period = 25 ms (max 120 rpm @ 20 slots)
uint32_t timeoutUs    = 600000;     // 600 ms with no clean pulse -> 0 rpm
float    rpmAlpha     = 0.30f;
uint8_t  rpmWindow    = 6;
uint8_t  edgeRatioPct = 50;

// ---- Motor ----
bool     motorReverse = false;
float    maxRpm       = 77.0f;      // listed value, re-measure with sweep
uint8_t  minDuty      = 31;
uint8_t  kickDuty     = 95;
uint32_t kickMs       = 250;
uint32_t stallGraceMs = 1500;
bool     stallCheck   = true;       // set stallcheck 0 if testing while sensor is noisy

uint8_t  appliedDuty  = 0;          // current PWM duty

// ---- PI ----
float    Kp             = 0.35f;
float    Ki             = 0.80f;
uint32_t ctrlIntervalMs = 50;

// ---- Stream ----
bool     streamAlways = false;

// ---- INA219 ----
const uint8_t  INA_ADDR       = 0x40;
const uint8_t  INA_REG_CONFIG = 0x00;
const uint8_t  INA_REG_SHUNT  = 0x01;    // 10 uV per count
const uint8_t  INA_REG_BUS    = 0x02;    // bits 15..3, 4 mV per count
// 32 V range, +/-320 mV shunt, shunt = 4 averaged samples (2.13 ms, about one PWM period)
const uint16_t INA_CONFIG     = 0x39D7;
const float    SHUNT_LSB_V    = 10e-6f;
const float    MAX_MOTOR_A    = 1.30f;
const float    OFFSET_ERR_A   = 0.002f;  // estimate, after izero
const float    GAIN_ERR_FRAC  = 0.020f;  // estimate, chip + shunt resistor
const uint16_t ZERO_WINDOW_MS = 500;
const uint32_t INA_SAMPLE_US  = 3000;    // just longer than one conversion cycle

const uint8_t  NUM_DUMMY = 6;
const float    DUMMY_I_A[NUM_DUMMY] = { 0.10f, 0.30f, 0.50f, 0.80f, 1.00f, 1.30f };

float    shuntOhm     = 0.100f;     // marked R100 on most modules
uint16_t currWindowMs = 100;
float    zeroRaw      = 0.0f;
float    currPolarity = 1.0f;
float    ktNmPerA     = 0.040f;     // DUMMY torque constant
float    iNoLoadA     = 0.10f;      // DUMMY no-load current
float    gearRatio    = 1.0f;
float    gearEff      = 1.0f;
float    iTheoA       = 0.80f;
bool     detailStream = false;

// ---- Display & test settings ----
float    bootTargetRpm = 0;
uint32_t printMs       = 2000;      // display once every 2 s (cmd: print <ms>)
bool     streamOn      = true;
float    stepRpmA      = 30;
float    stepRpmB      = 60;
uint16_t stepSeconds   = 8;
int      sweepStep     = 10;
uint32_t sweepHoldMs   = 2500;

// =====================================================================
//  ENCODER  (7 ms leaky integrator + raw Hz noise monitor)
// =====================================================================
volatile uint32_t rawEdgeCount = 0; // diagnostic count of ALL raw rises on D2
uint32_t rawRatePrev  = 0;
uint32_t rawRateMs    = 0;
float    rawHz        = 0.0f;

uint32_t encLastPollUs    = 0;
uint8_t  encIntegrator    = 0;
bool     encDebouncedHigh = false;

uint32_t edgeCount     = 0;
uint32_t lastEdgeUs    = 0;
uint32_t lastPeriodUs  = 0;
uint32_t rejectedCount = 0;
uint32_t edgeTimes[32];
uint8_t  runEdges      = 0;
float    filteredRpm   = 0.0f;
uint32_t lastSeenEdge  = 0;

void onRawEdge() {
  rawEdgeCount++;
}

void recordCleanEdge(uint32_t now) {
  if (edgeCount != 0) {
    uint32_t dt = (uint32_t)(now - lastEdgeUs);
    if (dt >= timeoutUs) {
      lastPeriodUs = 0;
      runEdges = 0;
    } else {
      if (dt < minEdgeUs) { rejectedCount++; return; }
      if (edgeRatioPct && lastPeriodUs &&
          (dt * 100UL) < (lastPeriodUs * (uint32_t)edgeRatioPct)) {
        rejectedCount++;
        return;
      }
      lastPeriodUs = dt;
    }
  }
  lastEdgeUs = now;
  edgeCount++;
  if (runEdges < 255) runEdges++;
  edgeTimes[edgeCount & 31] = now;
}

void testEncoderUpdate() {
  // 1) Fixed-rate leaky-integrator debounce (runs in loop, immune to brief glitches)
  uint32_t nowUs = micros();
  if ((uint32_t)(nowUs - encLastPollUs) >= ENC_POLL_US) {
    if ((uint32_t)(nowUs - encLastPollUs) > 5000UL) encLastPollUs = nowUs;
    else                                            encLastPollUs += ENC_POLL_US;

    if (digitalRead(PIN_ENCODER) == HIGH) {
      if (encIntegrator < encDebounceN) encIntegrator++;
    } else {
      if (encIntegrator > 0) encIntegrator--;
    }

    if (!encDebouncedHigh && encIntegrator >= encDebounceN) {
      encDebouncedHigh = true;
      recordCleanEdge(nowUs);
    } else if (encDebouncedHigh && encIntegrator == 0) {
      encDebouncedHigh = false;
    }
  }

  // 2) Update raw D2 pulse frequency every 1 s (noise diagnostic)
  uint32_t nowMs = millis();
  if ((uint32_t)(nowMs - rawRateMs) >= 1000UL) {
    noInterrupts();
    uint32_t r = rawEdgeCount;
    interrupts();
    rawHz = (float)(r - rawRatePrev) * 1000.0f / (float)(nowMs - rawRateMs);
    rawRatePrev = r;
    rawRateMs = nowMs;
  }

  // 3) Compute windowed, smoothed RPM from clean edges
  if (edgeCount < 2 || runEdges < 2 || (uint32_t)(nowUs - lastEdgeUs) > timeoutUs) {
    filteredRpm = 0.0f;
    lastSeenEdge = edgeCount;
    return;
  }
  if (edgeCount != lastSeenEdge) {
    lastSeenEdge = edgeCount;
    uint8_t k = runEdges - 1;
    if (k > rpmWindow) k = rpmWindow;
    uint32_t span = (uint32_t)(edgeTimes[edgeCount & 31] - edgeTimes[(edgeCount - k) & 31]);
    if (span == 0) return;
    float instRpm = 60.0e6f * (float)k / ((float)ticksPerRev * (float)span);
    if (filteredRpm <= 0.0f) filteredRpm = instRpm;
    else                     filteredRpm += rpmAlpha * (instRpm - filteredRpm);
  }
}

uint32_t testEncoderEdges() { return edgeCount; }
bool encNoiseDetected() {
  float expectedHz = filteredRpm * (float)ticksPerRev / 60.0f;
  return (rawHz > expectedHz * 2.0f + 15.0f);
}

// =====================================================================
//  I2C CHECK
// =====================================================================
void runI2cCheck() {
  // An idle bus must read HIGH on both lines
  Wire.end();
  pinMode(SDA, INPUT_PULLUP);
  pinMode(SCL, INPUT_PULLUP);
  delayMicroseconds(50);
  bool sdaOk = digitalRead(SDA);
  bool sclOk = digitalRead(SCL);
  if (!sdaOk || !sclOk) {
    Serial.print(F("I2C bus stuck LOW:"));
    if (!sdaOk) Serial.print(F(" SDA(A4)"));
    if (!sclOk) Serial.print(F(" SCL(A5)"));
    Serial.println(F(". Check wiring and sensor power."));
    return;
  }

  Wire.begin();
  Wire.setWireTimeout(3000, true);   // never hang on a bad bus
  uint8_t found = 0;
  for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("I2C device at 0x"));
      if (addr < 16) Serial.print('0');
      Serial.println(addr, HEX);
      found++;
    }
  }
  if (!found) Serial.println(F("No I2C device found. Check VCC, GND, SDA=A4, SCL=A5."));
}

// =====================================================================
//  CURRENT (INA219)
// =====================================================================
WindowStats lastIna = { 0.0f, 0.0f, 0.0f, 0, 0, 0 };
bool     hasInaWindow  = false;
bool     inaOk         = false;
float    busVolts      = 0.0f;
float    inaMean       = 0.0f;
float    inaM2         = 0.0f;
int      inaMin        = 32767;
int      inaMax        = -32768;
uint16_t inaCount      = 0;
uint32_t inaWinStartMs = 0;
uint32_t inaLastUs     = 0;
uint32_t inaRetryMs    = 0;

float ampsPerCount() { return SHUNT_LSB_V / shuntOhm; }
float quantErrA()    { return 0.5f * ampsPerCount(); }

bool inaWrite(uint8_t reg, uint16_t val) {
  Wire.beginTransmission(INA_ADDR);
  Wire.write(reg);
  Wire.write((uint8_t)(val >> 8));
  Wire.write((uint8_t)(val & 0xFF));
  return Wire.endTransmission() == 0;
}

bool inaRead(uint8_t reg, uint16_t &val) {
  Wire.beginTransmission(INA_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(INA_ADDR, (uint8_t)2) != 2) return false;
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();
  val = ((uint16_t)hi << 8) | lo;
  return true;
}

void resetInaAccumulator() {
  inaMean = 0.0f; inaM2 = 0.0f; inaMin = 32767; inaMax = -32768; inaCount = 0;
  inaWinStartMs = millis();
}

void inaBegin() {
  Wire.begin();
  Wire.setClock(400000);
  Wire.setWireTimeout(3000, true);   // never hang on a noisy or broken bus
  inaOk = inaWrite(INA_REG_CONFIG, INA_CONFIG);
  hasInaWindow = false;
  resetInaAccumulator();
}

void inaLost() {
  inaOk = false;
  hasInaWindow = false;
  resetInaAccumulator();
  Serial.println(F("INA219 NOT RESPONDING: type i2c with motor stopped"));
}

void addSample(float &mean, float &m2, int &mn, int &mx, uint16_t &count, int raw) {
  count++;
  float delta = (float)raw - mean;
  mean += delta / (float)count;
  m2 += delta * ((float)raw - mean);
  if (raw < mn) mn = raw;
  if (raw > mx) mx = raw;
}

WindowStats blockingSampleWindow(uint16_t windowMs) {
  WindowStats st = { 0.0f, 0.0f, 0.0f, 32767, -32768, 0 };
  uint32_t tStart = millis();
  float m2 = 0.0f;
  do {
    delayMicroseconds(INA_SAMPLE_US);
    uint16_t v;
    if (!inaRead(INA_REG_SHUNT, v)) { st.count = 0; return st; }
    addSample(st.mean, m2, st.mn, st.mx, st.count, (int16_t)v);
  } while ((uint32_t)(millis() - tStart) < windowMs);
  if (st.count > 1) {
    st.sd     = sqrtf(m2 / (float)(st.count - 1));
    st.seMean = st.sd / sqrtf((float)st.count);
  }
  return st;
}

void testCurrentUpdate() {
  if (!inaOk) {                       // retry once a second
    if (millis() - inaRetryMs >= 1000UL) {
      inaRetryMs = millis();
      inaOk = inaWrite(INA_REG_CONFIG, INA_CONFIG);
      if (inaOk) { resetInaAccumulator(); Serial.println(F("INA219 connected")); }
    }
    return;
  }
  uint32_t nowUs = micros();
  if ((uint32_t)(nowUs - inaLastUs) >= INA_SAMPLE_US) {
    inaLastUs = nowUs;
    uint16_t v;
    if (!inaRead(INA_REG_SHUNT, v)) { inaLost(); return; }
    addSample(inaMean, inaM2, inaMin, inaMax, inaCount, (int16_t)v);
  }
  if (inaCount > 0 && (uint32_t)(millis() - inaWinStartMs) >= currWindowMs) {
    lastIna.mean   = inaMean;
    lastIna.mn     = inaMin;
    lastIna.mx     = inaMax;
    lastIna.count  = inaCount;
    lastIna.sd     = (inaCount > 1) ? sqrtf(inaM2 / (float)(inaCount - 1)) : 0.0f;
    lastIna.seMean = lastIna.sd / sqrtf((float)inaCount);
    hasInaWindow   = true;
    uint16_t v;
    if (inaRead(INA_REG_BUS, v)) busVolts = (float)(v >> 3) * 0.004f;
    resetInaAccumulator();
  }
}

ErrorBand computeError(float currentA) {
  float g = GAIN_ERR_FRAC * fabsf(currentA);
  float q = quantErrA();
  ErrorBand e;
  e.wcA  = q + OFFSET_ERR_A + g;
  e.rssA = sqrtf(q * q + OFFSET_ERR_A * OFFSET_ERR_A + g * g);
  return e;
}

float torqueScaleNmPerA()  { return ktNmPerA * gearRatio * gearEff; }
float currentMeasA()       { return hasInaWindow ? (currPolarity * (lastIna.mean - zeroRaw) * ampsPerCount()) : 0.0f; }
float currTorqueEmMNm()    { return currentMeasA() * torqueScaleNmPerA() * 1000.0f; }
// Shaft torque magnitude: T = (|I| - I0) * kt * gear * eff. Zero when the motor is off.
float currTorqueShaftMNm() {
  float loadA = fabsf(currentMeasA()) - iNoLoadA;
  if (appliedDuty == 0 || loadA <= 0.0f) return 0.0f;
  return loadA * torqueScaleNmPerA() * 1000.0f;
}

void runCurrentZero() {
  Serial.println(F("Zeroing INA219 (motor OFF)..."));
  WindowStats z = blockingSampleWindow(ZERO_WINDOW_MS);
  if (z.count == 0) { inaLost(); return; }
  zeroRaw = z.mean;
  lastIna = z;
  hasInaWindow = true;
  resetInaAccumulator();
  inaLastUs = micros();
  Serial.print(F("zero offset = ")); Serial.print(zeroRaw * ampsPerCount() * 1000.0f, 1);
  Serial.print(F(" mA  noise = "));  Serial.print(z.sd * ampsPerCount() * 1000.0f, 1); Serial.println(F(" mA"));
  if (fabsf(zeroRaw * ampsPerCount()) > 0.020f) {
    Serial.println(F("WARNING: current flowing at zero. Check wiring."));
  }
}

void printDummyTable() {
  float s = torqueScaleNmPerA() * 1000.0f;
  Serial.println(F("=== DUMMY ERROR TABLE ===  I  err_rss  err_wc  T_em  T_shaft [mN*m]"));
  for (uint8_t i = 0; i < NUM_DUMMY; i++) {
    float I = DUMMY_I_A[i];
    ErrorBand e = computeError(I);
    Serial.print(I, 2);      Serial.print(F("A  "));
    Serial.print(e.rssA, 3); Serial.print(F("  "));
    Serial.print(e.wcA, 3);  Serial.print(F("  "));
    Serial.print(I * s, 1);  Serial.print(F("  "));
    Serial.println((I - iNoLoadA) * s, 1);
  }
}

// =====================================================================
//  MOTOR + PI
// =====================================================================
bool     closedLoop   = false;
bool     stalledFlag  = false;
bool     sweepActive  = false;
float    targetSpeed  = 0.0f;
float    integralTerm = 0.0f;
uint32_t lastCtrlMs   = 0;
uint32_t startMs      = 0;

uint8_t clampDuty(float val) {
  if (val < (float)minDuty) return minDuty;
  if (val > 255.0f) return 255;
  return (uint8_t)(val + 0.5f);
}

void applyDuty(uint8_t duty) {
  if (duty == 0) {
    digitalWrite(PIN_MOTOR_EN,  LOW);
    digitalWrite(PIN_MOTOR_IN1, LOW);
    digitalWrite(PIN_MOTOR_IN2, LOW);
    appliedDuty = 0;
    return;
  }
  digitalWrite(PIN_MOTOR_IN1, motorReverse ? LOW  : HIGH);
  digitalWrite(PIN_MOTOR_IN2, motorReverse ? HIGH : LOW);
  analogWrite(PIN_MOTOR_EN, duty);
  appliedDuty = duty;
}

void testMotorOff() {
  closedLoop = false;
  targetSpeed = 0.0f;
  integralTerm = 0.0f;
  applyDuty(0);
}

void testMotorSetDuty(uint8_t duty) {
  if (duty == 0) { testMotorOff(); return; }
  if (appliedDuty == 0) startMs = millis();
  stalledFlag = false;
  closedLoop  = false;
  targetSpeed = 0.0f;
  applyDuty(duty);
}

void testMotorSetTargetRpm(float rpm) {
  if (rpm <= 0.0f) { testMotorOff(); return; }
  if (rpm > maxRpm) rpm = maxRpm;
  bool wasStopped = (appliedDuty == 0);
  bool wasOpen    = !closedLoop;
  stalledFlag = false;
  targetSpeed = rpm;
  closedLoop  = true;

  float ff = (rpm / maxRpm) * 255.0f;
  if (ff < (float)minDuty) ff = (float)minDuty;
  if (ff > 255.0f) ff = 255.0f;

  if (wasStopped) {
    integralTerm = ff;
    startMs = millis();
    lastCtrlMs = startMs;
    applyDuty(kickDuty > (uint8_t)ff ? kickDuty : (uint8_t)ff);
  } else if (wasOpen) {
    integralTerm = appliedDuty;
    lastCtrlMs = millis();
  }
}

void testMotorUpdate() {
  if (appliedDuty == 0) return;
  uint32_t now = millis();

  if (stallCheck && !sweepActive && (now - startMs) >= stallGraceMs && filteredRpm <= 0.0f) {
    stalledFlag = true;
    testMotorOff();
    return;
  }
  if (!closedLoop || targetSpeed <= 0.0f) return;
  if (now - lastCtrlMs < ctrlIntervalMs) return;
  float dt = (float)(now - lastCtrlMs) * 0.001f;
  lastCtrlMs = now;
  if ((now - startMs) < kickMs && filteredRpm < (targetSpeed * 0.5f)) return;

  float error = targetSpeed - filteredRpm;
  integralTerm = constrain(integralTerm + Ki * error * dt, (float)minDuty, 255.0f);
  applyDuty(clampDuty(integralTerm + Kp * error));
}

// =====================================================================
//  REPORTS
// =====================================================================
void printCurrentDetail() {
  if (!hasInaWindow) { Serial.println(F("INA219: no data")); return; }
  float iMeas = currentMeasA();
  ErrorBand e = computeError(iMeas);
  Serial.print(F("rpm="));         Serial.print(filteredRpm, 1);
  Serial.print(F(" duty="));       Serial.print(appliedDuty);
  Serial.print(F(" rawHz="));      Serial.print(rawHz, 1);
  Serial.print(F(" e="));          Serial.print(edgeCount);
  Serial.print(F(" rej="));        Serial.print(rejectedCount);
  Serial.print(F(" | Vbus="));     Serial.print(busVolts, 2);
  Serial.print(F(" shunt_mV="));   Serial.print(lastIna.mean * SHUNT_LSB_V * 1000.0f, 2);
  Serial.print(F(" ["));           Serial.print(lastIna.mn * SHUNT_LSB_V * 1000.0f, 1);
  Serial.print(F(" .. "));         Serial.print(lastIna.mx * SHUNT_LSB_V * 1000.0f, 1);
  Serial.print(F("] I="));         Serial.print(iMeas, 3);
  Serial.print(F(" +/-"));         Serial.print(e.wcA, 3);
  Serial.print(F("A | T_em="));    Serial.print(currTorqueEmMNm(), 2);
  Serial.print(F(" T_sh="));       Serial.print(currTorqueShaftMNm(), 2);
  Serial.print(F(" mN*m | theo=")); Serial.print(iTheoA, 2);
  Serial.print(F("A diff="));      Serial.print(iMeas - iTheoA, 3);
  if (fabsf(iMeas) > MAX_MOTOR_A) Serial.print(F(" [OVER 1.3A!]"));
  if (iMeas < -0.02f)             Serial.print(F(" [NEG? pol]"));
  if (lastIna.mx >= 32000 || lastIna.mn <= -32000) Serial.print(F(" [SHUNT SATURATED]"));
  if (encNoiseDetected())         Serial.print(F(" [NOISE]"));
  Serial.println();
}

void printTorque() {
  if (!hasInaWindow) { Serial.println(F("INA219: no data")); return; }
  float t = currTorqueShaftMNm();
  Serial.print(F("I="));          Serial.print(currentMeasA(), 3);
  Serial.print(F("A  I0="));      Serial.print(iNoLoadA, 3);
  Serial.print(F("A  T="));       Serial.print(t, 2);
  Serial.print(F(" mN*m = "));    Serial.print(t / 98.0665f, 3);
  Serial.print(F(" kg*cm  Pmech="));
  Serial.print(t * 0.001f * filteredRpm * 0.1047198f, 3);
  Serial.println(F(" W"));
}

// Calibration needs a running motor and a valid current reading
bool readyForCal() {
  if (appliedDuty > 0 && filteredRpm > 0.0f && hasInaWindow) return true;
  Serial.println(F("Run the motor first (duty or rpm) and let it settle."));
  return false;
}

void printReading() {
  // Kept under 64 bytes so Serial TX buffer doesn't block the loop
  Serial.print(F("rpm="));    Serial.print(filteredRpm, 1);
  Serial.print(F(" tgt="));   Serial.print(closedLoop ? targetSpeed : 0.0f, 1);
  Serial.print(F(" d="));     Serial.print(appliedDuty);
  Serial.print(F(" I="));
  if (hasInaWindow) Serial.print(currentMeasA(), 3);
  else              Serial.print(F("--"));
  Serial.print(F("A T="));
  if (hasInaWindow) Serial.print(currTorqueShaftMNm(), 1);
  else              Serial.print(F("--"));
  Serial.print(F("mNm"));
  if (encNoiseDetected()) Serial.print(F(" [NOISE]"));
  Serial.println();
}

// =====================================================================
//  TESTS
// =====================================================================
bool     stepActive = false, stepOnB = false;
uint32_t stepLastMs = 0;
bool     sweepFirst = true;
int      sweepDuty = 255, sweepLastRunning = 0;
float    sweepMaxRpm = 0;
uint32_t sweepLastMs = 0;

void stopTests() { stepActive = false; sweepActive = false; }

void runTests() {
  uint32_t now = millis();

  if (stepActive && now - stepLastMs >= (uint32_t)stepSeconds * 1000UL) {
    stepLastMs = now;
    stepOnB = !stepOnB;
    testMotorSetTargetRpm(stepOnB ? stepRpmB : stepRpmA);
    Serial.print(F("STEP -> target ")); Serial.println(stepOnB ? stepRpmB : stepRpmA, 1);
  }

  if (sweepActive && now - sweepLastMs >= sweepHoldMs) {
    sweepLastMs = now;
    float r = filteredRpm;
    Serial.print(F("SWEEP duty=")); Serial.print(sweepDuty);
    Serial.print(F("  rpm="));      Serial.print(r, 1);
    Serial.print(F("  I="));        Serial.print(currentMeasA(), 3);
    Serial.print(F("  rawHz="));    Serial.println(rawHz, 1);
    if (sweepFirst) { sweepMaxRpm = r; sweepFirst = false; }
    if (r > 0.0f) sweepLastRunning = sweepDuty;

    if (r <= 0.0f || sweepDuty - sweepStep < 1) {
      testMotorOff();
      sweepActive = false;
      Serial.print(F("SWEEP DONE. max rpm = ")); Serial.print(sweepMaxRpm, 1);
      Serial.print(F("  lowest duty = "));       Serial.println(sweepLastRunning);
    } else {
      sweepDuty -= sweepStep;
      testMotorSetDuty((uint8_t)sweepDuty);
    }
  }
}

// =====================================================================
//  SERIAL COMMANDS
// =====================================================================
void printHelp() {
  Serial.println(F("\n=== COMMANDS ==="));
  Serial.println(F("duty <0-255>  open-loop PWM      rpm <x>  closed-loop    stop  motor off"));
  Serial.println(F("status  zero  sweep  step [A B s]"));
  Serial.println(F("print <ms>  plot <0/1>  detail <0/1>  always <0/1>"));
  Serial.println(F("debounce <1..60> (x0.5ms, def 14=7ms)  minedge <us>  ratio <0..100>"));
  Serial.println(F("izero  curr  table  theo <A>  kt <v>  i0 <A>  gear <r> <eff>  pol  iwin <ms>  shunt <ohm>"));
  Serial.println(F("i2c (scan bus, motor stopped)"));
  Serial.println(F("tq  i0cal  ktcal <g> <radius_mm>"));
  Serial.println(F("kp ki interval min kick kickms max grace stallcheck rev"));
  Serial.println(F("slots alpha window timeout sweepstep sweephold"));
}

void printStatus() {
  noInterrupts();
  uint32_t rTotal = rawEdgeCount;
  interrupts();
  Serial.println(F("\n=== SETTINGS ==="));
  Serial.print(F("slots="));      Serial.print(ticksPerRev);
  Serial.print(F(" deb="));       Serial.print(encDebounceN);
  Serial.print(F("("));           Serial.print(encDebounceN * 0.5f, 1);
  Serial.print(F("ms) minedge=")); Serial.print(minEdgeUs);
  Serial.print(F(" ratio="));     Serial.print(edgeRatioPct);
  Serial.print(F(" window="));    Serial.print(rpmWindow);
  Serial.print(F(" alpha="));     Serial.println(rpmAlpha, 2);
  Serial.print(F("max="));        Serial.print(maxRpm, 1);
  Serial.print(F(" min="));       Serial.print(minDuty);
  Serial.print(F(" kick="));      Serial.print(kickDuty);
  Serial.print(F(" kp="));        Serial.print(Kp, 2);
  Serial.print(F(" ki="));        Serial.print(Ki, 2);
  Serial.print(F(" stallcheck=")); Serial.print(stallCheck);
  Serial.print(F(" printMs="));   Serial.println(printMs);
  Serial.print(F("kt="));        Serial.print(ktNmPerA, 4);
  Serial.print(F(" i0="));        Serial.print(iNoLoadA, 3);
  Serial.print(F(" shunt="));     Serial.println(shuntOhm, 3);
  Serial.print(F("clean_edges=")); Serial.print(edgeCount);
  Serial.print(F(" turns="));      Serial.print((float)edgeCount / ticksPerRev, 2);
  Serial.print(F(" rej="));        Serial.print(rejectedCount);
  Serial.print(F(" raw_edges="));  Serial.print(rTotal);
  Serial.print(F(" rawHz="));      Serial.println(rawHz, 1);
  printReading();
}

void ack(const __FlashStringHelper* name, float v) {
  Serial.print(F("OK ")); Serial.print(name); Serial.print(F(" = ")); Serial.println(v, 3);
}

void handleCommand(char* line) {
  char* cmd = strtok(line, " ");
  if (!cmd) return;
  for (char* p = cmd; *p; p++) *p = (char)tolower(*p);
  char* a1 = strtok(NULL, " ");
  char* a2 = strtok(NULL, " ");
  char* a3 = strtok(NULL, " ");
  float v1 = a1 ? atof(a1) : 0.0f;
  float v2 = a2 ? atof(a2) : 0.0f;
  float v3 = a3 ? atof(a3) : 0.0f;
  int   n1 = (int)v1;

  if      (!strcmp(cmd, "help"))   printHelp();
  else if (!strcmp(cmd, "status")) printStatus();
  else if (!strcmp(cmd, "stop"))   { stopTests(); testMotorOff(); Serial.println(F("Motor OFF")); }
  else if (!strcmp(cmd, "rpm"))    { stopTests(); testMotorSetTargetRpm(v1); ack(F("target rpm"), targetSpeed); }
  else if (!strcmp(cmd, "duty"))   { stopTests(); testMotorSetDuty((uint8_t)constrain(n1, 0, 255)); ack(F("duty"), appliedDuty); }
  else if (!strcmp(cmd, "step")) {
    if (a1) stepRpmA = v1;
    if (a2) stepRpmB = v2;
    if (a3) stepSeconds = (uint16_t)max(1, (int)v3);
    stopTests();
    stepActive = true; stepOnB = false; stepLastMs = millis();
    testMotorSetTargetRpm(stepRpmA);
    Serial.println(F("STEP test (type stop to end)"));
  }
  else if (!strcmp(cmd, "sweep")) {
    stopTests(); testMotorOff();
    sweepActive = true; sweepFirst = true; sweepDuty = 255; sweepLastRunning = 0;
    sweepLastMs = millis();
    testMotorSetDuty(255);
    Serial.println(F("SWEEP started..."));
  }
  else if (!strcmp(cmd, "zero")) {
    if (appliedDuty > 0) { Serial.println(F("Stop motor first.")); return; }
    edgeCount = 0; rejectedCount = 0; runEdges = 0; lastPeriodUs = 0;
    lastSeenEdge = 0; filteredRpm = 0.0f;
    noInterrupts(); rawEdgeCount = 0; interrupts();
    rawRatePrev = 0; rawRateMs = millis(); rawHz = 0.0f;
    Serial.println(F("Edges zeroed (clean & raw)."));
  }
  else if (!strcmp(cmd, "debounce")) {
    encDebounceN = (uint8_t)constrain(n1, 1, 60);
    if (encIntegrator > encDebounceN) encIntegrator = encDebounceN;
    Serial.print(F("OK debounce = ")); Serial.print(encDebounceN);
    Serial.print(F(" (")); Serial.print(encDebounceN * 0.5f, 1); Serial.println(F(" ms)"));
  }
  else if (!strcmp(cmd, "izero")) {
    if (appliedDuty > 0) Serial.println(F("Stop motor first."));
    else runCurrentZero();
  }
  else if (!strcmp(cmd, "curr"))   printCurrentDetail();
  else if (!strcmp(cmd, "table"))  printDummyTable();
  else if (!strcmp(cmd, "pol"))    { currPolarity = -currPolarity; ack(F("pol"), currPolarity); }
  else if (!strcmp(cmd, "theo"))   { if (a1) iTheoA = v1; ack(F("theo A"), iTheoA); }
  else if (!strcmp(cmd, "kt"))     { if (v1 > 0) ktNmPerA = v1; ack(F("kt"), ktNmPerA); }
  else if (!strcmp(cmd, "i0"))     { if (a1 && v1 >= 0) iNoLoadA = v1; ack(F("i0 A"), iNoLoadA); }
  else if (!strcmp(cmd, "gear")) {
    if (v1 > 0 && v2 > 0 && v2 <= 1) { gearRatio = v1; gearEff = v2; ack(F("gear"), gearRatio); }
    else Serial.println(F("Usage: gear <ratio> <eff 0..1>"));
  }
  else if (!strcmp(cmd, "iwin"))   { currWindowMs = (uint16_t)constrain(n1, 20, 1000); resetInaAccumulator(); ack(F("iwin ms"), currWindowMs); }
  else if (!strcmp(cmd, "shunt"))  { if (v1 > 0) shuntOhm = v1; ack(F("shunt ohm"), shuntOhm); }
  else if (!strcmp(cmd, "tq"))     printTorque();
  else if (!strcmp(cmd, "i0cal")) {      // run with NO load on the shaft
    if (readyForCal()) { iNoLoadA = fabsf(currentMeasA()); ack(F("i0 A"), iNoLoadA); }
  }
  else if (!strcmp(cmd, "ktcal")) {      // ktcal <grams> <pulley radius mm>, while lifting
    if (v1 <= 0 || v2 <= 0) Serial.println(F("Usage: ktcal <grams> <radius_mm>"));
    else if (readyForCal()) {
      float loadA = fabsf(currentMeasA()) - iNoLoadA;
      if (loadA < 0.02f) Serial.println(F("Load too small: use a heavier weight."));
      else {
        float torqueNm = v1 * 0.001f * 9.80665f * v2 * 0.001f;
        ktNmPerA = torqueNm / (loadA * gearRatio * gearEff);
        Serial.print(F("OK kt = ")); Serial.println(ktNmPerA, 4);
      }
    }
  }
  else if (!strcmp(cmd, "detail")) { detailStream = (v1 != 0); ack(F("detail"), detailStream); }
  else if (!strcmp(cmd, "i2c")) {
    if (appliedDuty > 0) Serial.println(F("Stop motor first."));
    else { runI2cCheck(); inaBegin(); }
  }
  else if (!strcmp(cmd, "always"))     { streamAlways = (v1 != 0); ack(F("always"), streamAlways); }
  else if (!strcmp(cmd, "kp"))         { if (a1) Kp = v1; ack(F("Kp"), Kp); }
  else if (!strcmp(cmd, "ki"))         { if (a1) Ki = v1; ack(F("Ki"), Ki); }
  else if (!strcmp(cmd, "interval"))   { ctrlIntervalMs = (uint32_t)max(10, n1); ack(F("interval ms"), ctrlIntervalMs); }
  else if (!strcmp(cmd, "min"))        { if (a1) minDuty = (uint8_t)constrain(n1, 0, 255); ack(F("minDuty"), minDuty); }
  else if (!strcmp(cmd, "kick"))       { if (a1) kickDuty = (uint8_t)constrain(n1, 0, 255); ack(F("kickDuty"), kickDuty); }
  else if (!strcmp(cmd, "kickms"))     { if (a1) kickMs = (uint32_t)max(0, n1); ack(F("kickMs"), kickMs); }
  else if (!strcmp(cmd, "max"))        { if (v1 > 1) maxRpm = v1; ack(F("maxRpm"), maxRpm); }
  else if (!strcmp(cmd, "grace"))      { if (a1) stallGraceMs = (uint32_t)max(0, n1); ack(F("grace ms"), stallGraceMs); }
  else if (!strcmp(cmd, "stallcheck")) { if (a1) stallCheck = (v1 != 0); ack(F("stallCheck"), stallCheck); }
  else if (!strcmp(cmd, "rev"))        { stopTests(); testMotorOff(); motorReverse = (v1 != 0); ack(F("reverse"), motorReverse); }
  else if (!strcmp(cmd, "slots"))      { if (v1 >= 1) ticksPerRev = (uint16_t)v1; ack(F("slots"), ticksPerRev); }
  else if (!strcmp(cmd, "alpha"))      { if (a1) rpmAlpha = constrain(v1, 0.01f, 1.0f); ack(F("alpha"), rpmAlpha); }
  else if (!strcmp(cmd, "window"))     { if (a1) rpmWindow = (uint8_t)constrain(n1, 1, 31); ack(F("window"), rpmWindow); }
  else if (!strcmp(cmd, "ratio"))      { if (a1) edgeRatioPct = (uint8_t)constrain(n1, 0, 100); ack(F("ratio %"), edgeRatioPct); }
  else if (!strcmp(cmd, "minedge"))    { if (a1) { minEdgeUs = (uint32_t)max(0L, atol(a1)); } ack(F("minEdgeUs"), minEdgeUs); }
  else if (!strcmp(cmd, "timeout"))    { if (a1) { timeoutUs = (uint32_t)constrain(n1, 10, 20000) * 1000UL; } ack(F("timeout ms"), timeoutUs / 1000UL); }
  else if (!strcmp(cmd, "print"))      { printMs = (uint32_t)max(100, n1); ack(F("print ms"), printMs); }
  else if (!strcmp(cmd, "plot"))       { streamOn = (v1 != 0); ack(F("stream"), streamOn); }
  else if (!strcmp(cmd, "sweepstep"))  { sweepStep = max(1, n1); ack(F("sweepStep"), sweepStep); }
  else if (!strcmp(cmd, "sweephold"))  { sweepHoldMs = (uint32_t)max(500, n1); ack(F("sweepHoldMs"), sweepHoldMs); }
  else { Serial.print(F("Unknown command: ")); Serial.println(cmd); }
}

void readSerial() {
  static char buf[48];
  static uint8_t n = 0;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (n) { buf[n] = '\0'; handleCommand(buf); n = 0; }
    } else if (n < sizeof(buf) - 1) {
      buf[n++] = c;
    }
  }
}

// =====================================================================
//  ARDUINO
// =====================================================================
void setup() {
  Serial.begin(115200);
  pinMode(PIN_MOTOR_EN,  OUTPUT);
  pinMode(PIN_MOTOR_IN1, OUTPUT);
  pinMode(PIN_MOTOR_IN2, OUTPUT);
  testMotorOff();

  pinMode(PIN_ENCODER, INPUT_PULLUP);
  encDebouncedHigh = (digitalRead(PIN_ENCODER) == HIGH);
  encIntegrator    = encDebouncedHigh ? encDebounceN : 0;
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER), onRawEdge, RISING);

  Serial.println(F("Motor test ready (7ms debounce, 2s print). Type help"));
  inaBegin();
  if (inaOk) runCurrentZero();
  else       inaLost();

  encLastPollUs = micros();
  rawRateMs     = millis();
  if (bootTargetRpm > 0) testMotorSetTargetRpm(bootTargetRpm);
}

void loop() {
  readSerial();
  testEncoderUpdate();
  testMotorUpdate();
  testCurrentUpdate();
  runTests();

  static bool stallReported = false;
  if (stalledFlag && !stallReported) {
    stopTests();   // otherwise the step test restarts a stalled motor
    Serial.print(F("STALLED: no clean rpm (raw="));
    Serial.print(rawHz, 0);
    Serial.println(F("Hz). Check sensor/light, or send stallcheck 0 to test."));
    stallReported = true;
  }
  if (!stalledFlag) stallReported = false;

  static uint32_t lastPrintMs = 0;
  if (streamOn && (uint32_t)(millis() - lastPrintMs) >= printMs) {
    lastPrintMs = millis();
    if (appliedDuty > 0 || filteredRpm > 0.0f || streamAlways) {
      if (detailStream) printCurrentDetail();
      else              printReading();
    }
  }
}