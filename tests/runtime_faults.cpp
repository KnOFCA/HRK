#include "games/reference/reference.h"
#include "app/runtime_control.h"
#include "platform/harmony/audio_signals.h"
#include "kernel/gameplay/session.h"
#include "kernel/resource/resource.h"
#include "platform/headless/headless.h"
#include "platform/headless/scripted_audio.h"
#include <algorithm>
#include <iostream>

namespace {
using namespace hrk;
using testing::ScriptedAudio;
using Stage = ScriptedAudio::Stage;
using Sample = ScriptedAudio::Sample;
constexpr TimeNs origin = 10 * second, hit = second, commit = hit + 40 * ms;
constexpr TimeNs endSong = 4 * second, timeout = 500 * ms;
const RawInputEvent down{1, InputPhase::Down, {.5f, .8f}, origin + hit};

void check(bool ok, const char* what) {
  if (!ok) throw std::runtime_error(what);
}

struct VirtualClock final : MonotonicClock {
  const ScriptedAudio& audio;
  mutable size_t reads = 0;
  explicit VirtualClock(const ScriptedAudio& source) : audio(source) {}
  TimeNs now() const override { ++reads; return audio.host(); }
};

struct Fixture {
  reference::ReferenceGame game;
  ScriptedAudio audio{origin};
  VirtualClock clock{audio};
  GameplaySession session{game, audio, ControlPolicy::Runtime, &clock};
  Pcm pcm;
  std::shared_ptr<const IRuntimeChart> chart;
  Fixture() {
    const auto bytes = NativeFileSystem().read(HRK_DATA_DIR "/charts/single_note.json");
    chart = game.createChartLoader()->load(std::string(bytes.begin(), bytes.end()));
    pcm.channels = 1;
    pcm.samples.resize(48000 * 4);
  }
  void startMode(RuntimeMode mode) {
    Replay source;
    const auto descriptor = game.descriptor();
    source.header.gameId = descriptor.id;
    source.header.ruleVersion = descriptor.ruleVersion;
    source.header.chartHash = chart->hash();
    source.events = {{1, InputPhase::Down, down.position, hit},
                     {1, InputPhase::Up, down.position, hit + 1}};
    check(session.load(chart, pcm, mode, mode == RuntimeMode::Replay ? &source : nullptr) == Error::Ok,
          "mode load");
    check(session.start(origin) == Error::Ok && clock.reads == 1, "mode start");
  }
  void advance(TimeNs elapsed) {
    audio.frame(origin + elapsed, std::min(endSong, elapsed), Sample{origin + elapsed, elapsed});
  }
};

enum class Case { Normal, Load, Start, ResumeOk, Resume, Seek, Create, Restart, PauseOk, Pause,
                  Progress, Missing, Frozen, Eof, EofPause, TimeoutOk, TimeoutPause, Measure };

struct Result {
  std::vector<ScriptedAudio::Call> calls;
  std::vector<JudgmentResult> judgments;
  std::vector<uint8_t> replay;
  Score score;
  SessionState state;
  Error result;
  TimeNs time;
  bool live, running;
  bool sameGame(const Result& r) const {
    return judgments == r.judgments && replay == r.replay && score.value == r.score.value &&
           score.perfect == r.score.perfect && score.miss == r.score.miss;
  }
};

void seekMatrix(SessionState state, Stage failure) {
  Fixture f;
  auto& s = f.session;
  auto& a = f.audio;
  check(s.seek(-1, -1) == Error::InvalidState && a.calls().empty(), "Created precedence");
  check(s.load(f.chart, f.pcm, RuntimeMode::Play) == Error::Ok, "matrix load");
  if (state != SessionState::Ready) {
    check(s.start(origin) == Error::Ok, "matrix start");
    if (state == SessionState::Paused) check(s.pause() == Error::Ok, "matrix pause");
  }
  const auto before = a.calls().size();
  check(s.seek(-1, origin) == Error::InvalidArgument &&
        s.seek(endSong + 1, origin) == Error::InvalidArgument &&
        s.seek(0, -1) == Error::InvalidArgument && a.calls().size() == before &&
        s.state() == state && s.faultCause() == FaultCause::None, "parameter rejection");

  for (const auto target : {endSong, TimeNs{0}, hit / 2}) {
    check(s.seek(target, a.host()) == Error::Ok && s.time() == target &&
          s.state() == state && a.live() && a.running() == (state == SessionState::Playing),
          "boundary seek");
    check(s.score().miss == (target == endSong ? 1u : 0u), "seek rebuild");
  }
  // A forward failure must not invent the MISS that a successful seek to D would emit.
  const auto replay = serializeReplay(s.replay());
  a.failNext(failure);
  check(s.seek(endSong, a.host()) == Error::BackendFailure && !a.pendingFailure(),
        "injected seek failure");
  const auto count = a.calls().size();
  auto snapshot = [&] {
    check(!a.live() && !a.running() && s.faultCause() == FaultCause::Seek &&
          s.time() == hit / 2 && s.judgments().empty() && s.score().miss == 0 &&
          serializeReplay(s.replay()) == replay, "lost fault snapshot");
  };
  snapshot();
  check(s.state() == SessionState::Finished && s.pause() == Error::InvalidState &&
        s.resume(origin) == Error::InvalidState && s.start(origin) == Error::InvalidState &&
        s.seek(0, origin) == Error::InvalidState && s.update() == Error::InvalidState &&
        s.push(down) == Error::InvalidState, "fault state");
  s.stop();
  s.stop();
  snapshot();
  check(a.calls().size() == count, "post-fault query or duplicate release");

  a.failNext(Stage::Create);
  check(s.load(f.chart, f.pcm, RuntimeMode::Play) == Error::BackendFailure, "failed reload");
  snapshot();
  check(s.load(f.chart, f.pcm, RuntimeMode::Play) == Error::Ok &&
        s.state() == SessionState::Ready && s.faultCause() == FaultCause::None &&
        s.time() == 0 && !a.running(), "reload reset");
  check(s.start(origin) == Error::Ok && s.push(down) == Error::Ok, "restart after reload");
  f.advance(commit);
  check(s.update() == Error::Ok && s.score().perfect == 1 && s.replay().events.size() == 1,
        "play after reload");
}

void seekPlayback(RuntimeMode mode) {
  Fixture f;
  auto& s = f.session;
  f.startMode(mode);
  const auto replay = serializeReplay(s.replay());
  check(s.seek(hit, origin) == Error::Ok &&
        s.score().perfect == 1 && s.time() == hit, "playback inclusive target");
  const auto judgments = s.judgments();
  f.audio.failNext(Stage::Restart);
  check(s.seek(0, origin) == Error::BackendFailure && s.state() == SessionState::Finished &&
        s.time() == hit && s.score().perfect == 1 && s.judgments() == judgments &&
        serializeReplay(s.replay()) == replay && !f.audio.live(), "playback failed rewind");
}

enum class Timestamp { Missing, Stale, Frozen };

void stallBoundary(RuntimeMode mode, Timestamp stamp, TimeNs elapsed) {
  Fixture f;
  auto& s = f.session;
  auto& a = f.audio;
  f.startMode(mode);
  f.advance(hit);
  check(s.update() == Error::Ok && f.clock.reads == 2, "progress baseline");
  const auto prefix = serializeReplay(s.replay());
  const auto judgments = s.judgments();
  const auto score = s.score();
  const auto host = origin + hit + elapsed;
  if (stamp == Timestamp::Missing) a.frame(host, std::nullopt, std::nullopt);
  else a.frame(host, hit, Sample{stamp == Timestamp::Stale ? origin + hit : host, hit});

  NullRenderBackend render;
  for (int i = 0; i < 3; ++i) {
    s.render(render, host);
    check(s.time() == hit && s.state() == SessionState::Playing && f.clock.reads == 2,
          "render/status changed health");
  }
  if (mode == RuntimeMode::Play && elapsed >= timeout) {
    // At the committed watermark: the normal update would accept this DOWN.
    auto due = down;
    due.hostTime = origin + hit - 40 * ms;
    check(s.push(due) == Error::Ok, "pending at stall");
  }
  const auto calls = a.calls().size();
  const auto result = s.update();
  check(f.clock.reads == 3 && a.calls()[calls].stage == Stage::Position &&
        a.calls()[calls+1].stage == Stage::Sample, "health query order");
  check(s.judgments() == judgments && serializeReplay(s.replay()) == prefix &&
        s.score().value == score.value && s.score().miss == score.miss, "extra commit");
  if (elapsed < timeout) {
    check(result == Error::Ok && s.state() == SessionState::Playing &&
          s.faultCause() == FaultCause::None && a.running(), "premature stall");
    return;
  }
  check(result == Error::BackendFailure && s.state() == SessionState::Finished &&
        s.faultCause() == FaultCause::ClockStall && !a.live() && s.time() == hit &&
        s.update() == Error::InvalidState && f.clock.reads == 3, "stall termination");
  s.stop();
  check(s.time() == hit && s.faultCause() == FaultCause::ClockStall, "stall snapshot");
  check(s.load(f.chart, f.pcm, RuntimeMode::Play) == Error::Ok &&
        s.faultCause() == FaultCause::None && s.start(a.host()) == Error::Ok &&
        s.update() == Error::Ok, "fresh load baseline");
}

void progressBoundaries(RuntimeMode mode) {
  Fixture f;
  auto& a = f.audio;
  auto& s = f.session;
  // The input anchor deliberately differs from the completion clock.
  a.advanceHost(origin + 3 * timeout);
  f.startMode(mode);
  check(s.update() == Error::Ok, "start used input anchor");
  a.frame(a.host() + timeout - 1, std::nullopt, std::nullopt);
  check(s.update() == Error::Ok, "short outage");
  a.frame(a.host() + 1, 1, std::nullopt);
  check(s.update() == Error::Ok, "one ns progress at threshold");
  a.frame(a.host() + 5 * timeout, 2, std::nullopt);
  check(s.update() == Error::Ok, "progress after long frame");
  check(s.pause() == Error::Ok, "pause before gap");
  const auto reads = f.clock.reads;
  a.advanceHost(a.host() + 3 * timeout);
  check(s.update() == Error::InvalidState && f.clock.reads == reads, "paused clock check");
  check(s.resume(origin) == Error::Ok && f.clock.reads == reads + 1, "resume baseline");
  a.frame(a.host() + timeout - 1, 2, std::nullopt);
  check(s.update() == Error::Ok, "pause counted toward stall");
  a.advanceHost(a.host() + timeout);
  check(s.seek(0, origin) == Error::Ok && f.clock.reads == reads + 3, "seek baseline");
  a.frame(a.host() + timeout - 1, 0, std::nullopt);
  check(s.update() == Error::Ok, "seek inherited previous interval");
  check(s.seek(-1, a.host()) == Error::InvalidArgument, "rejected seek");
  a.frame(a.host() + 1, 0, Sample{a.host(), 0});
  check(s.update() == Error::BackendFailure && s.faultCause() == FaultCause::ClockStall,
        "rejected seek or sample reset timer");
}

void eofBoundary(RuntimeMode mode, bool readyOnEight) {
  Fixture f;
  auto& s = f.session;
  auto& a = f.audio;
  f.startMode(mode);
  f.advance(endSong - 1);
  check(s.update() == Error::Ok, "before EOF");
  if (mode == RuntimeMode::Play) {
    auto tail = down;
    tail.hostTime = origin + endSong;
    check(s.push(tail) == Error::Ok, "queue tail");
  }
  NullRenderBackend render;
  const int checks = mode == RuntimeMode::Play ? 8 : 1;
  for (int i = 1; i <= checks; ++i) {
    const TimeNs stamp = endSong + 40 * ms - (readyOnEight && i == 8 ? 0 : 1);
    // Keep the mapping one-to-one at D while health time advances independently.
    a.frame(a.host() + 20 * ms, endSong, Sample{origin + stamp, stamp});
    const auto reads = f.clock.reads;
    s.render(render, a.host());
    check(s.time() == endSong && f.clock.reads == reads, "EOF observation");
    const auto result = s.update();
    check(f.clock.reads == reads + 1, "EOF health read count");
    if (i < checks) {
      check(result == Error::Ok && s.state() == SessionState::Playing &&
            s.replay().events.empty(), "premature EOF or commit");
      continue;
    }
    const bool expired = mode == RuntimeMode::Play && !readyOnEight;
    check(result == (expired ? Error::BackendFailure : Error::Ok) &&
          s.state() == SessionState::Finished && !a.running() && s.time() == endSong &&
          s.faultCause() == (expired ? FaultCause::EofTimeout : FaultCause::None),
          "EOF priority");
    if (mode == RuntimeMode::Play)
      check(s.replay().events.size() == 1 && s.replay().events.front().songTime == endSong,
            "missing final input");
  }
}

void eofReset() {
  Fixture f;
  f.startMode(RuntimeMode::Play);
  auto& s = f.session;
  auto& a = f.audio;
  for (int cycle = 0; cycle < 3; ++cycle) {
    for (int i = 0; i < 7; ++i) {
      a.frame(a.host() + 20 * ms, endSong, std::nullopt);
      check(s.update() == Error::Ok && s.state() == SessionState::Playing,
            "EOF timer carried across epoch");
    }
    if (cycle == 0) {
      check(s.pause() == Error::Ok, "EOF pause");
      a.advanceHost(a.host() + 2 * timeout);
      check(s.resume(a.host()) == Error::Ok, "EOF resume");
    } else if (cycle == 1) {
      check(s.seek(endSong, a.host()) == Error::Ok, "EOF seek");
    }
  }
  a.advanceHost(a.host() + 20 * ms);
  check(s.update() == Error::BackendFailure && s.faultCause() == FaultCause::EofTimeout &&
        !s.pauseFailed() && s.state() == SessionState::Finished, "reset EOF elapsed time");
}

void clockMatrix() {
  for (auto mode : {RuntimeMode::Play, RuntimeMode::Replay, RuntimeMode::AutoPlay}) {
    for (auto stamp : {Timestamp::Missing, Timestamp::Stale, Timestamp::Frozen})
      for (auto elapsed : {timeout - 1, timeout, timeout + 1})
        stallBoundary(mode, stamp, elapsed);
    progressBoundaries(mode);
    eofBoundary(mode, false);
  }
  eofBoundary(RuntimeMode::Play, true);
  eofReset();
  for (auto mode : {RuntimeMode::Replay, RuntimeMode::AutoPlay}) {
    Fixture f;
    f.startMode(mode);
    f.advance(endSong);
    f.audio.failNext(Stage::Pause);
    check(f.session.update() == Error::BackendFailure && f.session.state() == SessionState::Finished &&
          f.session.faultCause() == FaultCause::EofPause && f.session.pauseFailed() &&
          f.session.score().perfect == 1 && !f.audio.live(), "playback EOF pause failure");
  }
  std::cout << "clock thresholds (27 cases), lifecycle, progress and EOF boundaries PASS\n";
}

using Op = TraceOperation;

void lifecycleMatrix() {
  using namespace hrk::harmony;
  AudioSignals signals;
  signals.interrupt();
  check(signals.take() == AudioSignal::Interrupt && signals.take() == AudioSignal::None,
        "interrupt was not consumed");
  signals.interrupt();
  signals.error();
  signals.interrupt();
  check(signals.take() == AudioSignal::Error && signals.take() == AudioSignal::None,
        "coalesced error priority");

  for (auto op : {Op::Pause, Op::Background, Op::SurfaceDestroy, Op::AudioInterrupt, Op::AudioError}) {
    for (bool fail : {false, true}) {
      Fixture f;
      auto& s = f.session;
      auto& a = f.audio;
      auto input = std::make_unique<TracedPlatformQueue>();
      f.startMode(RuntimeMode::Play);
      check(s.push(down) == Error::Ok, "initial DOWN");
      f.advance(commit);
      check(s.update() == Error::Ok, "commit before pause");
      const auto prefix = serializeReplay(s.replay());
      check(input->submit(down, a.host(), 1, 0, false), "lifecycle submit");
      if (fail) a.failNext(Stage::Pause);
      int destroyed = 0;
      const auto dispatch = [&](Op action) {
        return runControl(s, *input, action, a.host(), std::nullopt, [&] {
          ++destroyed;
          return Error::Ok;
        });
      };
      const auto result = dispatch(op);
      InputEnvelope event;
      check(result == (fail ? Error::BackendFailure : Error::Ok) && !input->poll(event) &&
            destroyed == (op == Op::SurfaceDestroy ? 1 : 0), "lifecycle result/cleanup");
      check(s.state() == (fail ? SessionState::Finished : SessionState::Paused) &&
            s.faultCause() == (fail ? FaultCause::Pause : FaultCause::None) &&
            s.pauseFailed() == fail && !a.running() && a.live() == !fail &&
            s.time() == commit && s.score().perfect == 1 && serializeReplay(s.replay()) == prefix,
            "lifecycle snapshot");
      check(input->submit(down, a.host(), 2, 0, false) &&
            dispatch(Op::Background) == Error::Ok && !input->poll(event) &&
            dispatch(Op::Foreground) == Error::InvalidArgument && !a.running(),
            "repeated background or auto-resume");
      check(std::count_if(a.calls().begin(), a.calls().end(), [](const auto& call) {
              return call.stage == Stage::Pause;
            }) == 1, "duplicate pause");
      check(s.pauseFailed() == fail && std::string_view(faultName(s.faultCause())) ==
            (fail ? "pause" : "none"), "latched cause overwritten");
      s.stop();
      check(s.load(f.chart, f.pcm, RuntimeMode::Play) == Error::Ok &&
            !s.pauseFailed() && s.faultCause() == FaultCause::None, "reload latch");
    }
  }

  for (auto op : {Op::Start, Op::Resume}) {
    for (bool safe : {false, true}) {
      Fixture f;
      auto& s = f.session;
      auto& a = f.audio;
      auto input = std::make_unique<TracedPlatformQueue>();
      check(s.load(f.chart, f.pcm, RuntimeMode::Play) == Error::Ok, "launch setup");
      if (op == Op::Resume)
        check(s.start(origin) == Error::Ok && s.pause() == Error::Ok, "resume setup");
      const auto before = s.state();
      a.retrySafe = safe;
      a.failNext(op == Op::Start ? Stage::Start : Stage::Resume);
      check(input->submit(down, a.host(), 1, 0, false), "launch submit");
      auto launch = [&] {
        return runControl(s, *input, op, a.host(), std::nullopt, [] { return Error::Ok; });
      };
      InputEnvelope event;
      check(launch() == Error::BackendFailure && !a.running() && a.live() == safe &&
            s.state() == (safe ? before : SessionState::Finished) && input->poll(event) == safe,
            "launch cleanup");
      if (safe) {
        check(s.faultCause() == FaultCause::None && input->submit(down, a.host(), 2, 0, false) &&
              launch() == Error::Ok && !input->poll(event) && a.running(), "launch retry");
      } else {
        check(s.faultCause() == (op == Op::Start ? FaultCause::Start : FaultCause::Resume) &&
              !s.pauseFailed(), "unsafe launch cause");
      }
    }
  }
  std::cout << "lifecycle (10 cases), launch failures (4 cases), signal consumption PASS\n";
}

void legacyControl() {
  Fixture f;
  GameplaySession archived(f.game, f.audio, ControlPolicy::LegacyTrace, &f.clock);
  check(archived.load(f.chart, f.pcm, RuntimeMode::Play) == Error::Ok, "legacy setup");
  f.audio.retrySafe = false;
  f.audio.failNext(Stage::Start);
  check(archived.start(origin) == Error::BackendFailure && archived.state() == SessionState::Ready &&
        archived.start(origin) == Error::Ok, "legacy start");
  f.audio.failNext(Stage::Pause);
  check(archived.pause() == Error::BackendFailure && archived.state() == SessionState::Playing &&
        f.audio.running() && !archived.pauseFailed(), "legacy pause");
  f.audio.advanceHost(origin + 2 * timeout);
  check(archived.update() == Error::Ok && f.clock.reads == 0, "legacy timing disabled");
  f.audio.failNext(Stage::Restart);
  check(archived.seek(hit, origin) == Error::BackendFailure &&
        archived.state() == SessionState::Playing && archived.faultCause() == FaultCause::None &&
        f.audio.live() && !f.audio.running(), "legacy control behavior");
}

Result run(Case scenario) {
  Fixture f;
  auto& a = f.audio;
  auto& s = f.session;
  auto finish = [&](Error result, SessionState state, bool live, bool running) {
    check(!a.pendingFailure() && s.state() == state, "stage not consumed or wrong state");
    check(a.live() == live && a.running() == running, "renderer state");
    const auto time = s.time();
    Result resultSnapshot{{}, s.judgments(), serializeReplay(s.replay()), s.score(),
                          state, result, time, live, running};
    s.stop();
    s.stop();
    int balance = 0;
    for (const auto& c : a.calls()) {
      if (c.stage == Stage::Create && c.success) ++balance;
      if (c.stage == Stage::Release) --balance;
      check(balance == int(c.live) && (!c.running || c.live), "unbalanced resource history");
    }
    check(balance == 0, "leak after explicit cleanup");
    resultSnapshot.calls = a.calls();
    return resultSnapshot;
  };

  if (scenario == Case::Load) a.failNext(Stage::Create);
  auto e = s.load(f.chart, f.pcm, RuntimeMode::Play);
  if (scenario == Case::Load) {
    check(e == Error::BackendFailure, "load failure");
    return finish(e, SessionState::Created, false, false);
  }
  check(e == Error::Ok, "load");
  if (scenario == Case::Start) a.failNext(Stage::Start);
  e = s.start(a.host());
  if (scenario == Case::Start) {
    check(e == Error::BackendFailure, "start failure");
    return finish(e, SessionState::Ready, true, false);
  }
  check(e == Error::Ok, "start");
  auto platform = std::make_unique<TracedPlatformQueue>();
  check(platform->submit(down, down.hostTime, 1, 0, false), "submit");
  if (scenario == Case::Measure)
    check(runControl(s, *platform, commandOperation("measure"), a.host(), std::nullopt,
                     [] { return Error::Ok; }) == Error::Ok, "measure result");
  InputEnvelope event;
  if (platform->poll(event)) check(s.pushTraced(event) == Error::Ok, "transfer");
  f.advance(commit);
  check(s.update() == Error::Ok, "initial update");
  if (scenario == Case::Measure) {
    f.advance(2 * second);
    check(s.update() == Error::Ok && s.score().perfect == 1 && s.replay().events.size() == 1, "measure loss");
    return finish(Error::Ok, SessionState::Playing, true, true);
  }
  check(s.score().perfect == 1 && s.replay().events.size() == 1, "committed hit");

  switch (scenario) {
  case Case::Normal: {
    f.advance(2 * second);
    check(s.update() == Error::Ok, "normal update");
    FakeAudioBackend plain;
    GameplaySession other(f.game, plain);
    check(other.load(f.chart, f.pcm, RuntimeMode::Play) == Error::Ok &&
          other.start(origin) == Error::Ok && other.push(down) == Error::Ok, "plain setup");
    plain.advance(commit);
    check(other.update() == Error::Ok, "plain hit");
    plain.advance(2 * second - commit);
    check(other.update() == Error::Ok && other.judgments() == s.judgments() &&
          serializeReplay(other.replay()) == serializeReplay(s.replay()) &&
          other.score().value == s.score().value && other.time() == 2 * second, "plain mismatch");
    return finish(Error::Ok, SessionState::Playing, true, true);
  }
  case Case::Seek:
  case Case::Create:
  case Case::Restart: {
    const auto n = a.calls().size();
    check(s.seek(-1, a.host()) == Error::InvalidArgument && a.calls().size() == n, "invalid seek");
    if (scenario == Case::Create) a.failNext(Stage::Create);
    if (scenario == Case::Restart) a.failNext(Stage::Restart);
    e = s.seek(hit / 2, a.host());
    const bool ok = scenario == Case::Seek;
    check(e == (ok ? Error::Ok : Error::BackendFailure), "seek result");
    check(a.calls().size() == n + (scenario == Case::Create ? 2u : ok ? 3u : 4u) &&
          a.calls()[n].stage == Stage::Release && a.calls()[n+1].stage == Stage::Create &&
          (scenario == Case::Create || a.calls()[n+2].stage == Stage::Restart), "seek stages");
    check(s.replay().events.empty() == ok && s.score().perfect == (ok ? 0u : 1u), "seek branch");
    check(s.faultCause() == (ok ? FaultCause::None : FaultCause::Seek), "seek cause");
    return finish(e, ok ? SessionState::Playing : SessionState::Finished, ok, ok);
  }
  case Case::ResumeOk:
  case Case::Resume:
    check(s.pause() == Error::Ok, "pause control");
    a.advanceHost(a.host() + timeout + 1);
    if (scenario == Case::ResumeOk) {
      check(s.resume(a.host()) == Error::Ok, "resume control");
      return finish(Error::Ok, SessionState::Playing, true, true);
    }
    a.failNext(Stage::Resume);
    e = s.resume(a.host());
    check(e == Error::BackendFailure, "resume failure");
    return finish(e, SessionState::Paused, true, false);
  case Case::PauseOk:
    check(s.pause() == Error::Ok, "pause control");
    return finish(Error::Ok, SessionState::Paused, true, false);
  case Case::Pause:
    a.failNext(Stage::Pause);
    e = s.pause();
    check(e == Error::BackendFailure, "pause failure");
    check(s.faultCause() == FaultCause::Pause && s.pauseFailed(), "pause fault");
    return finish(e, SessionState::Finished, false, false);
  case Case::Missing:
  case Case::Frozen:
  case Case::Progress:
    for (TimeNs delta : {timeout - 1, timeout, timeout + 1, 2 * timeout}) {
      const auto host = origin + commit + delta;
      const auto n = a.calls().size();
      if (scenario == Case::Missing) a.frame(host, std::nullopt, std::nullopt);
      else if (scenario == Case::Frozen) a.frame(host, commit, Sample{host, commit});
      else f.advance(commit + delta);
      const bool stalled = scenario != Case::Progress && delta >= timeout;
      e = s.update();
      check(e == (stalled ? Error::BackendFailure : Error::Ok) &&
            a.calls().size() == n + (stalled ? 3u : 2u), "stall update");
      check(a.calls()[n].stage == Stage::Position && a.calls()[n+1].stage == Stage::Sample &&
            a.calls()[n].success == (scenario != Case::Missing) &&
            a.calls()[n+1].success == (scenario != Case::Missing), "sample history");
      if (stalled) {
        check(s.faultCause() == FaultCause::ClockStall && !s.pauseFailed(), "stall cause");
        return finish(e, SessionState::Finished, false, false);
      }
    }
    return finish(Error::Ok, SessionState::Playing, true, true);
  case Case::Eof:
  case Case::EofPause:
  case Case::TimeoutOk:
  case Case::TimeoutPause: {
    const bool fail = scenario == Case::EofPause || scenario == Case::TimeoutPause;
    if (fail) a.failNext(Stage::Pause);
    if (scenario == Case::TimeoutPause || scenario == Case::TimeoutOk) {
      for (int i = 0; i < 8; ++i) {
        a.frame(origin + endSong + i * 20 * ms, endSong, std::nullopt);
        e = s.update();
        if (i < 7) check(e == Error::Ok && s.state() == SessionState::Playing, "early EOF");
      }
      check(e == Error::BackendFailure, "EOF timeout");
    } else {
      f.advance(endSong + 40 * ms);
      e = s.update();
      check(e == (fail ? Error::BackendFailure : Error::Ok), "EOF return");
    }
    const bool timedOut = scenario == Case::TimeoutPause || scenario == Case::TimeoutOk;
    check(s.faultCause() == (timedOut ? FaultCause::EofTimeout :
          fail ? FaultCause::EofPause : FaultCause::None) && s.pauseFailed() == fail, "EOF cause");
    return finish(e, SessionState::Finished, !fail, false);
  }
  default: throw std::logic_error("unhandled script");
  }
}

void verify(const char* name, Case scenario, Case control, size_t calls, size_t firstDiff) {
  const auto expected = run(control);
  const auto first = run(scenario);
  const auto repeat = run(scenario);
  check(first.calls == repeat.calls && first.sameGame(repeat) && first.state == repeat.state &&
        first.result == repeat.result && first.time == repeat.time &&
        first.live == repeat.live && first.running == repeat.running, "non-deterministic script");
  if (scenario == Case::Frozen || scenario == Case::Missing)
    check(first.time == commit && expected.time == commit + 2 * timeout, "stall position");
  if (scenario == Case::Restart || scenario == Case::Create)
    check(first.sameGame(run(Case::Normal)), "failed seek changed prefix");
  if (scenario == Case::Measure)
    check(first.calls == expected.calls && first.sameGame(expected), "measure comparison");
  if (scenario == Case::Pause || scenario == Case::Resume || scenario == Case::EofPause ||
      scenario == Case::TimeoutPause || scenario == Case::Frozen || scenario == Case::Missing)
    check(first.sameGame(expected), "unexpected gameplay difference");
  if (scenario != control && scenario != Case::Measure)
    check(first.calls != expected.calls, "missing injection difference");
  const auto mismatch = std::mismatch(first.calls.begin(), first.calls.end(),
                                      expected.calls.begin(), expected.calls.end());
  const auto diff = first.calls == expected.calls ? size_t{0} :
                    1 + static_cast<size_t>(mismatch.first - first.calls.begin());
  check(first.calls.size() == calls && diff == firstDiff, "script call count or divergence");
  constexpr const char* states[] = {"Created", "Loading", "Ready", "Playing", "Paused", "Finished"};
  std::cout << name << " calls=" << first.calls.size() << " firstCallDiff=";
  if (diff == 0) std::cout << "none";
  else std::cout << diff;
  std::cout << " result=" << errorName(first.result) << " state=" << states[static_cast<unsigned>(first.state)]
            << " live=" << first.live << " running=" << first.running << " time=" << first.time
            << " gameDiff=" << !first.sameGame(expected) << " perfect=" << first.score.perfect << " miss=" << first.score.miss << '\n';
}
} // namespace

