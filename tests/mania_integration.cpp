#include "../tools/input-trace/runner.h"
#include "app/composition.h"
#include "games/mania/mania.h"
#include "platform/headless/scripted_audio.h"
#include <iostream>
using namespace hrk;
namespace {
#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x))                                                                  \
      throw std::runtime_error(std::to_string(__LINE__) + " " #x);             \
  } while (false)
const std::string raw = "src/app/harmony/entry/src/main/resources/rawfile/";
const auto chartText = tracecli::readFile("tests/data/charts/mania_mixed.json");
const auto audioBytes = tracecli::readFile(raw + "mania_clicks.wav");
const std::vector<uint8_t> wav(audioBytes.begin(), audioBytes.end());
using Phase = InputPhase;
struct Backend : FakeAudioBackend {
  bool refuse = false;
  Error pause() override {
    return refuse ? Error::BackendFailure : FakeAudioBackend::pause();
  }
  Error seek(TimeNs t) override {
    return refuse ? Error::BackendFailure : FakeAudioBackend::seek(t);
  }
};
struct Fixture {
  Backend audio;
  mania::ManiaGame game;
  std::shared_ptr<const IRuntimeChart> chart =
      game.createChartLoader()->load(chartText);
  GameplaySession s{game, audio};
  Pcm pcm = decodeWav(wav);
  void start(RuntimeMode mode = RuntimeMode::Play, const Replay *r = nullptr) {
    CHECK(s.load(chart, pcm, mode, r) == Error::Ok);
    CHECK(s.start(0) == Error::Ok);
  }
  void frame(TimeNs delta, Error result = Error::Ok) {
    audio.advance(delta);
    CHECK(s.update() == result);
  }
  void send(TimeNs time, uint32_t id, float x, Phase phase = Phase::Down) {
    CHECK(s.push({id, phase, {x, .5f}, time}) == Error::Ok);
  }
};
void replayMatrix(const Replay &replay,
                  const std::vector<JudgmentResult> &expected) {
  Fixture f;
  std::vector<std::string> pages;
  auto bytes = serializeReplay(replay);
  auto r = deserializeReplay(bytes);
  CHECK(serializeReplay(r) == bytes);
  for (int hz : {30, 60, 90, 120})
    for (int run = 0; run < 100; ++run) {
      f.start(RuntimeMode::Replay, &r);
      for (int i = 0; i < 8 * hz + 1 && f.s.state() == SessionState::Playing;
           ++i)
        f.frame(second / hz);
      CHECK(f.s.state() == SessionState::Finished &&
            f.s.judgments() == expected);
      for (size_t i = 0; i < expected.size(); ++i) {
        auto page = f.s.feedbackPage(i);
        if (pages.size() == i)
          pages.push_back(page);
        CHECK(page == pages[i]);
      }
      auto hits = static_cast<uint32_t>(
          std::count_if(expected.begin(), expected.end(),
                        [](auto &j) { return j.type == 1; }));
      auto score = f.s.score();
      CHECK(score.perfect == hits && score.value == 100 * hits &&
            score.miss == expected.size() - hits);
    }
}
void feedbackFrames() {
  struct Screen : IRenderBackend {
    int holds = 0, labels = 0;
    bool begin() override { return true; }
    void end() override {}
    void clear(Color) override { holds = labels = 0; }
    void sprite(const SpriteDrawCommand &s) override {
      holds += s.position.y == .843f;
      labels += s.position.y == .936f;
    }
  } screen;
  Fixture f;
  auto &s = f.s;
  std::vector<uint8_t> bytes;
  std::vector<JudgmentResult> results;
  for (bool enabled : {false, true}) {
    CHECK(s.load(f.chart, f.pcm, RuntimeMode::Play) == Error::Ok);
    s.showFeedback(enabled);
    CHECK(s.start(0) == Error::Ok);
    f.send(second, 1, 0);
    f.send(second, 2, .6f);
    f.send(1100 * ms, 1, .9f, Phase::Move);
    s.render(screen, 0);
    CHECK(!screen.holds && !screen.labels);
    f.frame(1200 * ms);
    s.render(screen, 0);
    CHECK(screen.holds == (enabled ? 2 : 0) && !screen.labels);
    f.send(1500 * ms, 3, .3f);
    f.send(1500 * ms, 3, .3f, Phase::Up);
    f.frame(300 * ms);
    FrameSubmission failed{};
    s.render(screen, 0, &failed);
    f.frame(350 * ms);
    s.render(screen, 0);
    CHECK(screen.labels == int(enabled));
    f.send(2 * second, 1, 0, Phase::Up);
    f.send(2 * second, 2, .6f, Phase::Up);
    f.frame(300 * ms);
    s.render(screen, 0);
    CHECK(!screen.holds && screen.labels == (enabled ? 2 : 0));
    f.frame(6 * second);
    CHECK(s.score().value == 300);
    if (!enabled) {
      bytes = serializeReplay(s.replay());
      results = s.judgments();
    }
    CHECK(bytes == serializeReplay(s.replay()) && results == s.judgments());
  }
  f.start(RuntimeMode::AutoPlay);
  f.frame(1600 * ms);
  CHECK(s.pause() == Error::Ok);
  s.render(screen, 0);
  CHECK(screen.holds == 2 && screen.labels == 1);
  CHECK(s.seek(1600 * ms, 0) == Error::Ok);
  s.render(screen, 0);
  CHECK(screen.holds == 2 && !screen.labels);
  s.stop();
  s.render(screen, 0);
  CHECK(!screen.holds && !screen.labels &&
        s.feedbackPage(0).find("未完成 · 已结算 1/4") != std::string::npos);
}
void stoppedAfterLastNote() {
  Fixture f;
  f.start(RuntimeMode::AutoPlay);
  f.frame(3 * second);
  CHECK(f.s.score().perfect == 4);
  f.s.stop();
  CHECK(f.s.feedbackPage(0).find("未完成 · 已结算 4/4") == 0);
  f.start(RuntimeMode::AutoPlay);
  f.frame(8 * second);
  CHECK(f.s.feedbackPage(0).find("已结算 4/4") == 0);
}
void denseFeedback() {
  struct Canvas : IRenderContext {
    unsigned labels = 0;
    void clear(Color) override {}
    void sprite(const SpriteDrawCommand &s) override {
      if (s.position.y == .936f) {
        CHECK(s.size.x < .125f);
        ++labels;
      }
    }
  } canvas;
  std::string text = R"({"format":"hrk-mania-1","lanes":8,"notes":[)";
  for (int lane = 0; lane < 8; ++lane) {
    if (lane)
      text += ",";
    for (int start : {1000, 1101}) {
      if (start != 1000)
        text += ",";
      text += R"({"type":"tap","lane":)" + std::to_string(lane) +
              R"(,"startMs":)" + std::to_string(start) + "}";
    }
  }
  Fixture f;
  f.chart = f.game.createChartLoader()->load(text + "]}");
  f.start();
  for (unsigned i = 0; i < 8; ++i)
    f.send(second, i, static_cast<float>(i) / 8.f);
  f.frame(1200 * ms);
  auto view = f.s.feedback();
  CHECK(f.s.score().perfect == 8 && f.s.score().miss == 8);
  CHECK(f.s.feedbackPage(15).find("16/16") != std::string::npos);
  view->draw(canvas, 1200 * ms);
  CHECK(canvas.labels == 8);
  view->presented(1200 * ms);
  canvas.labels = 0;
  view->draw(canvas, 1500 * ms - 1);
  CHECK(canvas.labels == 8);
  canvas.labels = 0;
  view->draw(canvas, 1500 * ms);
  CHECK(canvas.labels == 0);
}
void geometry() {
  struct Canvas : IRenderContext {
    std::vector<SpriteDrawCommand> sprites;
    void clear(Color) override { sprites.clear(); }
    void sprite(const SpriteDrawCommand &command) override {
      sprites.push_back(command);
    }
  } canvas;
  Fixture f;
  auto render = f.game.createRenderer();
  for (auto time : {second, 1500 * ms, 2 * second}) {
    render->render(*f.chart, time, canvas);
    CHECK(canvas.sprites.back().position.y == .8f);
    std::vector<float> centers;
    for (const auto &sprite : canvas.sprites) {
      if (sprite.position.y == .8f && sprite.size.x < 1 &&
          (sprite.size.y == .032f || sprite.size.y == .018f))
        centers.push_back(sprite.position.x);
    }
    const std::vector<float> expected = time == 1500 * ms
                                            ? std::vector<float>{.375f}
                                            : std::vector<float>{.125f, .625f};
    CHECK(centers == expected);
  }
  auto longNote = f.game.createChartLoader()->load(
      R"({"lanes":4,"format":"hrk-mania-1","notes":[{"type":"hold","lane":0,"startMs":0,"endMs":6000}]})");
  render->render(*longNote, 3 * second, canvas);
  CHECK(canvas.sprites.size() == 6);
  CHECK(canvas.sprites[1].position.y == .5f && canvas.sprites[1].size.y == 1);
}
void controls() {
  Fixture f;
  auto &s = f.s;
  f.start();
  f.send(second, 9, .6f);
  f.send(second, 8, .1f);
  f.frame(1250 * ms);
  CHECK(s.judgments().empty());
  TracedPlatformQueue queue;
  for (auto op : {TraceOperation::Background, TraceOperation::SurfaceDestroy})
    CHECK(runControl(s, queue, op, 1250 * ms, std::nullopt,
                     [] { return Error::Ok; }) == Error::Ok);
  CHECK(s.state() == SessionState::Paused &&
        s.replay().interruptions.size() == 1);
  CHECK(s.committedTime() == 1250 * ms && s.committedRecords() == 3);
  CHECK(s.resume(1250 * ms) == Error::Ok);
  f.send(1500 * ms, 3, .3f);
  f.send(2 * second, 9, .6f, Phase::Up);
  f.frame(7 * second);
  const std::vector<JudgmentResult> expected = {
      {3, 2, 2 * second, 1250 * ms, -750 * ms},
      {2, 2, 2 * second, 1250 * ms, -750 * ms},
      {4, 1, 1500 * ms, 1500 * ms, 0},
      {1, 2, 2500 * ms, 2550 * ms + 1, 50 * ms + 1}};
  CHECK(s.judgments() == expected);
  replayMatrix(s.replay(), expected);
  f.start(RuntimeMode::AutoPlay);
  f.frame(1200 * ms);
  CHECK(s.pause() == Error::Ok && s.judgments().empty());
  CHECK(s.seek(1500 * ms, 1500 * ms) == Error::Ok && s.score().perfect == 1);
  CHECK(s.resume(1500 * ms) == Error::Ok);
  f.frame(7 * second);
  CHECK(s.score().perfect == 4 && s.replay().interruptions.empty());
  auto autoReplay = s.replay();
  replayMatrix(autoReplay, s.judgments());
  f.start(RuntimeMode::Replay, &autoReplay);
  CHECK(s.seek(second, second) == Error::Ok && s.pause() == Error::Ok);
  CHECK(s.resume(second) == Error::Ok);
  f.frame(7 * second);
  CHECK(s.score().perfect == 4);
  f.start();
  f.send(second, 1, 0);
  f.frame(1300 * ms);
  CHECK(s.seek(-1, 0) == Error::InvalidArgument &&
        s.replay().interruptions.empty());
  CHECK(s.seek(1100 * ms, 1300 * ms) == Error::Ok &&
        s.replay().interruptions.size() == 1);
  CHECK(s.judgments().at(1).inputTime == 1100 * ms);
  CHECK(s.seek(second, 1300 * ms) == Error::Ok &&
        s.replay().interruptions.size() == 1);
  CHECK(s.replay().interruptions[0].time == second);
  CHECK(s.seek(999 * ms, 1300 * ms) == Error::Ok && s.committedRecords() == 0 &&
        s.judgments().empty());
  s.stop();
  f.start();
  f.send(second, 1, 0);
  f.frame(second);
  f.audio.refuse = true;
  CHECK(s.seek(0, second) == Error::BackendFailure &&
        s.faultCause() == FaultCause::Seek);
  CHECK(s.committedRecords() == 1 && s.judgments().empty());
  f.audio.refuse = false;
  f.start();
  f.send(second, 1, 0);
  f.frame(second);
  s.stop();
  CHECK(s.judgments().empty() && s.committedRecords() == 1);
  f.start();
  f.send(second, 1, 0);
  f.frame(8 * second);
  CHECK(s.score().miss == 4 && s.judgments()[2].inputTime == 2050 * ms + 1);
}
void wire() {
  Fixture f;
  auto &s = f.s;
  f.start();
  f.send(second, 1, 0);
  f.frame(second);
  CHECK(s.pause() == Error::Ok && s.resume(second) == Error::Ok);
  f.send(second, 2, .6f);
  f.frame(0);
  s.stop();
  auto bytes = serializeReplay(s.replay());
  CHECK(bytes.size() == 116 && bytes[4] == 2 && bytes[28] == 3 &&
        bytes[60] == 1);
  auto r = deserializeReplay(bytes);
  CHECK(r.interruptions[0].inputsBefore == 1 && serializeReplay(r) == bytes);
  f.start(RuntimeMode::Replay, &r);
  f.frame(second);
  CHECK(s.judgments().size() == 1 && s.judgments()[0].entity == 3);
  CHECK(s.seek(second, second) == Error::Ok && s.judgments().size() == 1);
  s.stop();
  auto invalid = [&](Replay bad, Error err = Error::ReplayInvalid) {
    CHECK(s.load(f.chart, f.pcm, RuntimeMode::Replay, &bad) == err);
  };
  auto bad = r;
  bad.interruptions[0].inputsBefore = 0;
  invalid(bad);
  bad = r;
  bad.interruptions.push_back(bad.interruptions.front());
  invalid(bad);
  bad = r;
  bad.header.ruleVersion++;
  bad.header.chartHash++;
  invalid(bad, Error::ReplayIncompatible);
  bad = r;
  bad.header.chartHash++;
  invalid(bad, Error::ReplayChartMismatch);
  bad = r;
  bad.header.gameId = 1;
  invalid(bad, Error::ReplayIncompatible);
  bad = r;
  bad.events.back().songTime = 9 * second;
  invalid(bad);
  auto corrupt = [](const std::vector<uint8_t> &b,
                    Error expected = Error::ReplayInvalid) {
    try {
      deserializeReplay(b);
    } catch (const Failure &e) {
      CHECK(e.error == expected);
      return;
    }
    throw std::runtime_error("accepted corrupt Replay");
  };
  for (size_t n = 0; n < bytes.size(); ++n)
    corrupt({bytes.begin(), bytes.begin() + n});
  for (size_t i : {0, 28, 32, 72, 87}) {
    auto b = bytes;
    b[i] = 99;
    corrupt(b);
  }
  auto b = bytes;
  b[4] = 3;
  corrupt(b, Error::UnsupportedVersion);
  b = bytes;
  b.push_back(0);
  corrupt(b);
  b = bytes;
  b[4] = 1;
  corrupt(b);
  auto old = tracecli::readFile("tests/data/replay/mixed.replay");
  old[4] = 2;
  corrupt({old.begin(), old.end()});
}
void capacity(bool failPause) {
  Fixture f;
  f.start();
  auto &s = f.s;
  for (size_t i = 1; i < maxEvents; ++i) {
    f.send(0, 1, 0, Phase::Move);
    if (i % 1000 == 0)
      f.frame(0);
  }
  f.send(second, 1, 0);
  f.send(second, 1, 0, Phase::Up);
  f.audio.refuse = failPause;
  f.frame(8 * second, Error::ReplayFull);
  CHECK(s.replay().events.size() == maxEvents && s.committedTime() == second);
  if (failPause) {
    CHECK(s.pauseFailed() && s.faultCause() == FaultCause::Pause);
    CHECK(s.replay().interruptions.empty() && s.judgments().empty());
  } else {
    CHECK(s.state() == SessionState::Paused &&
          s.committedRecords() == maxEvents + 1);
    CHECK(s.judgments().size() == 1 && s.judgments()[0].inputTime == second);
    CHECK(s.seek(0, 8 * second) == Error::Ok &&
          s.committedRecords() == maxEvents - 1);
  }
}
using Audio = testing::ScriptedAudio;
struct Clock : MonotonicClock {
  TimeNs t = second;
  TimeNs now() const override { return t; }
};
void traceTest(int bias, const std::string &dir, bool spatial=false, bool hand=false) {
  const auto& source=hand?tracecli::readFile(raw+"gesture_mixed.json"):spatial?tracecli::readFile(raw+"arc_motion.json"):chartText;
  Clock clock;
  Audio audio(clock.t);
  Composition app(audio, &clock);
  CHECK(app.selectGame(hand?"gesture":spatial?"arc":"mania") == Error::Ok &&
        app.setTiming(bias, -bias, false) == Error::Ok);
  TraceHeader h;
  h.policyVersion = hand?"v0.3.0-gesture":spatial?"v0.2.0-arc":"v0.1.4-mania";
  h.origin = "synthetic";
  h.runId = h.sourceRevision = h.specRevision = h.osVersion = h.deviceModel =
      "test";
#ifdef NDEBUG
  h.buildMode = "Release";
#else
  h.buildMode = "Debug";
#endif
  h.chartSha256 = sha256(source);
  h.audioSha256 = sha256(audioBytes);
  CHECK(app.beginCapture(h) == CaptureError::Ok);
  CHECK(app.load(source, wav, RuntimeMode::Play, {}) == Error::Ok);
  auto &s = app.session();
  CHECK(s.start(second) == Error::Ok);
  auto frame = [&](TimeNs t) {
    clock.t = second + t;
    audio.frame(clock.t, t, Audio::Sample{clock.t, t});
    CHECK(s.update() == Error::Ok);
  };
  frame(500 * ms);
  auto send = [&](TimeNs time, Phase phase, uint32_t id, float x) {
    CHECK(s.push({id, phase, {x, .5f}, second + time + bias * ms}) ==
          Error::Ok);
  };
  if(hand){
    CHECK(source==tracecli::readFile("tests/data/charts/gesture_mixed.json"));
    send(second,Phase::Down,1,.2f);
    for(int t=1100;t<=1500;t+=50)
      send(t*ms,Phase::Move,1,.2f+(t-1000)*.0006f);
    send(1500*ms,Phase::Down,9,.5f);
    send(1500*ms,Phase::Up,1,.5f);
    frame(1600*ms);
    CHECK(s.pause()==Error::Ok && s.feedbackPage(0)=="StartTimeout" &&
          s.feedbackPage(1)=="Interrupted" && s.committedRecords()==13);
  }else if(spatial){
    CHECK(s.push({1,Phase::Down,{.25f,.65f},second+1500*ms+bias*ms})==Error::Ok);
    frame(1600*ms);
    CHECK(s.pause()==Error::Ok && s.feedbackPage(0)=="Interrupted");
  }
  if(hand||spatial){
    CHECK(app.endCapture()==CaptureError::Ok);
    const auto base=dir+(hand?"/gesture-":"/arc-")+std::to_string(bias);
    CHECK(app.exportCapture(base+".jsonl")==CaptureError::Ok);
    const auto bytes=serializeReplay(s.replay());
    std::ofstream file(base+".replay",std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    CHECK(file.good());
    return;
  }
  send(second, Phase::Down, 1, 0);
  send(second, Phase::Down, 2, .6f);
  send(1100 * ms, Phase::Move, 1, 1);
  send(1200 * ms, Phase::Cancel, 2, .2f);
  send(1500 * ms, Phase::Down, 3, .3f);
  frame(1400 * ms);
  CHECK(s.replay().events.size() == 4 && s.judgments().size() == 1);
  CHECK(s.replay().events[2].songTime == 1100 * ms &&
        s.judgments()[0].inputTime == 1200 * ms);
  CHECK(s.pause() == Error::Ok);
  auto w = 1360 * ms - std::max(0, bias) * ms;
  CHECK(s.committedTime() == w && s.committedRecords() == 5 &&
        s.judgments()[1].inputTime == w);
  CHECK(app.endCapture() == CaptureError::Ok);
  auto path = dir + "/mania-" + std::to_string(bias) + ".jsonl";
  CHECK(app.exportCapture(path) == CaptureError::Ok);
  auto rows = tracecli::readTrace(path);
  const auto result = tracecli::runTrace(rows, chartText, audioBytes).result;
  CHECK(result.at("interruptions").array.size() == 1 &&
        result.at("watermark").value == std::to_string(w));
  CHECK(result.at("judgments").array.size() == 2 &&
        result.at("score").at("miss").value == "2");
  CHECK(result.at("interruptions").array.front().at("recordSequence").value ==
        "5");
  auto edited = rows;
  bool changed = false;
  for (auto &r : edited) {
    if (r.object.count("lastInterrupt") && r.at("lastInterrupt").value == "5") {
      r.at("interruptTime") = std::to_string(w - 1);
      changed = true;
    }
  }
  CHECK(changed);
  bool refused = false;
  try {
    tracecli::runTrace(edited, chartText, audioBytes);
  } catch (const tracecli::Problem &) {
    refused = true;
  }
  CHECK(refused);
  rows.front().at("captureConfig").at("mania").at("chartHash") = "0";
  bool rejected = false;
  try {
    tracecli::runTrace(rows, chartText, audioBytes);
  } catch (const tracecli::Problem &) {
    rejected = true;
  }
  CHECK(rejected);
  auto bytes = serializeReplay(s.replay());
  std::ofstream out(dir + "/mania-" + std::to_string(bias) + ".replay",
                    std::ios::binary);
  out.write(reinterpret_cast<const char *>(bytes.data()),
            static_cast<std::streamsize>(bytes.size()));
  CHECK(out.good());
}
} // namespace
int main(int argc, char **argv) {
  try {
    CHECK(argc == 2);
    CHECK(tracecli::readFile(raw + "mania_mixed.json") == chartText);
    stoppedAfterLastNote();
    denseFeedback();
    feedbackFrames();
    geometry();
    wire();
    controls();
    std::cout << "wire, controls, 800 replays OK\n";
    capacity(false);
    capacity(true);
    std::cout << "capacity OK\n";
    for (int bias : {-30, 0, 30})
      {traceTest(bias, argv[1]);traceTest(bias,argv[1],true);traceTest(bias,argv[1],false,true);}
    std::cout << "calibration and trace OK\n";
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}