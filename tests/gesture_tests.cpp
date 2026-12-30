#include "allocation_probe.h"
#include "app/composition.h"
#include "games/gesture/gesture.h"
#include "platform/headless/headless.h"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace hrk;
namespace {
#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x))                                                                  \
      throw std::runtime_error(std::to_string(__LINE__) + " " #x);             \
  } while (false)
gesture::GestureGame game;
using P = InputPhase;
std::string chart(std::string notes) {
  return R"({"format":"hrk-gesture-1","notes":[)" + notes + "]}";
}
auto load(const std::string &text) {
  return game.createChartLoader()->load(text);
}
void reject(const std::string &text) {
  try {
    load(text);
  } catch (const Failure &f) {
    CHECK(f.error == Error::ChartParseError);
    return;
  }
  CHECK(false);
}
std::string point(int t, int x = 5000, int y = 5000) {
  return R"("tMs":)" + std::to_string(t) + R"(,"x":)" + std::to_string(x) +
         R"(,"y":)" + std::to_string(y);
}
std::string trace(int t, int x = 5000) {
  return R"({"type":"trace",)" + point(t, x) + "}";
}
std::string flick(std::string d = "right", int x = 5000) {
  return R"({"type":"flick","direction":")" + d + R"(",)" + point(1000, x) +
         "}";
}
std::string slide(int end = 1600, int x = 5000, int start = 1000) {
  return R"({"type":"slide","points":[{)" + point(start, x) + "},{" +
         point(end) + "}]}";
}
void parser() {
  for (auto bad : {"", "{}", R"({"type":"trace","tMs":1,"x":0,"x":1,"y":1})",
                   R"({"type":"trace","tMs":0.0,"x":0,"y":1})",
                   R"({"type":"trace","tMs":0,"x":0,"y":1,"direction":"up"})",
                   R"({"type":"slide","points":[]})",
                   R"({"type":"flick","tMs":1,"x":0,"y":1})"})
    reject(chart(bad));
  for (auto bad :
       {slide(1299), flick("bad"), flick("right", 8801), trace(86399950),
        trace(0, 10001), trace(900) + "," + trace(1000, 6600),
        slide() + "," + trace(1150) + "," + trace(1250, 8000),
        flick() + "," + trace(1050)})
    reject(chart(bad));
  CHECK(load(chart(flick() + "," + trace(1051)))->size() == 2);
  CHECK(load(chart(trace(86399949) + "," + flick("right", 8800)))->endTime() ==
        86399999 * ms + 1);
  auto bytes = chart(trace(1));
  bytes.resize(8 * 1024 * 1024, ' ');
  CHECK(load(bytes)->size() == 1);
  reject(bytes + " ");
  reject(chart(trace(0)) + '\xff');
  CHECK(load(chart(slide(50000000, 5000, 0)))->size() == 1);
  reject(chart(slide(50000050, 5000, 0)));
  std::string notes;
  for (int i = 0; i < 10000; i++) {
    if (i)
      notes += ',';
    notes += trace(i * 101);
  }
  CHECK(load(chart(notes))->size() == 10000);
  reject(chart(notes + "," + trace(1010000)));
  auto path = [](int t, int count, int interval = 50) {
    std::string s = R"({"type":"slide","points":[)";
    for (int j = 0; j < count; j++) {
      if (j)
        s += ',';
      s += "{" + point(t + interval * j, 0, 0) + "}";
    }
    return s + "]}";
  };
  reject(chart(path(0, 65)));
  reject(chart(path(0, 8, 49)));
  notes.clear();
  for (int i = 0; i < 3125; i++) {
    if (i)
      notes += ',';
    notes += path(i * 4000, 64);
  }
  CHECK(load(chart(notes))->size() == 3125);
  notes.replace(0, path(0, 64).size(), path(0, 63));
  reject(chart(notes + "," + path(13000000, 2, 300)));
}
struct Run : IJudgmentSink {
  std::shared_ptr<const IRuntimeChart> data;
  std::unique_ptr<IGameRules> rules = game.createRules();
  std::vector<JudgmentResult> results;
  explicit Run(std::string notes) : Run(load(chart(notes))) {}
  explicit Run(std::shared_ptr<const IRuntimeChart> source)
      : data(std::move(source)) {
    rules->reset(*data);
  }
  void emit(const JudgmentResult &j) override { results.push_back(j); }
  void send(TimeNs t, P phase, uint32_t id = 1, int x = 5000, int y = 5000) {
    rules->input({id, phase, {x / 10000.f, y / 10000.f}, t}, *this);
  }
  void expect(std::string reason, TimeNs time, EntityId id = 1) {
    CHECK(!results.empty());
    auto j = results.back();
    CHECK(j.inputTime == time && j.entity == id &&
          j.error == time - j.targetTime);
    CHECK(rules->feedback()->page(results.size() - 1, true) == reason);
    CHECK(j.type == (reason == "Hit" ? 1u : 2u));
  }
  void advance(TimeNs t) { rules->advance(t, *this); }
};
void transfers() {
  for (auto t :
       {1050 * ms - 1, 1050 * ms, 1300 * ms, 1550 * ms - 1, 1550 * ms}) {
    Run r(slide());
    r.send(950 * ms, P::Down);
    r.send(t, P::Down, 2);
    r.send(t, P::Down, 3);
    r.send(t, P::Cancel);
    if (t < 1050 * ms || t >= 1550 * ms)
      r.expect("Cancel", t);
    else {
      CHECK(r.results.empty());
      r.send(1600 * ms, P::Up, 2);
      r.expect("Hit", 1600 * ms);
    }
    r.advance(2 * second);
    CHECK(r.results.size() == 1);
  }
  Run reverse(slide());
  reverse.send(second, P::Down);
  reverse.send(1300 * ms, P::Up);
  reverse.send(1300 * ms, P::Down, 2);
  reverse.expect("EarlyUp", 1300 * ms);
  Run lost(slide());
  lost.send(second, P::Down);
  lost.send(1100 * ms, P::Move, 1, 5801);
  lost.send(1100 * ms, P::Down, 2);
  lost.advance(1100 * ms + 1);
  lost.expect("TrackingLost", 1100 * ms + 1);
  CHECK(lost.results.back().targetTime == 1100 * ms);
  Run reuse(slide() + "," + slide(2400, 5000, 2000));
  reuse.send(second, P::Down);
  reuse.send(1100 * ms, P::Down, 1, 0);
  reuse.send(1550 * ms, P::Up, 1, 5800);
  reuse.expect("Hit", 1550 * ms);
  reuse.send(2000 * ms, P::Down);
  reuse.send(2400 * ms, P::Up);
  reuse.expect("Hit", 2400 * ms, 2);
  Run two(slide(1600, 2000) + "," + slide(1600, 8000));
  two.send(second, P::Down, 1, 2000);
  two.send(second, P::Down, 2, 8000);
  for (int t = 1100; t <= 1500; t += 50) {
    two.send(t * ms, P::Move, 1, 2000 + 5 * (t - 1000));
    two.send(t * ms, P::Move, 2, 8000 - 5 * (t - 1000));
  }
  two.send(1500 * ms, P::Down, 3);
  two.send(1500 * ms, P::Cancel, 1);
  CHECK(two.results.empty());
  two.send(1500 * ms, P::Cancel, 3);
  two.expect("Cancel", 1500 * ms);
  two.send(1600 * ms, P::Up, 2);
  two.expect("Hit", 1600 * ms, 2);
}
void gestures() {
  for (auto d : {"left", "right", "up", "down"}) {
    auto dir = std::string(d);
    int dx = (dir == "right") - (dir == "left"),
        dy = (dir == "down") - (dir == "up");
    for (int n : {-1200, 1199, 1200}) {
      Run f(flick(d));
      f.send(950 * ms, P::Down, 1, 5100);
      f.send(1050 * ms, P::Up, 1, 5100 + n * dx, 5000 + n * dy);
      f.expect(n == 1200 ? "Hit" : "InsufficientGesture", 1050 * ms);
    }
  }
  Run f(flick());
  f.send(second, P::Down);
  f.send(second, P::Move, 1, 6200, 5601);
  CHECK(f.results.empty());
  f.send(second + 1, P::Move, 1, 6200, 5600);
  f.expect("Hit", second + 1);
  Run late(flick());
  late.send(second + 1, P::Down);
  late.expect("StartTimeout", second + 1);
  for (auto dt : {TimeNs{0}, TimeNs{1}}) {
    Run c(flick());
    c.send(second, P::Down);
    c.send(1050 * ms + dt, P::Cancel, 1, 6200);
    c.expect(dt ? "EndTimeout" : "Cancel", 1050 * ms + dt);
  }
  Run mixed(slide() + "," + trace(1300));
  mixed.send(second, P::Down);
  mixed.send(1300 * ms, P::Move);
  CHECK(mixed.results.empty());
  mixed.send(1300 * ms, P::Down, 2);
  mixed.expect("Hit", 1300 * ms, 2);
  mixed.send(1600 * ms, P::Up);
  mixed.expect("Hit", 1600 * ms);
  Run r(trace(1200) + "," + trace(1000));
  r.send(950 * ms - 1, P::Move);
  CHECK(r.results.empty());
  r.send(950 * ms, P::Move, 9, 4200);
  r.expect("Hit", 950 * ms, 2);
  r.send(1250 * ms, P::Move, 9);
  r.expect("Hit", 1250 * ms);
  Run gap(trace(1000));
  gap.send(950 * ms, P::Move, 1, 4000);
  gap.send(1050 * ms, P::Move, 1, 6000);
  gap.advance(1050 * ms + 1);
  gap.expect("StartTimeout", 1050 * ms + 1);
}

void boundaries() {
  Run expired(trace(1000) + "," + flick("left", 8000));
  expired.send(second, P::Down, 7, 8000);
  expired.advance(1050 * ms + 1);
  CHECK(expired.results.size() == 2 && expired.results[0].entity == 1);
  CHECK(expired.rules->feedback()->page(0, true) == "StartTimeout");
  expired.expect("EndTimeout", 1050 * ms + 1, 2);
  Run tail(slide());
  tail.send(1050 * ms, P::Down);
  tail.send(1650 * ms, P::Up, 1, 4199);
  tail.expect("OffTarget", 1650 * ms);
  Run absent(slide());
  absent.send(1050 * ms + 1, P::Down);
  absent.expect("StartTimeout", 1050 * ms + 1);
  Run late(slide());
  late.send(second, P::Down);
  late.send(1650 * ms + 1, P::Up);
  late.expect("EndTimeout", 1650 * ms + 1);
  Run twice(slide());
  twice.send(second, P::Down);
  twice.send(1100 * ms, P::Down, 2);
  twice.send(1100 * ms + 1, P::Down, 1);
  twice.send(1100 * ms + 2, P::Cancel, 2);
  twice.send(1600 * ms, P::Up, 1);
  twice.expect("Hit", 1600 * ms);
  Run first(flick());
  first.send(950 * ms - 1, P::Down);
  first.send(950 * ms, P::Move, 1, 6200);
  first.send(second, P::Down);
  first.send(second, P::Down, 1, 6200);
  first.send(second, P::Move, 2, 6200);
  CHECK(first.results.empty());
  first.send(second, P::Up, 1, 6200);
  first.expect("Hit", second);
}
void reconstruction(const std::shared_ptr<const IRuntimeChart> &data,
                    const Pcm &pcm, Replay replay) {
  FakeAudioBackend audio;
  GameplaySession s(game, audio);
  // Transfer the first Slide at the crossing. Preserve FIFO with the other
  // finger.
  std::vector<InputEvent> input;
  for (auto e : replay.events) {
    if (e.pointerId == 1 && e.songTime > 1500 * ms)
      e.pointerId = 9;
    input.push_back(e);
    if (e.pointerId == 1 && e.songTime == 1500 * ms) {
      input.push_back({9, P::Down, {.51f, .5f}, e.songTime});
      input.push_back({1, P::Up, e.position, e.songTime});
    }
  }
  replay.events = input;
  auto bytes = serializeReplay(replay);
  auto r = deserializeReplay(bytes);
  CHECK(serializeReplay(r) == bytes);
  auto start = [&](RuntimeMode mode) {
    CHECK(s.load(data, pcm, mode, mode == RuntimeMode::Replay ? &r : nullptr) ==
          Error::Ok);
    CHECK(s.start(0) == Error::Ok);
  };
  auto frame = [&](TimeNs t) {
    audio.advance(t);
    CHECK(s.update() == Error::Ok);
  };
  struct Screen : NullRenderBackend {
    bool owner = false;
    void sprite(const SpriteDrawCommand &cmd) override {
      owner |= cmd.position.x == .51f && cmd.position.y == .5f;
    }
  } screen;
  for (auto mode : {RuntimeMode::Replay, RuntimeMode::AutoPlay}) {
    for (auto target : {1500 * ms - 1, 1500 * ms, 1500 * ms + 1, 2510 * ms}) {
      start(mode);
      frame(3000 * ms);
      CHECK(s.pause() == Error::Ok);
      CHECK(s.seek(target, 3000 * ms) == Error::Ok);
      screen.owner = false;
      CHECK(s.render(screen, 3000 * ms) == Error::Ok && screen.count > 0);
      CHECK(screen.owner == (mode == RuntimeMode::Replay &&
                             target >= 1500 * ms && target < 2000 * ms));
      CHECK(s.resume(3100 * ms) == Error::Ok);
      frame(6 * second);
      CHECK(s.state() == SessionState::Finished && s.score().value == 800);
      CHECK(s.judgments().size() == 8);
      for (size_t i = 0; i < 8; ++i)
        CHECK(s.judgments()[i].entity == i + 1 && s.feedbackPage(i) == "Hit");
    }
  }
  start(RuntimeMode::Play);
  for (auto e : input)
    if (e.songTime <= 1500 * ms)
      CHECK(s.push({e.pointerId, e.phase, e.position, e.songTime}) ==
            Error::Ok);
  frame(1500 * ms);
  CHECK(s.pause() == Error::Ok && s.replay().interruptions.size() == 1);
  CHECK(s.score().miss == 2 && s.feedbackPage(0) == "Interrupted" &&
        s.feedbackPage(1) == "Interrupted");
  CHECK(s.seek(1400 * ms, 1600 * ms) == Error::Ok &&
        s.replay().interruptions.size() == 1);
  CHECK(s.replay().interruptions.front().time == 1400 * ms &&
        s.score().miss == 2);
  auto cut = s.replay();
  s.stop();
  cut.interruptions.push_back(cut.interruptions.front());
  CHECK(s.load(data, pcm, RuntimeMode::Replay, &cut) == Error::ReplayInvalid);
  r.header.gameId = 3;
  CHECK(s.load(data, pcm, RuntimeMode::Replay, &r) ==
        Error::ReplayIncompatible);
  r.header.gameId = 4;
  r.header.chartHash++;
  CHECK(s.load(data, pcm, RuntimeMode::Replay, &r) ==
        Error::ReplayChartMismatch);
  start(RuntimeMode::Play);
  CHECK(s.push({1, P::Down, {.2f, .5f}, second}) == Error::Ok);
  frame(second);
  s.stop();
  CHECK(s.judgments().empty() && s.replay().interruptions.empty());
}
void capacity(bool failPause) {
  struct Audio : FakeAudioBackend {
    bool failPause = false;
    Error pause() override {
      return failPause ? Error::BackendFailure : FakeAudioBackend::pause();
    }
  } audio;
  GameplaySession s(game, audio);
  Pcm pcm;
  pcm.samples.resize(4 * 48000);
  CHECK(s.load(load(chart(flick())), pcm, RuntimeMode::Play) == Error::Ok);
  CHECK(s.start(0) == Error::Ok);
  for (size_t i = 1; i < maxEvents; ++i) {
    CHECK(s.push({1, P::Move, {.5f, .5f}, 0}) == Error::Ok);
    if (i % 1000 == 0)
      CHECK(s.update() == Error::Ok);
  }
  CHECK(s.push({1, P::Down, {.5f, .5f}, second}) == Error::Ok);
  CHECK(s.push({1, P::Up, {.5f, .5f}, second}) == Error::Ok);
  audio.failPause = failPause;
  audio.advance(2 * second);
  CHECK(s.update() == Error::ReplayFull);
  CHECK(s.committedTime() == second && s.replay().events.size() == maxEvents);
  if (failPause) {
    CHECK(s.faultCause() == FaultCause::Pause && s.judgments().empty() &&
          s.replay().interruptions.empty());
  } else {
    CHECK(s.replay().interruptions.size() == 1 &&
          s.feedbackPage(0) == "Interrupted");
    CHECK(s.seek(0, 2 * second) == Error::Ok &&
          s.committedRecords() == maxEvents - 1);
  }
}
void realtime(const std::shared_ptr<const IRuntimeChart> &chart,
              const Pcm &pcm) {
  FakeAudioBackend audio;
  NullRenderBackend output;
  GameplaySession session(game, audio);
  auto events = game.createInput()->autoPlay(*chart);
  CHECK(session.load(chart, pcm, RuntimeMode::Play) == Error::Ok);
  const auto before = allocationCount.load();
  CHECK(session.start(0) == Error::Ok);
  for (auto e : events) {
    if (e.songTime > 1500 * ms && e.pointerId == 1)
      e.pointerId = 9;
    CHECK(session.push({e.pointerId, e.phase, e.position, e.songTime}) ==
          Error::Ok);
    if (e.songTime == 1500 * ms && e.pointerId == 1) {
      CHECK(session.push({9, P::Down, e.position, e.songTime}) == Error::Ok);
      CHECK(session.push({1, P::Up, e.position, e.songTime}) == Error::Ok);
    }
  }
  for (int i = 0; i < 500; ++i) {
    audio.advance(10 * ms);
    CHECK(session.update() == Error::Ok);
    CHECK(session.render(output, (i + 1) * 10 * ms) == Error::Ok);
  }
  CHECK(session.score().perfect == 8);
  CHECK(session.pause() == Error::Ok);
  CHECK(session.seek(1500 * ms, 5 * second) == Error::Ok);
  CHECK(session.replay().interruptions.size() == 1);
  CHECK(allocationCount.load() == before);
}
void projection() {
  auto renderer = game.createRenderer();
  NullRenderBackend screen;
  for (int x : {0, 5000, 10000})
    for (int y : {0, 5000, 10000}) {
      auto data = load(chart(R"({"type":"trace",)" + point(1000, x, y) + "}"));
      renderer->render(*data, second, screen);
      CHECK(screen.rangeCount == 8 && screen.count == 48);
      for (auto width : {800u, 1920u, 3036u}) {
        float cx = 0, cy = 0;
        for (size_t i = 0; i < screen.count; ++i) {
          cx += screen.vertices[i].x;
          cy += screen.vertices[i].y;
        }
        CHECK(std::abs(cx / 48 - x / 10000.f) * width < 1 &&
              std::abs(cy / 48 - y / 10000.f) * width < 1);
      }
    }
  auto arrow = load(chart(flick()));
  renderer->render(*arrow, second, screen);
  CHECK(screen.rangeCount == 11 && screen.vertices[2].x > screen.vertices[0].x);
  struct Reject : NullRenderBackend {
    bool triangles(const Vertex *, size_t) override { return false; }
  } reject;
  auto rules = game.createRules();
  rules->reset(*arrow);
  CHECK(renderer->scene(*arrow, second, reject, *rules) ==
        Error::BackendFailure);
}
void sample() {
  std::ifstream file("tests/data/charts/gesture_mixed.json", std::ios::binary);
  std::string text(std::istreambuf_iterator<char>{file}, {});
  auto data = load(text);
  CHECK(data->hash() == hashBytes(text) && data->size() == 8 &&
        data->endTime() == 4850 * ms + 1);
  FakeAudioBackend audio;
  Composition app(audio);
  CHECK(app.descriptor().id == 1 &&
        app.selectGame("unknown") == Error::InvalidArgument);
  CHECK(app.selectGame("gesture", true) == Error::InvalidState);
  CHECK(app.selectGame("gesture") == Error::Ok);
  CHECK(app.descriptor().id == 4 && app.descriptor().ruleVersion == 1 &&
        app.descriptor().replayVersion == 2);
  auto &session = app.session();
  std::ifstream wav("tests/data/audio/short_test.wav", std::ios::binary);
  std::vector<uint8_t> shortAudio(std::istreambuf_iterator<char>{wav}, {});
  CHECK(app.load(chart(slide(50000050, 5000, 0)), shortAudio, RuntimeMode::Play,
                 {}) == Error::ChartParseError);
  CHECK(app.load(chart(slide(50000000, 5000, 0)), shortAudio, RuntimeMode::Play,
                 {}) == Error::InvalidArgument);
  Pcm pcm;
  pcm.samples.resize(8 * 48000);
  CHECK(session.load(data, pcm, RuntimeMode::Play) == Error::InvalidArgument);
  pcm.samples.resize(12 * 48000);
  CHECK(session.load(data, pcm, RuntimeMode::AutoPlay) == Error::Ok);
  CHECK(session.start(0) == Error::Ok);
  CHECK(app.selectGame("arc") == Error::InvalidState);
  audio.advance(6 * second);
  CHECK(session.update() == Error::Ok);
  CHECK(session.score().value == 800 && session.score().perfect == 8 &&
        session.score().miss == 0);
  CHECK(session.judgments().size() == 8);
  const auto &events = session.replay().events;
  CHECK(events.size() == 52);
  realtime(data, pcm);
  reconstruction(data, pcm, session.replay());
  projection();
  // Follow only the first Slide, change hands at the crossing and keep
  // all subsequent Flick and Trace inputs from the automatic sequence.
  Run transfer(data);
  for (auto e : events) {
    if (e.pointerId == 2)
      continue;
    if (e.pointerId == 1 && e.songTime > 1500 * ms)
      e.pointerId = 9;
    transfer.rules->input(e, transfer);
    if (e.pointerId == 1 && e.songTime == 1500 * ms) {
      transfer.send(e.songTime, P::Down, 9);
      transfer.send(e.songTime, P::Up, 1);
    }
  }
  CHECK(transfer.rules->complete() && transfer.results.size() == 8);
  CHECK(transfer.results[0].entity == 2 && transfer.results[0].type == 2);
  CHECK(transfer.results[1].entity == 1);
  for (size_t i = 1; i < 8; i++)
    CHECK(transfer.results[i].type == 1);
  for (size_t i = 0; i < 8; ++i)
    CHECK(session.judgments()[i].entity == i + 1);
  CHECK(events[48].phase == P::Down && events[49].phase == P::Up &&
        events[48].songTime == events[49].songTime);
}
} // namespace
int main() {
  try {
    parser();
    transfers();
    gestures();
    boundaries();
    capacity(false);
    capacity(true);
    sample();
    std::cout << "gesture host PASS\n";
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
