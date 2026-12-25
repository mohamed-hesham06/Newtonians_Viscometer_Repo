#pragma once
#include <stdint.h>
#include "config.h"

// Plain running average (sum / count)
class RunningMean {
 public:
  void     reset()             { sum_ = 0.0f; n_ = 0; }
  void     add(float x)        { sum_ += x; n_++; }
  uint16_t count() const       { return n_; }
  float    mean() const        { return n_ ? sum_ / n_ : 0.0f; }
 private:
  float    sum_ = 0.0f;
  uint16_t n_   = 0;
};

// Remembers the last STABLE_WINDOW samples and tells you if they have settled.
class StabilityWindow {
 public:
  void  reset();
  void  add(float x);
  bool  full() const { return n_ >= STABLE_WINDOW; }
  float mean() const;
  // Stable = window full AND (max - min) <= max(relTol * |mean|, absTol)
  bool  stable(float relTol, float absTol) const;
 private:
  float buf_[STABLE_WINDOW];
  int   idx_ = 0;
  int   n_   = 0;
};