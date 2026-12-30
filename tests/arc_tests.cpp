#include "app/composition.h"
#include "games/arc/arc.h"
#include "platform/headless/headless.h"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace hrk;
using Phase = InputPhase;
namespace {
#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x))                                                                  \
      throw std::runtime_error(std::to_string(__LINE__) + " " #x);             \
  } while (false)
arc::ArcGame game;
std::string chart(std::string paths) {
  return R"({"format":"hrk-arc-1","arcs":[)" + paths + "]}";
}
std::string path(int start = 1000, int end = 1400, int x = 2000, int y = 5000) {
  return R"({"points":[{"tMs":)" + std::to_string(start) + R"(,"x":)" +
         std::to_string(x) + R"(,"y":)" + std::to_string(y) + R"(},{"tMs":)" +
         std::to_string(end) + R"(,"x":6000,"y":5000}]})";
}
auto load(const std::string &s) { return game.createChartLoader()->load(s); }
void reject(const std::string &s) {
  try {
    load(s);
  } catch (const Failure &f) {
    CHECK(f.error == Error::ChartParseError);
    return;
  }
  CHECK(false);
}
std::string polyline(int start, int points, int dt = 50) {
  std::string result = R"({"points":[)";
  for (int j = 0; j < points; ++j) {
    if (j)
      result += ',';
    result +=
        R"({"tMs":)" + std::to_string(start + j * dt) + R"(,"x":0,"y":0})";
  }
  return result + "]}";
}
void budgets() {
  reject(chart(polyline(0, 65)));
  reject(chart(polyline(0, 8, 49)));
  std::string paths;
  for (int i = 0; i < 3125; ++i) {
    if (i)
      paths += ',';
    paths += polyline(i * 4000, 64);
  }
  CHECK(load(chart(paths))->size() == 3125);
  paths.replace(0, polyline(0, 64).size(), polyline(0, 63));
  reject(chart(paths + "," + path(13000000, 13000300)));
  paths.clear();
  for (int i = 0; i < 10000; ++i) {
    if (i)
      paths += ',';
    paths += path(i * 500, i * 500 + 300);
  }
  CHECK(load(chart(paths))->size() == 10000);
  reject(chart(paths + "," + path(5000000, 5000300)));
}
void parser() {
  budgets();
  auto text = chart(path(2000, 2400) + "," + path());
  auto data = load(text);
  auto &c = static_cast<const arc::Chart &>(*data);
  CHECK(c.hash() == hashBytes(text) && c.size() == 2 &&
        c.endTime() == 2450 * ms + 1);
  CHECK(c.paths[0].id == 2 && c.paths[1].id == 1);
  CHECK(c.paths[0].at(1100 * ms).x == 3000);
  arc::Path half{1, {{0, {0, 1}}, {300 * ms, {1, 0}}}};
  CHECK(half.at(150 * ms).x == 1 && half.at(150 * ms).y == 1);
  CHECK(half.at(150 * ms - 1).x == 0 && half.at(150 * ms + 1).y == 0);
  for (auto s : {"", "{}", "null", "[]", R"({"format":"hrk-arc-1","arcs":[]})"})
    reject(s);
  for (auto s :
       {path(0, 299), path(1, 1), path(1, 301, 10001), path(0, 300, 0, -1),
        path(0, 50000050), path(86399000, 86399950),
        path() + "," + path(1100, 1500, 3600),
        path() + "," + path(1000, 1400, 5000) + "," + path(1450, 1800)})
    reject(chart(s));
  for (auto x : {"1.0", "1e3", "-1", "01", "0,\"x\":2", "0,\"bad\":1", "null",
                 "99999999999999999999"}) {
    auto s = chart(path());
    s.replace(s.find("2000"), 4, x);
    reject(s);
  }
  auto s = chart(path());
  s[2] = static_cast<char>(0xff);
  reject(s);
  CHECK(load(chart(path() + "," + path(1100, 1500, 3601)))->size() == 2);
  CHECK(load(chart(path(0, 50000049)))->size() == 1);
  CHECK(load(chart(path(86399000, 86399949)))->endTime() == 86399999 * ms + 1);
  s = chart(path());
  s.resize(8 * 1024 * 1024, ' ');
  CHECK(load(s)->size() == 1);
  reject(s + " ");
}
struct Run : IJudgmentSink {
  std::shared_ptr<const IRuntimeChart> data;
  std::unique_ptr<IGameRules> rules = game.createRules();
  std::vector<JudgmentResult> out;
  explicit Run(std::string s = chart(path())) : data(load(s)) {
    rules->reset(*data);
  }
  void emit(const JudgmentResult &j) override { out.push_back(j); }
  void send(TimeNs t, Phase phase, float x, uint32_t id = 0, float y = .5f) {
    rules->input({id, phase, {x, y}, t}, *this);
  }
  void advance(TimeNs t) { rules->advance(t, *this); }
  std::string reason(size_t i = 0) { return rules->feedback()->page(i, true); }
  void start() { send(second, Phase::Down, .2f); }
};
void timing() {
  constexpr auto t = 1100 * ms;
  for (int offset : {-1, 0, 1}) {
    Run r;
    r.start();
    r.send(t + offset, Phase::Move, .22f);
    r.advance(t + 1);
    CHECK(r.out.size() == (offset > 0 ? 1u : 0u));
  }
  Run lost;
  lost.start();
  lost.send(t, Phase::Move, .3f);
  lost.send(t, Phase::Move, .2199f);
  lost.advance(2 * second);
  CHECK(lost.reason() == "TrackingLost" && lost.out.size() == 1);
  CHECK((lost.out[0] == JudgmentResult{1, 2, t, t + 1, 1}));
  Run timeout;
  timeout.send(second, Phase::Move, .2f);
  timeout.advance(1050 * ms);
  CHECK(timeout.out.empty());
  timeout.advance(1050 * ms + 1);
  CHECK(timeout.reason() == "StartTimeout");
  for (auto end : {1350 * ms, 1450 * ms, 1450 * ms + 1, 1350 * ms - 1}) {
    Run r;
    r.send(950 * ms, Phase::Down, .2f, 1);
    for (auto e : game.createInput()->autoPlay(*r.data))
      if (e.phase == Phase::Move && e.songTime < end)
        r.send(e.songTime, e.phase, e.position.x, e.pointerId);
    r.send(end, Phase::Up, .6f, 1);
    CHECK(r.reason() == (end < 1350 * ms   ? "EarlyUp"
                         : end > 1450 * ms ? "EndTimeout"
                                           : "Hit"));
  }
  Run reuse(chart(path(1000, 1400, 6000) + "," + path(1600, 1900, 6000)));
  reuse.send(second, Phase::Down, .6f);
  reuse.send(1400 * ms, Phase::Up, .6f, 0, .5801f);
  reuse.send(1600 * ms, Phase::Down, .6f);
  reuse.send(1900 * ms, Phase::Up, .6f, 0, .58f);
  CHECK(reuse.reason() == "OffTarget" && reuse.reason(1) == "Hit");
  Run fifo;
  fifo.start();
  fifo.send(t, Phase::Move, .1f);
  fifo.send(t, Phase::Move, .3f);
  fifo.advance(t + 1);
  CHECK(fifo.out.empty());
  Run stationary(chart(path(1000, 1400, 6000)));
  stationary.send(1050 * ms, Phase::Down, .6f);
  stationary.send(t, Phase::Down, .1f);
  stationary.send(t, Phase::Up, .6f, 9);
  stationary.send(1400 * ms, Phase::Up, .6f);
  CHECK(stationary.reason() == "Hit");
}
void crossing(const std::string &text) {
  Run r(text);
  r.start();
  r.send(second, Phase::Down, .6f, 1);
  r.send(1050 * ms, Phase::Cancel, .2f);
  for (auto e : game.createInput()->autoPlay(*r.data))
    if (e.pointerId == 2 && e.phase != Phase::Down) {
      e.pointerId = 1;
      r.send(e.songTime, e.phase, e.position.x, e.pointerId);
    }
  CHECK(r.reason() == "Cancel" && r.reason(1) == "Hit" && r.out[1].entity == 2);
  Run both(text);
  both.start();
  both.send(second, Phase::Down, .6f, 1);
  both.rules->interrupt(1050 * ms, both);
  CHECK(both.out.size() == 2 && both.out[0].entity == 1 &&
        both.out[1].entity == 2 && !both.rules->hasContinuousState());
  Run swap(text);
  for (auto e : game.createInput()->autoPlay(*swap.data)) {
    if (e.songTime > 1200 * ms)
      e.pointerId = 3 - e.pointerId;
    swap.rules->input(e, swap);
  }
  CHECK(swap.reason() == "TrackingLost" && swap.reason(1) == "TrackingLost" &&
        swap.out[0].targetTime == 1250 * ms);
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
  CHECK(s.load(load(chart(path())), pcm, RuntimeMode::Play) == Error::Ok);
  CHECK(s.start(0) == Error::Ok);
  for (size_t i = 1; i < maxEvents; ++i) {
    CHECK(s.push({1, Phase::Move, {.2f, .5f}, 0}) == Error::Ok);
    if (i % 1000 == 0)
      CHECK(s.update() == Error::Ok);
  }
  CHECK(s.push({1, Phase::Down, {.2f, .5f}, second}) == Error::Ok);
  CHECK(s.push({1, Phase::Up, {.2f, .5f}, second}) == Error::Ok);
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
void geometry(const std::string &text) {
  NullRenderBackend screen;
  auto renderer = game.createRenderer();
  auto c = load(text);
  struct Guide : NullRenderBackend {
    float line = 0, outer = 0;
    void sprite(const SpriteDrawCommand &cmd) override {
      if (cmd.size.x == .064f && cmd.position.x < .2f)
        line = cmd.position.x;
      if (cmd.size.x == .006f && cmd.position.x < .2f)
        outer = cmd.position.x;
    }
  } guide;
  renderer->render(*c, 200 * ms, guide);
  const auto line = guide.line, outer = guide.outer;
  renderer->render(*c, 900 * ms, guide);
  CHECK(line > 0 && guide.line == line && guide.outer > outer &&
        guide.outer < .2f);
  renderer->render(*c, 1200 * ms, screen);
  CHECK(screen.count == 12 && screen.rangeCount == 2);
  CHECK(screen.ranges[0].id == 1 && screen.ranges[1].id == 2);
  CHECK(screen.ranges[0].start == 1200 * ms &&
        screen.ranges[0].end == 1400 * ms);
  auto center = [&](int a, int b, float x, float y, float d) {
    auto l = screen.vertices[a], r = screen.vertices[b];
    CHECK(std::abs((l.x + r.x) * .5f - x) * screen.width <= 1);
    CHECK(std::abs((l.y + r.y) * .5f - y) * screen.height <= 1);
    CHECK(std::abs(l.depth - d) < 1e-6f && r.depth == l.depth);
  };
  center(0, 1, .4f, .5f, 0);
  center(6, 7, .4f, .5f, 0);
  for (int x : {0, 5000, 10000})
    for (int y : {0, 5000, 10000}) {
      auto raw = chart(path(0, 4000, x, y));
      auto tail = raw.find("6000");
      raw.replace(tail, 4, std::to_string(x));
      raw.replace(raw.rfind("5000"), 4, std::to_string(y));
      auto stationary = load(raw);
      for (auto w : {320u, 3840u}) {
        screen.width = w;
        screen.height = 2160;
        renderer->render(*stationary, second, screen);
        CHECK(screen.rangeCount == 1 && screen.ranges[0].start == second &&
              screen.ranges[0].end == 3 * second);
        center(0, 1, x / 10000.f, y / 10000.f, 0);
        center(2, 5, .25f + x / 20000.f, .25f + y / 20000.f, 1);
      }
    }
  renderer->render(*c, 2 * second, screen);
  CHECK(!screen.count && !screen.rangeCount);
  CHECK(!screen.triangles(screen.vertices.data(), 1026) &&
        !screen.triangles(screen.vertices.data(), 4));
  screen.vertices[1].depth = 2;
  CHECK(!screen.triangles(screen.vertices.data(), 3));
  FakeAudioBackend audio;
  GameplaySession s(game, audio);
  Pcm pcm;
  pcm.samples.resize(4 * 48000);
  CHECK(s.load(c, pcm, RuntimeMode::AutoPlay) == Error::Ok &&
        s.start(0) == Error::Ok);
  audio.advance(1200 * ms);
  CHECK(s.update() == Error::Ok);
  auto events = s.replay().events;
  struct Reject : NullRenderBackend {
    bool triangles(const Vertex *, size_t) override { return false; }
  } rejectBatch;
  CHECK(s.render(rejectBatch, 0) == Error::BackendFailure &&
        rejectBatch.count == 0);
  screen.width = 0;
  CHECK(s.render(screen, 0) == Error::BackendFailure);
  screen.width = 1080;
  CHECK(s.render(screen, 0) == Error::Ok && screen.count == 12);
  CHECK(s.replay().events == events && s.judgments().empty());
  audio.advance(200 * ms);
  CHECK(s.update() == Error::Ok && s.score().value == 200);
  CHECK(s.render(screen, 0) == Error::Ok && screen.count == 0);
  CHECK(s.seek(1200 * ms, 2 * second) == Error::Ok &&
        s.render(screen, 0) == Error::Ok && screen.count == 12);
}
void sessionTests(const std::string &text) {
  FakeAudioBackend audio;
  Composition app(audio);
  CHECK(app.descriptor().id == 1);
  CHECK(app.selectGame("arc", true) == Error::InvalidState);
  CHECK(app.selectGame("arc") == Error::Ok && app.descriptor().id == 3);
  auto &s = app.session();
  auto data = load(text);
  Pcm pcm;
  pcm.samples.resize(2 * 48000);
  CHECK(s.load(data, pcm, RuntimeMode::Play) == Error::InvalidArgument);
  pcm.samples.resize(4 * 48000);
  auto start = [&](RuntimeMode mode, const Replay *replay = nullptr) {
    CHECK(s.load(data, pcm, mode, replay) == Error::Ok);
    CHECK(s.start(0) == Error::Ok);
  };
  auto frame = [&](TimeNs delta) {
    audio.advance(delta);
    CHECK(s.update() == Error::Ok);
  };
  start(RuntimeMode::AutoPlay);
  CHECK(app.selectGame("mania") == Error::InvalidState);
  frame(2 * second);
  CHECK(s.score().value == 200 && s.judgments().size() == 2);
  auto autoReplay = s.replay();
  CHECK(autoReplay.events.size() == 16);
  auto expected = s.judgments();
  auto matrix = [&](const Replay &source, const std::string &reason) {
    auto bytes = serializeReplay(source);
    auto replay = deserializeReplay(bytes);
    CHECK(serializeReplay(replay) == bytes);
    for (int hz : {30, 60, 90, 120})
      for (int run = 0; run < 100; ++run) {
        start(RuntimeMode::Replay, &replay);
        for (int i = 0; i <= 2 * hz && s.state() == SessionState::Playing; ++i)
          frame(second / hz);
        CHECK(s.state() == SessionState::Finished && s.judgments() == expected);
        CHECK(s.feedbackPage(0) == reason && s.feedbackPage(1) == reason);
        CHECK(s.score().value == (reason == "Hit" ? 200u : 0u));
      }
  };
  matrix(autoReplay, "Hit");
  for (auto mode : {RuntimeMode::AutoPlay, RuntimeMode::Replay}) {
    start(mode, mode == RuntimeMode::Replay ? &autoReplay : nullptr);
    frame(1300 * ms);
    CHECK(s.pause() == Error::Ok);
    CHECK(s.seek(1100 * ms + 1, 1300 * ms) == Error::Ok);
    CHECK(s.resume(1400 * ms) == Error::Ok);
    frame(second);
    CHECK(s.judgments() == expected);
  }
  start(RuntimeMode::Play);
  CHECK(s.push({1, Phase::Down, {.2f, .5f}, second}) == Error::Ok);
  frame(second);
  s.stop();
  CHECK(s.judgments().empty());
  start(RuntimeMode::Play);
  for (auto e : autoReplay.events)
    if (e.songTime <= 1200 * ms)
      CHECK(s.push({e.pointerId, e.phase, e.position, e.songTime}) ==
            Error::Ok);
  frame(1200 * ms);
  CHECK(s.pause() == Error::Ok);
  CHECK(s.replay().interruptions.size() == 1 && s.score().miss == 2);
  CHECK(s.seek(1100 * ms, 1300 * ms) == Error::Ok);
  CHECK(s.replay().events.size() == 4 && s.replay().interruptions.size() == 1);
  CHECK(s.replay().interruptions.front().time == 1100 * ms);
  expected = s.judgments();
  auto cut = s.replay();
  s.stop();
  matrix(cut, "Interrupted");
  auto invalid = [&](Replay r, Error error) {
    CHECK(s.load(data, pcm, RuntimeMode::Replay, &r) == error);
  };
  cut.interruptions.push_back({1100 * ms, 4});
  invalid(cut, Error::ReplayInvalid);
  cut.interruptions.push_back({1100 * ms, 4});
  invalid(cut, Error::ReplayInvalid);
  autoReplay.header.chartHash++;
  invalid(autoReplay, Error::ReplayChartMismatch);
  autoReplay.header.gameId = 2;
  invalid(autoReplay, Error::ReplayIncompatible);
}
} // namespace
int main() {
  try {
    std::ifstream in("tests/data/charts/arc_cross.json", std::ios::binary);
    CHECK(in.good());
    std::string text(std::istreambuf_iterator<char>{in}, {});
    parser();
    timing();
    crossing(text);
    geometry(text);
    capacity(false);
    capacity(true);
    sessionTests(text);
    std::cout << "Arc host checks passed, 800 replay runs\n";
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
