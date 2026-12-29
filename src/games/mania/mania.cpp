#include "games/mania/mania.h"
#include <algorithm>
#include <iomanip>
#include <sstream>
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
  TimeNs down = -1;
};
enum Reason {
  Tap,
  MissTap,
  MissHead,
  Release,
  Early,
  Cancel,
  Timeout,
  Interrupted,
  ReasonCount
};
constexpr const char *labels[] = {
    "点击命中", "点击未命中", "未成功起按",       "释放命中",
    "提前释放", "触摸取消",   "尾窗内无有效释放", "持有中断"};
struct Detail {
  size_t index;
  TimeNs down, up;
  Reason reason;
};
static_assert(sizeof(Detail) <= 48);
struct Marker {
  JudgmentId result = 0;
  TimeNs since = -1;
};

// 3x5 glyphs in a strip below the line. Merge adjacent pixels per row.
void label(IRenderContext &out, float x, float width, bool hit) {
  constexpr unsigned good[] = {0x7be4, 0x79e7, 0x6bad, 0x79e4,
                               0x79e7, 0x7927, 0x7492};
  constexpr unsigned bad[] = {0x5fed, 0x7497, 0x79cf, 0x79cf};
  const auto *glyphs = hit ? good : bad;
  const int count = hit ? 7 : 4;
  const float dx = width / 31.f;
  const Color ink = hit ? Color{.3f, 1, .81f, 1} : Color{1, .48f, .36f, 1};
  out.sprite({{x, .936f}, {width * .96f, .084f}, {.02f, .04f, .09f, 1}});
  for (int i = 0; i < count; ++i)
    for (int row = 0; row < 5; ++row) {
      auto bits = (glyphs[i] >> (12 - 3 * row)) & 7u;
      for (int col = 0; col < 3;) {
        if (!(bits & (4u >> col))) {
          ++col;
          continue;
        }
        int left = col++;
        while (col < 3 && (bits & (4u >> col)))
          ++col;
        float offset =
            static_cast<float>(4 * i - 2 * count) + .5f * (left + col + 1);
        out.sprite({{x + dx * offset, .91f + .009f * row},
                    {dx * (col - left), .009f},
                    ink});
      }
    }
  for (int i = 0; i < (hit ? 1 : 2); ++i)
    out.sprite(
        {{x, .958f + .009f * i}, {width * (hit ? .72f : .4f), .005f}, ink});
}
class Rules final : public IGameRules, public IGameFeedback {
  std::unique_ptr<Detail[]> details;
  size_t capacity = 0;
  std::array<size_t, ReasonCount> counts{};
  std::array<Marker, 8> markers{};
  const Chart *chart = nullptr;
  std::array<TrackState, 8> states{};
  size_t done = 0;
  const Note *current(uint32_t lane) const {
    const auto &indices = chart->tracks[lane];
    auto i = states[lane].cursor;
    return i < indices.size() ? &chart->notes[indices[i]] : nullptr;
  }
  void finish(uint32_t lane, Reason reason, TimeNs time, IJudgmentSink &sink) {
    auto &state = states[lane];
    auto &n = *current(lane);
    auto target = state.holding ? n.end : n.start;
    const auto result = reason == Tap || reason == Release ? perfect : miss;
    if (details) {
      details[done] = {
          chart->tracks[lane][state.cursor], reason == Tap ? time : state.down,
          reason == Release || reason == Early ? time : -1, reason};
      ++counts[reason];
      markers[lane] = {result, -1};
    }
    state = {state.cursor + 1, false, 0};
    ++done;
    sink.emit({n.id, result, target, time, time - target});
  }

public:
  void reset(const IRuntimeChart &c) override {
    chart = dynamic_cast<const Chart *>(&c);
    require(chart != nullptr, Error::InvalidArgument);
    if (capacity != chart->size()) {
      details.reset(new (std::nothrow) Detail[chart->size()]);
      capacity = chart->size();
    }
    counts = {};
    clearMarkers();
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
      finish(lane,
             states[lane].holding    ? Timeout
             : current(lane)->hold() ? MissHead
                                     : MissTap,
             first, sink);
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
        finish(i,
               hit                             ? Release
               : e.phase == InputPhase::Cancel ? Cancel
                                               : Early,
               e.songTime, sink);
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
      state.down = e.songTime;
    } else
      finish(lane, Tap, e.songTime, sink);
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
        finish(i, Interrupted, time, sink);
  }
  IGameFeedback *feedback() override { return this; }
  void discardContinuous(const IRuntimeChart &) override { states = {}; }
  void clearMarkers() override { markers = {}; }
  void presented(TimeNs song) override {
    for (auto &m : markers)
      if (m.result && m.since < 0)
        m.since = song;
  }
  void draw(IRenderContext &out, TimeNs song) const override {
    if (!details)
      return;
    float w = 1.f / static_cast<float>(chart->lanes);
    for (uint32_t lane = 0; lane < chart->lanes; ++lane) {
      float x = (static_cast<float>(lane) + .5f) * w;
      if (states[lane].holding) {
        for (float side : {-1.f, 1.f})
          out.sprite({{x + side * w * .455f, .8f},
                      {w * .055f, .09f},
                      {1, .85f, .23f, 1}});
        out.sprite({{x, .843f}, {w * .95f, .009f}, {1, .85f, .23f, 1}});
      }
      const auto &m = markers[lane];
      if (m.result && (m.since < 0 || song - m.since < 300 * ms))
        label(out, x, w, m.result == perfect);
    }
  }
  std::string page(size_t index, bool ended) const override {
    if (!details)
      return "判定反馈不可用";
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << (ended && complete() ? "已结算 " : "未完成 · 已结算 ") << done << "/"
        << chart->size();
    for (size_t i = 0; i < counts.size(); ++i)
      if (counts[i])
        out << "  " << labels[i] << " ×" << counts[i];
    if (index >= done)
      return out.str();
    const auto &d = details[index];
    const auto &n = chart->notes[d.index];
    out << "\n"
        << index + 1 << "/" << done << "  #" << n.id << " 第" << n.lane + 1
        << "轨 " << (n.hold() ? "Hold " : "Tap ") << n.start / ms;
    if (n.hold())
      out << "–" << n.end / ms;
    out << " ms · "
        << (d.reason == Tap || d.reason == Release ? "PERFECT " : "MISS ")
        << labels[d.reason];
    auto timing = [&](TimeNs actual, TimeNs target) {
      if (actual < 0) {
        out << "无有效输入";
        return;
      }
      auto diff = actual - target;
      auto magnitude = std::abs(diff);
      out << std::fixed << std::setprecision(6) << milliseconds(actual)
          << " ms (" << (diff < 0 ? "-" : "+") << milliseconds(magnitude)
          << " ms)";
    };
    out << "\n按 ";
    timing(d.down, n.start);
    if (n.hold() && d.down >= 0) {
      out << "\n放 ";
      timing(d.up, n.end);
    }
    return out.str();
  }
  bool complete() const override { return chart && done == chart->size(); }
};

static_assert(sizeof(Rules) <= 4096);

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