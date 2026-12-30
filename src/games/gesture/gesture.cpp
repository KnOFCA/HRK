#include "games/gesture/gesture.h"
#include "games/chart_parser.h"
#include <algorithm>
#include <tuple>
namespace hrk::gesture {
namespace {
enum class Kind { Slide, Flick, Trace };
struct Position {
  int x, y;
};
struct Point {
  TimeNs time;
  Position pos;
};
struct Note {
  EntityId id;
  Kind kind{};
  std::vector<Point> points;
  Position direction{};
  TimeNs start() const { return points.front().time; }
  TimeNs end() const { return points.back().time; }
  TimeNs lastDown() const {
    return start() + (kind == Kind::Flick ? 0 : 50 * ms);
  }
  Position at(TimeNs t) const;
};
struct Chart final : IRuntimeChart {
  std::vector<Note> notes;
  std::array<std::vector<size_t>, 2> tracks;
  TimeNs duration = 0;
  size_t events = 0;
  uint64_t digest = 0;
  size_t size() const override { return notes.size(); }
  TimeNs endTime() const override { return duration; }
  uint64_t hash() const override { return digest; }
};
Position Note::at(TimeNs t) const {
  if (t <= start())
    return points.front().pos;
  if (t >= end())
    return points.back().pos;
  auto hi = std::upper_bound(
      points.begin(), points.end(), t,
      [](TimeNs time, const Point &point) { return time < point.time; });
  const auto &lo = *(hi - 1);
  auto axis = [&](int a, int b) {
    auto dt = hi->time - lo.time;
    return static_cast<int>((a * (hi->time - t) + b * (t - lo.time) + dt / 2) /
                            dt);
  };
  return {axis(lo.pos.x, hi->pos.x), axis(lo.pos.y, hi->pos.y)};
}

using chart_json::check;
constexpr TimeNs step = 50 * ms;
int distance2(Position a, Position b) {
  int dx = a.x - b.x, dy = a.y - b.y;
  return dx * dx + dy * dy;
}
bool inside(Position a, Position b) { return distance2(a, b) <= 800 * 800; }
class Parser : private chart_json::Parser {
  size_t count = 0;

