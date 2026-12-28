#include "../tools/input-trace/sha256.h"
#include "../tools/input-trace/trace.h"
#include "app/composition.h"
#include "platform/headless/scripted_audio.h"
#include <iostream>
#include <tuple>

using namespace hrk;
using Audio = testing::ScriptedAudio;
struct Clock final : MonotonicClock {
  TimeNs host = second;
  TimeNs now() const override { return host; }
};
static void check(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

static auto run(const std::string& policy, const std::string& path) {
  Clock clock;
  Audio audio(clock.host);
  Composition app(audio, &clock);
  auto& s = app.session();
  auto& trace = app.inputTrace();
  const auto chart = tracecli::readFile("tests/data/charts/simple_sequence.json");
  const auto wav = tracecli::readFile("tests/data/audio/short_test.wav");
  if (!policy.empty()) {
    TraceHeader h;
    h.policyVersion = policy;
    h.runId = h.deviceModel = h.osVersion = h.sourceRevision = h.specRevision = "test";
    h.origin = "synthetic";
#ifdef NDEBUG
    h.buildMode = "Release";
#else
    h.buildMode = "Debug";
#endif
    h.chartSha256 = sha256(chart);
    h.audioSha256 = sha256(wav);
    check(app.beginCapture(h) == CaptureError::Ok, "begin capture");
  }
  check(app.load(chart, {wav.begin(),wav.end()}, RuntimeMode::Play, {}) == Error::Ok, "load");
  check(s.start(clock.host) == Error::Ok, "start");
  auto frame = [&](TimeNs pos, Error expected = Error::Ok) {
    clock.host = second + pos;
    audio.frame(clock.host, pos, Audio::Sample{clock.host,pos});
    check(s.update() == expected, "update");
  };
  frame(400*ms);
  for (float x : {0.25f,0.75f})
    check(s.push({7,InputPhase::Down,{x,0.5f},second+500*ms}) == Error::Ok, "push");
  frame(500*ms);
  check(s.replay().events.empty(), "not yet due");
  frame(540*ms);
  check(s.replay().events.size() == 2 && s.score().perfect == 1, "due at 40ms");
  check(s.push({7,InputPhase::Down,{},second+499*ms}) == Error::Ok, "late");
  frame(600*ms, Error::LateInput);
  check(s.pause() == Error::Ok && s.resume(clock.host) == Error::Ok, "resume");
  frame(700*ms);
  clock.host = second + audio.duration() + 40*ms;
  audio.frame(clock.host, audio.duration(), Audio::Sample{clock.host,audio.duration()+40*ms});
  check(s.update() == Error::Ok, "EOF grace");
  check(s.state() == SessionState::Finished && s.faultCause() == FaultCause::None, "end");
  if (!policy.empty()) {
    trace.failedFrame();
    check(app.endCapture() == CaptureError::Ok && trace.summary().complete, "end capture");
    const auto bytes = trace.allocatedBytes() + traceAssociationBudget;
    check(bytes <= InputTrace::memoryBudget && sizeof(TraceSlot) <= 256, "budget");
    std::cout << policy << " slot=" << sizeof(TraceSlot) << " budgeted=" << bytes << '\n';
    check(app.exportCapture(path) == CaptureError::Ok, "export");
  }
  const auto score = s.score();
  return std::make_tuple(audio.calls(), serializeReplay(s.replay()), s.judgments(),
                         score.value, score.perfect, score.miss, s.diagnostics().rejectedInputs);
}

int main(int argc, char** argv) {
  if (argc != 3) return 2;
  try {
    const auto baseline = run("", "");
    check(run("v0.1.2-runtime",argv[1]) == baseline, "runtime isolation");
    check(run("v0.1.3-timing",argv[2]) == baseline, "timing isolation");
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
