#include <Wire.h>
#include <HX711.h>
#include <Adafruit_INA219.h>

// Pins as in the schematic
const uint8_t PIN_ENC = 2;   // IR_OUT_LM393
const uint8_t PIN_DT  = 3;   // HX711_DT_1
const uint8_t PIN_SCK = 4;   // HX711_SCK_1
const uint8_t PIN_IN1 = 7;
const uint8_t PIN_IN2 = 8;
const uint8_t PIN_EN  = 9;

// Geometry in METRES
const float R_SPINDLE = 0.0315f;
const float R_CUP     = 0.0350f;
const float L_WET     = 0.0f;    // FILL IN: spindle length under the liquid

// Viscosity in Pa.s at about 20 C. Change to match your liquids.
const float MU_WATER    = 0.001002f;
const float MU_GLYCERIN = 1.41f;   // pure glycerin
const float MU_OIL      = 0.20f;   // placeholder, depends on the oil grade

// Load cell (nominal datasheet value)
const float RATED_mV_V       = 1.0f;
const float RATED_TORQUE_mNm = 568.98f;
const float COUNTS_PER_mNm   = RATED_mV_V * 2147483.6f / RATED_TORQUE_mNm;

// Motor 78:1, from the datasheet, not calibrated
const float KT_mNm_PER_A = 452.6f;
float noLoad_mA = 34.0f;            // your measured value
const uint8_t SAMPLES = 20;

// Speed control
const uint8_t SLOTS = 20;                 // encoder wheel on the spindle shaft
const unsigned long CONTROL_MS = 600;
const float GAIN = 0.8f;                  // PWM change per rpm of error

HX711 scale;
Adafruit_INA219 ina;
char fluid = 'w';
float targetRpm = 11.0f;
float actualRpm = 0;
float pwmValue = 0;
bool running = false;
uint8_t steadyCount = 0;

volatile unsigned long pulses = 0;
volatile unsigned long lastEdge = 0;
unsigned long prevPulses = 0, prevEdge = 0, lastControl = 0;

void onSlot() {
  unsigned long now = micros();
  if (now - lastEdge > 10000UL) {   // ignore noise
    pulses++;
    lastEdge = now;
  }
}

void driveMotor() {
  int value = (int)pwmValue;
  digitalWrite(PIN_IN1, value > 0 ? HIGH : LOW);
  digitalWrite(PIN_IN2, LOW);
  analogWrite(PIN_EN, value);
}

void updateSpeed() {
  if (!running || millis() - lastControl < CONTROL_MS) return;
  lastControl = millis();

  noInterrupts();
  unsigned long count = pulses;
  unsigned long edge = lastEdge;
  interrupts();

  unsigned long n = count - prevPulses;
  if (n > 0 && edge != prevEdge) {
    actualRpm = n * 60000000.0f / (SLOTS * (float)(edge - prevEdge));
    prevPulses = count;
    prevEdge = edge;
  } else {
    actualRpm = 0;
  }

  float error = targetRpm - actualRpm;
  pwmValue = constrain(pwmValue + GAIN * error, 0.0f, 255.0f);
  driveMotor();

  if (fabs(error) <= 0.08f * targetRpm + 0.3f) {
    if (steadyCount < 255) steadyCount++;
  } else {
    steadyCount = 0;
  }
}

void startMotor() {
  noInterrupts();
  prevPulses = pulses;
  interrupts();
  prevEdge = micros();
  lastControl = millis();
  steadyCount = 0;
  actualRpm = 0;
  pwmValue = targetRpm * 255.0f / 77.0f;   // first guess
  running = true;
  driveMotor();
}

void stopMotor() {
  running = false;
  pwmValue = 0;
  actualRpm = 0;
  driveMotor();
}

// Reads load cell counts and motor current while holding the speed
bool measure(float &counts, float &mA) {
  float countSum = 0, currentSum = 0;
  for (uint8_t i = 0; i < SAMPLES; i++) {
    if (!scale.wait_ready_timeout(1000)) return false;
    countSum += scale.read();
    for (uint8_t j = 0; j < 5; j++) {
      currentSum += ina.getCurrent_mA();
      delay(3);
    }
    updateSpeed();
  }
  counts = countSum / SAMPLES - scale.get_offset();
  mA = currentSum / (SAMPLES * 5);
  return true;
}