int main() {
  try {
    for (auto state : {SessionState::Ready, SessionState::Playing, SessionState::Paused})
      seekMatrix(state, Stage::Create);
    seekMatrix(SessionState::Playing, Stage::Restart);
    seekPlayback(RuntimeMode::Replay);
    seekPlayback(RuntimeMode::AutoPlay);
    legacyControl();
    clockMatrix();
    lifecycleMatrix();
    std::cout << "seek boundaries, fault recovery, Replay, AutoPlay and legacy start/pause/seek PASS\n";
    // Fixed schedules: total backend observations, first differing call (1-based, 0 = equal).
    verify("normal", Case::Normal, Case::Normal, 10, 0);
    verify("load-create", Case::Load, Case::Normal, 1, 1);
    verify("start", Case::Start, Case::Normal, 3, 2);
    verify("resume", Case::Resume, Case::ResumeOk, 10, 9);
    verify("seek-ok", Case::Seek, Case::Seek, 11, 0);
    verify("seek-create", Case::Create, Case::Seek, 8, 8);
    verify("seek-restart", Case::Restart, Case::Seek, 10, 9);
    verify("pause", Case::Pause, Case::PauseOk, 8, 7);
    verify("progress", Case::Progress, Case::Progress, 16, 0);
    verify("missing", Case::Missing, Case::Progress, 11, 7);
    verify("frozen", Case::Frozen, Case::Progress, 11, 7);
    verify("eof", Case::Eof, Case::Eof, 11, 0);
    verify("eof-pause", Case::EofPause, Case::Eof, 10, 9);
    verify("timeout-pause", Case::TimeoutPause, Case::TimeoutOk, 24, 23);
    verify("platform-measure", Case::Measure, Case::Normal, 10, 0);
  } catch (const std::exception& e) {
    std::cerr << "FAIL " << e.what() << '\n';
    return 1;
  }
}
