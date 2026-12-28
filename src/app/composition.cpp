#include "app/composition.h"
#include "games/reference/reference.h"
#include "kernel/audio/audio.h"
namespace hrk {
Composition::Composition(IAudioBackend &audio,
                         const MonotonicClock *progressClock)
    : monitor_(progressClock != nullptr), audio_(audio),
      game_(std::make_unique<reference::ReferenceGame>()),
      session_(std::make_unique<GameplaySession>(
          *game_, audio, ControlPolicy::Runtime, progressClock)) {
  session_->setTrace(&trace_);
}
CaptureError Composition::beginCapture(TraceHeader header) {
  if (header.policyVersion == "v0.1.3-timing") {
    if (!monitor_ || !audio_.reorderInputs())
      return CaptureError::CaptureInvalidState;
  } else {
    header.policyVersion = monitor_               ? "v0.1.2-runtime"
                           : audio_.reorderInputs() ? "v0.1.1-reorder"
                                                    : "v0.1.0-observe";
  }
  if (header.policyVersion == "v0.1.3-timing") header.settings = settings_;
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
    if (mode == RuntimeMode::Replay)
      r = deserializeReplay(replay);
    auto result = session_->load(c, pcm, mode,
                                 mode == RuntimeMode::Replay ? &r : nullptr, settings_);
    session_->finishTrace(scope, result);
    return result;
  } catch (const Failure &e) {
    if (trace_.runtime())
      trace_.issue(CaptureError::TraceIncomplete);
    session_->finishTrace(scope, e.error);
    return e.error;
  }
}
} // namespace hrk
