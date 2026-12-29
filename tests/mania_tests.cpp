#include "app/composition.h"
#include "games/mania/mania.h"
#include "kernel/resource/resource.h"
#include "platform/headless/headless.h"
#include <iostream>

namespace {
using namespace hrk;
using Phase = InputPhase;
#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x))                                                                  \
      throw std::runtime_error(std::to_string(__LINE__) + " " #x);             \
  } while (false)
mania::ManiaGame game;
std::string chart(std::string notes, int lanes = 4) {
  return R"({"format":"hrk-mania-1","notes":[)" + notes + R"(],"lanes":)" +
         std::to_string(lanes) + "}";
}
std::string tap(int lane, int t = 1000) {
  return R"({"type":"tap","lane":)" + std::to_string(lane) + R"(,"startMs":)" +
         std::to_string(t) + "}";
}
std::string hold(int lane, int end = 2000) {
  return R"({"type":"hold","lane":)" + std::to_string(lane) +
         R"(,"startMs":1000,"endMs":)" + std::to_string(end) + "}";
}
auto load(const std::string &text) {
  return game.createChartLoader()->load(text);
}
void reject(const std::string &text) {
  try {
    load(text);
  } catch (const Failure &e) {
    CHECK(e.error == Error::ChartParseError);
    return;
  }
  throw std::runtime_error("unexpected chart acceptance: " +
                           text.substr(0, 100));
}
std::string sample() {
  auto data = NativeFileSystem{}.read("tests/data/charts/mania_mixed.json");
  return {data.begin(), data.end()};
}
struct Run : IJudgmentSink {
  std::shared_ptr<const IRuntimeChart> c;
  std::unique_ptr<IGameRules> rules = game.createRules();
  std::unique_ptr<IScoreSystem> scoring = game.createScoreSystem();
  std::vector<JudgmentResult> results;
  explicit Run(const std::string &text) : c(load(text)) {
    rules->reset(*c);
    scoring->reset();
  }
  void emit(const JudgmentResult &j) override {
    results.push_back(j);
    scoring->add(j);
  }
  void send(TimeNs t, float x, uint32_t id = 0, Phase phase = Phase::Down) {
    rules->input({id, phase, {x, 1}, t}, *this);
  }
  void finish() {
    rules->advance(c->endTime(), *this);
    CHECK(rules->complete() && results.size() == c->size());
  }
  void expect(size_t i, EntityId id, JudgmentId type, TimeNs target, TimeNs t) {
    JudgmentResult expected{id, type, target, t, t - target};
    CHECK(results.at(i) == expected);
  }
};
void explanations() {
  auto text = chart(hold(0));
  for (auto t : {1950 * ms - 1, 1950 * ms, 2050 * ms, 2050 * ms + 1}) {
    Run r(text);
    r.send(950 * ms, 0);
    r.send(t, 1, 0, Phase::Up);
    r.finish();
    auto page = r.rules->feedback()->page(0, true);
    CHECK(page.find("-50.000000 ms") != std::string::npos);
    CHECK(page.find(t < 1950 * ms   ? "提前释放"
                    : t > 2050 * ms ? "尾窗内无有效释放"
                                    : "释放命中") != std::string::npos);
    CHECK((page.find("放 无有效输入") != std::string::npos) == (t > 2050 * ms));
  }
  for (int kind = 0; kind < 3; ++kind) {
    Run r(text);
    r.send(1050 * ms, 0);
    r.send(1200 * ms, 0, 9, Phase::Up);
    if (kind == 2)
      r.rules->interrupt(1300 * ms, r);
    else
      r.send(1300 * ms, 0, 0, kind ? Phase::Cancel : Phase::Up);
    r.rules->interrupt(1300 * ms, r);
    r.finish();
    auto page = r.rules->feedback()->page(0, true);
    CHECK(page.find(kind == 2 ? "持有中断"
                    : kind    ? "触摸取消"
                              : "提前释放") != std::string::npos);
    CHECK((page.find("-700.000000 ms") != std::string::npos) == (kind == 0));
  }
  Run r(chart(tap(1) + "," + hold(0) + "," + tap(2)));
  r.send(950 * ms - 1, 0);
  r.send(950 * ms, .3f);
  r.send(1050 * ms + 1, .6f);
  r.finish();
  auto *view = r.rules->feedback();
  CHECK(view->page(0, true).find("PERFECT 点击命中") != std::string::npos);
  CHECK(view->page(1, true).find("MISS 未成功起按") != std::string::npos);
  CHECK(view->page(2, true).find("MISS 点击未命中") != std::string::npos);
  CHECK(view->page(2, true).find("50.000001") == std::string::npos);
}
void parsing() {
  auto s = sample();
  auto base = load(s);
  const auto &c = dynamic_cast<const mania::Chart &>(*base);
  CHECK(c.hash() == hashBytes(s) && load(s + " ")->hash() != c.hash());
  CHECK(c.lanes == 4 && c.size() == 4 && c.endTime() == 2550 * ms + 1);
  CHECK(c.notes[0].id == 3 && c.notes[0].lane == 0 &&
        c.notes[0].start == second && c.notes[0].end == 2 * second);
  CHECK(c.notes[1].id == 2 && c.notes[2].id == 4 && c.notes[3].id == 1);
  for (int n : {4, 5, 8})
    CHECK(load(chart(tap(n - 1, 0), n))->size() == 1);
  for (int n : {3, 9})
    reject(chart(tap(0), n));
  reject("");
  reject(chart(""));
  reject(chart(tap(4)));
  reject(chart(hold(0, 1199)));
  CHECK(load(chart(hold(0, 1200)))->size() == 1);
  reject(chart(hold(0) + "," + tap(0, 2100)));
  reject(chart(hold(0) + "," + tap(0, 1500)));
  CHECK(load(chart(hold(0) + "," + tap(0, 2101)))->size() == 2);
  reject(chart(tap(0, 86399950)));
  CHECK(load(chart(tap(0, 86399949)))->endTime() == maxTime - ms + 1);
  for (auto bad : {R"({})", R"({"type":"tap","lane":0,"startMs":1,"endMs":1})",
                   R"({"type":"tap","lane":0,"\u006cane":1,"startMs":1})",
                   R"({"type":"tap","lane":1,"extra":2,"startMs":1})",
                   R"({"type":"hold","lane":1,"startMs":0})",
                   R"({"type":"slide","lane":0,"startMs":1})"})
    reject(chart(bad));
  for (auto num : {"1.0", "01", "1e0", "-1", "true", "null", "\"1\"",
                   "999999999999999999999999999"})
    reject(
        chart(std::string(R"({"type":"tap","lane":0,"startMs":)") + num + "}"));
  reject("\xef\xbb\xbf" + s);
  reject(s + "\xff");
  reject(s + "{}");
  CHECK(load(chart(R"({"type":"t\u0061p","lane":0,"startMs":1})"))->size() ==
        1);
  std::string many;
  for (int i = 0; i < 100000; ++i) {
    if (i)
      many += ',';
    many += tap(0, 101 * i);
  }
  Run run(chart(many));
  CHECK(run.c->size() == 100000);
  auto events = game.createInput()->autoPlay(*run.c);
  CHECK(events.size() == 200000);
  for (auto &e : events)
    run.rules->input(e, run);
  run.finish();
  CHECK(run.scoring->score().value == 10000000);
  reject(chart(many + "," + tap(0, 10100000)));
}
void taps() {
  for (auto delta : {-50 * ms - 1, -50 * ms, 50 * ms, 50 * ms + 1}) {
    Run r(chart(tap(0)));
    r.send(second + delta, 0);
    r.finish();
    bool hit = std::abs(delta) <= 50 * ms;
    r.expect(0, 1, hit ? 1 : 2, second, hit ? second + delta : 1050 * ms + 1);
  }
  for (float x :
       {0.f, std::nextafter(.25f, 0.f), .25f, std::nextafter(.25f, 1.f), 1.f}) {
    Run r(chart(tap(x < .25f ? 0 : x == 1 ? 3 : 1)));
    r.send(second, x);
    r.send(second, x);
    r.finish();
    r.expect(0, 1, 1, second, second);
  }
  Run fifth(chart(tap(2), 5));
  fifth.send(second, .6f);
  CHECK(fifth.results.empty());
  fifth.send(second, std::nextafter(.6f, 0.f));
  fifth.finish();
  fifth.expect(0, 1, 1, second, second);
  Run r(chart(tap(2) + "," + tap(0) + "," + tap(3, 1200) + "," + tap(1, 1200)));
  r.send(second, .5f, 1);
  r.send(second, 0, 2);
  r.finish();
  r.expect(0, 1, 1, second, second);
  r.expect(1, 2, 1, second, second);
  r.expect(2, 4, 2, 1200 * ms, 1250 * ms + 1);
  r.expect(3, 3, 2, 1200 * ms, 1250 * ms + 1);
  auto s = r.scoring->score();
  CHECK(s.value == 200 && s.perfect == 2 && s.miss == 2);
}
void holds() {
  for (auto delta : {-50 * ms - 1, -50 * ms, 50 * ms, 50 * ms + 1}) {
    Run r(chart(hold(0)));
    r.send(second, 0);
    CHECK(r.results.empty());
    r.send(2 * second + delta, 1, 0, Phase::Up);
    r.finish();
    r.expect(0, 1, std::abs(delta) <= 50 * ms ? 1 : 2, 2 * second,
             2 * second + delta);
  }
  Run missed(chart(hold(1)));
  missed.finish();
  missed.expect(0, 1, 2, second, 1050 * ms + 1);
  Run r(chart(hold(0) + "," + hold(3) + "," + tap(2, 2000)));
  r.send(second, 0, 1);
  r.send(second, 1, 1);
  r.send(second, 0, 2);
  r.send(second, 1, 2);
  r.send(1500 * ms, 1, 1, Phase::Move);
  r.send(1500 * ms, 0, 2, Phase::Move);
  r.send(1600 * ms, 1, 3, Phase::Cancel);
  r.send(1700 * ms, 0, 3, Phase::Up);
  r.send(2 * second, .5f, 1);
  CHECK(r.results.empty());
  r.send(2 * second, 0, 2, Phase::Cancel);
  r.send(2 * second, .5f, 2);
  r.send(2 * second, 1, 1, Phase::Up);
  r.finish();
  r.expect(0, 2, 2, 2 * second, 2 * second);
  r.expect(1, 3, 1, 2 * second, 2 * second);
  r.expect(2, 1, 1, 2 * second, 2 * second);
  Run timeout(chart(hold(0)));
  timeout.send(second, 0);
  timeout.send(2 * second, 0, 1, Phase::Up);
  timeout.finish();
  timeout.expect(0, 1, 2, 2 * second, 2050 * ms + 1);
}
void rejectedRelease() {
  FakeAudioBackend audio;
  Composition app(audio);
  CHECK(app.selectGame("mania") == Error::Ok);
  auto wav = NativeFileSystem{}.read("tests/data/audio/short_test.wav");
  auto text = chart(hold(0) + "," + tap(2, 1500));
  CHECK(app.load(text, wav, RuntimeMode::Play, {}) == Error::Ok);
  CHECK(app.load("{}", wav, RuntimeMode::Play, {}) == Error::ChartParseError);
  CHECK(app.session().start(0) == Error::InvalidState);
  CHECK(app.load(text, wav, RuntimeMode::Play, {}) == Error::Ok);
  auto &s = app.session();
  CHECK(s.start(0) == Error::Ok);
  CHECK(s.push({7, Phase::Down, {0, 0}, second}) == Error::Ok);
  audio.advance(1200 * ms);
  CHECK(s.update() == Error::Ok);
  CHECK(s.push({7, Phase::Up, {0, 0}, 1100 * ms}) == Error::Ok);
  CHECK(s.push({7, Phase::Down, {.5f, 0}, 1500 * ms}) == Error::Ok);
  audio.advance(300 * ms);
  CHECK(s.update() == Error::LateInput);
  CHECK(s.judgments().empty() && s.replay().events.size() == 2);
  CHECK(s.push({7, Phase::Up, {1, 0}, 2 * second}) == Error::Ok);
  audio.advance(500 * ms);
  CHECK(s.update() == Error::Ok);
  const std::vector<JudgmentResult> expected = {
      {2, 2, 1500 * ms, 1550 * ms + 1, 50 * ms + 1},
      {1, 1, 2 * second, 2 * second, 0}};
  CHECK(s.judgments() == expected);
}
void composition() {
  FakeAudioBackend audio;
  Composition app(audio);
  CHECK(app.descriptor().id == 1 && app.descriptor().replayVersion == 1);
  CHECK(app.selectGame("invalid") == Error::InvalidArgument);
  CHECK(app.selectGame("mania", true) == Error::InvalidState);
  TraceHeader h;
  h.runId = h.sourceRevision = h.specRevision = h.deviceModel = h.osVersion =
      "test";
  h.buildMode = "Debug";
  h.origin = "synthetic";
  h.chartSha256 = h.audioSha256 = std::string(64, '0');
  CHECK(app.beginCapture(h) == CaptureError::Ok);
  CHECK(app.selectGame("mania") == Error::InvalidState);
  CHECK(app.endCapture() == CaptureError::Ok);
  auto wav = NativeFileSystem{}.read("tests/data/audio/short_test.wav");
  CHECK(app.load(sample(), wav, RuntimeMode::Play, {}) ==
        Error::ChartParseError);
  CHECK(app.selectGame("mania") == Error::Ok);
  CHECK(app.descriptor().id == 2 && app.descriptor().ruleVersion == 1 &&
        app.descriptor().replayVersion == 2);
  CHECK(app.load(chart(tap(0, 8000)), wav, RuntimeMode::Play, {}) ==
        Error::InvalidArgument);
  CHECK(app.load(sample(), wav, RuntimeMode::Replay,
                 NativeFileSystem{}.read("tests/data/replay/mixed.replay")) ==
        Error::ReplayIncompatible);
  CHECK(app.load(sample(), wav, RuntimeMode::AutoPlay, {}) == Error::Ok);
  auto &session = app.session();
  CHECK(app.selectGame("reference") == Error::InvalidState);
  auto &e = session.replay().events;
  CHECK(e.size() == 8 && e[0].pointerId == 1 && e[1].pointerId == 3);
  CHECK(e[0].position.x == .125f && e[0].position.y == .5f);
  CHECK(e[2].phase == Phase::Down && e[3].phase == Phase::Up &&
        e[2].songTime == e[3].songTime);
  CHECK(session.start(0) == Error::Ok);
  CHECK(app.selectGame("reference") == Error::InvalidState);
  CHECK(session.pause() == Error::Ok);
  CHECK(app.selectGame("reference") == Error::InvalidState);
  CHECK(session.resume(0) == Error::Ok);
  audio.advance(8 * second);
  CHECK(session.update() == Error::Ok);
  CHECK(session.score().value == 400 && session.score().perfect == 4 &&
        session.score().miss == 0);
  CHECK(session.judgments().size() == 4);
  const EntityId ids[] = {4, 3, 2, 1};
  for (size_t i = 0; i < 4; ++i)
    CHECK(session.judgments()[i].entity == ids[i] &&
          session.judgments()[i].error == 0);
  CHECK(app.selectGame("reference") == Error::Ok &&
        app.session().judgments().empty());
}
} // namespace
int main() {
  try {
    explanations();
    parsing();
    composition();
    std::cout << "TEST-002 OK\n";
    taps();
    std::cout << "TEST-003 OK\n";
    holds();
    rejectedRelease();
    std::cout << "TEST-004 OK\n";
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}