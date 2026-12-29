#pragma once
#include <cstdint>
namespace hrk {
enum class FaultCause : uint8_t {
  None,
  Seek,
  ClockStall,
  EofTimeout,
  EofPause,
  Pause,
  Start,
  Resume,
  Recording
};
enum class RuntimeMode : uint8_t { Play, Replay, AutoPlay };
enum class SessionState : uint8_t {
  Created,
  Loading,
  Ready,
  Playing,
  Paused,
  Finished
};
inline const char *faultName(FaultCause cause) {
  switch (cause) {
  case FaultCause::None:
    return "none";
  case FaultCause::Seek:
    return "seek";
  case FaultCause::ClockStall:
    return "clock_stall";
  case FaultCause::EofTimeout:
    return "eof_timeout";
  case FaultCause::EofPause:
    return "eof_pause";
  case FaultCause::Pause:
    return "pause";
  case FaultCause::Start:
    return "start";
  case FaultCause::Resume:
    return "resume";
  case FaultCause::Recording:
    return "recording";
  }
  return "none";
}
inline const char *stateName(SessionState state) {
  constexpr const char *names[] = {"Created", "Loading", "Ready",
                                   "Playing", "Paused",  "Finished"};
  return names[static_cast<unsigned>(state)];
}
inline const char *modeName(RuntimeMode mode) {
  constexpr const char *names[] = {"Play", "Replay", "AutoPlay"};
  return names[static_cast<unsigned>(mode)];
}
} // namespace hrk
