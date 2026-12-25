#include "state_machine.h"
#include "viscosity.h"
#include "validity.h"
#include <math.h>

StateMachine::StateMachine(Hardware& hw) : hw_(hw), state_(State::IDLE), m_(), dist_() {
  m_.liquid  = LiquidId::WATER;
  m_.quality = Quality::OK;
}

void StateMachine::enter(State s) {
  state_ = s;
  uint32_t now = hw_.nowMs();
  stateStartMs_ = now;
  lastSampleMs_ = now;
  switch (s) {
    case State::SELECT:      hw_.knobSteps(); break;          // drop old knob turns
    case State::TARING:      hw_.tareScale(); break;
    case State::WEIGH:       massMean_.reset(); liveMassG_ = NAN; break;
    case State::BASE_SPINUP:
    case State::SPINUP:
      rpmWin_.reset(); near_ = false; liveRpm_ = 0.0f;
      hw_.motorStart(getLiquid(m_.liquid).targetRpm);
      break;
    case State::BASE_SAMPLE:
    case State::SAMPLE:
      count_ = 0; liveNetMa_ = NAN; rpmMean_.reset(); currentMean_.reset(); break;
    case State::SHOW:        page_ = 0; hw_.knobSteps(); break;
    default: break;
  }
}

void StateMachine::fail(Quality q) {
  hw_.motorStop();
  m_.quality = q;
  failedState_ = state_;
  enter(State::ERROR);
}

void StateMachine::abort() {
  fail(Quality::ABORTED);
}

bool StateMachine::due(uint32_t periodMs) {
  uint32_t now = hw_.nowMs();
  if (now - lastSampleMs_ >= periodMs) {   // unsigned maths survives millis() rollover
    lastSampleMs_ = now;
    return true;
  }
  return false;
}

bool StateMachine::timedOut(uint32_t limitMs) {
  return (hw_.nowMs() - stateStartMs_) >= limitMs;
}

// True once SPINUP_MIN_MS has passed AND rpm has stayed near target for SPINUP_HOLD_MS
bool StateMachine::spinupDone() {
  if (timedOut(SPINUP_TIMEOUT_MS)) { fail(Quality::TIMEOUT); return false; }
  if (!due(SAMPLE_INTERVAL_MS)) return false;
  liveRpm_ = hw_.readRpm();
  rpmWin_.add(liveRpm_);
  if (USE_STORED_RPM) {                      // fixed time, whatever the rpm reads
    if (!timedOut(state_ == State::BASE_SPINUP ? BASE_SPINUP_MS : SPINUP_MIN_MS)) return false;
    if (liveRpm_ <= 0.0f) { fail(Quality::TIMEOUT); return false; }   // motor not turning
    return true;
  }
  if (!timedOut(SPINUP_MIN_MS)) return false;

  float target = getLiquid(m_.liquid).targetRpm;
  bool nearNow = rpmWin_.full() && fabs(rpmWin_.mean() - target) <= RPM_NEAR_TARGET * target;
  if (!nearNow) { near_ = false; return false; }
  if (!near_)   { near_ = true; nearSinceMs_ = hw_.nowMs(); }
  return (hw_.nowMs() - nearSinceMs_) >= SPINUP_HOLD_MS;
}

void StateMachine::finishRun() {
  analyze(readings_, count_, dist_);
  m_.modeMa  = dist_.mode;
  m_.meanMa  = dist_.mean;
  m_.sigmaMa = dist_.sigma;
  m_.netMa   = HEADLINE_USES_MODE ? dist_.mode : dist_.mean;
  m_.rpm     = USE_STORED_RPM ? getLiquid(m_.liquid).targetRpm : rpmMean_.mean();
  m_.torqueNm = (MOTOR_KT_NM_PER_A > 0.0f && m_.netMa > 0.0f)
                  ? MOTOR_KT_NM_PER_A * m_.netMa * 0.001f : NAN;

  const Liquid& q = getLiquid(m_.liquid);
  float tempAvg  = 0.5f * (m_.tempStartC + m_.tempEndC);
  m_.muRefCP = q.muRefCP;
  if (WATER_REF_FOLLOWS_TEMP && m_.liquid == LiquidId::WATER && !isnan(tempAvg))
    m_.muRefCP = waterViscosityCP(tempAvg);

  m_.ktFromRef = NAN;
  if (m_.muRefCP > 0.0f && m_.netMa >= MIN_NET_CURRENT_MA) {
    float refTorqueNm = m_.muRefCP * 0.001f * rpmToOmega(m_.rpm) / geometryConst(FIXED_SPINDLE);
    m_.ktFromRef = refTorqueNm / (m_.netMa * 0.001f);
  }

  m_.dynamicCP    = dynamicCP(m_.torqueNm, m_.rpm, FIXED_SPINDLE);
  m_.kinematicCST = kinematicCST(m_.dynamicCP, m_.densityGcc);
  m_.reynolds     = reynoldsNumber(m_.rpm, FIXED_SPINDLE, m_.kinematicCST);
  m_.quality      = assessMeasurement(m_);
}

