#include "kernel/time/time.h"
#include <algorithm>
namespace hrk {
void PlaybackProgress::reset(TimeNs song) {
  if (!host_) return;
  baseHost_ = host_->now();
  baseSong_ = song;
}

bool PlaybackProgress::stalled(TimeNs song, TimeNs duration) {
  if (!host_) return false;
  const TimeNs host = lastHost = host_->now();
  if (song >= duration) return false;
  if (song > baseSong_) {
    baseHost_ = host;
    baseSong_ = song;
    return false;
  }
  return host - baseHost_ >= 500 * ms;
}

TimeNs SongClock::now() const { if (state_ == ClockState::Playing) time_ = std::max(time_, audio_.now()); return time_; }
Error ClockMapper::map(TimeNs host, TimeNs& song) const {
  if (host < epoch_) return Error::StaleInput;
  if (host - host_ > maxTime - song_) return Error::InvalidArgument;
  song = song_ + (host - host_); return validTime(song) ? Error::Ok : Error::StaleInput;
}
}
