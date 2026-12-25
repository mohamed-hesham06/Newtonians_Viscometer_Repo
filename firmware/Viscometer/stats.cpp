#include "stats.h"
#include <math.h>

void StabilityWindow::reset() {
  idx_ = 0;
  n_   = 0;
}

void StabilityWindow::add(float x) {
  buf_[idx_] = x;
  idx_ = (idx_ + 1) % STABLE_WINDOW;
  if (n_ < STABLE_WINDOW) n_++;
}

float StabilityWindow::mean() const {
  if (n_ == 0) return 0.0f;
  float sum = 0.0f;
  for (int i = 0; i < n_; i++) sum += buf_[i];
  return sum / static_cast<float>(n_);
}

bool StabilityWindow::stable(float relTol, float absTol) const {
  if (!full()) return false;
  float mn = buf_[0], mx = buf_[0];
  for (int i = 1; i < STABLE_WINDOW; i++) {
    if (buf_[i] < mn) mn = buf_[i];
    if (buf_[i] > mx) mx = buf_[i];
  }
  float allowed = relTol * fabsf(mean());
  if (allowed < absTol) allowed = absTol;
  return (mx - mn) <= allowed;
}