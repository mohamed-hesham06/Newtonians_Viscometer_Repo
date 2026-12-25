// Module: lcd_ui           Owner: lead
#include "lcd_ui.h"
#include "config.h"
#include "validity.h"
#include "viscosity.h"
#include "distribution.h"
#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {

LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);

char     wanted[LCD_ROWS][LCD_COLS + 1];   // what the screen should show
char     shown[LCD_ROWS][LCD_COLS];        // what it shows now
uint32_t lastBuildMs = 0;
State    lastState   = State::IDLE;
uint8_t  lastPage    = 0;
LiquidId lastLiquid  = LiquidId::WATER;

// DDRAM start address of each row on a 16x4 panel. The library's setCursor()
// assumes 20x4 and would shift rows 3 and 4 by four characters.
const uint8_t ROW_ADDR[LCD_ROWS] = { 0x00, 0x40, 0x10, 0x50 };

void putLine(uint8_t row, const char* text) {       // pad with spaces to 16
  snprintf_P(wanted[row], LCD_COLS + 1, PSTR("%-16s"), text);
}

void putLineP(uint8_t row, PGM_P text) {
  char buf[LCD_COLS + 1];
  strncpy_P(buf, text, LCD_COLS);
  buf[LCD_COLS] = '\0';
  putLine(row, buf);
}

// AVR printf has no %f, so numbers go through dtostrf. NAN shows as "---".
const char* num(char* out, float v, uint8_t decimals) {
  if (isnan(v) || isinf(v) || fabsf(v) > 999999.0f) strcpy_P(out, PSTR("---"));
  else dtostrf(v, 1, decimals, out);
  return out;
}

uint8_t reDecimals(float re) { return re >= 10.0f ? 0 : (re >= 0.1f ? 2 : 3); }

// Re expected for this liquid at its rpm, NAN if unknown
float estimatedRe(const Liquid& q) {
  if (q.muEstCP <= 0.0f || q.rhoEstGcc <= 0.0f) return NAN;
  return reynoldsNumber(q.targetRpm, FIXED_SPINDLE, q.muEstCP / q.rhoEstGcc);
}

void buildSelect(const Measurement& m) {
  char line[24], a[16];
  for (uint8_t i = 0; i < LIQUID_COUNT && i < LCD_ROWS; i++) {
    snprintf_P(line, sizeof(line), PSTR("%c%-9s%3srpm"),
               i == static_cast<uint8_t>(m.liquid) ? '>' : ' ',
               LIQUIDS[i].name, num(a, LIQUIDS[i].targetRpm, 0));
    putLine(i, line);
  }
}

// Theory vs measured, in percent
float errorPct(float measured, float ref) { return (measured - ref) / ref * 100.0f; }

void buildCompare(const Measurement& m) {
  char line[32], a[16], b[16];
  float rhoRef = getLiquid(m.liquid).rhoRefGcc;
  if (m.muRefCP > 0.0f) {
    uint8_t dp = m.muRefCP < 10.0f ? 3 : 1;
    snprintf_P(line, sizeof(line), PSTR("mu ref %s"), num(a, m.muRefCP, dp));
    putLine(0, line);
    snprintf_P(line, sizeof(line), PSTR("mu err %s%%"), num(b, errorPct(m.dynamicCP, m.muRefCP), 1));
    putLine(1, line);
  } else {
    putLineP(0, PSTR("No ref viscosity"));
    putLineP(1, PSTR("(not compared)"));
  }
  if (rhoRef > 0.0f && !isnan(m.densityGcc)) {
    snprintf_P(line, sizeof(line), PSTR("rho ref %s"), num(a, rhoRef, 3));
    putLine(2, line);
    snprintf_P(line, sizeof(line), PSTR("rho err %s%%"), num(b, errorPct(m.densityGcc, rhoRef), 1));
    putLine(3, line);
  } else {
    putLineP(2, PSTR(""));
    putLineP(3, PSTR("compared"));
  }
}

