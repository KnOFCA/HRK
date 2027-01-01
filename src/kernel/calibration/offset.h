#pragma once
#include "kernel/base/base.h"
#include <algorithm>
#include <optional>
#include <utility>

namespace hrk {
enum class CalibrationStatus { Invalid, Insufficient, Limit, Dispersed, Ok };
struct OffsetConfig {
  size_t samples = 20, warmup = 4;
  TimeNs limit = 150 * ms, maxMad = 30 * ms;
};
struct OffsetResult {
  CalibrationStatus status = CalibrationStatus::Invalid;
  size_t count = 0;
  double medianNs = 0, madNs = 0;
  std::optional<int> suggestion;
};
// Control path. Twice the median avoids rounding before threshold checks.
inline OffsetResult calibrate(const std::vector<TimeNs> &errors, OffsetConfig config = {}) {
  OffsetResult r;
  if (config.samples <= config.warmup || config.samples > maxEvents || !validTime(config.limit) ||
      !validTime(config.maxMad))
    return r;
  if (errors.size() < config.samples) {
    r.status = CalibrationStatus::Insufficient;
    if (errors.size() > config.warmup)
      r.count = errors.size() - config.warmup;
    return r;
  }
  std::vector<TimeNs> values;
  values.reserve(config.samples - config.warmup);
  for (size_t i = config.warmup; i < config.samples; ++i) {
    if (errors[i] < -maxTime || errors[i] > maxTime)
      return r;
    values.push_back(errors[i]);
  }
  r.count = values.size();
  auto middleSum = [&]() {
    std::sort(values.begin(), values.end());
    return values[(r.count - 1) / 2] + values[r.count / 2];
  };
  const auto twice = middleSum();
  for (auto &x : values)
    x = std::abs(2 * x - twice);
  const auto fourMad = middleSum();
  r.medianNs = static_cast<double>(twice) / 2;
  r.madNs = static_cast<double>(fourMad) / 4;
  if (std::abs(twice) > 2 * config.limit)
    r.status = CalibrationStatus::Limit;
  else if (fourMad > 4 * config.maxMad)
    r.status = CalibrationStatus::Dispersed;
  else {
    r.status = CalibrationStatus::Ok;
    r.suggestion = static_cast<int>((twice + (twice < 0 ? -ms : ms)) / (2 * ms));
  }
  return r;
}

class BeatMatcher {
  std::vector<TimeNs> beats_;
  std::vector<uint8_t> used_;
  size_t count_ = 0;

public:
  explicit BeatMatcher(std::vector<TimeNs> beats) : beats_(std::move(beats)) {
    require(!beats_.empty() && beats_.size() <= maxEvents, Error::InvalidArgument);
    TimeNs last = -1;
    for (auto t : beats_) {
      require(validTime(t) && t > last, Error::InvalidArgument);
      last = t;
    }
    used_.resize(beats_.size());
  }
  BeatMatcher(TimeNs first, TimeNs interval, size_t n) {
    require(validTime(first) && interval > 0 && n > 0 && n <= maxEvents &&
                static_cast<TimeNs>(n - 1) <= (maxTime - first) / interval,
            Error::InvalidArgument);
    used_.resize(n);
    beats_.reserve(n);
    for (size_t i = 0; i < n; ++i)
      beats_.push_back(first + static_cast<TimeNs>(i) * interval);
  }
  size_t count() const { return count_; }
  std::optional<TimeNs> click(TimeNs song, bool preview = false) {
    if (preview || !validTime(song))
      return {};
    auto p = std::lower_bound(beats_.begin(), beats_.end(), song);
    if (p == beats_.end() || (p != beats_.begin() && song - *(p - 1) <= *p - song))
      --p;
    auto index = static_cast<size_t>(p - beats_.begin());
    if (used_[index])
      return {};
    used_[index] = 1;
    ++count_;
    return song - *p;
  }
};
} // namespace hrk
