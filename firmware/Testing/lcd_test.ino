// Standalone 16x4 I2C LCD test with knob. Turn the knob to choose the screen version;
// push the knob to toggle the backlight. Also prints to Serial (115200).
// Library: "LiquidCrystal I2C". Wiring: SDA=A4, SCL=A5, knob CLK=A2, DT=A3, SW=A0.
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const uint8_t COLS = 16, ROWS = 4;
const uint8_t ROW_ADDR[ROWS] = { 0x00, 0x40, 0x10, 0x50 };
const uint8_t PIN_CLK = A2, PIN_DT = A3, PIN_SW = A0;
const uint8_t VERSIONS = 5;
const bool    KNOB_REVERSE = false;   // true if clockwise goes backwards

LiquidCrystal_I2C* lcd = nullptr;
uint8_t version = 0;
bool backlightOn = true;
long knobCount = 0;

uint8_t findLcd() {
  uint8_t found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("I2C device at 0x")); Serial.println(a, HEX);
      if (!found && ((a >= 0x20 && a <= 0x27) || (a >= 0x38 && a <= 0x3F))) found = a;
    }
  }
  return found;
}

void line(uint8_t r, const char* text) {          // pads to 16 chars
  lcd->command(0x80 | ROW_ADDR[r]);
  uint8_t n = 0;
  while (text[n] && n < COLS) lcd->write(text[n++]);
  while (n++ < COLS) lcd->write(' ');
}

void draw() {
  char b[20];
  Serial.print(F("Screen version ")); Serial.println(version + 1);
  switch (version) {
    case 0:  line(0, "V1 Row test"); line(1, "Row2 0123456789"); line(2, "Row3 ABCDEFGHIJ"); line(3, "Row4 -------END-"); break;
    case 1:  line(0, "V2 Menu"); line(1, ">Water   100mL"); line(2, " Glycerol 100mL"); line(3, " Oil      100mL"); break;
    case 2:  line(0, "V3 Running"); line(1, "RPM  60.0/60"); line(2, "T    22.5 C"); line(3, "Rev 2/3 [##-]"); break;
    case 3:  line(0, "V4 Result"); line(1, "mu 1410 cP"); line(2, "rho 1.26 g/cc"); line(3, "Quality: OK"); break;
    default: line(0, "V5 Knob counter"); snprintf(b, sizeof(b), "Count %ld", knobCount); line(1, b);
             line(2, "Push = backlight"); line(3, "Turn = version"); break;
  }
}

// Polled quadrature decode (test only; the main sketch uses an interrupt).
int8_t knobDetents() {
  static const int8_t T[16] = { 0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0 };
  static uint8_t prev = (digitalRead(PIN_CLK) << 1) | digitalRead(PIN_DT);
  static int8_t q = 0;
  uint8_t s = (digitalRead(PIN_CLK) << 1) | digitalRead(PIN_DT);
  q += T[(prev << 2) | s];
  prev = s;
  if (q >= 4)  { q -= 4; return KNOB_REVERSE ? -1 : 1; }
  if (q <= -4) { q += 4; return KNOB_REVERSE ? 1 : -1; }
  return 0;
}

void setup() {
  Serial.begin(115200);
  Serial.println(F("BOOT: sketch is running"));
  pinMode(PIN_CLK, INPUT_PULLUP); pinMode(PIN_DT, INPUT_PULLUP); pinMode(PIN_SW, INPUT_PULLUP);
  Wire.begin();
  Wire.setWireTimeout(3000, true);   // a stuck bus must not freeze the sketch
  Wire.setClock(100000UL);
  Serial.println(F("Scanning I2C..."));
  uint8_t addr = findLcd();
  Serial.println(F("Scan done"));
  if (!addr) { Serial.println(F("No LCD backpack found (0x20-0x27, 0x38-0x3F). Check GND, SDA, SCL.")); while (true) {} }
  Serial.print(F("Using 0x")); Serial.println(addr, HEX);
  lcd = new LiquidCrystal_I2C(addr, COLS, ROWS);
  lcd->init(); lcd->backlight(); lcd->clear();
  draw();
}

void loop() {
  int8_t d = knobDetents();
  if (d) {
    knobCount += d;
    version = (version + VERSIONS + d) % VERSIONS;
    draw();
  }
  static bool swPrev = true; static uint32_t swMs = 0;
  bool sw = digitalRead(PIN_SW);
  if (sw != swPrev && millis() - swMs > 30) {
    swMs = millis(); swPrev = sw;
    if (!sw) { backlightOn = !backlightOn; backlightOn ? lcd->backlight() : lcd->noBacklight(); }
  }
}
