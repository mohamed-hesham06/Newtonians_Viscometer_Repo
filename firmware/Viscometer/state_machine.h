#pragma once
#include "types.h"
#include "config.h"
#include "hardware.h"
#include "stats.h"
#include "distribution.h"

constexpr uint8_t RESULT_PAGES = 5;   // results, comparison, bell curve, details, run again
constexpr uint8_t RERUN_PAGE   = RESULT_PAGES - 1;

class StateMachine {
 public:
  explicit StateMachine(Hardware& hw);
  void update();                       // call every loop
  void abort();
  State state() const { return state_; }
  const Measurement& measurement() const { return m_; }
  const Distribution& distribution() const { return dist_; }
  float reading(uint8_t i) const { return decodeReading(readings_[i]); }

  // Known liquid with a stored beaker mass: no taring step
  bool     storedBeaker() const { return BEAKER_MASS_G > 0.0f && (QUICK_MODE || m_.liquid != LiquidId::OTHERS); }

  // Read-only values for the display
  State    failedState() const { return failedState_; }
  uint8_t  page()        const { return page_; }
  float    liveMassG()   const { return liveMassG_; }
  float    liveRpm()     const { return liveRpm_; }
  float    liveNetMa()   const { return liveNetMa_; }
  float    liveTempC()   const { return hw_.readTempC(); }
  uint8_t  samplesDone() const { return count_; }

 private:
  void enter(State s);
  void fail(Quality q);
  bool due(uint32_t periodMs);
  bool timedOut(uint32_t limitMs);
  bool spinupDone();                   // shared by the empty-cup run and the real run
  void finishRun();

  Hardware&    hw_;
  State        state_;
  Measurement  m_;
  Distribution dist_;
  uint32_t     stateStartMs_ = 0;
  uint32_t     lastSampleMs_ = 0;
  uint32_t     nearSinceMs_  = 0;
  bool         near_         = false;
  State        failedState_  = State::IDLE;
  uint8_t      page_         = 0;
  uint8_t      count_        = 0;
  float        liveMassG_    = NAN;
  float        liveRpm_      = 0.0f;
  float        liveNetMa_    = NAN;
  int16_t      readings_[SAMPLE_COUNT];
  StabilityWindow rpmWin_;
  RunningMean     massMean_, rpmMean_, currentMean_;
};