// Histogram of the 100 readings: 16 columns, 3 rows high (24 levels).
// Custom characters 8..15 are bars 1..8 pixels tall.
void buildHistogram(const StateMachine& sm) {
  const Distribution& d = sm.distribution();
  char line[32], a[16];
  snprintf_P(line, sizeof(line), PSTR("Mode %s mA"), num(a, d.mode, 2));
  putLine(0, line);
  uint8_t top = 1;
  for (uint8_t i = 0; i < HIST_BINS; i++) if (d.hist[i] > top) top = d.hist[i];
  for (uint8_t row = 1; row < LCD_ROWS; row++) {
    int base = (LCD_ROWS - 1 - row) * 8;                // pixel height under this row
    for (uint8_t c = 0; c < LCD_COLS; c++) {
      int h = ((int)d.hist[c] * 24 + top - 1) / top;    // rounded up, so 1 reading shows
      int fill = h - base;
      if (fill > 8) fill = 8;
      wanted[row][c] = fill > 0 ? (char)(7 + fill) : ' ';
    }
  }
}

void buildResults(const StateMachine& sm) {
  const Measurement& m = sm.measurement();
  char line[32], a[16], b[16];

  switch (sm.page()) {
    case 0:
      if (MOTOR_KT_NM_PER_A <= 0.0f) {
        putLineP(0, PSTR("Kt not set"));
        snprintf_P(line, sizeof(line), PSTR("dI=%s mA"), num(a, m.netMa, 2));
        putLine(1, line);
        snprintf_P(line, sizeof(line), PSTR("Kt ref=%s"), num(a, m.ktFromRef, 3));
        putLine(2, line);
        snprintf_P(line, sizeof(line), PSTR("mass=%s g"), num(a, m.massG, 1));
        putLine(3, line);
        break;
      }
      snprintf_P(line, sizeof(line), PSTR("mu=%s mPa.s"), num(a, m.dynamicCP, m.dynamicCP < 10.0f ? 3 : 1));
      putLine(0, line);
      snprintf_P(line, sizeof(line), ASSUMED_MASS_G > 0.0f ? PSTR("nu=%s @%sg") : PSTR("nu=%s cSt"),
                 num(a, m.kinematicCST, 1), num(b, m.massG, 0));
      putLine(1, line);
      snprintf_P(line, sizeof(line), PSTR("dI=%s mA"), num(a, m.netMa, 1));
      putLine(2, line);
      switch (m.quality) {
        case Quality::OK:           putLineP(3, PSTR("OK     turn:more")); break;
        case Quality::LOW_SIGNAL:   putLineP(3, PSTR("!LOW SIGNAL"));      break;
        case Quality::OUT_OF_RANGE: putLineP(3, PSTR("!RPM OUT RANGE"));   break;
        case Quality::TURBULENT:    putLineP(3, PSTR("!VORTEX RISK"));     break;
        case Quality::UNSTABLE:     putLineP(3, PSTR("!TEMP DRIFT/NA"));   break;
        default:                    putLineP(3, PSTR("!CHECK RUN"));       break;
      }
      if (QUICK_MODE && !EMPTY_MA_MEASURED) putLineP(3, PSTR("!EMPTY mA GUESS"));
      break;

    case 1:
      if (WATER_SIMULATED && m.liquid == LiquidId::WATER) {
        putLineP(0, PSTR("Water is below"));
        putLineP(1, PSTR("detection limit"));
        putLineP(2, PSTR("No comparison"));
        break;
      }
      buildCompare(m);
      break;

    case 2:
      buildHistogram(sm);
      break;

    case 3:
      snprintf_P(line, sizeof(line), PSTR("dI=%s s=%s"), num(a, m.meanMa, 1), num(b, m.sigmaMa, 1));
      putLine(0, line);
      snprintf_P(line, sizeof(line), USE_STORED_RPM ? PSTR("%sC Nset=%s") : PSTR("%sC N=%s"), num(a, m.tempEndC, 1), num(b, m.rpm, 1));
      putLine(1, line);
      snprintf_P(line, sizeof(line), PSTR("Kt ref=%s"), num(a, m.ktFromRef, 3));
      putLine(2, line);
      snprintf_P(line, sizeof(line), PSTR("Re meas=%s"), num(a, m.reynolds, reDecimals(m.reynolds)));
      putLine(3, line);
      break;

    default:                                        // RERUN_PAGE
      putLineP(0, PSTR("Run again?"));
      putLineP(1, PSTR("Leave cup as is"));
      putLineP(2, PSTR("Press = run"));
      putLineP(3, PSTR("ABORT = menu"));
      break;
  }
}