  unsigned coordinate(const std::string &k, Point &p) {
    if (k == "tMs") {
      p.time = number() * ms;
      return 1;
    }
    if (k != "x" && k != "y")
      return 0;
    auto n = number();
    check(n <= 10000);
    (k == "x" ? p.pos.x : p.pos.y) = static_cast<int>(n);
    return k == "x" ? 2 : 4;
  }
  Note note(EntityId id) {
    Note p{};
    p.id = id;
    Point center{};
    unsigned fields = 0;
    object(
        [&](const std::string &k) -> unsigned {
          if (k == "type") {
            auto type = token();
            check(type == "slide" || type == "trace" || type == "flick");
            p.kind = type == "slide"   ? Kind::Slide
                     : type == "trace" ? Kind::Trace
                                       : Kind::Flick;
            return 8;
          }
          if (k == "points") {
            fields |= 16;
            expect('[');
            do {
              check(count < 200000 && p.points.size() < 64);
              Point next{};
              object(
                  [&](const std::string &key) { return coordinate(key, next); },
                  7);
              check(p.points.empty() || next.time - p.end() >= step);
              p.points.push_back(next);
              ++count;
            } while (take(','));
            expect(']');
            return 16;
          }
          if (k == "direction") {
            fields |= 32;
            auto d = token();
            if (d == "left")
              p.direction = {-1, 0};
            else if (d == "right")
              p.direction = {1, 0};
            else if (d == "up")
              p.direction = {0, -1};
            else if (d == "down")
              p.direction = {0, 1};
            else
              check(false);
            return 32;
          }
          auto bit = coordinate(k, center);
          fields |= bit;
          return bit;
        },
        8);
    if (p.kind == Kind::Slide) {
      check(fields == 16 && p.end() - p.start() >= 6 * step);
    } else {
      check(fields == (p.kind == Kind::Trace ? 7u : 39u));
      auto valid = [](int n) { return n >= 0 && n <= 10000; };
      check(valid(center.pos.x + 1200 * p.direction.x) &&
            valid(center.pos.y + 1200 * p.direction.y));
      p.points.push_back(center);
    }
    check(p.end() + step + 1 <= maxTime);
    return p;
  }

public:
  explicit Parser(const std::string &s) : chart_json::Parser(s) {}
  void parse(Chart &c) {
    object(
        [&](const std::string &k) {
          if (k == "format") {
            check(token(13) == "hrk-gesture-1");
            return 1;
          }
          if (k != "notes")
            return 0;
          expect('[');
          do {
            check(c.size() < 10000);
            auto p = note(c.size() + 1);
            c.events += p.kind != Kind::Slide
                            ? 2
                            : static_cast<size_t>(
                                  (p.end() - p.start() - 3 * step) / step) +
                                  3;
            check(c.events <= maxEvents);
            c.duration = std::max(c.duration, p.end() + step + 1);
            c.notes.push_back(std::move(p));
          } while (take(','));
          expect(']');
          return 2;
        },
        3);
    space();
    check(pos == text.size());
  }
};
class Loader final : public IChartLoader {
public:
  std::shared_ptr<const IRuntimeChart> load(const std::string &text) override {
    check(text.size() <= 8 * 1024 * 1024);
    auto c = std::make_shared<Chart>();
    Parser(text).parse(*c);
    auto &paths = c->notes;
    std::sort(paths.begin(), paths.end(), [](const Note &a, const Note &b) {
      return std::make_pair(a.start(), a.id) < std::make_pair(b.start(), b.id);
    });
    // Each track has disjoint closed windows. Only its last path can overlap.
    for (size_t i = 0; i < paths.size(); ++i) {
      auto &p = paths[i];
      std::vector<size_t> *freeTrack = nullptr;
      for (auto &track : c->tracks) {
        if (track.empty() || p.start() - paths[track.back()].end() > 2 * step) {
          freeTrack = &track;
          continue;
        }
        auto &q = paths[track.back()];
        if (p.start() - step <= q.lastDown())
          check(distance2(p.points.front().pos, q.points.front().pos) >
                1600 * 1600);
      }
      check(freeTrack != nullptr);
      freeTrack->push_back(i);
    }
    c->digest = hashBytes(text);
    return c;
  }
};
class Auto final : public IGameInput {
public:
  std::vector<InputEvent> autoPlay(const IRuntimeChart &chart) override {
    auto &c = static_cast<const Chart &>(chart);
    std::vector<InputEvent> result;
    result.reserve(c.events);
    for (auto &p : c.notes) {
      auto add = [&](TimeNs time, InputPhase phase) {
        auto pos = p.at(time);
        if (phase == InputPhase::Up && p.kind == Kind::Flick) {
          time += 25 * ms;
          pos.x += 1200 * p.direction.x;
          pos.y += 1200 * p.direction.y;
        }
        result.push_back({static_cast<uint32_t>(p.id),
                          phase,
                          {pos.x / 10000.f, pos.y / 10000.f},
                          time});
      };
      add(p.start(), InputPhase::Down);
      for (auto t = p.start() + 2 * step; t <= p.end() - step; t += step)
        add(t, InputPhase::Move);
      add(p.end(), InputPhase::Up);
    }
    std::stable_sort(result.begin(), result.end(), [](auto &a, auto &b) {
      return std::tie(a.songTime, a.pointerId) <
             std::tie(b.songTime, b.pointerId);
    });
    return result;
  }
};
struct Cursor {
  size_t index = 0;
  bool held = false;
  uint32_t owner = 0;
  Position pos{};
  TimeNs next = 0, handoff = -1;
  Position origin{};
  bool swapped = false;
};
class Rules final : public IGameRules, public IGameFeedback {
  const Chart *chart = nullptr;
  std::array<Cursor, 2> cursors{};
  std::vector<const char *> reasons;
  std::vector<uint8_t> terminal;