void StateMachine::update() {
  // 1) Abort is always checked first
  if (hw_.abortPressed()) {
    switch (state_) {
      case State::IDLE:      enter(State::SELECT); break;   // "any button" on the splash
      case State::SELECT:
      case State::EMPTY_CUP:
      case State::TARING:
      case State::POUR:
      case State::SHOW:
      case State::ERROR:     enter(State::IDLE); break;
      default:               abort(); break;
    }
    return;
  }

  // 2) Do this state's work
  switch (state_) {

    case State::IDLE:
      if (hw_.startPressed()) enter(State::SELECT);
      break;

    case State::SELECT: {
      int8_t steps = hw_.knobSteps();
      if (steps != 0) {
        int next = (static_cast<int>(m_.liquid) + steps) % LIQUID_COUNT;
        if (next < 0) next += LIQUID_COUNT;
        m_.liquid = static_cast<LiquidId>(next);
      }
      if (hw_.startPressed()) {
        if (!QUICK_MODE) { enter(State::EMPTY_CUP); break; }
        hw_.useStoredZero();
        m_.baseMa = EMPTY_CUP_MA[static_cast<uint8_t>(m_.liquid)];
        if (isnan(hw_.readCurrentMa())) fail(Quality::TIMEOUT);   // no torque sensor
        else                            enter(State::POUR);
      }
      break;
    }

    case State::EMPTY_CUP:                       // shows rpm and Re estimate
      if (hw_.startPressed()) {
        if (!storedBeaker()) { enter(State::TARING); break; }
        hw_.useStoredZero();
        m_.baseMa = NAN;
        if (isnan(hw_.readCurrentMa())) fail(Quality::TIMEOUT);   // no torque sensor
        else                            enter(State::BASE_SPINUP);
      }
      break;

    case State::TARING:
      if (timedOut(TARE_TIMEOUT_MS)) { fail(Quality::TIMEOUT); break; }
      if (timedOut(TARE_MIN_MS) && hw_.tareDone()) {
        m_.baseMa = NAN;
        if (isnan(hw_.readCurrentMa())) fail(Quality::TIMEOUT);   // no torque sensor
        else                            enter(State::BASE_SPINUP);
      }
      break;

    case State::BASE_SPINUP:
      if (spinupDone()) enter(State::BASE_SAMPLE);
      break;

    case State::BASE_SAMPLE:
      if (timedOut(SAMPLING_TIMEOUT_MS)) { fail(Quality::TIMEOUT); break; }
      if (due(READING_PERIOD_MS)) {
        liveRpm_ = hw_.readRpm();
        float ma = hw_.readCurrentMa();
        if (!isnan(ma)) { currentMean_.add(ma); count_++; }
        if (count_ >= BASELINE_COUNT) {
          m_.baseMa = currentMean_.mean();
          hw_.motorStop();
          enter(State::POUR);
        }
      }
      break;

    case State::POUR:
      if (hw_.startPressed()) enter(State::WEIGH);
      break;

    case State::WEIGH:                          // fixed duration, so it cannot hang
      if (ASSUMED_MASS_G > 0.0f) {              // no weighing: use the assumed mass
        m_.massG      = ASSUMED_MASS_G;
        m_.densityGcc = densityGcc(m_.massG, SAMPLE_VOLUME_ML);
        m_.tempStartC = hw_.readTempC();
        enter(State::SPINUP);
        break;
      }
      if (due(SAMPLE_INTERVAL_MS)) {
        liveMassG_ = hw_.readMassG();
        if (storedBeaker()) liveMassG_ -= BEAKER_MASS_G;    // NAN stays NAN
        if (timedOut(WEIGH_SETTLE_MS) && !isnan(liveMassG_)) massMean_.add(liveMassG_);
      }
      if (timedOut(WEIGH_SETTLE_MS + WEIGH_AVERAGE_MS)) {
        m_.massG = massMean_.count() ? massMean_.mean() : NAN;
        // A mass that is too small (or negative) gives no density, but the run continues
        m_.densityGcc = (m_.massG >= MIN_FLUID_MASS_G) ? densityGcc(m_.massG, SAMPLE_VOLUME_ML) : NAN;
        m_.tempStartC = hw_.readTempC();
        enter(State::SPINUP);
      }
      break;

    case State::SPINUP:
      if (spinupDone()) enter(State::SAMPLE);
      break;

    case State::SAMPLE:
      if (timedOut(SAMPLING_TIMEOUT_MS)) { fail(Quality::TIMEOUT); break; }
      if (due(READING_PERIOD_MS)) {
        liveRpm_ = hw_.readRpm();
        float ma = hw_.readCurrentMa();
        if (!isnan(ma)) {                      // one bad read must not poison the set
          liveNetMa_ = ma - m_.baseMa;
          readings_[count_++] = encodeReading(liveNetMa_);
          rpmMean_.add(liveRpm_);
        }
        if (count_ >= SAMPLE_COUNT) {
          hw_.motorStop();
          m_.tempEndC = hw_.readTempC();
          finishRun();
          enter(State::SHOW);
        }
      }
      break;

    case State::SHOW: {
      int8_t steps = hw_.knobSteps();
      if (steps != 0) {
        int next = (page_ + steps) % RESULT_PAGES;
        if (next < 0) next += RESULT_PAGES;
        page_ = next;
      }
      // On the last page, press = same liquid again (tare and empty-cup current kept)
      if (hw_.startPressed()) enter(page_ == RERUN_PAGE ? State::WEIGH : State::IDLE);
      break;
    }

    case State::ERROR:
      if (hw_.startPressed()) enter(State::IDLE);
      break;
  }
}
