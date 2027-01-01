#pragma once
#include "interface/platform/platform.h"
namespace hrk {
class MonotonicClock {
public:
  virtual ~MonotonicClock() = default;
  virtual TimeNs now() const { return monotonicNow(); }
};

// Only the Playing update path checks progress. Each entry into Playing
// replaces the baseline, independent of the input mapping epoch.
class PlaybackProgress {
  const MonotonicClock* host_;
  TimeNs baseHost_ = 0, baseSong_ = 0;
public:
  explicit PlaybackProgress(const MonotonicClock* host) : host_(host) {}
  TimeNs lastHost = 0;
  TimeNs baseHost() const { return baseHost_; }
  TimeNs baseSong() const { return baseSong_; }
  bool enabled() const { return host_ != nullptr; }
  void reset(TimeNs song);
  bool stalled(TimeNs song, TimeNs duration);
};
class AudioClock { IAudioBackend& backend_; public: explicit AudioClock(IAudioBackend& b) : backend_(b) {} TimeNs now() const { return backend_.position(); } };
enum class ClockState { Stopped, Playing, Paused };
class SongClock {
  AudioClock audio_; ClockState state_ = ClockState::Stopped; mutable TimeNs time_ = 0;
public:
  explicit SongClock(IAudioBackend& backend) : audio_(backend) {}
  TimeNs now() const;
  TimeNs observe() const;
  void start() { time_ = audio_.now(); state_ = ClockState::Playing; }
  TimeNs cached() const { return time_; }
  void freeze() { state_ = ClockState::Paused; }
  void pause() { time_ = now(); freeze(); }
  void resume() { state_ = ClockState::Playing; }
  void seek(TimeNs time) { time_ = time; }
  void stop() { time_ = 0; state_ = ClockState::Stopped; }
  ClockState state() const { return state_; }
};
// A repeated device block may confirm EOF, but cannot replace the input anchor.
struct SampleHistory {
  enum class Result { Invalid, Repeated, Fresh };
  TimeNs host = -1, song = 0;
  Result inspect(TimeNs stamp, TimeNs position, TimeNs start, TimeNs now) {
    if (stamp < start || stamp > now || stamp < host || !validTime(position))
      return Result::Invalid;
    if (stamp == host)
      return position == song ? Result::Repeated : Result::Invalid;
    host = stamp;
    song = position;
    return Result::Fresh;
  }
};
class ClockMapper {
  TimeNs host_ = 0, song_ = 0, epoch_ = 0;
public:
  void anchor(TimeNs host, TimeNs song) { require(host >= 0 && validTime(song), Error::InvalidArgument); host_ = epoch_ = host; song_ = song; }
  void synchronize(TimeNs host, TimeNs song) { require(host >= 0 && validTime(song), Error::InvalidArgument); host_ = host; song_ = song; }
  SampleHistory currentAnchor() const { return {host_, song_}; }
  Error map(TimeNs host, TimeNs& song) const;
};
}
