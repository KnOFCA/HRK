#include "../tools/input-trace/trace.h"
#include "games/reference/reference.h"
#include "games/mania/mania.h"
#include "games/arc/arc.h"
#include "games/gesture/gesture.h"
#include "kernel/audio/audio.h"
#include "kernel/gameplay/session.h"
#include "platform/headless/headless.h"
#include <iostream>

int main(int argc, char **argv) {
  using namespace hrk;
  using namespace tracecli;
  const bool hand=argc==6 && std::string(argv[5])=="gesture";
  const bool spatial=hand || (argc==6 && std::string(argv[5])=="arc");
  const bool multi = spatial || (argc == 6 && std::string(argv[5]) == "mania");
  if (argc != 5 && !multi)
    return 2;
  try {
    reference::ReferenceGame original;
    mania::ManiaGame alternate;
    gesture::GestureGame mixed;
  arc::ArcGame continuous;
    IGameModule &game = hand ? static_cast<IGameModule&>(mixed) : spatial ? static_cast<IGameModule&>(continuous) : multi ? static_cast<IGameModule &>(alternate) : original;
    auto chart = game.createChartLoader()->load(readFile(argv[1]));
    const auto wav = readFile(argv[2]), bytes = readFile(argv[3]);
    const auto pcm = decodeWav({wav.begin(), wav.end()});
    const auto replay = deserializeReplay({bytes.begin(), bytes.end()});
    const auto expected = Parser(readFile(argv[4])).parse();
    FakeAudioBackend audio;
    GameplaySession session(game, audio);
    const auto limit = multi ? intValue(expected.at("watermark")) : pcm.duration();
    require(validTime(limit) && limit <= pcm.duration(), Error::InvalidArgument);
    for (int hz : {30, 60, 90, 120}) {
      for (int n = 0; n < 100; ++n) {
        require(session.load(chart, pcm, RuntimeMode::Replay, &replay) ==
                    Error::Ok,
                Error::ReplayInvalid);
        require(session.start(0) == Error::Ok, Error::InvalidState);
        TimeNs elapsed = 0;
        for (TimeNs frame = 1; session.state() == SessionState::Playing;
             ++frame) {
          const auto next = frame * second / hz;
          const auto t = next > limit ? limit : next;
          require(elapsed <= pcm.duration(), Error::InvalidState);
          audio.advance(t - elapsed);
          elapsed = t;
          require(session.update() == Error::Ok, Error::InvalidState);
          if (t == limit) break;
        }
        require(session.committedTime() == limit, Error::InvalidState);
        if (multi)
          require(session.committedRecords() == uintValue(expected.at("committedRecords")),
                  Error::ReplayIncompatible);
        if (limit < pcm.duration()) session.stop();
        const auto score = session.score();
        auto match = [](const Json &obj, const char *key, auto value) {
          require(obj.at(key).value == std::to_string(value),
                  Error::ReplayIncompatible);
        };
        match(expected, "score", score.value);
        match(expected, "perfect", score.perfect);
        match(expected, "miss", score.miss);
        const auto &judgments = expected.at("judgments").array;
        require(judgments.size() == session.judgments().size(),
                Error::ReplayIncompatible);
        if(spatial)require(expected.at("reasons").array.size()==judgments.size(),Error::ReplayIncompatible);
        for (size_t i = 0; i < judgments.size(); ++i) {
          if(spatial)require(expected.at("reasons").array[i].value==session.feedbackPage(i),Error::ReplayIncompatible);
          const auto &j = session.judgments()[i];
          match(judgments[i], "id", j.entity);
          match(judgments[i], "type", j.type);
          match(judgments[i], "targetTime", j.targetTime);
          match(judgments[i], "inputTime", j.inputTime);
          match(judgments[i], "error", j.error);
        }
      }
      std::cout << hz << " Hz x 100 PASS\n";
    }
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
