#pragma once
#include "interface/game/game.h"
#include "kernel/input/input.h"
#include "kernel/replay/replay.h"
namespace hrk {
class PresentationClock;
struct SyncMetrics;
// ArchivedRuntime replays pre-sync runtime traces with their original EOF policy.
enum class ControlPolicy { Runtime, LegacyTrace, ArchivedRuntime };

struct Diagnostics { uint64_t frames=0, inputs=0, judgments=0, rejectedInputs=0, reorderDropped=0, previewDropped=0, pendingPeak=0; double fps=0; TimeNs maxInputDelay=0; };
class GameplaySession : public IJudgmentSink {
  IGameModule& game_; TraceAudioBackend audio_;
  std::shared_ptr<const IRuntimeChart> chart_;
  std::unique_ptr<IGameRules> rules_; std::unique_ptr<IScoreSystem> score_; std::unique_ptr<IGameRenderer> renderer_;
  const ControlPolicy policy_;
  FaultCause fault_ = FaultCause::None;
  bool pauseFailed_ = false;
  PlaybackProgress progress_;
  SongClock clock_; ClockMapper mapper_; InputQueue queue_; PointerState pointers_;
  RuntimeMode mode_=RuntimeMode::Play; SessionState state_=SessionState::Created;
  Replay replay_; ReplayCursor replayCursor_; std::vector<JudgmentResult> judgments_;
  Diagnostics diagnostics_; TimeNs watermark_=0, previousFrame_=0;
  InputEvent pending_{}; bool hasPending_=false;
  InputTrace* trace_=nullptr;TraceInput pendingTrace_{};uint64_t mappingSample_=0;TimeNs epochHost_=0;
  bool showFeedback_=true, endedNormally_=false;
  TimingSettings settings_{};
  TimeNs duration_=0;
  struct Hint {uint64_t event; Vec2 position;};
  std::unique_ptr<Hint[]> hints_;
  size_t hintCount_=0;
  uint64_t nextHint_=0, frame_=0;
  void cancelHint(const TraceInput&);
  struct Observation;
  Error advance(Observation&);
  Error drawFrame(IRenderBackend&,TimeNs,const FrameSubmission*,const TimeNs*);
  struct BufferedInput { TraceInput input; size_t ordinal; };
  static constexpr size_t pendingLimit=2048;
  struct ReorderBuffer {
    BufferedInput items[2*pendingLimit];
    TimeNs eofStart=-1;
    SampleHistory samples;
  };
  std::unique_ptr<ReorderBuffer> buffered_;
  size_t retained_=0;
  unsigned eofUpdates_=0;
  Error finishEof(Error result, bool timedOut);
  Error updateBuffered(TimeNs now, TimeNs duration, bool sampled, TimeNs sampleSong);
  void clearBuffered(size_t first, size_t end);
  RecordingPosition recordingPosition() const;
  TraceOutcome snapshot() const { return {clock_.cached(), state_, fault_, pauseFailed_}; }
  void resetProgress(TimeNs);
  void clearInputs();
  Error terminateFault(FaultCause cause);
  Error launchFailure(Error result, FaultCause cause);
  void replayThrough(TimeNs);
  Error interruptPlay();
  void releaseContinuous();
  void resetResults(); void feed(const InputEvent& event);
public:
  GameplaySession(IGameModule& game,IAudioBackend& audio, ControlPolicy policy = ControlPolicy::Runtime,
                  const MonotonicClock* progressClock = nullptr);
  ~GameplaySession() override;
  Error load(std::shared_ptr<const IRuntimeChart> chart,const Pcm& pcm,RuntimeMode mode,const Replay* replay=nullptr,TimingSettings settings={});
  Error start(TimeNs host); Error pause(); Error resume(TimeNs host); Error seek(TimeNs time,TimeNs host); void stop();
  Error push(const RawInputEvent& event);
  Error pushTraced(const InputEnvelope& event);
  void setTrace(InputTrace* trace){trace_=trace;audio_.trace(trace);}
  InputTrace* trace() const{return trace_;}
  void finishTrace(InputTrace::Scope&,Error result=Error::Ok) const;
  Error update(TracedPlatformQueue* platform = nullptr); Error render(IRenderBackend& output,TimeNs host,const FrameSubmission* submission=nullptr);
  Error renderTimed(IRenderBackend&,FrameTiming,PresentationClock&,const FrameSubmission* = nullptr,SyncMetrics* = nullptr);
  void emit(const JudgmentResult& judgment) override;
  SessionState state() const { return state_; } TimeNs time() const;
  FaultCause faultCause() const { return fault_; }
  bool pauseFailed() const { return pauseFailed_; }
  void showFeedback(bool enabled) { if(state_==SessionState::Ready) showFeedback_=enabled; }
  IGameFeedback* feedback() const { return rules_->feedback(); }
  std::string feedbackPage(size_t index) const {
    auto view=feedback();
    return view ? view->page(index,endedNormally_) : std::string{};
  }
  Score score() const { return score_->score(); }
  const Diagnostics& diagnostics() const { return diagnostics_; }
  const std::vector<JudgmentResult>& judgments() const { return judgments_; }
  TimeNs committedTime() const { return watermark_; }
  size_t committedRecords() const { return mode_==RuntimeMode::Play ? replay_.size() : replayCursor_.inputs+replayCursor_.controls; }
  const Replay& replay() const { return replay_; }
  uint64_t overflowCount() const { return queue_.overflow(); }
};
}
