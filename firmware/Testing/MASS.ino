#include <HX711.h>

const float KNOWN_GRAMS = 100;
HX711 scale;
long zero = 0;
float factor = 1;

// Returns false if any sample is a dropout
bool readRaw(long &avg, int samples) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    if (!scale.wait_ready_timeout(1000)) return false;
    long v = scale.read();
    if (labs(v) < 1000) return false;   // your real readings are about 445000
    sum += v;
  }
  avg = sum / samples;
  return true;
}

void stopWith(const char *msg) {
  Serial.println(msg);
  while (true) {}
}

void setup() {
  Serial.begin(9600);
  scale.begin(3, 4);   // DT, SCK

  Serial.println("Keep the plate EMPTY. Zeroing in 5 s...");
  delay(5000);
  if (!readRaw(zero, 20)) stopWith("Dropout while zeroing. Check wiring, press reset.");

  Serial.println("Place the known weight. Calibrating in 10 s...");
  delay(10000);
  long loaded;
  if (!readRaw(loaded, 20)) stopWith("Dropout while calibrating. Check wiring, press reset.");

  factor = (loaded - zero) / KNOWN_GRAMS;
  if (fabs(factor) < 10) stopWith("Almost no change. Check weight, press reset.");

  Serial.print("Calibration factor: ");
  Serial.println(factor, 3);
}

void loop() {
  if (Serial.available() && Serial.read() == 't') {
    if (readRaw(zero, 20)) Serial.println("Zeroed");
    else Serial.println("Dropout, not zeroed");
  }

  long raw;
  if (readRaw(raw, 10)) {
    Serial.print("Mass (g): ");
    Serial.println((raw - zero) / factor, 1);
  } else {
    Serial.println("Connection dropout");
  }
  delay(200);
}