void buildScreen(StateMachine& sm) {
  const Measurement& m = sm.measurement();
  const Liquid&      q = getLiquid(m.liquid);
  char line[32], a[16], b[16];

  for (uint8_t r = 0; r < LCD_ROWS; r++) putLineP(r, PSTR(""));

  switch (sm.state()) {
    case State::IDLE:
      putLineP(0, PSTR(" The Newtonians"));
      putLineP(1, PSTR(" Press to start"));
      snprintf_P(line, sizeof(line), PSTR(" Temp: %s C"), num(a, sm.liveTempC(), 1));
      putLine(3, line);
      break;

    case State::SELECT:
      buildSelect(m);
      break;

    case State::EMPTY_CUP: {
      snprintf_P(line, sizeof(line), PSTR("%s %s RPM"), q.name, num(a, q.targetRpm, 0));
      putLine(0, line);
      float re = estimatedRe(q);
      snprintf_P(line, sizeof(line), PSTR("Re est: %s"), num(a, re, reDecimals(re)));
      putLine(1, line);
      putLineP(2, PSTR("Empty cup in,"));
      if (sm.storedBeaker()) putLineP(3, PSTR("press to start"));
      else                   putLineP(3, PSTR("press to tare"));
      break;
    }

    case State::TARING:
      putLineP(0, PSTR("Taring..."));
      putLineP(1, PSTR("Do not touch"));
      break;

    case State::BASE_SPINUP:
    case State::BASE_SAMPLE:
      putLineP(0, PSTR("Empty-cup run"));
      if (sm.state() == State::BASE_SAMPLE) {
        snprintf_P(line, sizeof(line), PSTR("Reading %u/%u"),
                   (unsigned)sm.samplesDone(), (unsigned)BASELINE_COUNT);
        putLine(1, line);
      } else {
        putLineP(1, PSTR("Do not pour yet"));
      }
      if (USE_STORED_RPM) snprintf_P(line, sizeof(line), PSTR("Set RPM=%s"), num(a, q.targetRpm, 0));
      else                snprintf_P(line, sizeof(line), PSTR("RPM=%s"), num(a, sm.liveRpm(), 1));
      putLine(2, line);
      putLineP(3, PSTR("ABORT to stop"));
      break;

    case State::POUR:
      if (QUICK_MODE) {
        snprintf_P(line, sizeof(line), PSTR("%s %s RPM"), q.name, num(a, q.targetRpm, 0));
        putLine(0, line);
        float re = estimatedRe(q);
        snprintf_P(line, sizeof(line), PSTR("Re est: %s"), num(a, re, reDecimals(re)));
        putLine(1, line);
        putLineP(2, PSTR("Pour liquid and"));
        putLineP(3, PSTR("press start"));
        break;
      }
      snprintf_P(line, sizeof(line), PSTR("Pour %s"), q.name);
      putLine(0, line);
      putLineP(1, PSTR("and press start"));
      if (SAMPLE_VOLUME_ML > 0.0f) {
        snprintf_P(line, sizeof(line), PSTR("Fill: %s mL"), num(a, SAMPLE_VOLUME_ML, 1));
        putLine(2, line);
      }
      break;

    case State::WEIGH:
      putLineP(0, PSTR("Weighing..."));
      snprintf_P(line, sizeof(line), PSTR("m=%s g"), num(a, sm.liveMassG(), 1));
      putLine(1, line);
      snprintf_P(line, sizeof(line), PSTR("T=%s C"), num(a, sm.liveTempC(), 1));
      putLine(2, line);
      putLineP(3, PSTR("ABORT to cancel"));
      break;

    case State::SPINUP:
    case State::SAMPLE:
      if (sm.state() == State::SPINUP) {
        putLineP(0, PSTR("Reaching speed"));
      } else {
        snprintf_P(line, sizeof(line), PSTR("Reading %u/%u"),
                   (unsigned)sm.samplesDone(), (unsigned)SAMPLE_COUNT);
        putLine(0, line);
      }
      if (USE_STORED_RPM) snprintf_P(line, sizeof(line), PSTR("Set RPM=%s"), num(a, q.targetRpm, 0));
      else snprintf_P(line, sizeof(line), PSTR("RPM=%s/%s"), num(a, sm.liveRpm(), 1), num(b, q.targetRpm, 0));
      putLine(1, line);
      if (sm.state() == State::SAMPLE) {
        snprintf_P(line, sizeof(line), PSTR("dI=%s T=%sC"), num(a, sm.liveNetMa(), 1), num(b, sm.liveTempC(), 1));
      } else {
        snprintf_P(line, sizeof(line), PSTR("T=%s C"), num(a, sm.liveTempC(), 1));
      }
      putLine(2, line);
      putLineP(3, PSTR("ABORT to stop"));
      break;

    case State::SHOW:
      buildResults(sm);
      break;

    case State::ERROR:
      if (m.quality == Quality::ABORTED) {
        putLineP(0, PSTR("ABORTED"));
      } else {
        putLineP(0, PSTR("TIMEOUT"));
        if (sm.failedState() == State::EMPTY_CUP || sm.failedState() == State::SELECT) {
          putLineP(1, PSTR("Check INA219"));
        } else if (sm.failedState() == State::TARING) {
          putLineP(1, PSTR("Check scale/INA"));
        } else if (sm.failedState() == State::SPINUP || sm.failedState() == State::BASE_SPINUP) {
          putLineP(1, PSTR("RPM not reached"));
          snprintf_P(line, sizeof(line), PSTR("Got %s of %s"), num(a, sm.liveRpm(), 1), num(b, q.targetRpm, 0));
          putLine(2, line);
        } else {
          putLineP(1, PSTR("Sensor no data"));
        }
      }
      putLineP(3, PSTR("Press to restart"));
      {
        float backup = BACKUP_MU_CP[static_cast<uint8_t>(m.liquid)];
        if (m.quality != Quality::ABORTED && backup > 0.0f) {   // keep the reason on top
          memcpy(wanted[0], wanted[1], LCD_COLS + 1);
          snprintf_P(line, sizeof(line), PSTR("Mu=%s cP"), num(a, backup, backup < 10.0f ? 3 : 0));
          putLine(1, line);
          putLineP(2, PSTR(""));
        }
      }
      break;
  }
}

