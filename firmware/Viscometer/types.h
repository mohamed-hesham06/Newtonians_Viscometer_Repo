#pragma once
#include <stdint.h>

enum class Quality { OK, LOW_SIGNAL, OUT_OF_RANGE, TURBULENT, UNSTABLE, TIMEOUT, ABORTED };

enum class State { IDLE, SELECT, EMPTY_CUP, TARING, BASE_SPINUP, BASE_SAMPLE, POUR, WEIGH,
                   SPINUP, SAMPLE, SHOW, ERROR };

enum class LiquidId : uint8_t { WATER = 0, GLYCERIN = 1, OIL = 2, OTHERS = 3 };

// Geometry and limits of the spindle (lengths in metres)
struct Spindle {
  float r1_m;        // spindle radius
  float r2_m;        // cup radius
  float len_m;       // immersed length
  float minRpm;      // operating window
  float maxRpm;
  float taCrit;      // critical Taylor number
  float maxDriftC;   // allowed temperature drift during a reading
};

// Preset for one test liquid
struct Liquid {
  char  name[10];
  float targetRpm;   // rpm used for this liquid
  float muEstCP;     // expected viscosity, only for the Re estimate (0 = unknown)
  float rhoEstGcc;   // expected density, only for the Re estimate (0 = unknown)
  float muRefCP;     // theoretical viscosity to compare with (0 = empty, no comparison)
  float rhoRefGcc;   // theoretical density to compare with (0 = empty, no comparison)
};

struct Measurement {
  LiquidId liquid;
  float massG;
  float densityGcc;
  float tempStartC, tempEndC;
  float rpm;
  float torqueNm;      // Kt * netMa (NAN while Kt is 0)
  float netMa;         // headline rise in current over the empty cup
  float modeMa;        // most common net current
  float meanMa;        // mean net current (outliers removed)
  float sigmaMa;       // standard deviation (outliers removed)
  float baseMa;        // mean current with the cup empty, same rpm
  float ktFromRef;     // Kt this run implies if the liquid matches muRefCP (NAN = none)
  float muRefCP;       // theoretical value at this temperature (0 = none)
  float dynamicCP;
  float kinematicCST;
  float reynolds;      // from the MEASURED viscosity
  Quality quality;
};