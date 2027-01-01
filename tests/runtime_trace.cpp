#include "../tools/input-trace/sha256.h"
#include "../tools/input-trace/trace.h"
#include "app/composition.h"
#include "app/runtime_control.h"
#include "platform/headless/scripted_audio.h"
#include <iostream>
using namespace hrk;
using Audio = testing::ScriptedAudio;
using Stage = Audio::Stage;
using Op = TraceOperation;
struct Clock final : MonotonicClock {
  TimeNs host = second;
  TimeNs now() const override { return host; }
};
#define check(x)                                                               \
  do {                                                                         \
    if (!(x))                                                                  \
      throw std::runtime_error(#x);                                            \
  } while (false)
int main(int argc, char **argv) {
  if (argc != 2)
    return 2;
  try {
    auto chart = tracecli::readFile("tests/data/charts/simple_sequence.json");
    auto wav = tracecli::readFile("tests/data/audio/short_test.wav");
    auto replay = tracecli::readFile("tests/data/replay/mixed.replay");
    for (auto mode :
         {RuntimeMode::Play, RuntimeMode::Replay, RuntimeMode::AutoPlay}) {
      Clock clock;
      Audio audio(clock.host);
      Composition app(audio, &clock);
      auto &s = app.session();
      auto &trace = app.inputTrace();
      TracedPlatformQueue queue;
      queue.setTrace(&trace);
      TraceHeader h;
      h.runId = modeName(mode);
      h.sourceRevision = h.specRevision = h.deviceModel = h.osVersion = "test";
      h.origin = "synthetic";
#ifdef NDEBUG
      h.buildMode = "Release";
#else
      h.buildMode = "Debug";
#endif
      h.chartSha256 = sha256(chart);
      h.audioSha256 = sha256(wav);
      check(app.beginCapture(h) == CaptureError::Ok);
      auto load = [&](Error expected = Error::Ok) {
        InputTrace::Scope scope(&trace, Op::Load, clock.host);
        s.stop();
        queue.clear();
        auto result = app.load(chart, {wav.begin(), wav.end()}, mode,
                               {replay.begin(), replay.end()});
        s.finishTrace(scope, result);
        check(result == expected);
        if (result == Error::Ok)
          check(!s.pauseFailed() && s.faultCause() == FaultCause::None);
      };
      auto command = [&](Op op, Error expected = Error::Ok) {
        auto result = runControl(s, queue, op, clock.host, 0, [&] {
          return op == Op::Request120Hz ? Error::BackendFailure : Error::Ok;
        });
        check(result == expected);
      };
      auto status = [&](FaultCause cause, bool failed) {
        s.time();
        check(s.state() == SessionState::Finished && s.faultCause() == cause &&
              s.pauseFailed() == failed);
      };
      load();
      auto duration = audio.duration();
      auto frame = [&](TimeNs pos, Error expected, bool sample = false) {
        clock.host += pos == duration ? 20 * ms : 100 * ms;
        audio.frame(
            clock.host, pos,
            sample ? std::optional<Audio::Sample>{{clock.host, pos + 40 * ms}}
                   : std::nullopt);
        check(s.update(&queue) == expected);
      };
      if (mode == RuntimeMode::Play) {
        for (auto op : {Op::SurfaceCreate, Op::SurfaceResize}) {
          InputTrace::Scope scope(&trace, op, clock.host);
          trace.platformResult(Error::Ok);
          s.finishTrace(scope, Error::Ok);
        }
        command(Op::Start);
        {
          InputTrace::Writer writer(trace);
          check(queue.submit({3, InputPhase::Down, {}, clock.host}, clock.host, trace.batch(), 0, true));
        }
        command(Op::Measure);
        command(Op::Request120Hz, Error::BackendFailure);
        command(Op::UnknownCommand, Error::InvalidArgument);
        {
          InputEnvelope event;
          check(queue.poll(event));
          InputTrace::Transfer transfer(&trace);
          trace.platformPoll(event);
          check(s.pushTraced(event) == Error::Ok);
        }
        frame(100 * ms, Error::Ok);
        check(s.replay().events.size() == 1);
        command(Op::Stop);
        load();
        for (auto op : {Op::Pause, Op::Background, Op::SurfaceDestroy,
                        Op::AudioInterrupt, Op::AudioError}) {
          command(Op::Start);
          command(op);
          command(Op::Background);
          command(Op::Resume);
          check(s.push({1, InputPhase::Down, {}, clock.host}) == Error::Ok);
          command(Op::Measure);
          command(Op::Request120Hz, Error::BackendFailure);
          command(Op::UnknownCommand, Error::InvalidArgument);
          audio.failNext(Stage::Pause);
          command(op, Error::BackendFailure);
          status(FaultCause::Pause, true);
          command(Op::Background);
          audio.failNext(Stage::Create);
          load(Error::BackendFailure);
          check(s.faultCause() == FaultCause::Pause && s.pauseFailed());
          load();
        }
        for (auto stage : {Stage::Create, Stage::Restart}) {
          command(Op::Start);
          command(Op::Seek);
          audio.failNext(stage);
          command(Op::Seek, Error::BackendFailure);
          status(FaultCause::Seek, false);
          load();
        }
        for (auto op : {Op::Start, Op::Resume}) {
          if (op == Op::Resume) {
            command(Op::Start);
            command(Op::Pause);
          }
          for (bool safe : {true, false}) {
            audio.retrySafe = safe;
            audio.failNext(op == Op::Start ? Stage::Start : Stage::Resume);
            command(op, Error::BackendFailure);
          }
          status(op == Op::Start ? FaultCause::Start : FaultCause::Resume,
                 false);
          load();
        }
        command(Op::Start);
        frame(100 * ms, Error::Ok);
        for (int i = 0; i < 4; ++i)
          frame(100 * ms, Error::Ok);
        {
          InputTrace::Writer writer(trace);
          check(queue.submit({2, InputPhase::Down, {}, clock.host}, clock.host,
                             0, 0, true));
        }
        frame(100 * ms, Error::BackendFailure);
        status(FaultCause::ClockStall, false);
        load();
        for (bool timeout : {false, true})
          for (bool fail : {false, true}) {
            command(Op::Start);
            check(s.push({1, InputPhase::Down, {}, clock.host}) == Error::Ok);
            if (timeout)
              for (int i = 0; i < 7; ++i)
                frame(duration, Error::Ok);
            if (fail)
              audio.failNext(Stage::Pause);
            frame(duration, fail || timeout ? Error::BackendFailure : Error::Ok,
                  !timeout);
            status(timeout ? FaultCause::EofTimeout
                   : fail  ? FaultCause::EofPause
                           : FaultCause::None,
                   fail);
            check(s.time() == duration);
            load();
          }
      }
      command(Op::Start);
      if (mode == RuntimeMode::Replay)
        check(s.push({1, InputPhase::Down, {}, clock.host}) ==
              Error::InvalidState);
      frame(duration, Error::Ok, true);
      status(FaultCause::None, false);
      check(app.endCapture() == CaptureError::Ok && trace.summary().complete);
      check(app.exportCapture(
                (std::filesystem::path(argv[1]) / (h.runId + ".jsonl"))
                    .string()) == CaptureError::Ok);
      check(app.beginCapture(h) == CaptureError::CaptureInvalidState);
      if (mode == RuntimeMode::Play) {
        auto verifyCapacity = [&](bool overflow) {
          Composition bounded(audio, &clock);
          auto &capture = bounded.inputTrace();
          check(bounded.beginCapture(h) == CaptureError::Ok);
          check(bounded.load(chart, {wav.begin(), wav.end()}, mode, {}) ==
                Error::Ok);
          auto &ready = bounded.session();
          auto left = [&] {
            return InputTrace::capacity -
                   capture.recordCount(TraceSource::Session);
          };
          while ((left() + (overflow ? 1 : 0)) % 3)
            runControl(ready, queue, Op::Request120Hz, clock.host, std::nullopt,
                       [] { return Error::Ok; });
          while (left())
            ready.time();
          check(ready.state() == SessionState::Ready);
          check(bounded.endCapture() == CaptureError::Ok);
          check(capture.summary().complete == !overflow);
          check(capture.summary().sessionDropped == (overflow ? 1u : 0u));
          check(capture.allocatedBytes() + traceAssociationBudget <= InputTrace::memoryBudget);
        };
        for (const auto* policy : {"v0.1.2-runtime", "v0.1.3-timing"}) {
          h.policyVersion = policy;
          verifyCapacity(false);
          verifyCapacity(true);
        }
      }
      std::cout << h.runId << " PASS\n";
    }
  } catch (const std::exception &e) {
    std::cerr << e.what();
    return 1;
  }
}