// Send only characters that changed, a few per loop, so loop() stays fast.
void flushSome() {
  uint8_t budget = LCD_CHARS_PER_LOOP;
  for (uint8_t r = 0; r < LCD_ROWS && budget; r++) {
    bool cursorHere = false;
    for (uint8_t c = 0; c < LCD_COLS && budget; c++) {
      if (wanted[r][c] == shown[r][c]) { cursorHere = false; continue; }
      if (!cursorHere) lcd.command(0x80 | (ROW_ADDR[r] + c));   // set DDRAM address
      lcd.write(wanted[r][c]);
      shown[r][c] = wanted[r][c];
      cursorHere = true;
      budget--;
    }
  }
}

}  // namespace

void lcdUiBegin() {
  lcd.init();          // uses delay(); acceptable here because it runs once in setup()
  lcd.backlight();
  for (uint8_t h = 1; h <= 8; h++) {                  // bar glyphs for the histogram
    uint8_t glyph[8];
    for (uint8_t row = 0; row < 8; row++) glyph[row] = (row >= 8 - h) ? 0x1F : 0x00;
    lcd.createChar(h - 1, glyph);
  }
  memset(shown, ' ', sizeof(shown));
  for (uint8_t r = 0; r < LCD_ROWS; r++) putLineP(r, PSTR(""));
  lastBuildMs = millis() - LCD_REFRESH_MS;
}

void lcdUiUpdate(StateMachine& sm) {
  uint32_t now = millis();
  bool changed = sm.state() != lastState || sm.page() != lastPage ||
                 sm.measurement().liquid != lastLiquid;
  if (changed || now - lastBuildMs >= LCD_REFRESH_MS) {
    lastBuildMs = now;
    lastState   = sm.state();
    lastPage    = sm.page();
    lastLiquid  = sm.measurement().liquid;
    buildScreen(sm);
  }
  flushSome();
}