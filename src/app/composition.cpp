#include "app/composition.h"
#include "games/reference/reference.h"
#include "games/mania/mania.h"
#include "games/arc/arc.h"
#include "games/gesture/gesture.h"
#include "kernel/audio/audio.h"
namespace hrk {
Composition::Composition(IAudioBackend &audio,
                         const MonotonicClock *progressClock)
    : monitor_(progressClock != nullptr), progressClock_(progressClock), audio_(audio),
      game_(std::make_unique<reference::ReferenceGame>()),
      session_(std::make_unique<GameplaySession>(
          *game_, audio, ControlPolicy::Runtime, progressClock)) {
  session_->setTrace(&trace_);
}
Error Composition::selectGame(const std::string &name, bool trial) {
  if (name != "reference" && name != "mania" && name != "arc" && name != "gesture")
    return Error::InvalidArgument;
  if (!idle() || trial || trace_.active())
    return Error::InvalidState;
  try {
    std::unique_ptr<IGameModule> next;
    if (name == "gesture")
      next = std::make_unique<gesture::GestureGame>();
    else if (name == "arc")
      next = std::make_unique<arc::ArcGame>();
    else if (name == "mania")
      next = std::make_unique<mania::ManiaGame>();
    else
      next = std::make_unique<reference::ReferenceGame>();
    auto session = std::make_unique<GameplaySession>(
        *next, audio_, ControlPolicy::Runtime, progressClock_);
    session->setTrace(&trace_);
    session_ = std::move(session);
    game_ = std::move(next);
    return Error::Ok;
  } catch (const std::bad_alloc &) {
    return Error::BackendFailure;
  }
}
CaptureError Composition::beginCapture(TraceHeader header) {
  const auto module = descriptor();
  const bool hand = header.policyVersion == "v0.3.0-gesture";
  const bool spatial = header.policyVersion == "v0.2.0-arc";
  const bool multi = hand || spatial || header.policyVersion == "v0.1.4-mania";
  if (module.id != (hand ? 4u : spatial ? 3u : multi ? 2u : 1u) || !header.moduleKey.empty())
    return CaptureError::CaptureInvalidState;
  if (multi) {
    header.moduleKey = hand ? "gesture" : spatial ? "arc" : "mania";
    header.gameId = module.id;
    header.ruleVersion = module.ruleVersion;
    header.replayVersion = module.replayVersion;
  }
  if (multi || header.policyVersion == "v0.1.3-timing") {
    if (!monitor_ || !audio_.reorderInputs())
      return CaptureError::CaptureInvalidState;
  } else {
    header.policyVersion = monitor_               ? "v0.1.2-runtime"
                           : audio_.reorderInputs() ? "v0.1.1-reorder"
                                                    : "v0.1.0-observe";
  }
  if (multi || header.policyVersion == "v0.1.3-timing") header.settings = settings_;
  header.inputDeliveryGrace = audio_.inputDeliveryGrace();
  const auto state = session_->state();
  return trace_.beginCapture(header, monitor_
                                         ? state != SessionState::Created
                                         : state == SessionState::Playing ||
                                               state == SessionState::Paused);
}
Error Composition::load(const std::string &chart,
                        const std::vector<uint8_t> &bytes, RuntimeMode mode,
                        const std::vector<uint8_t> &replay) {
  InputTrace::Scope scope(&trace_, TraceOperation::Load,
                          trace_.active() ? monotonicNow() : 0);
  if (trace_.runtime()) {
    try {
      trace_.verifyAssets(chart, bytes);
    } catch (...) {
      trace_.issue(CaptureError::TraceIncomplete);
    }
  }
  try {
    auto c = game_->createChartLoader()->load(chart);
    auto pcm = decodeWav(bytes);
    Replay r;
    if (mode == RuntimeMode::Replay) {
      r = deserializeReplay(replay);
      require(r.header.formatVersion == descriptor().replayVersion,
              Error::ReplayIncompatible);
    }
    auto result = session_->load(c, pcm, mode,
                                 mode == RuntimeMode::Replay ? &r : nullptr, settings_);
    session_->finishTrace(scope, result);
    return result;
  } catch (const Failure &e) {
    // A failed replacement must not leave the previous v2 chart startable.
    if (descriptor().replayVersion == 2 && session_->state() == SessionState::Ready)
      session_->stop();
    if (trace_.runtime())
      trace_.issue(CaptureError::TraceIncomplete);
    session_->finishTrace(scope, e.error);
    return e.error;
  }
}
} // namespace hrk
