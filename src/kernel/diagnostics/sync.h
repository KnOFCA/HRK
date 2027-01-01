#pragma once
#include "kernel/base/base.h"
#include <algorithm>
namespace hrk {
struct TimingSummary {
  size_t count = 0;
  uint64_t overwritten = 0;
  TimeNs p95 = 0, p99 = 0, maximum = 0;
};
class TimingWindow {
  std::array<TimeNs, 256> values_{};
  size_t count_ = 0, next_ = 0;
  uint64_t overwritten_ = 0;

public:
  void add(TimeNs value) {
    values_[next_] = value;
    next_ = (next_ + 1) % values_.size();
    if (count_ < values_.size())
      ++count_;
    else
      ++overwritten_;
  }
  // Control thread only, after stopping collection.
  TimingSummary summary() const {
    if (!count_)
      return {};
    auto sorted = values_;
    std::sort(sorted.begin(), sorted.begin() + static_cast<ptrdiff_t>(count_));
    return {count_, overwritten_, sorted[(count_ * 95 - 1) / 100], sorted[(count_ * 99 - 1) / 100],
            sorted[count_ - 1]};
  }
};
class IntervalWindow : public TimingWindow {
  TimeNs last_ = -1;

public:
  uint64_t rejected = 0;
  bool observe(TimeNs t) {
    if (t <= last_) {
      ++rejected;
      return false;
    }
    if (last_ >= 0)
      add(t - last_);
    last_ = t;
    return true;
  }
};
struct SyncMetrics {
  IntervalWindow callbacks, submissions, presentations, updates;
  TimingWindow ages, errors;
  uint64_t missing = 0, early = 0, distant = 0, degraded = 0, reanchors = 0, invalidSamples = 0,
           failedFrames = 0;
  void sample(TimeNs now, TimeNs host, TimeNs residual, bool jumped) {
    if (host < 0 || now < host || !updates.observe(host)) {
      ++invalidSamples;
      return;
    }
    ages.add(now - host);
    errors.add(residual);
    if (jumped)
      ++reanchors;
  }
  void reset() { *this = {}; }
};
} // namespace hrk
