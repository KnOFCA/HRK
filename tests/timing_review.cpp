#include "games/reference/reference.h"
#include "games/mania/mania.h"
#include "kernel/audio/audio.h"
#include "kernel/calibration/offset.h"
#include "kernel/diagnostics/sync.h"
#include "kernel/gameplay/session.h"
#include "kernel/time/presentation.h"
#include "platform/headless/headless.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>

namespace {
using namespace hrk;
constexpr TimeNs endSong = 30 * second;
#define EXPECT(x)                                                                                  \
  do {                                                                                             \
    if (!(x))                                                                                      \
      throw std::runtime_error(#x);                                                                \
  } while (false)

struct Device : FakeAudioBackend, MonotonicClock {
  TimeNs host = 0, positionNs = 0, stamp = 0, song = 0;
  int pauses = 0;
  bool reordered = true;
  TimeNs now() const override { return host; }
  TimeNs position() const override { return positionNs; }
  bool reorderInputs() const override { return reordered; }
  TimeNs inputDeliveryGrace() const override { return reordered ? 40 * ms : 0; }
  bool clockSample(TimeNs &h, TimeNs &s) const override {
    h = stamp;
    s = song;
    return true;
  }
  Error pause() override {
    ++pauses;
    return FakeAudioBackend::pause();
  }
};
struct Probe : reference::ReferenceGame {
  std::vector<TimeNs> delivered;
  TimeNs scene = -1;
  bool normal = false;
  struct Rules : IGameRules, IGameFeedback {
    Probe &p;
    explicit Rules(Probe &owner) : p(owner) {}
    void reset(const IRuntimeChart &) override { p.delivered.clear(); }
    void advance(TimeNs, IJudgmentSink &) override {}
    void input(const InputEvent &e, IJudgmentSink &) override { p.delivered.push_back(e.songTime); }
    bool complete() const override { return true; }
    IGameFeedback *feedback() override { return this; }
    void draw(IRenderContext &, TimeNs) const override {}
    void presented(TimeNs) override {}
    void clearMarkers() override {}
    std::string page(size_t, bool ended) const override {
      p.normal = ended;
      return {};
    }
  };
  struct Renderer : IGameRenderer {
    Probe &p;
    explicit Renderer(Probe &owner) : p(owner) {}
    void render(const IRuntimeChart &, TimeNs t, IRenderContext &) override { p.scene = t; }
  };
  std::unique_ptr<IGameRules> createRules() override { return std::make_unique<Rules>(*this); }
  std::unique_ptr<IGameRenderer> createRenderer() override {
    return std::make_unique<Renderer>(*this);
  }
};
struct Run {
  Probe game;
  Device d;
  GameplaySession s{game, d, ControlPolicy::Runtime, &d};
  NullRenderBackend output;
  PresentationClock v{80 * ms, 33330000, 100 * ms, 30 * ms};
  explicit Run(int offset = 0, RuntimeMode mode = RuntimeMode::Play, bool reordered = true) {
    d.reordered = reordered;
    auto chart = game.createChartLoader()->load(R"({"bpm":120,"notes":[]})");
    Pcm pcm;
    pcm.sampleRate = 1000;
    pcm.channels = 1;
    pcm.samples.resize(30000);
    EXPECT(s.load(chart, pcm, mode, nullptr, {offset, 0, false}) == Error::Ok);
    EXPECT(s.start(0) == Error::Ok);
    v.reset(1, 0, 0);
  }
  Error step(TimeNs now, TimeNs position, TimeNs stamp, TimeNs song) {
    d.host = now;
    d.positionNs = position;
    d.stamp = stamp;
    d.song = song;
    return s.update();
  }
  void push(TimeNs t, uint32_t id = 1) {
    EXPECT(s.push({id, InputPhase::Down, {}, t}) == Error::Ok);
  }
};
std::vector<uint8_t> bytes(const char *name) {
  std::ifstream in(name, std::ios::binary);
  EXPECT(in.good());
  return {std::istreambuf_iterator<char>(in), {}};
}
void archived() {
  reference::ReferenceGame game;
  FakeAudioBackend audio;
  GameplaySession s(game, audio);
  auto data = bytes("tests/data/charts/simple_sequence.json");
  auto chart = game.createChartLoader()->load(std::string(data.begin(), data.end()));
  auto replay = deserializeReplay(bytes("tests/data/replay/mixed.replay"));
  auto pcm = decodeWav(bytes("tests/data/audio/short_test.wav"));
  EXPECT(s.load(chart, pcm, RuntimeMode::Replay, &replay) == Error::Ok);
  EXPECT(s.start(0) == Error::Ok);
  audio.advance(pcm.duration());
  EXPECT(s.update() == Error::Ok && s.state() == SessionState::Finished);
  const std::vector<JudgmentResult> expected = {{1, 1, 500 * ms, 500 * ms, 0},
                                                {2, 1, second, 1020 * ms, 20 * ms},
                                                {3, 2, 1500 * ms, 1550 * ms + 1, 50 * ms + 1},
                                                {4, 1, 2 * second, 1960 * ms, -40 * ms}};
  EXPECT(s.judgments() == expected && s.score().value == 300 && s.replay().interruptions.empty());
  EXPECT(serializeReplay(s.replay()) == bytes("tests/data/replay/mixed.replay"));
}
void ties() {
  Run r(20);
  r.push(520 * ms, 2);
  r.push(520 * ms, 1);
  EXPECT(r.step(560 * ms, 560 * ms, 560 * ms, 560 * ms) == Error::Ok);
  EXPECT(r.game.delivered == std::vector<TimeNs>({500 * ms, 500 * ms}));
  EXPECT(r.s.replay().events.at(0).pointerId == 2 && r.s.replay().events.at(1).pointerId == 1);
}
void tail() {
  for (int bias : {-150, 0, 150}) {
    Run r(bias);
    const TimeNs deadline = endSong + (40 + std::max(0, bias)) * ms;
    EXPECT(r.step(endSong, endSong, endSong, endSong) == Error::Ok);
    const auto before = deadline - 2 * ms;
    r.push(endSong + bias * ms - ms, 2);
    EXPECT(r.step(before, endSong, before, before) == Error::Ok && r.game.delivered.empty());
    r.push(endSong + bias * ms - ms, 1);
    r.push(endSong + bias * ms, 3);
    r.push(endSong + bias * ms + 1, 4);
    EXPECT(r.step(deadline, endSong, deadline, deadline) == Error::Ok);
    EXPECT(r.game.delivered == std::vector<TimeNs>({endSong - ms, endSong - ms, endSong}));
    const auto &records = r.s.replay().events;
    EXPECT(records.size() == 3 && records[0].pointerId == 2 && records[1].pointerId == 1);
    r.s.feedbackPage(0);
    EXPECT(r.game.normal && r.s.committedTime() == endSong && r.s.update() == Error::InvalidState &&
           r.d.pauses == 1);
  }
}
void repeatedPair() {
  Run r(150);
  const auto cutoff = endSong + 190 * ms;
  // Position is read first, then a newer sample arrives in the same update.
  EXPECT(r.step(cutoff, endSong - 1, cutoff, cutoff) == Error::Ok);
  EXPECT(r.s.state() == SessionState::Playing);
  EXPECT(r.step(cutoff + ms, endSong, cutoff, cutoff) == Error::Ok);
  EXPECT(r.s.state() == SessionState::Finished && r.d.pauses == 1);
}
void timeout() {
  Run r(150);
  for (int i = 0; i < 100; ++i)
    EXPECT(r.step(endSong, endSong, endSong, endSong) == Error::Ok);
  EXPECT(r.step(endSong + 290 * ms - 1, endSong, endSong, endSong) == Error::Ok);
  EXPECT(r.step(endSong + 291 * ms, endSong, endSong, endSong) == Error::BackendFailure);
  r.s.feedbackPage(0);
  EXPECT(!r.game.normal && r.s.faultCause() == FaultCause::EofTimeout && r.d.pauses == 1);
}
void futureStamp() {
  Run r;
  EXPECT(r.step(endSong, endSong, INT64_MAX, endSong + 40 * ms) == Error::Ok);
  EXPECT(r.s.state() == SessionState::Playing);
  EXPECT(r.step(endSong + 40 * ms, endSong, endSong + 40 * ms, endSong + 40 * ms) == Error::Ok);
  EXPECT(r.s.state() == SessionState::Finished);
}
void fifoOrdering() {
  Run r(150, RuntimeMode::Play, false);
  EXPECT(r.step(second, 500 * ms, second, 500 * ms) == Error::Ok);
  r.push(1020 * ms);
  EXPECT(r.step(1050 * ms, 550 * ms, 999 * ms, 0) == Error::Ok);
  r.push(1070 * ms);
  EXPECT(r.step(1100 * ms, 600 * ms, second, 0) == Error::Ok);
  EXPECT(r.game.delivered == std::vector<TimeNs>({520 * ms, 570 * ms}));
  EXPECT(r.s.diagnostics().rejectedInputs == 0);
}
void badSample() {
  Run r(0, RuntimeMode::AutoPlay);
  EXPECT(r.step(ms, ms, ms, -1) == Error::Ok);
  EXPECT(r.step(2 * ms, 2 * ms, -1, 0) == Error::Ok);
  EXPECT(r.step(endSong, endSong, endSong, endSong) == Error::Ok &&
         r.s.state() == SessionState::Finished);
}
void epoch() {
  Run r;
  EXPECT(r.step(second, 500 * ms, second, 500 * ms) == Error::Ok);
  EXPECT(r.s.pause() == Error::Ok);
  r.d.host = 11 * second;
  EXPECT(r.s.resume(r.d.host) == Error::Ok);
  r.push(11 * second);
  EXPECT(r.step(11050 * ms, 550 * ms, second + ms, 20 * second) == Error::Ok);
  EXPECT(r.game.delivered == std::vector<TimeNs>{500 * ms});
  EXPECT(r.s.seek(200 * ms, 12 * second) == Error::Ok);
  r.push(12 * second - 1);
  EXPECT(r.step(12100 * ms, 300 * ms, 11999 * ms, 20 * second) == Error::StaleInput);
  EXPECT(r.s.committedTime() == 260 * ms);
}
void age() {
  Run r;
  SyncMetrics m;
  EXPECT(r.v.synchronize({0, 0, 1}));
  for (auto now : {100 * ms, 101 * ms, second}) {
    EXPECT(r.s.renderTimed(r.output, {now, now, 0}, r.v, nullptr, &m) == Error::Ok);
    EXPECT(r.game.scene == 100 * ms);
  }
  EXPECT(m.degraded == 2);
  EXPECT(r.step(second, 0, 0, 0) == Error::BackendFailure &&
         r.s.faultCause() == FaultCause::ClockStall);
}
void filter() {
  for (int sign : {-1, 1}) {
    PresentationClock c(80 * ms, 33330000, 100 * ms, 30 * ms);
    c.reset(1, 0, second);
    EXPECT(c.synchronize({0, second, 1}));
    for (TimeNs t : {7 * ms, 19 * ms, 56 * ms, 80 * ms, 113 * ms, 160 * ms}) {
      EXPECT(c.synchronize({t, second + t + sign * 20 * ms, 1}));
      auto expected = second + t + sign * std::llround(20e6 * (1 - std::exp2(-double(t) / 80e6)));
      for (int repeat = 0; repeat < 10; ++repeat)
        EXPECT(std::abs(c.estimate(t, t + ms).song - expected - ms) <= 3);
    }
    c.presented(c.estimate(160 * ms, 180 * ms).song);
    EXPECT(c.synchronize({181 * ms, second + 181 * ms + sign * 80 * ms, 1}) && c.reanchors() == 1);
    EXPECT(c.estimate(181 * ms, 181 * ms).song >= second + 165 * ms);
  }
}
void predictionRange() {
  Run r;
  SyncMetrics m;
  EXPECT(r.v.synchronize({0, maxTime - ms, 1}));
  EXPECT(r.s.renderTimed(r.output, {0, 2 * ms, 0}, r.v, nullptr, &m) == Error::Ok);
  EXPECT(r.game.scene == endSong && m.degraded == 1);
}
void renderIsolation() {
  for (int draws : {0, 1, 8}) {
    Run r;
    EXPECT(r.step(100 * ms, 100 * ms, 100 * ms, 100 * ms) == Error::Ok);
    EXPECT(r.v.synchronize({100 * ms, 100 * ms, 1}));
    // A transient observation between updates must not change the official watermark.
    r.d.positionNs = 150 * ms;
    for (int i = 0; i < draws; ++i)
      EXPECT(r.s.renderTimed(r.output, {110 * ms, 125 * ms, 0}, r.v) == Error::Ok);
    EXPECT(r.step(120 * ms, 120 * ms, 120 * ms, 120 * ms) == Error::Ok);
    EXPECT(r.s.committedTime() == 80 * ms);
    r.push(90 * ms);
    EXPECT(r.step(140 * ms, 140 * ms, 140 * ms, 140 * ms) == Error::Ok);
    EXPECT(r.game.delivered == std::vector<TimeNs>{90 * ms});
  }
}
void holdAcrossPause() {
  mania::ManiaGame game;
  const auto chart = game.createChartLoader()->load(
      R"({"format":"hrk-mania-1","lanes":4,"notes":[{"type":"hold","lane":0,"startMs":1000,"endMs":2000}]})");
  Pcm pcm;
  pcm.sampleRate = 1000;
  pcm.channels = 1;
  pcm.samples.resize(3000);
  std::vector<uint8_t> baseline;
  std::vector<JudgmentResult> expected;
  for (int hz : {60, 90, 120, 144})
    for (bool predict : {false, true}) {
      Replay replay;
      for (auto mode : {RuntimeMode::Play, RuntimeMode::Replay}) {
        Device d;
        GameplaySession s(game, d, ControlPolicy::Runtime, &d);
        NullRenderBackend out;
        PresentationClock c(80 * ms, 33330000, 100 * ms, 30 * ms);
        EXPECT(s.load(chart, pcm, mode, &replay, {20, 150, false}) == Error::Ok);
        EXPECT(s.start(0) == Error::Ok);
        uint64_t epoch = 1;
        c.reset(epoch, 0, 0);
        TimeNs frame = 0;
        for (TimeNs t = 0; t <= 3060 * ms; t += 10 * ms) {
          d.host = d.stamp = d.song = t;
          d.positionNs = std::min(t, 3 * second);
          if (t == 1030 * ms && mode == RuntimeMode::Play)
            EXPECT(s.push({1, InputPhase::Down, {.1f, .8f}, 1020 * ms}) == Error::Ok);
          EXPECT(s.update() == Error::Ok);
          if (s.state() == SessionState::Finished)
            break;
          if (t == 1300 * ms) {
            EXPECT(s.pause() == Error::Ok);
            c.pause(t);
            EXPECT(s.resume(t) == Error::Ok);
            c.resume(++epoch, t);
          }
          EXPECT(c.synchronize({t, t, epoch}));
          while (frame * second / hz < t + 10 * ms) {
            const auto callback = frame++ * second / hz;
            if (frame % 3 == 0)
              continue;
            int draws = frame % 5 == 0 ? 2 : 1;
            while (draws--) {
              const auto e =
                  predict ? s.renderTimed(out, {callback, callback + second / hz, second / hz}, c)
                          : s.render(out, callback);
              EXPECT(e == Error::Ok);
            }
          }
        }
        EXPECT(s.state() == SessionState::Finished && d.pauses == 2 && s.score().miss == 1);
        const auto &controls = s.replay().interruptions;
        EXPECT(controls.size() == 1 && controls[0].inputsBefore == 1 &&
               controls[0].time == 1240 * ms);
        const auto data = serializeReplay(s.replay());
        if (baseline.empty()) {
          baseline = data;
          expected = s.judgments();
        }
        EXPECT(data == baseline && expected == s.judgments() && expected.size() == 1);
        if (mode == RuntimeMode::Play)
          replay = deserializeReplay(data);
      }
    }
}
void windows() {
  SyncMetrics m;
  m.callbacks.observe(0);
  m.callbacks.observe(second);
  for (int i = 1; i <= 256; ++i)
    m.callbacks.observe(second + i * ms);
  auto a = m.callbacks.summary();
  EXPECT(a.count == 256 && a.maximum == ms && a.overwritten == 1);
  m.presentations.observe(1);
  m.presentations.observe(6);
  m.submissions.observe(3);
  m.submissions.observe(7);
  EXPECT(m.presentations.summary().maximum == 5 && m.submissions.summary().maximum == 4);
  m.reset();
  EXPECT(m.callbacks.observe(0) && !m.callbacks.summary().count && !m.submissions.summary().count);
}
void fractions() {
  for (int sign : {-1, 1}) {
    auto r = calibrate({sign * 150 * ms, sign * (150 * ms + 1)}, {2, 0});
    EXPECT(r.status == CalibrationStatus::Limit && !r.suggestion);
    r = calibrate({-30 * ms, 30 * ms + 1}, {2, 0});
    EXPECT(r.status == CalibrationStatus::Dispersed && r.madNs == 30000000.5 && !r.suggestion);
    r = calibrate({sign * 20 * ms, sign * 21 * ms}, {2, 0});
    EXPECT(r.suggestion == sign * 21);
  }
  BeatMatcher b(std::vector<TimeNs>{0, 10, 30});
  EXPECT(b.click(5) == 5 && !b.click(0) && b.click(20) == 10 && b.count() == 2);
}
} // namespace
int main() {
  int failures = 0;
  auto test = [&](const char *name, void (*check)()) {
    try {
      check();
      std::cout << name << " PASS\n";
    } catch (const std::exception &e) {
      ++failures;
      std::cout << name << " FAIL " << e.what() << '\n';
    }
  };
  test("AC01 archive", archived);
  test("AC02 ties", ties);
  test("AC03-04 rule delivery", tail);
  test("AC03 repeated pair", repeatedPair);
  test("AC05 timeout", timeout);
  test("AC06 future", futureStamp);
  test("AC06/18 FIFO ordering", fifoOrdering);
  test("AC06/18 invalid sample", badSample);
  test("AC06-07 session epoch", epoch);
  test("AC08 expiry", age);
  test("AC09-11 filter", filter);
  test("AC12 range", predictionRange);
  test("AC13/17 render isolation", renderIsolation);
  test("AC14 eviction", windows);
  test("AC17 hold interruption", holdAcrossPause);
  test("AC15-16 fractions", fractions);
  return failures != 0;
}
