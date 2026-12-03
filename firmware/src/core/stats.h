#pragma once
// ============================================================================
// stats.h  (core layer: PURE MATH, no hardware, no dynamic memory)
//
// Rolling-window statistics and "is the signal stable?" detection.
// Used by the WAIT_STABLE state to decide when the torque has settled.
//
// OWNER: Mohamed Zein
//
// NOT handled here: the timeout. The state machine owns it and goes to ERROR.
// ============================================================================

#include "config.h"

// Fixed-size circular buffer of the most recent STATS_WINDOW_SIZE samples.
// Once full, each push() overwrites the oldest sample.
class RollingStats {
public:
  // Add a sample. NAN/infinite values are ignored (so a bad reading can neither
  // corrupt the statistics nor make the signal look stable).
  void push(float x);

  // Number of valid samples currently held (0 .. STATS_WINDOW_SIZE).
  int count() const;

  // True once the window holds STATS_WINDOW_SIZE samples.
  bool full() const;

  // Mean of the samples in the window. Returns 0 if empty.
  float mean() const;

  // Sample standard deviation (divides by n-1). Returns 0 if fewer than 2 samples.
  float stddev() const;

  // Least-squares slope of the window in units per sample (oldest -> newest).
  // Returns 0 if fewer than 2 samples.
  float slope() const;

  // Empty the window (call when a new measurement starts).
  void reset();

private:
  float buf_[STATS_WINDOW_SIZE] = {0};
  int   head_  = 0;   // index where the next sample is written (= oldest once full)
  int   count_ = 0;

  float at(int i) const;   // i-th sample in chronological order (0 = oldest)
};

// Stable = window full AND noise small AND no trend:
//   stddev / ref        < maxRelStdDev
//   |slope*(n-1)| / ref < maxRelDrift     (total change across the window)
// where ref = max(|mean|, refFloor). The floor prevents division by ~0.
bool isStable(const RollingStats& s,
              float maxRelStdDev = STABLE_MAX_REL_STDDEV,
              float maxRelDrift  = STABLE_MAX_REL_DRIFT,
              float refFloor     = STABLE_REF_FLOOR);