// Concentric cylinders, laminar flow, end effects ignored
float theoryTorque_mNm(float rpm) {
  if (L_WET <= 0) return -1;
  float mu = MU_WATER;
  if (fluid == 'g') mu = MU_GLYCERIN;
  if (fluid == 'o') mu = MU_OIL;
  float omega = rpm * 2.0f * PI / 60.0f;
  float ri2 = R_SPINDLE * R_SPINDLE;
  float ro2 = R_CUP * R_CUP;
  return 4.0f * PI * mu * L_WET * omega * ri2 * ro2 / (ro2 - ri2) * 1000.0f;
}

void printTest() {
  if (fluid == 'w') Serial.print(F("Water"));
  else if (fluid == 'g') Serial.print(F("Glycerin"));
  else Serial.print(F("Motor oil"));
  Serial.print(F(" @ "));
  Serial.print(targetRpm, 1);
  Serial.print(F(" rpm"));
}

void setup() {
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_EN, OUTPUT);
  pinMode(PIN_ENC, INPUT);
  stopMotor();
  attachInterrupt(digitalPinToInterrupt(PIN_ENC), onSlot, RISING);

  Serial.begin(9600);
  Serial.setTimeout(100);
  if (!ina.begin()) {
    Serial.println(F("INA219 not found, check SDA/SCL"));
    while (true) {}
  }
  scale.begin(PIN_DT, PIN_SCK);
  if (!scale.wait_ready_timeout(2000)) {
    Serial.println(F("HX711 not found, check wiring"));
    while (true) {}
  }
  Serial.println(F("Taring, don't touch..."));
  scale.tare(30);
  Serial.println(F("w = water, g = glycerin, o = oil, r30 = set 30 rpm"));
  Serial.println(F("s = start, x = stop, t = tare, z = save no-load current"));
}

void loop() {
  float counts, mA;
  updateSpeed();

  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (s == "s") {
      startMotor();
    } else if (s == "x") {
      stopMotor();
      Serial.println(F("Stopped"));
    } else if (s == "t") {
      stopMotor();
      delay(3000);
      scale.tare(30);
      Serial.println(F("Tared"));
    } else if (s == "z" && running && steadyCount >= 3) {
      if (measure(counts, mA)) {
        noLoad_mA = mA;
        Serial.print(F("No-load mA = "));
        Serial.println(noLoad_mA, 1);
      }
    } else if (s == "w" || s == "g" || s == "o") {
      stopMotor();
      fluid = s[0];
      targetRpm = (fluid == 'w') ? 11.0f : 60.0f;
      printTest();
      Serial.println();
    } else if (s.startsWith("r")) {
      float value = s.substring(1).toFloat();
      if (value >= 5 && value <= 60) {
        targetRpm = value;
        steadyCount = 0;
      }
      printTest();
      Serial.println();
    }
  }

  if (!running) return;

  if (steadyCount < 3) {
    static unsigned long lastMessage = 0;
    if (millis() - lastMessage >= 1000) {
      lastMessage = millis();
      Serial.print(F("Settling, rpm="));
      Serial.println(actualRpm, 1);
    }
    return;
  }

  if (!measure(counts, mA)) {
    Serial.println(F("HX711 timeout"));
    return;
  }
  if (steadyCount < 3) return;   // speed drifted, discard this reading

  float loadT = fabs(counts / COUNTS_PER_mNm);
  float currentT = KT_mNm_PER_A * (fabs(mA) - noLoad_mA) / 1000.0f;
  float theoryT = theoryTorque_mNm(actualRpm);

  printTest();
  Serial.print(F("  rpm="));
  Serial.print(actualRpm, 1);
  Serial.print(F("  I="));
  Serial.print(mA, 1);
  Serial.print(F(" mA  T_load="));
  Serial.print(loadT, 4);
  Serial.print(F("  T_current="));
  Serial.print(currentT, 4);

  if (theoryT <= 0) {
    Serial.println(F(" mN.m  (set L_WET for theory)"));
    return;
  }

  float errLoad = fabs(loadT - theoryT) / theoryT * 100.0f;
  float errCurrent = fabs(currentT - theoryT) / theoryT * 100.0f;

  Serial.print(F("  T_theory="));
  Serial.print(theoryT, 4);
  Serial.print(F(" mN.m  err_load="));
  Serial.print(errLoad, 1);
  Serial.print(F("%  err_current="));
  Serial.print(errCurrent, 1);
  Serial.print(F("%  closest="));
  if (errLoad <= errCurrent) {
    Serial.print(F("LOAD CELL "));
    Serial.println(loadT, 4);
  } else {
    Serial.print(F("INA219 "));
    Serial.println(currentT, 4);
  }
}