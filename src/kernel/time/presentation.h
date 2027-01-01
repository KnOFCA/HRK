#pragma once
#include "kernel/time/estimator.h"
#include <algorithm>
namespace hrk {
class PresentationClock {
  ClockEstimator audio_;
  TimeNs half_, threshold_, host_ = -1, base_ = 0, floor_ = 0, error_ = 0;
  uint64_t jumps_ = 0;
  bool paused_ = false;

public:
  PresentationClock(TimeNs half, TimeNs threshold, TimeNs age, TimeNs lead)
      : audio_(age, lead), half_(half), threshold_(threshold) {
    require(validTime(half) && half > 0 && validTime(threshold) && threshold > 0,
            Error::InvalidArgument);
  }
  void reset(uint64_t epoch, TimeNs start, TimeNs song) {
    require(validTime(song), Error::InvalidArgument);
    audio_.reset(epoch, start);
    host_ = -1;
    base_ = floor_ = song;
    error_ = 0;
    jumps_ = 0;
    paused_ = false;
  }
  void stop() {
    audio_.stop();
    host_ = -1;
    base_ = floor_ = error_ = 0;
    jumps_ = 0;
    paused_ = false;
  }
  void pause(TimeNs song) {
    require(validTime(song), Error::InvalidArgument);
    base_ = floor_ = song;
    paused_ = true;
    audio_.stop();
  }
  void resume(uint64_t epoch, TimeNs start) { reset(epoch, start, base_); }
  bool synchronize(ClockSample sample) {
    if (paused_ || !audio_.synchronize(sample))
      return false;
    TimeNs next = sample.song;
    error_ = 0;
    // The filter advances at sample time, never at the predicted frame time.
    if (host_ >= 0) {
      const auto dt = sample.host - host_;
      if (dt > maxTime - base_)
        ++jumps_;
      else {
        error_ = sample.song - (base_ + dt);
        if (std::abs(error_) >= threshold_)
          ++jumps_;
        else
          next -= std::llround(static_cast<double>(error_) *
                               std::exp2(-static_cast<double>(dt) / static_cast<double>(half_)));
      }
    }
    base_ = next;
    host_ = sample.host;
    return true;
  }
  TimeNs maxLead() const { return audio_.maxLead(); }
  TimeNs error() const { return error_; }
  uint64_t reanchors() const { return jumps_; }
  // Commit only the pre-offset estimate of a successfully drawn frame.
  void presented(TimeNs song) {
    if (validTime(song))
      floor_ = std::max(floor_, song);
  }
  ClockEstimate estimate(TimeNs now, TimeNs target) const {
    if (paused_)
      return {base_, ClockStatus::Paused};
    auto v = audio_.estimate(now, target);
    if (!v.valid())
      return {floor_, v.status};
    const auto dt = target - host_;
    if (dt > maxTime - base_)
      return {floor_, ClockStatus::Invalid};
    return {std::max(floor_, base_ + dt), ClockStatus::Ready};
  }
};
} // namespace hrk