  const Note *current(size_t i) const {
    auto &track = chart->tracks[i];
    auto n = cursors[i].index;
    return n < track.size() ? &chart->notes[track[n]] : nullptr;
  }
  void finish(size_t i, TimeNs t, TimeNs target, const char *reason,
              IJudgmentSink &sink, bool hit = false) {
    auto id = current(i)->id;
    auto &c = cursors[i];
    ++c.index;
    c.held = false;
    terminal[id - 1] = 1;
    reasons.push_back(reason);
    sink.emit({id, hit ? 1u : 2u, target, t, t - target});
  }

public:
  void reset(const IRuntimeChart &data) override {
    chart = &static_cast<const Chart &>(data);
    cursors = {};
    clearMarkers();
    terminal.assign(chart->size(), 0);
    reasons.clear();
    reasons.reserve(chart->size());
  }
  void discardContinuous(const IRuntimeChart &) override {
    for (auto &c : cursors)
      c.held = false;
  }
  bool complete() const override { return reasons.size() == chart->size(); }
  bool hasContinuousState() const override {
    return cursors[0].held || cursors[1].held;
  }
  void advance(TimeNs t, IJudgmentSink &sink) override {
    // Merge two ordered deadline streams. Events exactly at a checkpoint
    // remain eligible until the following nanosecond.
    for (;;) {
      size_t chosen = 2;
      TimeNs due = t;
      for (size_t i = 0; i < 2; ++i) {
        auto p = current(i);
        if (!p)
          continue;
        auto &c = cursors[i];
        auto d = (!c.held                     ? p->lastDown()
                  : c.next <= p->end() - step ? c.next
                                              : p->end() + step) +
                 1;
        if (d <= t && (chosen == 2 || d < due ||
                       (d == due && p->id < current(chosen)->id))) {
          chosen = i;
          due = d;
        }
      }
      if (chosen == 2)
        return;
      auto &c = cursors[chosen];
      auto &p = *current(chosen);
      if (!c.held)
        finish(chosen, due, p.start(), "StartTimeout", sink);
      else if (c.next > p.end() - step)
        finish(chosen, due, p.end(), "EndTimeout", sink);
      else if (!inside(c.pos, p.at(c.next)))
        finish(chosen, due, c.next, "TrackingLost", sink);
      else
        c.next += step;
    }
  }
  void input(const InputEvent &e, IJudgmentSink &sink) override {
    auto t = e.songTime;
    advance(t, sink);
    auto axis = [](float v) {
      return static_cast<int>(static_cast<double>(v) * 10000 + 0.5);
    };
    Position pos{axis(e.position.x), axis(e.position.y)};
    for (size_t i = 0; i < 2; ++i) {
      auto &c = cursors[i];
      if (!c.held || c.owner != e.pointerId)
        continue;
      auto &p = *current(i);

      if (e.phase == InputPhase::Down)
        return;
      if (p.kind == Kind::Flick) {
        c.pos = pos;
        auto dx = pos.x - c.origin.x, dy = pos.y - c.origin.y;
        auto forward = dx * p.direction.x + dy * p.direction.y;
        auto cross = dx * p.direction.y - dy * p.direction.x;
        if (e.phase == InputPhase::Cancel)
          finish(i, t, p.end(), "Cancel", sink);
        else if (forward >= 1200 && 2 * std::abs(cross) <= forward)
          finish(i, t, p.end(), "Hit", sink, true);
        else if (e.phase == InputPhase::Up)
          finish(i, t, p.end(), "InsufficientGesture", sink);
        return;
      }
      switch (e.phase) {
      case InputPhase::Down:
        break;
      case InputPhase::Move:
        c.pos = pos;
        break;
      case InputPhase::Cancel:
        finish(i, t, p.end(), "Cancel", sink);
        break;
      case InputPhase::Up:
        if (t < p.end() - step)
          finish(i, t, p.end(), "EarlyUp", sink);
        else if (!inside(pos, p.points.back().pos))
          finish(i, t, p.end(), "OffTarget", sink);
        else
          finish(i, t, p.end(), "Hit", sink, true);
        break;
      }
      return;
    }

    if (e.phase != InputPhase::Down && e.phase != InputPhase::Move)
      return;
    // Select before mutation. Starting an object precedes transferring a Slide.
    using Rank = std::tuple<bool, int, TimeNs, EntityId>;
    Rank best{};
    size_t selected = 2;
    for (size_t i = 0; i < 2; ++i) {
      auto p = current(i);
      if (!p)
        continue;
      auto &c = cursors[i];
      if (e.phase == InputPhase::Move && p->kind != Kind::Trace)
        continue;
      if (c.held) {
        if (p->kind != Kind::Slide || t < p->start() + step ||
            t >= p->end() - step || c.handoff == t)
          continue;
      } else if (t < p->start() - step || t > p->lastDown())
        continue;
      auto center = c.held ? p->at(t) : p->points.front().pos;
      if (!inside(pos, center) || (c.held && !inside(c.pos, center)))
        continue;
      Rank rank{c.held, distance2(pos, center),
                c.held ? 0 : std::abs(t - p->start()), p->id};
      if (selected == 2 || rank < best) {
        best = rank;
        selected = i;
      }
    }
    if (selected == 2)
      return;
    auto &c = cursors[selected];
    auto &p = *current(selected);
    if (p.kind == Kind::Trace) {
      finish(selected, t, p.start(), "Hit", sink, true);
      return;
    }
    if (c.held) {
      c.handoff = t;
      c.swapped = !c.swapped;
    } else {
      c.swapped = false;
      c.held = true;
      c.handoff = -1;
      c.origin = pos;
      c.next = p.start() + 2 * step;
    }
    c.owner = e.pointerId;
    c.pos = pos;
  }
  void interrupt(TimeNs t, IJudgmentSink &sink) override {
    advance(t, sink);
    while (hasContinuousState()) {
      size_t i = !cursors[0].held ||
                         (cursors[1].held && current(1)->id < current(0)->id)
                     ? 1
                     : 0;
      finish(i, t, current(i)->end(), "Interrupted", sink);
    }
  }
  IGameFeedback *feedback() override { return this; }
  std::string page(size_t index, bool) const override {
    return index < reasons.size() ? reasons[index] : "";
  }

