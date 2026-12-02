#include "fusion.h"
#include <math.h>

FusedTorque fuse(const TorqueEstimate& a, const TorqueEstimate& b, float chiMax) {
  FusedTorque f{};
  if (a.valid && b.valid) {
    float wa = 1.0f / (a.sigma * a.sigma);
    float wb = 1.0f / (b.sigma * b.sigma);
    f.nmm   = (wa * a.nmm + wb * b.nmm) / (wa + wb);
    f.sigma = sqrtf(1.0f / (wa + wb));
    f.chi   = fabsf(a.nmm - b.nmm) / sqrtf(a.sigma * a.sigma + b.sigma * b.sigma);
    f.consistent  = f.chi < chiMax;
    f.sourcesUsed = 2;
  } else if (a.valid || b.valid) {
    const TorqueEstimate& s = a.valid ? a : b;
    f.nmm = s.nmm; f.sigma = s.sigma;
    f.consistent  = false;   // cannot cross-check
    f.sourcesUsed = 1;
  }
  return f;
}
