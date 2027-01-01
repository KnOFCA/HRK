#include "games/reference/reference.h"
#include "kernel/gameplay/session.h"
#include "platform/headless/scripted_audio.h"
#include "platform/headless/headless.h"
#include <iostream>
#include <algorithm>
#include <cmath>
#include "kernel/time/presentation.h"
#include "kernel/diagnostics/sync.h"
#include "allocation_probe.h"
#include "kernel/calibration/offset.h"
using namespace hrk;
using Audio = testing::ScriptedAudio;
#define CHECK(x)                                                                                   \
  do {                                                                                             \
    if (!(x))                                                                                      \
      throw std::runtime_error(#x);                                                                \
  } while (false)
constexpr TimeNs D = 30 * second;
struct Host : MonotonicClock {
  TimeNs t = 0;
  TimeNs now() const override { return t; }
};
struct Game : reference::ReferenceGame {
  TimeNs scene = -1;
  struct Feedback : IGameFeedback {
    mutable TimeNs drawn = -1;
    TimeNs shown = -1;
    void draw(IRenderContext &, TimeNs song) const override { drawn = song; }
    void presented(TimeNs song) override { shown = song; }
    void clearMarkers() override {}
    std::string page(size_t, bool) const override { return {}; }
  } feedback;
  struct Rules : IGameRules {
    std::unique_ptr<IGameRules> delegate;
    Feedback &view;
    Rules(std::unique_ptr<IGameRules> rules, Feedback &feedback)
        : delegate(std::move(rules)), view(feedback) {}
    IGameFeedback *feedback() override { return &view; }
    void reset(const IRuntimeChart &c) override { delegate->reset(c); }
    void advance(TimeNs t, IJudgmentSink &sink) override { delegate->advance(t, sink); }
    void input(const InputEvent &e, IJudgmentSink &sink) override { delegate->input(e, sink); }
    bool complete() const override { return delegate->complete(); }
  };
  std::unique_ptr<IGameRules> createRules() override {
    return std::make_unique<Rules>(ReferenceGame::createRules(), feedback);
  }
  struct View : IGameRenderer {
    TimeNs &value;
    explicit View(TimeNs &v) : value(v) {}
    void render(const IRuntimeChart &, TimeNs t, IRenderContext &) override { value = t; }
  };
  std::unique_ptr<IGameRenderer> createRenderer() override { return std::make_unique<View>(scene); }
};
struct Fixture {
  Game game;
  Audio audio{0};
  Host host;
  GameplaySession s{game, audio, ControlPolicy::Runtime, &host};
  NullRenderBackend out;
  Fixture(int b = 0, int v = 0, RuntimeMode mode = RuntimeMode::Play,
          const Replay *replay = nullptr, bool sequence = false) {
    Pcm pcm;
    pcm.channels = 1;
    pcm.samples.resize(30 * 48000);
    auto chart = game.createChartLoader()->load(
        sequence
            ? R"({"bpm":120,"notes":[{"beat":1,"x":0.5},{"beat":2,"x":0.5},{"beat":3,"x":0.5},{"beat":4,"x":0.5}]})"
            : R"({"bpm":120,"notes":[{"beat":1,"x":0.5}]})");
    CHECK(s.load(chart, pcm, mode, replay, {b, v, false}) == Error::Ok);
    CHECK(s.start(0) == Error::Ok);
  }
  Error tick(TimeNs t, TimeNs song) {
    host.t = t;
    audio.frame(t, std::min(D, song), Audio::Sample{t, song});
    return s.update();
  }
  void push(TimeNs t, uint32_t id = 1) {
    CHECK(s.push({id, InputPhase::Down, {.5f, .8f}, t}) == Error::Ok);
  }
};
void AC01() {
  Fixture f;
  f.push(500 * ms);
  CHECK(f.tick(540 * ms, 540 * ms) == Error::Ok);
  CHECK(f.s.render(f.out, 550 * ms) == Error::Ok && f.game.scene == 540 * ms);
  CHECK(f.tick(D + 40 * ms, D + 40 * ms) == Error::Ok && f.s.state() == SessionState::Finished);
  CHECK(f.s.score().value == 100 && f.s.judgments().size() == 1 &&
        f.s.replay().interruptions.empty());
  for (auto mode : {RuntimeMode::AutoPlay, RuntimeMode::Replay}) {
    Fixture g(0, 0, mode, &f.s.replay());
    CHECK(g.tick(D, D) == Error::Ok && g.s.judgments() == f.s.judgments());
  }
}
void AC02() {
  Fixture f(20);
  f.push(520 * ms, 2);
  f.push(520 * ms, 1);
  CHECK(f.tick(560 * ms, 560 * ms) == Error::Ok);
  auto &e = f.s.replay().events;
  CHECK(e.size() == 2 && e[0].pointerId == 2 && e[1].pointerId == 1);
  for (auto &i : e)
    CHECK(i.songTime == 500 * ms);
  Fixture g(20, 0, RuntimeMode::Replay, &f.s.replay());
  CHECK(g.tick(D, D) == Error::Ok && g.s.judgments() == f.s.judgments());
}
void AC03() {
  Fixture f(150);
  CHECK(f.tick(30040 * ms, 30040 * ms) == Error::Ok && f.s.state() == SessionState::Playing);
  f.push(30149 * ms);
  CHECK(f.tick(30188 * ms, 30188 * ms) == Error::Ok && f.s.state() == SessionState::Playing);
  CHECK(f.tick(30190 * ms, 30190 * ms) == Error::Ok && f.s.state() == SessionState::Finished);
  CHECK(f.s.update() == Error::InvalidState && f.s.time() == D);
  CHECK(f.s.replay().events.size() == 1 && f.s.replay().events[0].songTime == 29999 * ms);
}
void AC04() {
  for (int b : {0, -150}) {
    Fixture f(b);
    f.push(D + (1 + b) * ms);
    CHECK(f.tick(D + 40 * ms, D + 40 * ms) == Error::Ok && f.s.state() == SessionState::Finished);
    CHECK(f.s.replay().events.empty());
  }
}
void AC05() {
  for (int hz : {60, 120, 144})
    for (bool recover : {false, true}) {
      Fixture f(150);
      for (TimeNs i = 0; i * second / hz < 290 * ms; ++i) {
        CHECK(f.tick(D + i * second / hz, D) == Error::Ok && f.s.state() == SessionState::Playing);
      }
      if (recover)
        CHECK(f.tick(D + 289 * ms, D + 190 * ms) == Error::Ok &&
              f.s.state() == SessionState::Finished);
      else
        CHECK(f.tick(D + 290 * ms, D) == Error::BackendFailure &&
              f.s.faultCause() == FaultCause::EofTimeout);
    }
}
void AC06() {
  ClockEstimator c(100 * ms, 30 * ms);
  c.reset(1, 900 * ms);
  CHECK(!c.synchronize({999 * ms, -1, 1}));
  CHECK(c.synchronize({1000 * ms, 500 * ms, 1}));
  CHECK(!c.synchronize({999 * ms, 100 * ms, 1}));
  CHECK(!c.synchronize({1001 * ms, maxTime + 1, 1}));
  TimeNs t;
  CHECK(c.map(990 * ms, t) == Error::Ok && t == 490 * ms);
  CHECK(c.map(1018 * ms, t) == Error::Ok && t == 518 * ms);
  CHECK(c.map(899 * ms, t) == Error::StaleInput);
  CHECK(c.map(INT64_MAX, t) == Error::InvalidArgument);
  CHECK(c.estimate(1010 * ms, 1041 * ms).status == ClockStatus::Invalid);
  CHECK(c.estimate(1018 * ms, 1018 * ms).song == 518 * ms);
  Fixture f;
  CHECK(f.tick(1000 * ms, 500 * ms) == Error::Ok);
  f.host.t = 1050 * ms;
  f.audio.frame(f.host.t, 550 * ms, Audio::Sample{999 * ms, D + 40 * ms});
  f.push(990 * ms);
  CHECK(f.s.update() == Error::Ok && f.s.replay().events.at(0).songTime == 490 * ms);
  f.host.t += 10 * ms;
  f.audio.frame(f.host.t, D, Audio::Sample{998 * ms, D + 40 * ms});
  CHECK(f.s.update() == Error::Ok && f.s.state() == SessionState::Playing);
}
PresentationClock visual() { return PresentationClock(80 * ms, 33330000, 100 * ms, 30 * ms); }
void AC07() {
  auto c = visual();
  c.reset(1, 0, 0);
  CHECK(c.synchronize({500 * ms, 500 * ms, 1}));
  c.pause(500 * ms);
  CHECK(c.estimate(10500 * ms, 10500 * ms).song == 500 * ms);
  c.resume(2, 10500 * ms);
  CHECK(!c.synchronize({10501 * ms, 10501 * ms, 1}));
  CHECK(c.estimate(10501 * ms, 10501 * ms).song == 500 * ms);
  CHECK(c.synchronize({10502 * ms, 502 * ms, 2}));
  CHECK(c.estimate(10502 * ms, 10502 * ms).song == 502 * ms);
  c.reset(3, 10600 * ms, 200 * ms);
  CHECK(c.synchronize({10600 * ms, 200 * ms, 3}));
  CHECK(c.estimate(10610 * ms, 10610 * ms).song == 210 * ms);
  c.stop();
  CHECK(!c.estimate(10610 * ms, 10610 * ms).valid());
}
void AC08() {
  auto c = visual();
  c.reset(1, 0, 0);
  CHECK(c.synchronize({0, 0, 1}));
  CHECK(c.estimate(100 * ms, 100 * ms).valid());
  CHECK(c.estimate(101 * ms, 101 * ms).status == ClockStatus::Expired);
  CHECK(c.estimate(10 * second, 10 * second).song <= 100 * ms);
  CHECK(c.synchronize({10 * second, 10 * second, 1}));
  CHECK(c.estimate(10 * second, 10 * second).valid());
  Fixture f;
  CHECK(f.tick(500 * ms, 0) == Error::BackendFailure && f.s.faultCause() == FaultCause::ClockStall);
}
void AC09() {
  auto c = visual();
  c.reset(1, 0, 0);
  TimeNs last = -1, next = 0;
  for (int n = 0; n <= 600; ++n) {
    TimeNs t = n * second / 120;
    while (next <= t) {
      CHECK(c.synchronize({next, next, 1}));
      next += 10 * ms;
    }
    auto v = c.estimate(t, t);
    CHECK(v.valid() && v.song > last && std::abs(v.song - t) <= ms);
    last = v.song;
  }
}
void AC10() {
  for (int step : {5, 10, 20, 80}) {
    auto c = visual();
    c.reset(1, 0, 0);
    CHECK(c.synchronize({0, 0, 1}));
    for (TimeNs t = step * ms; t <= 160 * ms; t += step * ms) {
      CHECK(c.synchronize({t, t + 20 * ms, 1}));
      auto v = c.estimate(t, t);
      CHECK(c.estimate(t, t).song == v.song);
      if (t % (80 * ms) == 0)
        CHECK(std::abs(v.song - t - (t == 80 * ms ? 10 : 15) * ms) <= ms);
    }
  }
}
void AC11() {
  for (int sign : {-1, 1}) {
    auto c = visual();
    c.reset(1, 0, 0);
    CHECK(c.synchronize({0, 0, 1}));
    c.presented(90 * ms);
    CHECK(c.synchronize({100 * ms, (100 + 60 * sign) * ms, 1}) && c.reanchors() == 1);
    CHECK(c.estimate(100 * ms, 100 * ms).song >= 90 * ms);
    if (sign < 0)
      for (TimeNs t = 100 * ms; t <= 150 * ms; t += ms)
        CHECK(c.estimate(t, t).song == 90 * ms);
    CHECK(c.estimate(170 * ms, 170 * ms).song == (170 + 60 * sign) * ms);
  }
}
void AC12() {
  for (TimeNs predicted : {1026 * ms, TimeNs{-1}, 1009 * ms, 1041 * ms}) {
    Fixture f(0, 20);
    auto c = visual();
    c.reset(1, 900 * ms, 0);
    CHECK(c.synchronize({1000 * ms, 500 * ms, 1}));
    f.push(1000 * ms);
    CHECK(f.tick(1000 * ms, 500 * ms) == Error::Ok);
    SyncMetrics m;
    CHECK(f.s.renderTimed(f.out, {1010 * ms, predicted, 16 * ms}, c, nullptr, &m) == Error::Ok);
    CHECK(f.game.feedback.drawn == 500 * ms && f.game.feedback.shown == 500 * ms);
    CHECK(f.game.scene == (predicted == 1026 * ms ? 546 : 530) * ms);
    CHECK(m.missing == (predicted == -1) && m.early == (predicted == 1009 * ms) &&
          m.distant == (predicted == 1041 * ms));
    CHECK(f.s.time() == 500 * ms && f.s.judgments().empty());
    CHECK(f.tick(1050 * ms, 550 * ms) == Error::Ok &&
          f.s.replay().events.at(0).songTime == 500 * ms);
    CHECK(f.s.renderTimed(f.out, {1200 * ms, -1, 0}, c, nullptr, &m) == Error::Ok &&
          m.degraded == 1);
  }
}
void AC13() {
  for (int v : {-150, 0, 150}) {
    Fixture f(0, v);
    auto c = visual();
    for (TimeNs t : {TimeNs{0}, D}) {
      c.reset(1, t, t);
      CHECK(c.synchronize({t, t, 1}));
      for (int n = 0; n < 3; ++n) {
        CHECK(f.s.renderTimed(f.out, {t, t, 0}, c) == Error::Ok);
        CHECK(f.game.scene == std::clamp(t + v * ms, TimeNs{0}, D));
      }
    }
    CHECK(f.s.pause() == Error::Ok);
    CHECK(f.s.renderTimed(f.out, {D, D, 0}, c) == Error::Ok &&
          f.game.scene == std::max(TimeNs{0}, v * ms));
    CHECK(f.s.committedTime() == 0 && !f.s.committedRecords() && !f.s.score().value);
  }
}
void AC14() {
  SyncMetrics m;
  auto before = allocationCount.load();
  TimeNs t = 0;
  m.callbacks.observe(0);
  for (int i = 1; i <= 100; ++i) {
    t += i * ms;
    m.callbacks.observe(t);
  }
  auto stats = m.callbacks.summary();
  CHECK(stats.count == 100 && stats.p95 == 95 * ms && stats.p99 == 99 * ms &&
        stats.maximum == 100 * ms);
  CHECK(!m.submissions.summary().count && !m.presentations.summary().count);
  m.reset();
  CHECK(!m.callbacks.summary().count);
  for (int i = 0; i <= 300; ++i)
    m.callbacks.observe(i * ms);
  CHECK(m.callbacks.summary().count == 256 && m.callbacks.summary().overwritten == 44);
  m.sample(10 * ms, 0, -3 * ms, true);
  m.sample(20 * ms, 15 * ms, 2 * ms, false);
  CHECK(m.ages.summary().maximum == 10 * ms && m.updates.summary().maximum == 15 * ms);
  CHECK(m.errors.summary().maximum == 2 * ms && m.reanchors == 1);
  m.sample(30 * ms, 14 * ms, 5 * ms, true);
  CHECK(m.invalidSamples == 1 && m.reanchors == 1 && m.ages.summary().count == 2);
  CHECK(allocationCount.load() == before);
}
void AC15() {
  for (TimeNs x : std::vector<TimeNs>{20 * ms, -20500000LL, 150 * ms, -150 * ms, 150100000LL}) {
    std::vector<TimeNs> values(20, x);
    std::fill_n(values.begin(), 4, 500 * ms);
    auto r = calibrate(values);
    CHECK(r.count == 16 && r.medianNs == static_cast<double>(x));
    if (x > 150 * ms)
      CHECK(!r.suggestion && r.status == CalibrationStatus::Limit);
    else
      CHECK(r.suggestion && *r.suggestion == (x == -20500000LL ? -21 : x / ms));
    values.pop_back();
    CHECK(calibrate(values).status == CalibrationStatus::Insufficient &&
          !calibrate(values).suggestion);
  }
  CHECK(calibrate({}, {4, 4}).status == CalibrationStatus::Invalid);
}
void AC16() {
  for (int n : {30, 31}) {
    std::vector<TimeNs> values(20, n * ms);
    std::fill_n(values.begin() + 4, 8, -n * ms);
    auto r = calibrate(values);
    CHECK(r.madNs == n * ms && r.medianNs == 0);
    CHECK(r.status == (n == 30 ? CalibrationStatus::Ok : CalibrationStatus::Dispersed));
    CHECK(bool(r.suggestion) == (n == 30));
  }
  for (auto beats : {BeatMatcher(std::vector<TimeNs>{500 * ms, second, 1500 * ms}),
                     BeatMatcher(500 * ms, 500 * ms, 3)}) {
    CHECK(!beats.click(510 * ms, true) && beats.count() == 0);
    CHECK(beats.click(520 * ms) == 20 * ms && !beats.click(530 * ms));
    CHECK(beats.click(1490 * ms) == -10 * ms && beats.count() == 2);
  }
}

struct Outcome {
  std::vector<JudgmentResult> notes;
  std::vector<uint8_t> recording;
  Score score;
  size_t endings = 0;
  std::vector<size_t> combos;
  bool operator==(const Outcome &other) const {
    return combos == other.combos && notes == other.notes && recording == other.recording &&
           score.value == other.score.value && score.perfect == other.score.perfect &&
           score.miss == other.score.miss && endings == other.endings;
  }
};
Outcome perform(int hz, bool prediction, int offset, RuntimeMode mode, Replay &replay) {
  Fixture f(20, offset, mode, &replay, true);
  auto c = visual();
  c.reset(1, 0, 0);
  FakeFrameScheduler scheduler;
  scheduler.setCallback([&](TimeNs callback) {
    if (prediction)
      CHECK(f.s.renderTimed(f.out, {callback, callback + second / hz, second / hz}, c) ==
            Error::Ok);
    else
      CHECK(f.s.render(f.out, callback) == Error::Ok);
  });
  TimeNs frame = 0;
  uint64_t epoch = 1;
  size_t endings = 0;
  for (TimeNs t = 0; t <= D + 60 * ms; t += 10 * ms) {
    if ((t == 530 * ms || t == 1030 * ms || t == 2030 * ms) && mode == RuntimeMode::Play)
      f.push(t - 10 * ms);
    CHECK(f.tick(t, t) == Error::Ok);
    if (f.s.state() == SessionState::Finished) {
      ++endings;
      break;
    }
    if (t == 700 * ms) {
      CHECK(f.s.pause() == Error::Ok);
      c.pause(t);
      CHECK(f.s.resume(t) == Error::Ok);
      c.resume(++epoch, t);
    }
    CHECK(c.synchronize({t, t, epoch}));
    while (frame * second / hz < t + 10 * ms) {
      scheduler.frame(frame++ * second / hz);
    }
  }
  CHECK(endings == 1 && f.s.update() == Error::InvalidState &&
        f.s.score().value == (mode == RuntimeMode::AutoPlay ? 400u : 300u));
  if (mode == RuntimeMode::Play)
    replay = f.s.replay();
  // Reference exposes judgment types, so derive the host combo after each note.
  Outcome out{f.s.judgments(), serializeReplay(f.s.replay()), f.s.score(), endings, {}};
  size_t combo = 0;
  for (auto &note : out.notes) {
    combo = note.type == reference::Perfect ? combo + 1 : 0;
    out.combos.push_back(combo);
  }
  return out;
}
void AC17() {
  Replay replay;
  auto baseline = perform(60, false, 0, RuntimeMode::Play, replay);
  CHECK(baseline.combos == std::vector<size_t>({1, 2, 0, 1}));
  auto automatic = perform(60, false, 0, RuntimeMode::AutoPlay, replay);
  for (int hz : {60, 90, 120, 144})
    for (bool prediction : {false, true})
      for (int v : {-150, 0, 150}) {
        CHECK(perform(hz, prediction, v, RuntimeMode::Play, replay) == baseline);
        CHECK(perform(hz, prediction, v, RuntimeMode::Replay, replay) == baseline);
        CHECK(perform(hz, prediction, v, RuntimeMode::AutoPlay, replay) == automatic);
      }
}
void AC18() {
  Game game;
  FakeAudioBackend audio;
  auto chart = game.createChartLoader()->load(R"({"bpm":120,"notes":[{"beat":1,"x":0.5}]})");
  Pcm pcm;
  pcm.samples.resize(96000);
  for (auto policy : {ControlPolicy::Runtime, ControlPolicy::LegacyTrace}) {
    GameplaySession s(game, audio, policy);
    CHECK(s.load(chart, pcm, RuntimeMode::Play, nullptr, {150, 0, false}) == Error::Ok);
    CHECK(s.start(0) == Error::Ok &&
          s.push({2, InputPhase::Down, {.5f, .8f}, 500 * ms}) == Error::Ok);
    audio.advance(500 * ms);
    CHECK(s.update() == Error::Ok && s.replay().events.at(0).songTime == 500 * ms);
    CHECK(s.pause() == Error::Ok);
    audio.fail = true;
    CHECK(s.resume(second) == Error::BackendFailure && s.state() == SessionState::Paused);
    audio.fail = false;
  }
  Fixture f;
  SyncMetrics m;
  auto c = visual();
  c.reset(1, 0, 0);
  CHECK(c.synchronize({0, 0, 1}));
  FrameSubmission failed{false, 5 * ms};
  CHECK(f.s.renderTimed(f.out, {0, 10 * ms, 0}, c, &failed, &m) == Error::BackendFailure);
  CHECK(f.game.feedback.shown == -1);
  CHECK(m.failedFrames == 1 && !m.presentations.summary().count && !m.submissions.summary().count);
  CHECK(c.estimate(0, 0).song == 0);
  FrameSubmission success{true, 15 * ms};
  CHECK(f.s.renderTimed(f.out, {10 * ms, 12 * ms, 0}, c, &success, &m) == Error::Ok);
  CHECK(!m.submissions.summary().count && !m.presentations.summary().count);
  success.host = 35 * ms;
  CHECK(f.s.renderTimed(f.out, {30 * ms, 32 * ms, 0}, c, &success, &m) == Error::Ok);
  CHECK(m.submissions.summary().count == 1 && m.submissions.summary().maximum == 20 * ms);
  CHECK(!m.presentations.summary().count);
}
int main(int argc, char **argv) {
  int failures = 0, runs = 0;
  auto run = [&](std::string name, void (*test)()) {
    if (argc > 1 && name != argv[1])
      return;
    ++runs;
    try {
      test();
      std::cout << name << " PASS\n";
    } catch (const std::exception &e) {
      std::cerr << name << " FAIL " << e.what() << '\n';
      ++failures;
    }
  };
  run("AC01", AC01);
  run("AC02", AC02);
  run("AC03", AC03);
  run("AC04", AC04);
  run("AC05", AC05);
  run("AC06", AC06);
  run("AC07", AC07);
  run("AC08", AC08);
  run("AC09", AC09);
  run("AC10", AC10);
  run("AC11", AC11);
  run("AC12", AC12);
  run("AC13", AC13);
  run("AC14", AC14);
  run("AC15", AC15);
  run("AC16", AC16);
  run("AC17", AC17);
  run("AC18", AC18);
  return failures || !runs;
}
