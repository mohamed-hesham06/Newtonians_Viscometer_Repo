#include "report.h"
#include <Arduino.h>

namespace {
void value(const __FlashStringHelper* name, float v, uint8_t dp) {
  Serial.print(name);
  Serial.println(v, dp);
}
}  // namespace

void reportUpdate(StateMachine& sm) {
  static State last = State::IDLE;
  State now = sm.state();
  if (now == last) return;
  last = now;
  if (now != State::SHOW) return;

  const Measurement&  m = sm.measurement();
  const Distribution& d = sm.distribution();

  Serial.println(F("\n=== RUN ==="));
  Serial.println(getLiquid(m.liquid).name);
  value(USE_STORED_RPM ? F("rpm_preset_not_measured,") : F("rpm,"), m.rpm, 2);
  value(F("temp_start_C,"), m.tempStartC, 2);
  value(F("temp_end_C,"), m.tempEndC, 2);
  value(ASSUMED_MASS_G > 0.0f ? F("mass_g_assumed,") : F("mass_g,"), m.massG, 2);
  value(F("net_current_mode_mA,"), m.modeMa, 3);
  value(F("net_current_mean_mA,"), m.meanMa, 3);
  value(F("net_current_sigma_mA,"), m.sigmaMa, 3);
  value(F("empty_cup_mA,"), m.baseMa, 2);
  value(F("Kt_set_NmPerA,"), MOTOR_KT_NM_PER_A, 4);
  value(F("Kt_implied_by_ref,"), m.ktFromRef, 4);
  value(F("torque_mNm,"), m.torqueNm * 1000.0f, 4);
  value(F("mu_mPas,"), m.dynamicCP, 3);
  value(F("mu_ref_mPas,"), m.muRefCP, 3);
  value(F("nu_cSt,"), m.kinematicCST, 3);
  value(F("rho_gcc,"), m.densityGcc, 4);
  value(F("Re,"), m.reynolds, 3);

  Serial.println(F("reading,net_current_mA"));
  for (uint8_t i = 0; i < sm.samplesDone(); i++) {
    Serial.print(i + 1); Serial.print(',');
    Serial.println(sm.reading(i), 2);
  }
  Serial.println(F("bin_centre_mA,count,normal_fit"));
  for (uint8_t i = 0; i < HIST_BINS; i++) {
    Serial.print(d.lo + (i + 0.5f) * d.binWidth, 3); Serial.print(',');
    Serial.print(d.hist[i]); Serial.print(',');
    Serial.println(normalExpected(d, i), 2);
  }
}
