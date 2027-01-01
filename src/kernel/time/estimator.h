#pragma once
#include "kernel/time/time.h"

namespace hrk {
struct ClockSample {
  TimeNs host, song;
  uint64_t epoch;
};
enum class ClockStatus { Ready, Missing, Expired, Invalid, Paused };
struct ClockEstimate {
  TimeNs song;
  ClockStatus status;
  bool valid() const { return status == ClockStatus::Ready; }
};

class ClockEstimator {
  ClockMapper mapper_;
  TimeNs age_, lead_, start_ = -1;
  ClockSample last_{-1, 0, 0};

public:
  ClockEstimator(TimeNs age, TimeNs lead) : age_(age), lead_(lead) {
    require(validTime(age) && validTime(lead), Error::InvalidArgument);
  }
  void reset(uint64_t epoch, TimeNs start) {
    require(start >= 0, Error::InvalidArgument);
    start_ = start;
    last_ = {-1, 0, epoch};
    mapper_.anchor(start, 0);
  }
  void stop() {
    start_ = -1;
    last_.host = -1;
  }
  bool synchronize(ClockSample s) {
    if (start_ < 0 || s.epoch != last_.epoch || s.host < start_ || s.host <= last_.host ||
        !validTime(s.song))
      return false;
    mapper_.synchronize(s.host, s.song);
    last_ = s;
    return true;
  }
  Error map(TimeNs host, TimeNs &song) const {
    return last_.host < 0 ? Error::StaleInput : mapper_.map(host, song);
  }
  TimeNs maxLead() const { return lead_; }
  ClockEstimate estimate(TimeNs now, TimeNs target) const {
    if (last_.host < 0)
      return {0, ClockStatus::Missing};
    if (now < last_.host || target < now || target - now > lead_)
      return {last_.song, ClockStatus::Invalid};
    if (now - last_.host > age_)
      return {last_.song, ClockStatus::Expired};
    TimeNs song;
    if (map(target, song) != Error::Ok)
      return {last_.song, ClockStatus::Invalid};
    return {song, ClockStatus::Ready};
  }
};
} // namespace hrk
