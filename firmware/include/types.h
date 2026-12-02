#pragma once
#include <stdint.h>

// ===== SHARED CONTRACT: change only via pull request reviewed by the lead =====

enum class Quality { OK, OUT_OF_RANGE, TURBULENT, SENSOR_DISAGREE, TIMEOUT, ABORTED };

enum class State { IDLE, SELECT, WEIGH, READ_T_START, START_MOTOR,
                   WAIT_STABLE, AVG_TORQUE, STOP_MOTOR, COMPUTE, SHOW, ERROR };

enum class Spindle : uint8_t { SPINDLE_L = 0, SPINDLE_M = 1, SPINDLE_H = 2 };

enum class Quality { OK, OUT_OF_RANGE, TURBULENT, SENSOR_DISAGREE, TEMP_DRIFT, TIMEOUT, ABORTED };

struct TorqueEstimate {
  float    nmm;     // torque estimate [N*mm]
  float    sigma;   // 1-sigma uncertainty [N*mm]
  bool     valid;   // sensor healthy and in range
  uint32_t t_us;    // timestamp
};

struct FusedTorque {
  float   nmm;
  float   sigma;
  float   chi;          // |a-b| / sqrt(sa^2+sb^2)
  bool    consistent;   // chi < threshold
  uint8_t sourcesUsed;  // 2, 1, or 0
};

struct Measurement {
  float massG;
  float densityGcc;
  float tempStartC, tempEndC;
  float rpm;
  Spindle spindle;      // which spindle was used
  float torqueCurrentNmm, torqueLoadNmm, torqueFusedNmm, torqueSigma, chi;
  float dynamicCP;      // cP
  float kinematicCST;   // cSt
  Quality quality;
};

class ITorqueSensor {
public:
  virtual void update() = 0;
  virtual TorqueEstimate revAveraged() = 0;   // average over last N whole revs
  virtual ~ITorqueSensor() {}
};