  void clearMarkers() override {}
  void presented(TimeNs) override {}
  bool done(EntityId id) const { return terminal[id - 1] != 0; }
  void draw(IRenderContext &out, TimeNs) const override {
    for (size_t i = 0; i < cursors.size(); ++i) {
      const auto &c = cursors[i];
      if (!c.held)
        continue;
      Vec2 p{c.pos.x / 10000.f, c.pos.y / 10000.f};
      Color tint = i == 0 ? Color{.45f, .66f, 1, 1} : Color{.2f, .96f, .8f, 1};
      out.sprite({p, {.026f, .036f}, tint});
      // One or two tabs above the owner's actual sample distinguish the tracks.
      float y = p.y < .08f ? p.y + .058f : p.y - .058f;
      for (size_t j = 0; j <= i; ++j) {
        float x =
            p.x + (static_cast<float>(j) - .5f * static_cast<float>(i)) * .024f;
        out.sprite({{x, y},
                    c.swapped ? Vec2{.018f, .029f} : Vec2{.018f, .011f},
                    tint});
      }
    }
  }
};
class Scores final : public IScoreSystem {
  Score value{};

public:
  void reset() override { value = {}; }
  void add(const JudgmentResult &j) override {
    if (j.type == 1) {
      ++value.perfect;
      value.value += 100;
    } else
      ++value.miss;
  }
  Score score() const override { return value; }
};

class Renderer final : public IGameRenderer {
  // The 500 ms preview spans at most six starts per disjoint track.
  static constexpr TimeNs preview = 500 * ms;
  std::array<Vertex, vertexLimit> vertices{};
  std::array<Segment, vertexLimit / 6> spans{};
  size_t count = 0;
  static Vec2 xy(Position p) { return {p.x / 10000.f, p.y / 10000.f}; }
  void line(const Note &note, Vec2 a, Vec2 b, float half, Color color,
            float depth, TimeNs start, TimeNs end) {
    float dx = b.x - a.x, dy = b.y - a.y;
    float length = std::sqrt(dx * dx + dy * dy);
    if (!length)
      return;
    float x = -dy * half / length, y = dx * half / length;
    const Vertex l{a.x + x, a.y + y, depth, color},
        r{a.x - x, a.y - y, depth, color}, u{b.x + x, b.y + y, depth, color},
        v{b.x - x, b.y - y, depth, color};
    require(count < spans.size(), Error::BackendFailure);
    spans[count] = {note.id, start, end};
    auto i = count++ * 6;
    for (auto vertex : {l, r, u, r, v, u})
      vertices[i++] = vertex;
  }
  Error draw(const Chart &chart, TimeNs time, IRenderContext &out,
             const Rules *rules) {
    if (!out.supportsTriangles())
      return Error::BackendFailure;
    out.clear({.025f, .046f, .095f, 1});
    count = 0;
    constexpr Color white{.95f, .98f, 1, 1}, gold{1, .76f, .27f, 1},
        mint{.2f, .96f, .8f, 1}, blue{.45f, .66f, 1, 1};
    constexpr float k = .707107f;
    constexpr Vec2 ring[] = {{1, 0},   {k, k},  {0, 1},  {-k, k}, {-1, 0},
                             {-k, -k}, {0, -1}, {k, -k}, {1, 0}};
    for (const auto &track : chart.tracks) {
      auto it = std::lower_bound(
          track.begin(), track.end(), time - step,
          [&](size_t i, TimeNs at) { return chart.notes[i].end() < at; });
      for (; it != track.end(); ++it) {
        const auto &n = chart.notes[*it];
        if (n.start() > time + preview)
          break;
        if (rules && rules->done(n.id))
          continue;
        auto center = xy(n.at(time));
        auto mark = [&](Vec2 a, Vec2 b, float width, Color color) {
          line(n, a, b, width, color, .2f, n.start(), n.end());
        };
        auto circle = [&](float radius, Color color) {
          auto at = [&](Vec2 v) {
            return Vec2{center.x + radius * v.x, center.y + radius * v.y};
          };
          for (int j = 0; j < 8; j++)
            mark(at(ring[j]), at(ring[j + 1]), .004f, color);
        };
        // At most 11 clipped path segments per track plus 11 strokes per start.
        if (n.kind == Kind::Slide) {
          Color tint = &track == &chart.tracks[0] ? blue : mint;
          TimeNs from = std::clamp(time, n.start(), n.end());
          for (auto &point : n.points) {
            if (point.time <= from)
              continue;
            auto to = std::min(point.time, time + preview);
            if (to <= from)
              break;
            line(n, xy(n.at(from)), xy(n.at(to)), .014f, tint, .7f, from, to);
            from = to;
          }
          if (n.end() <= time + preview) {
            auto end = xy(n.points.back().pos);
            mark({end.x - .04f, end.y}, {end.x + .04f, end.y}, .009f, gold);
          }
          mark({center.x - .036f, center.y}, {center.x + .036f, center.y},
               .005f, white);
          mark({center.x, center.y - .047f}, {center.x, center.y + .047f},
               .005f, white);
        } else if (n.kind == Kind::Flick) {
          auto point = [&](float along, float side) {
            return Vec2{center.x + n.direction.x * along - n.direction.y * side,
                        center.y + n.direction.y * along +
                            n.direction.x * side};
          };
          auto tip = point(.116f, 0);
          mark(center, tip, .008f, gold);
          for (float side : {-.037f, .037f})
            mark(tip, point(.071f, side), .008f, gold);
        }
        auto remaining = std::max(TimeNs{0}, n.start() - time);
        circle(.05f + .09f * static_cast<float>(remaining) / preview,
               n.kind == Kind::Trace ? mint
               : remaining           ? blue
                                     : white);
      }
    }
    if (count && !out.triangles(vertices.data(), count * 6))
      return Error::BackendFailure;
    out.segments(spans.data(), count);
    return Error::Ok;
  }

public:
  void render(const IRuntimeChart &data, TimeNs t,
              IRenderContext &out) override {
    require(draw(static_cast<const Chart &>(data), t, out, nullptr) ==
                Error::Ok,
            Error::BackendFailure);
  }
  Error scene(const IRuntimeChart &data, TimeNs t, IRenderContext &out,
              const IGameRules &rules) override {
    return draw(static_cast<const Chart &>(data), t, out,
                &static_cast<const Rules &>(rules));
  }
};
} // namespace
std::unique_ptr<IChartLoader> GestureGame::createChartLoader() {
  return std::make_unique<Loader>();
}
std::unique_ptr<IGameRules> GestureGame::createRules() {
  return std::make_unique<Rules>();
}
std::unique_ptr<IGameInput> GestureGame::createInput() {
  return std::make_unique<Auto>();
}
std::unique_ptr<IGameRenderer> GestureGame::createRenderer() {
  return std::make_unique<Renderer>();
}
std::unique_ptr<IScoreSystem> GestureGame::createScoreSystem() {
  return std::make_unique<Scores>();
}
} // namespace hrk::gesture
