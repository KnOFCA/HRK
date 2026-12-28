#pragma once
#include "kernel/gameplay/session.h"
#include <optional>
#include <string_view>

namespace hrk {

inline TraceOperation commandOperation(std::string_view name) {
  using Op = TraceOperation;
  if (name == "start") return Op::Start;
  if (name == "pause") return Op::Pause;
  if (name == "resume") return Op::Resume;
  if (name == "seek") return Op::Seek;
  if (name == "stop") return Op::Stop;
  if (name == "background") return Op::Background;
  if (name == "foreground") return Op::Foreground;
  if (name == "measure") return Op::Measure;
  if (name == "120hz") return Op::Request120Hz;
  return Op::UnknownCommand;
}

// Called under the session owner's control lock. Clear only once, after the
// transition, so events published after the queue snapshot survive.
template<class Queue, class PlatformAction>
Error runControl(GameplaySession& session, Queue& input, TraceOperation op,
                 TimeNs host, std::optional<TimeNs> target, PlatformAction platform) {
  using Op = TraceOperation;
  InputTrace::Scope scope(session.trace(), op, host, target.value_or(0));
  const auto before = session.state();
  Error result = Error::InvalidArgument;
  bool clear = false;
  switch (op) {
    case Op::Start:
      result = session.start(host);
      clear = result == Error::Ok;
      break;
    case Op::Resume:
      result = session.resume(host);
      clear = result == Error::Ok;
      break;
    case Op::Pause:
      result = session.pause();
      clear = result == Error::Ok;
      break;
    case Op::Seek:
      if (target) result = session.seek(*target, host);
      clear = result == Error::Ok;
      break;
    case Op::Stop:
      session.stop();
      result = Error::Ok;
      clear = true;
      break;
    case Op::Background:
    case Op::SurfaceDestroy:
    case Op::AudioInterrupt:
    case Op::AudioError:
      result = before == SessionState::Playing ? session.pause() : Error::Ok;
      clear = true;
      break;
    case Op::Measure:
    case Op::Request120Hz:
      result = platform();
      break;
    default: // Includes foreground and unknown commands (legacy InvalidArgument).
      break;
  }
  const bool terminated = before != SessionState::Finished &&
                          session.state() == SessionState::Finished;
  if (clear || terminated) input.clear();
  if (op == Op::SurfaceDestroy) platform();

  // The legacy capture policy cleared even rejected and observational commands.
  if (scope.trace && op == Op::Request120Hz) scope.trace->platformResult(result);
  if (scope.trace && scope.trace->runtime() && op == Op::Seek && !target)
    scope.trace->issue(CaptureError::TraceIncomplete);
  if (scope.trace && !scope.trace->runtime() && (!clear || op == Op::AudioInterrupt || op == Op::AudioError))
    scope.trace->issue(CaptureError::TraceIncomplete);
  session.finishTrace(scope, result);
  return result;
}
} // namespace hrk
