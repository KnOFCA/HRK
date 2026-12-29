#include "games/mania/mania.h"
#include <algorithm>
#include <tuple>

namespace hrk::mania {
namespace {
constexpr TimeNs window = 50 * ms;
constexpr JudgmentId perfect = 1, miss = 2;
void check(bool valid) { require(valid, Error::ChartParseError); }

// Fixed-depth grammar. All permitted keys and string values are ASCII,
// including their JSON Unicode escape spellings.
class Parser {
  const std::string &text;
  size_t pos = 0;
  char peek() const { return pos < text.size() ? text[pos] : '\0'; }
  char read() {
    check(pos < text.size());
    return text[pos++];
  }
  void space() {
    while (peek() == ' ' || peek() == '\t' || peek() == '\n' || peek() == '\r')
      ++pos;
  }
  bool take(char c) {
    space();
    if (peek() != c)
      return false;
    ++pos;
    return true;
  }
  void expect(char c) { check(take(c)); }
  std::string token() {
    expect('"');
    std::string value;
    while (peek() != '"') {
      unsigned code = static_cast<unsigned char>(read());
      if (code == '\\') {
        check(read() == 'u');
        code = 0;
        for (int i = 0; i < 4; ++i) {
          char c = read();
          code *= 16;
          if (c >= '0' && c <= '9')
            code += c - '0';
          else if (c >= 'a' && c <= 'f')
            code += c - 'a' + 10;
          else if (c >= 'A' && c <= 'F')
            code += c - 'A' + 10;
          else
            check(false);
        }
      }
      check(code >= 32 && code < 128 && value.size() < 11);
      value.push_back(static_cast<char>(code));
    }
    ++pos;
    return value;
  }
  TimeNs number() {
    space();
    bool negative = peek() == '-';
    if (negative)
      ++pos;
    if (peek() == '0') {
      ++pos;
      return 0;
    }
    check(!negative && peek() >= '1' && peek() <= '9');
    TimeNs n = 0;
    while (peek() >= '0' && peek() <= '9') {
      n = n * 10 + (read() - '0');
      check(n <= maxTime / ms);
    }
    return n;
  }
  template <class F> void object(F field, unsigned required) {
    expect('{');
    unsigned seen = 0;
    do {
      auto key = token();
      expect(':');
      unsigned bit = field(key);
      check(bit && !(seen & bit));
      seen |= bit;
    } while (take(','));
    expect('}');
    check((seen & required) == required);
  }
  Note note(EntityId id) {
    Note n{id, 0, 0, -1};
    bool hold = false;
    object(
        [&](const std::string &k) {
          if (k == "type") {
            auto type = token();
            hold = type == "hold";
            check(hold || type == "tap");
            return 1;
          }
          if (k == "lane") {
            n.lane = static_cast<uint32_t>(number());
            return 2;
          }
          if (k == "startMs") {
            n.start = number() * ms;
            return 4;
          }
          if (k == "endMs") {
            n.end = number() * ms;
            return 8;
          }
          return 0;
        },
        7);
    if (hold)
      check(n.end - n.start >= 200 * ms);
    else {
      check(n.end == -1);
      n.end = n.start;
    }
    return n;
  }

public:
  explicit Parser(const std::string &s) : text(s) {}
  void parse(Chart &chart) {
    auto &notes = chart.notes;
    object(
        [&](const std::string &k) {
          if (k == "format") {
            check(token() == "hrk-mania-1");
            return 1;
          }
          if (k == "lanes") {
            chart.lanes = static_cast<uint32_t>(number());
            check(chart.lanes >= 4 && chart.lanes <= 8);
            return 2;
          }
          if (k == "notes") {
            expect('[');
            do {
              check(notes.size() < 100000);
              notes.push_back(note(notes.size() + 1));
            } while (take(','));
            expect(']');
            return 4;
          }
          return 0;
        },
        7);
    space();
    check(pos == text.size());
  }
};

class Loader final : public IChartLoader {
public:
  std::shared_ptr<const IRuntimeChart> load(const std::string &text) override {
    auto c = std::make_shared<Chart>();
    Parser(text).parse(*c);
    auto &notes = c->notes;
    std::sort(notes.begin(), notes.end(), [](const Note &a, const Note &b) {
      return std::tie(a.start, a.lane, a.id) < std::tie(b.start, b.lane, b.id);
    });
    for (size_t i = 0; i < notes.size(); ++i) {
      const auto &n = notes[i];
      check(n.lane < c->lanes);
      auto &track = c->tracks[n.lane];
      check(track.empty() || n.start - notes[track.back()].end > 2 * window);
      track.push_back(i);
      c->duration = std::max(c->duration, n.end + window + 1);
    }
    check(c->duration <= maxTime);
    c->digest = hashBytes(text);
    return c;
  }
};
struct TrackState {
  size_t cursor = 0;
  bool holding = false;
  uint32_t owner = 0;
};
class Rules final : public IGameRules {
  const Chart *chart = nullptr;
  std::array<TrackState, 8> states{};
  size_t done = 0;
  const Note *current(uint32_t lane) const {
    const auto &indices = chart->tracks[lane];
    auto i = states[lane].cursor;
    return i < indices.size() ? &chart->notes[indices[i]] : nullptr;
  }
  void finish(uint32_t lane, JudgmentId result, TimeNs time,
              IJudgmentSink &sink) {
    auto &state = states[lane];
    auto &n = *current(lane);
    auto target = state.holding ? n.end : n.start;
    state = {state.cursor + 1, false, 0};
    ++done;
    sink.emit({n.id, result, target, time, time - target});
  }

public:
  void reset(const IRuntimeChart &c) override {
    chart = dynamic_cast<const Chart *>(&c);
    require(chart != nullptr, Error::InvalidArgument);
    states = {};
    done = 0;
  }
  void advance(TimeNs time, IJudgmentSink &sink) override {
    // Ascending scan resolves equal deadlines by lane. Only one candidate per
    // lane.
    for (;;) {
      TimeNs first = time + 1;
      uint32_t lane = chart->lanes;
      for (uint32_t i = 0; i < chart->lanes; ++i) {
        auto n = current(i);
        if (!n)
          continue;
        auto due = (states[i].holding ? n->end : n->start) + window + 1;
        if (due < first) {
          lane = i;
          first = due;
        }
      }
      if (lane == chart->lanes)
        return;
      finish(lane, miss, first, sink);
    }
  }
  void input(const InputEvent &e, IJudgmentSink &sink) override {
    advance(e.songTime, sink);
    if (e.phase == InputPhase::Move)
      return;
    for (uint32_t i = 0; i < chart->lanes; ++i) {
      if (!states[i].holding || states[i].owner != e.pointerId)
        continue;
      if (e.phase == InputPhase::Up || e.phase == InputPhase::Cancel) {
        bool hit =
            e.phase == InputPhase::Up && e.songTime >= current(i)->end - window;
        finish(i, hit ? perfect : miss, e.songTime, sink);
      }
      return;
    }
    if (e.phase != InputPhase::Down)
      return;
    auto lane = std::min(chart->lanes - 1,
                         static_cast<uint32_t>(
                             static_cast<double>(e.position.x) * chart->lanes));
    auto n = current(lane);
    auto &state = states[lane];
    if (!n || state.holding || e.songTime < n->start - window)
      return;
    if (n->hold()) {
      state.holding = true;
      state.owner = e.pointerId;
    } else
      finish(lane, perfect, e.songTime, sink);
  }
  bool hasContinuousState() const override {
    for (const auto &state : states)
      if (state.holding)
        return true;
    return false;
  }
  void interrupt(TimeNs time, IJudgmentSink &sink) override {
    for (uint32_t i = 0; i < chart->lanes; ++i)
      if (states[i].holding)
        finish(i, miss, time, sink);
  }
  bool complete() const override { return chart && done == chart->size(); }
};

class Scoring final : public IScoreSystem {
  Score value;

public:
  void reset() override { value = {}; }
  void add(const JudgmentResult &j) override {
    if (j.type == perfect) {
      value.value += 100;
      ++value.perfect;
    } else if (j.type == miss)
      ++value.miss;
  }
  Score score() const override { return value; }
};

float center(uint32_t lane, uint32_t lanes) {
  return (static_cast<float>(lane) + .5f) / static_cast<float>(lanes);
}
class Input final : public IGameInput {
public:
  std::vector<InputEvent> autoPlay(const IRuntimeChart &chart) override {
    const auto &c = dynamic_cast<const Chart &>(chart);
    std::vector<InputEvent> events;
    events.reserve(2 * c.size());
    for (auto &n : c.notes) {
      Vec2 p{center(n.lane, c.lanes), .5f};
      events.push_back({n.lane + 1, InputPhase::Down, p, n.start});
      events.push_back({n.lane + 1, InputPhase::Up, p, n.end});
    }
    std::sort(events.begin(), events.end(),
              [](const InputEvent &a, const InputEvent &b) {
                return std::tie(a.songTime, a.pointerId, a.phase) <
                       std::tie(b.songTime, b.pointerId, b.phase);
              });
    return events;
  }
};

class Renderer final : public IGameRenderer {
public:
  void render(const IRuntimeChart &chart, TimeNs time,
              IRenderContext &out) override {
    const auto &c = dynamic_cast<const Chart &>(chart);
    const auto low = time - second / 2, high = time + 2 * second;
    const auto y = [time](TimeNs t) {
      return .8f - .4f * static_cast<float>(seconds(t - time));
    };
    float width = 1.f / static_cast<float>(c.lanes);
    out.clear({.03f, .05f, .09f, 1});
    for (uint32_t i = 0; i < c.lanes; ++i) {
      float x = center(i, c.lanes);
      out.sprite({{x, .5f}, {width * .97f, 1}, {.08f, .12f, .2f, 1}, 0});
      const auto &track = c.tracks[i];
      auto it = std::lower_bound(
          track.begin(), track.end(), low,
          [&](size_t index, TimeNs t) { return c.notes[index].end < t; });
      for (; it != track.end(); ++it) {
        const auto &n = c.notes[*it];
        if (n.start > high)
          break;
        if (n.hold()) {
          float top = y(std::min(high, n.end)),
                bottom = y(std::max(low, n.start));
          out.sprite({{x, (top + bottom) * .5f},
                      {width * .46f, bottom - top},
                      {.42f, .31f, .78f, 1},
                      0});
          if (n.end <= high)
            out.sprite(
                {{x, top}, {width * .75f, .018f}, {1, .74f, .29f, 1}, 0});
        }
        if (n.start >= low)
          out.sprite(
              {{x, y(n.start)},
               {width * .88f, .032f},
               n.hold() ? Color{.86f, .62f, 1, 1} : Color{.2f, .9f, .85f, 1},
               0});
      }
    }
    out.sprite({{.5f, .8f}, {1, .005f}, {1, 1, 1, 1}, 0});
  }
};
} // namespace
std::unique_ptr<IChartLoader> ManiaGame::createChartLoader() {
  return std::make_unique<Loader>();
}
std::unique_ptr<IGameRules> ManiaGame::createRules() {
  return std::make_unique<Rules>();
}
std::unique_ptr<IGameInput> ManiaGame::createInput() {
  return std::make_unique<Input>();
}
std::unique_ptr<IGameRenderer> ManiaGame::createRenderer() {
  return std::make_unique<Renderer>();
}
std::unique_ptr<IScoreSystem> ManiaGame::createScoreSystem() {
  return std::make_unique<Scoring>();
}
} // namespace hrk::mania