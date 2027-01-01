#include "kernel/gameplay/session.h"
#include "kernel/base/sha256.h"
#include <algorithm>
#include <new>
#include "kernel/time/presentation.h"
#include "kernel/diagnostics/sync.h"
namespace hrk {
struct GameplaySession::Observation {
  GameplaySession& session; InputTrace::Scope scope; Error error=Error::Ok;
  TimeNs before,now=0;bool hasTimes=false;
  Observation(GameplaySession& s,TraceOperation op,TimeNs host,TimeNs target=0,bool update=false):session(s),scope(s.trace_,op,host,target,update),before(s.watermark_){}
  ~Observation(){if(scope.trace){std::array<uint32_t,32> ids{};auto n=session.pointers_.snapshot(ids);scope.finish(error,ids,n,before,session.watermark_,now,hasTimes,session.snapshot(),session.recordingPosition());}}
  Error result(Error e){error=e;return e;}
};
RecordingPosition GameplaySession::recordingPosition() const {
  RecordingPosition position{committedRecords(),0,watermark_,0};
  const auto count = mode_==RuntimeMode::Play ? replay_.interruptions.size() : replayCursor_.controls;
  if(count){
    const auto& last=replay_.interruptions[count-1];
    position.lastInterrupt=last.inputsBefore+count;
    position.interruptTime=last.time;
  }
  return position;
}
void GameplaySession::finishTrace(InputTrace::Scope& scope,Error result) const{if(scope.trace){std::array<uint32_t,32> ids{};auto n=pointers_.snapshot(ids);scope.finish(result,ids,n,0,0,0,false,snapshot(),recordingPosition());}}
TimeNs GameplaySession::time() const{InputTrace::Scope scope(trace_,TraceOperation::Status,trace_ && trace_->active()?monotonicNow():0);auto t=clock_.now();finishTrace(scope);return t;}
void GameplaySession::cancelHint(const TraceInput& i){
  if(i.event.raw.phase!=InputPhase::Down)return;
  for(size_t n=0;n<hintCount_;++n)if(hints_[n].event==i.event.trace.event){
    for(size_t j=n+1;j<hintCount_;++j)hints_[j-1]=hints_[j];
    --hintCount_;
    break;
  }
}
void GameplaySession::clearInputs(){
  hintCount_=0;
  if(trace_ && trace_->active()){
    queue_.clearObserved([&](const InputEnvelope& e){trace_->cleared(e);});
    if(hasPending_){auto i=pendingTrace_;i.before=i.after=watermark_;i.valid&=~SongValue;i.stage=TraceStage::Terminal;i.disposition=TraceDisposition::Cleared;i.reason=TraceReason::LifecycleClear;trace_->input(TraceSource::Session,i);}
  }else queue_.clear();
  clearBuffered(0,retained_);
  retained_=0;
  eofUpdates_=0;
  if(buffered_){
    buffered_->eofStart=-1;
    buffered_->samples={};
  }
  hasPending_=false;
}
GameplaySession::GameplaySession(IGameModule& g, IAudioBackend& a, ControlPolicy policy,
                                 const MonotonicClock* progressClock)
    : game_(g), audio_(a), rules_(g.createRules()), score_(g.createScoreSystem()),
      renderer_(g.createRenderer()), policy_(policy),
      progress_(policy != ControlPolicy::LegacyTrace ? progressClock : nullptr), clock_(audio_) {}
GameplaySession::~GameplaySession(){audio_.stop();}
void GameplaySession::resetResults(){rules_->reset(*chart_);score_->reset();judgments_.clear();pointers_.clear();replayCursor_={};watermark_=0;diagnostics_.inputs=diagnostics_.judgments=0;}
Error GameplaySession::load(std::shared_ptr<const IRuntimeChart> c,const Pcm& pcm,RuntimeMode mode,const Replay* replay,TimingSettings settings){
  Observation observe(*this,TraceOperation::Load,trace_ && trace_->active()?monotonicNow():0,0,false);
  if (trace_ && trace_->runtime()) {
    try {
      std::string hash;
      if (mode == RuntimeMode::Replay && replay) {
        const auto bytes = serializeReplay(*replay);
        hash = sha256(std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
      }
      trace_->loadMode(mode, hash);
      if (!progress_.enabled() || (mode == RuntimeMode::Replay && hash.empty()))
        trace_->issue(CaptureError::TraceIncomplete);
    } catch (...) { trace_->issue(CaptureError::TraceIncomplete); }
  }
  if(state_==SessionState::Playing || state_==SessionState::Paused) return observe.result(Error::InvalidState);
  if(!settings.valid())return observe.result(Error::InvalidArgument);
  stop(); endedNormally_=false; state_=SessionState::Loading;
  try {
    require(c!=nullptr && pcm.frames()>0 && pcm.duration()>=c->endTime(),Error::InvalidArgument);
    static_assert(sizeof(InputTrace)+InputTrace::capacity+4098*sizeof(TraceContext)
                  +sizeof(ReorderBuffer)<1024*1024, "trace and reorder budget");
    if(mode==RuntimeMode::Play && audio_.reorderInputs()){
      require(audio_.inputDeliveryGrace()==40*ms,Error::InvalidArgument);
      if(!buffered_)buffered_.reset(new(std::nothrow) ReorderBuffer);
      if(!buffered_){state_=SessionState::Created;return observe.result(Error::BackendFailure);}
    }else buffered_.reset();
    static_assert(sizeof(Hint)*pendingLimit<=65536);
    if(settings.preview && buffered_ && !hints_){
      hints_.reset(new(std::nothrow) Hint[pendingLimit]);
      require(hints_!=nullptr,Error::BackendFailure);
    }
    Replay candidate; const auto descriptor=game_.descriptor(); candidate.header.formatVersion=descriptor.replayVersion;candidate.header.gameId=descriptor.id; candidate.header.ruleVersion=descriptor.ruleVersion; candidate.header.chartHash=c->hash();
    if(mode==RuntimeMode::Replay){require(replay!=nullptr,Error::ReplayInvalid);validateReplay(*replay,c->hash(),descriptor.id,descriptor.ruleVersion,descriptor.replayVersion);
      if(!replay->interruptions.empty()){
        require(replay->interruptions.back().time<=pcm.duration() && replay->interruptions.size()<=c->size(),Error::ReplayInvalid);
        // Validate semantics in a private state, before replacing the session.
        struct Ignore final : IJudgmentSink { void emit(const JudgmentResult&) override {} } sink;
        auto check=game_.createRules();
        check->reset(*c);
        size_t input=0;
        for(const auto& control:replay->interruptions){
          while(input<control.inputsBefore)check->input(replay->events[input++],sink);
          check->advance(control.time,sink);
          require(check->hasContinuousState(),Error::ReplayInvalid);
          check->interrupt(control.time,sink);
        }
      }
      candidate=*replay;}
    else if(mode==RuntimeMode::AutoPlay) candidate.events=game_.createInput()->autoPlay(*c);
    require(candidate.events.empty() || candidate.events.back().songTime<=pcm.duration(),Error::ReplayInvalid);
    if(mode==RuntimeMode::Play){
      candidate.events.reserve(maxEvents);
      if(descriptor.replayVersion==2)candidate.interruptions.reserve(c->size());
    }
    judgments_.reserve(c->size());
    auto result=audio_.load(pcm);require(result==Error::Ok,result);
    chart_=std::move(c);mode_=mode;replay_=std::move(candidate);replayCursor_={};
    settings_=settings;
    duration_=pcm.duration();
    nextHint_=frame_=0;
    if(trace_){
      trace_->bindModule(descriptor.id,descriptor.ruleVersion,descriptor.replayVersion,chart_->hash());
      trace_->bindSettings(settings);
    }
    fault_=FaultCause::None;pauseFailed_=false;clock_.stop();
    diagnostics_={};previousFrame_=0;resetResults();state_=SessionState::Ready;return observe.result(Error::Ok);
  }catch(const std::bad_alloc&){audio_.stop();state_=SessionState::Created;return observe.result(Error::BackendFailure);}
  catch(const Failure& e){audio_.stop();state_=SessionState::Created;return observe.result(e.error);}
}
Error GameplaySession::launchFailure(Error result, FaultCause cause) {
  if (policy_ == ControlPolicy::LegacyTrace || audio_.launchFailureRetrySafe()) return result;
  return terminateFault(cause);
}

void GameplaySession::resetProgress(TimeNs song) {
  progress_.reset(song);
  if (trace_ && trace_->runtime()) {
    RuntimeRecord r{};
    r.phase = RuntimePhase::Baseline;
    r.host = progress_.baseHost();
    r.song = song;
    trace_->runtimeRecord(r);
  }
}

Error GameplaySession::start(TimeNs host){
  Observation observe(*this,TraceOperation::Start,host,0,false);
  if(host<0)return observe.result(Error::InvalidArgument);
  if(state_!=SessionState::Ready) return observe.result(Error::InvalidState);
  const auto e = audio_.start();
  if (e != Error::Ok) return observe.result(launchFailure(e, FaultCause::Start));
  clock_.start();const auto song=clock_.now();mapper_.anchor(host,song);epochHost_=host;if(trace_)mappingSample_=trace_->anchor(host,song);state_=SessionState::Playing;
  resetProgress(song);
  return observe.result(Error::Ok);
}
void GameplaySession::releaseContinuous(){
  if(chart_ && rules_->hasContinuousState())rules_->discardContinuous(*chart_);
  if(auto view=feedback())view->clearMarkers();
}
Error GameplaySession::interruptPlay(){
  if(mode_!=RuntimeMode::Play || !rules_->hasContinuousState())return Error::Ok;
  auto& controls=replay_.interruptions;
  if(controls.size()>=controls.capacity() || controls.size()>=maxInterruptions)
    return terminateFault(FaultCause::Recording);
  controls.push_back({watermark_,replay_.events.size()});
  rules_->interrupt(watermark_,*this);
  return Error::Ok;
}
void GameplaySession::replayThrough(TimeNs t){
  auto& cursor=replayCursor_;
  while(cursor.due(replay_,t)){
    if(cursor.control(replay_)){
      const auto time=replay_.interruptions[cursor.controls++].time;
      rules_->advance(time,*this);
      rules_->interrupt(time,*this);
    }else feed(replay_.events[cursor.inputs++]);
  }
}
Error GameplaySession::pause(){
  Observation observe(*this,TraceOperation::Pause,trace_ && trace_->active()?monotonicNow():0,0,false);
  if(state_!=SessionState::Playing)return observe.result(Error::InvalidState);
  const auto e = audio_.pause();
  if (e != Error::Ok) {
    if (policy_ == ControlPolicy::LegacyTrace) return observe.result(e);
    pauseFailed_ = true;
    return observe.result(terminateFault(FaultCause::Pause));
  }
  clock_.pause();
  clearInputs();
  pointers_.clear();
  state_ = SessionState::Paused;
  return observe.result(interruptPlay());
}
Error GameplaySession::resume(TimeNs host){
  Observation observe(*this,TraceOperation::Resume,host,0,false);
  if(host<0)return observe.result(Error::InvalidArgument);
  if(state_!=SessionState::Paused)return observe.result(Error::InvalidState);
  const auto e = audio_.resume();
  if (e != Error::Ok) return observe.result(launchFailure(e, FaultCause::Resume));
  const auto song=clock_.now();mapper_.anchor(host,song);epochHost_=host;if(trace_)mappingSample_=trace_->anchor(host,song);clock_.resume();state_=SessionState::Playing;
  resetProgress(song);
  return observe.result(Error::Ok);
}
Error GameplaySession::terminateFault(FaultCause cause) {
  // Preserve the cached position without querying a failed renderer.
  releaseContinuous();
  clock_.freeze();
  audio_.stop();
  clearInputs();
  pointers_.clear();
  if (fault_ == FaultCause::None) fault_ = cause;
  state_ = SessionState::Finished;
  // The legacy capture format has no fault outcome or cleanup policy.
  if (trace_ && trace_->active() && !trace_->runtime()) trace_->issue(CaptureError::TraceIncomplete);
  return Error::BackendFailure;
}

void GameplaySession::stop() {
  Observation observe(*this,TraceOperation::Stop,trace_ && trace_->active()?monotonicNow():0);
  audio_.stop();
  releaseContinuous();
  if (fault_ == FaultCause::None) clock_.stop();
  clearInputs();
  pointers_.clear();
  state_ = SessionState::Finished;
}
Error GameplaySession::push(const RawInputEvent& event){
  InputTrace::Transfer action(trace_);
  if(trace_ && trace_->active())return pushTraced(trace_->receive(event,monotonicNow(),0,0,TraceSource::Session));
  return pushTraced(InputEnvelope{event,{}});
}
Error GameplaySession::pushTraced(const InputEnvelope& event){
  InputTrace::Transfer action(trace_);TraceInput i{};i.event=event;
  const bool preview=settings_.preview && buffered_ && event.raw.phase==InputPhase::Down;
  if(preview && !i.event.trace.event)i.event.trace.event=++nextHint_;
  Error e=(state_!=SessionState::Playing || mode_!=RuntimeMode::Play)?Error::InvalidState:queue_.pushTraced(i.event);
  if(trace_ && trace_->active()){
    i.stage=e==Error::Ok?TraceStage::SessionEnqueue:TraceStage::Terminal;i.disposition=e==Error::Ok?TraceDisposition::Queued:TraceDisposition::Rejected;i.error=e;
    if(e!=Error::Ok)i.reason=e==Error::InvalidState?TraceReason::InvalidState:e==Error::QueueFull?TraceReason::SessionQueueFull:TraceReason::InvalidInput;
    trace_->input(TraceSource::Session,i);
  }
  if(e==Error::Ok && preview){
    if(hintCount_==pendingLimit){
      ++diagnostics_.previewDropped;
      if(trace_)trace_->preview(i.event.trace.event,0,{});
    }else hints_[hintCount_++]={i.event.trace.event,event.raw.position};
  }
  return e;
}
void GameplaySession::emit(const JudgmentResult& j){judgments_.push_back(j);score_->add(j);++diagnostics_.judgments;}
void GameplaySession::feed(const InputEvent& e){pointers_.apply(e);rules_->input(e,*this);++diagnostics_.inputs;}
Error GameplaySession::seek(TimeNs t,TimeNs host){
  Observation observe(*this,TraceOperation::Seek,host,t,false);
  if(state_!=SessionState::Ready && state_!=SessionState::Playing && state_!=SessionState::Paused)return observe.result(Error::InvalidState);
  if(host<0 || !validTime(t) || t>audio_.duration())return observe.result(Error::InvalidArgument);
  const auto result = audio_.seek(t);
  if (result != Error::Ok) {
    if (policy_ == ControlPolicy::LegacyTrace) return observe.result(result);
    return observe.result(terminateFault(FaultCause::Seek));
  }
  clearInputs();
  if(mode_==RuntimeMode::Play) replay_.events.erase(std::upper_bound(replay_.events.begin(),replay_.events.end(),t,[](TimeNs time,const InputEvent& e){return time<e.songTime;}),replay_.events.end());
  if(mode_==RuntimeMode::Play){
    auto& controls=replay_.interruptions;
    while(!controls.empty() && controls.back().time>t)controls.pop_back();
  }
  resetResults();
  replayThrough(t);
  rules_->advance(t,*this);watermark_=t;clock_.seek(t);mapper_.anchor(host,t);epochHost_=host;if(trace_)mappingSample_=trace_->anchor(host,t);pointers_.clear();
  if(interruptPlay()!=Error::Ok)return observe.result(Error::BackendFailure);
  if(auto view=feedback())view->clearMarkers();
  if (state_ == SessionState::Playing) resetProgress(t);
  return observe.result(Error::Ok);
}
void GameplaySession::clearBuffered(size_t first,size_t end){
  if(!trace_ || !trace_->active())return;
  for(size_t n=first;n<end;++n){
    auto& i=buffered_->items[n].input;
    i.before=i.after=watermark_;
    i.valid&=~SongValue;
    i.stage=TraceStage::Terminal;
    i.disposition=TraceDisposition::Cleared;
    i.reason=TraceReason::LifecycleClear;
    trace_->input(TraceSource::Session,i);
  }
}

Error GameplaySession::finishEof(Error result, bool timedOut) {
  const auto paused = audio_.pause();
  if (policy_ != ControlPolicy::LegacyTrace) {
    if (paused != Error::Ok) {
      pauseFailed_ = true;
      return terminateFault(timedOut ? FaultCause::EofTimeout : FaultCause::EofPause);
    }
    if (timedOut) fault_ = FaultCause::EofTimeout;
  }
  clock_.pause();
  endedNormally_=!timedOut && result==Error::Ok;
  state_ = SessionState::Finished;
  return timedOut ? Error::BackendFailure : result;
}

Error GameplaySession::updateBuffered(TimeNs now,TimeNs duration,bool sampled,TimeNs sampleSong){
  const auto grace=audio_.inputDeliveryGrace();
  const TimeNs bias=settings_.inputMs*ms;
  // Runtime health checks already sampled the injected clock during advance().
  const bool archived=policy_!=ControlPolicy::Runtime;
  const TimeNs delivery=grace+(archived ? 0 : std::max(TimeNs{0},bias));
  const bool ready=now>=duration && sampled && sampleSong>=duration && sampleSong-duration>=delivery;
  bool timedOut=false;
  if(now>=duration && !ready){
    if(archived) timedOut=++eofUpdates_>=8;
    else {
      const auto host=progress_.enabled() ? progress_.lastHost : monotonicNow();
      auto& start=buffered_->eofStart;
      if(start<0) start=host;
      timedOut=host>=start && host-start>=delivery+100*ms;
    }
  }
  const bool finished=ready || timedOut;
  const auto horizon=finished?duration:std::max(watermark_,now-grace-std::max(TimeNs{0},bias));
  Error result=Error::Ok;
  auto record=[&](TraceInput& i,TraceStage stage,TraceDisposition disposition){
    i.stage=stage;
    i.disposition=disposition;
    if(trace_)trace_->input(TraceSource::Session,i);
  };
  auto reject=[&](TraceInput& i,Error error,TraceReason reason){
    cancelHint(i);
    ++diagnostics_.rejectedInputs;
    result=i.error=error;
    i.reason=reason;
    record(i,TraceStage::Terminal,TraceDisposition::Rejected);
  };

  // Freeze the queue tail once. All candidates see the same committed watermark.
  size_t count=retained_;
  queue_.clearObserved([&](const InputEnvelope& envelope){
    TraceInput i{};
    i.event=envelope;
    i.consumed=trace_ && trace_->active()?monotonicNow():0;
    i.valid=ConsumeValue|WatermarkValue|SongValue;
    i.before=i.after=watermark_;
    i.now=now;
    i.sample=mappingSample_;
    const auto host=envelope.raw.hostTime;
    const auto error=mapper_.map(host,i.mapped);
    if(error!=Error::Ok){
      reject(i,error,host<epochHost_?TraceReason::BeforeEpoch:TraceReason::MappedOutOfRange);
      return;
    }
    i.valid|=MappedValue;
    i.corrected=i.mapped-bias;
    record(i,TraceStage::Map,TraceDisposition::Observed);
    diagnostics_.maxInputDelay=std::max(diagnostics_.maxInputDelay,now-i.mapped);
    if(!validTime(i.corrected)){
      reject(i,Error::InvalidArgument,TraceReason::CalibrationRange);
      return;
    }
    if(i.corrected<watermark_){
      reject(i,Error::LateInput,TraceReason::BeforeWatermark);
      return;
    }
    buffered_->items[count]={i,count};
    ++count;
  });

  // One immutable bias preserves the ordering of all mapped times.
  // Retained entries already have FIFO ranks within each equal-time group.
  auto less=[](const BufferedInput& a,const BufferedInput& b){
    if(a.input.corrected!=b.input.corrected)return a.input.corrected<b.input.corrected;
    return a.ordinal<b.ordinal;
  };
  auto first=buffered_->items;
  if(count>retained_ && count>1){
    std::make_heap(first,first+count,less);
    std::sort_heap(first,first+count,less);
  }
  retained_=0;
  TimeNs committed=watermark_;
  for(size_t n=0;n<count;++n){
    auto& i=first[n].input;
    i.before=i.after=watermark_;
    i.now=now;
    const auto corrected=i.corrected;
    if(corrected>horizon){
      if(finished){clearBuffered(n,count);break;}
      if(retained_==pendingLimit){
        ++diagnostics_.reorderDropped;
        reject(i,Error::QueueFull,TraceReason::ReorderFull);
        continue;
      }
      if(i.stage!=TraceStage::Pending)record(i,TraceStage::Pending,TraceDisposition::Pending);
      if(n!=retained_)first[retained_]={i,retained_};
      else first[n].ordinal=retained_;
      ++retained_;
      diagnostics_.pendingPeak=std::max<uint64_t>(diagnostics_.pendingPeak,retained_);
      continue;
    }
    if(replay_.events.size()==maxEvents){
      reject(i,Error::ReplayFull,TraceReason::ReplayFull);
      clearBuffered(n+1,count);
      watermark_=committed;
      pause();
      return result;
    }
    const auto& raw=i.event.raw;
    const InputEvent event{raw.pointerId,raw.phase,raw.position,corrected};
    replay_.events.push_back(event);
    const bool timing = trace_ && trace_->timing();
    const bool down = timing && raw.phase == InputPhase::Down;
    const auto prior = down ? score().perfect : 0;
    feed(event);
    if (timing) {
      i.acceptedHost = monotonicNow();
      i.hit = down && score().perfect > prior;
    }
    committed=corrected;
    record(i,TraceStage::Terminal,TraceDisposition::Accepted);
  }
  rules_->advance(horizon,*this);
  watermark_=horizon;
  if(finished){
    hintCount_=0;
    pointers_.clear();
    return finishEof(result, timedOut);
  }
  return result;
}

Error GameplaySession::update(TracedPlatformQueue* platform){
  Observation observe(*this,TraceOperation::Update,trace_ && trace_->active()?monotonicNow():0,0,true);
  const bool playing = state_ == SessionState::Playing;
  const auto result = advance(observe);
  if (playing && platform && (state_ == SessionState::Paused ||
      fault_ == FaultCause::ClockStall || pauseFailed_)) platform->clear();
  return result;
}
Error GameplaySession::advance(Observation& observe){
  if(state_!=SessionState::Playing)return observe.result(Error::InvalidState);
  const TimeNs now=clock_.now();observe.now=now;observe.hasTimes=true; Error result=Error::Ok;
  TimeNs sampleHost=0,sampleSong=0;
  bool sampled=audio_.clockSample(sampleHost,sampleSong);
  const auto duration = audio_.duration();
  const auto baseSong = progress_.baseSong(), baseHost = progress_.baseHost();
  const bool stalled = progress_.stalled(now, duration);
  if (trace_ && trace_->runtime()) {
    RuntimeRecord r{};
    r.phase = RuntimePhase::Check;
    r.host = progress_.lastHost;
    r.song = now;
    r.baseSong = baseSong;
    r.baseHost = baseHost;
    r.decision = now >= duration ? "eof" : now > baseSong ? "progress" : stalled ? "stall" : "wait";
    trace_->runtimeRecord(r);
  }
  if (stalled)
    return observe.result(terminateFault(FaultCause::ClockStall));
  bool fresh=sampled;
  if(sampled && policy_==ControlPolicy::Runtime){
    const auto host=progress_.enabled() ? progress_.lastHost : monotonicNow();
    // FIFO already holds its latest accepted pair in the mapper. Reordered
    // Play distinguishes the lifecycle anchor from the first device sample.
    auto anchor=mapper_.currentAnchor();
    auto& history=buffered_ ? buffered_->samples : anchor;
    const auto status=history.inspect(sampleHost,sampleSong,epochHost_,host);
    sampled=status!=SampleHistory::Result::Invalid;
    fresh=status==SampleHistory::Result::Fresh;
  }
  if(fresh){mapper_.synchronize(sampleHost,sampleSong);mappingSample_=audio_.lastSample();}
  if(buffered_)return observe.result(updateBuffered(now,duration,sampled,sampleSong));
  const TimeNs grace=mode_==RuntimeMode::Play?audio_.inputDeliveryGrace():0;
  const bool finished=now>=duration && (grace==0 || (sampled && sampleSong>=duration+grace));
  if(mode_==RuntimeMode::Play){
    for(;;){
      InputEvent event;TraceInput i{};
      if(hasPending_){event=pending_;i=pendingTrace_;hasPending_=false;}
      else{
        InputEnvelope envelope;if(!queue_.popTraced(envelope))break;const auto& raw=envelope.raw;
        i.event=envelope;i.consumed=trace_ && trace_->active()?monotonicNow():0;i.valid=ConsumeValue|WatermarkValue|SongValue;i.before=i.after=watermark_;i.now=now;i.sample=mappingSample_;
        event={raw.pointerId,raw.phase,raw.position,0};auto error=mapper_.map(raw.hostTime,event.songTime);
        if(error!=Error::Ok){
          ++diagnostics_.rejectedInputs;result=error;i.stage=TraceStage::Terminal;i.disposition=TraceDisposition::Rejected;i.error=error;i.reason=raw.hostTime<epochHost_?TraceReason::BeforeEpoch:TraceReason::MappedOutOfRange;
          if(trace_)trace_->input(TraceSource::Session,i);
          continue;
        }
        i.mapped=event.songTime;i.sample=mappingSample_;i.valid|=MappedValue;i.stage=TraceStage::Map;if(trace_)trace_->input(TraceSource::Session,i);
      }
      i.before=i.after=watermark_;i.now=now;
      diagnostics_.maxInputDelay=std::max(diagnostics_.maxInputDelay,now-event.songTime);
      if(event.songTime<watermark_){++diagnostics_.rejectedInputs;result=Error::LateInput;i.stage=TraceStage::Terminal;i.disposition=TraceDisposition::Rejected;i.reason=TraceReason::BeforeWatermark;i.error=result;if(trace_)trace_->input(TraceSource::Session,i);continue;}
      if(event.songTime>now){pending_=event;hasPending_=true;i.stage=TraceStage::Pending;i.disposition=TraceDisposition::Pending;pendingTrace_=i;if(trace_)trace_->input(TraceSource::Session,i);break;}
      if(replay_.events.size()==maxEvents){i.stage=TraceStage::Terminal;i.disposition=TraceDisposition::Rejected;i.reason=TraceReason::ReplayFull;i.error=Error::ReplayFull;if(trace_)trace_->input(TraceSource::Session,i);pause();return observe.result(Error::ReplayFull);}
      replay_.events.push_back(event);feed(event);watermark_=event.songTime;i.after=watermark_;i.stage=TraceStage::Terminal;i.disposition=TraceDisposition::Accepted;if(trace_)trace_->input(TraceSource::Session,i);
    }
  }else replayThrough(now);
  const TimeNs horizon=finished?now:std::max(TimeNs{0},now-grace);
  rules_->advance(horizon,*this);watermark_=std::max(watermark_,horizon);
  return observe.result(finished ? finishEof(result, false) : result);
}
Error GameplaySession::render(IRenderBackend& output,TimeNs host,const FrameSubmission* submission){
  return drawFrame(output,host,submission,nullptr);
}
Error GameplaySession::renderTimed(IRenderBackend& output,FrameTiming frame,PresentationClock& visual,
                                   const FrameSubmission* submission,SyncMetrics* metrics){
  if(frame.callback<0)return Error::InvalidArgument;
  if(!chart_)return Error::Ok;
  if(metrics)metrics->callbacks.observe(frame.callback);
  const bool active=state_==SessionState::Playing && policy_==ControlPolicy::Runtime;
  auto target=frame.callback;
  if(active){
    if(frame.predicted<0){if(metrics)++metrics->missing;}
    else if(frame.predicted<frame.callback){if(metrics)++metrics->early;}
    else if(frame.predicted-frame.callback>visual.maxLead()){if(metrics)++metrics->distant;}
    else target=frame.predicted;
  }
  auto estimate=visual.estimate(frame.callback,target);
  if(active && !estimate.valid()){
    if(metrics)++metrics->degraded;
    if(target!=frame.callback)estimate=visual.estimate(frame.callback,frame.callback);
  }
  const auto result=drawFrame(output,frame.callback,submission,active ? &estimate.song : nullptr);
  if(result==Error::Ok){
    if(active)visual.presented(estimate.song);
    if(metrics && submission && submission->success)metrics->submissions.observe(submission->host);
  }else if(metrics)++metrics->failedFrames;
  return result;
}
Error GameplaySession::drawFrame(IRenderBackend& output,TimeNs host,const FrameSubmission* submission,const TimeNs* scene){
  Observation observe(*this,TraceOperation::Render,host);
  if(!chart_)return Error::Ok;
  if(!output.begin())return Error::BackendFailure;
  // A transient position seen only by a draw must not advance the next update.
  const auto song=policy_==ControlPolicy::Runtime ? clock_.observe() : clock_.now();
  const auto display=std::clamp((scene ? *scene : song)+settings_.visualMs*ms,TimeNs{0},duration_);
  if(renderer_->scene(*chart_,display,output,*rules_)!=Error::Ok){
    output.end();return observe.result(Error::BackendFailure);
  }
  auto view=showFeedback_ && (state_==SessionState::Playing || state_==SessionState::Paused) ? feedback() : nullptr;
  if(view)view->draw(output,song);
  ++frame_;
  for(size_t n=0;n<hintCount_;++n){
    const auto p=hints_[n].position;
    output.sprite({p,{.046f,.006f},{.83f,.94f,1.f,1.f}});
    output.sprite({p,{.006f,.046f},{.83f,.94f,1.f,1.f}});
  }
  output.end();
  if(view && (!submission || submission->success))view->presented(song);
  if(hintCount_){
    const auto result=submission?*submission:FrameSubmission{true,monotonicNow()};
    if(trace_ && trace_->timing())
      for(size_t n=0;n<hintCount_;++n)trace_->preview(hints_[n].event,frame_,result);
    if(result.success)hintCount_=0;
  }
  ++diagnostics_.frames;
  if(previousFrame_ && host>previousFrame_)diagnostics_.fps=static_cast<double>(second)/static_cast<double>(host-previousFrame_);
  previousFrame_=host;
  return submission && !submission->success ? Error::BackendFailure : Error::Ok;
}
}
