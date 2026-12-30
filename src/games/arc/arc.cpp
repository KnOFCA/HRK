#include "games/arc/arc.h"
#include "games/chart_parser.h"
#include <algorithm>
#include <tuple>
namespace hrk::arc {
Position Path::at(TimeNs t) const {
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
namespace {
using chart_json::check;
constexpr TimeNs step = 50 * ms;
int distance2(Position a, Position b) {
  int dx = a.x - b.x, dy = a.y - b.y;
  return dx * dx + dy * dy;
}
bool inside(Position a, Position b) { return distance2(a, b) <= 800 * 800; }
class Parser : private chart_json::Parser {
  size_t count = 0;
  Point point() {
    Point p{};
    object(
        [&](const std::string &k) {
          if (k == "tMs") {
            p.time = number() * ms;
            return 1;
          }
          if (k == "x" || k == "y") {
            auto n = number();
            check(n <= 10000);
            (k == "x" ? p.pos.x : p.pos.y) = static_cast<int>(n);
            return k == "x" ? 2 : 4;
          }
          return 0;
        },
        7);
    return p;
  }
  Path path(EntityId id) {
    Path p{id, {}};
    expect('{');
    check(token() == "points");
    expect(':');
    expect('[');
    do {
      check(count < 200000 && p.points.size() < 64);
      auto next = point();
      check(p.points.empty() || next.time - p.end() >= step);
      p.points.push_back(next);
      ++count;
    } while (take(','));
    expect(']');
    expect('}');
    check(p.end() - p.start() >= 6 * step && p.end() + step + 1 <= maxTime);
    return p;
  }

public:
  explicit Parser(const std::string &s) : chart_json::Parser(s) {}
  void parse(Chart &c) {
    object(
        [&](const std::string &k) {
          if (k == "format") {
            check(token() == "hrk-arc-1");
            return 1;
          }
          if (k != "arcs")
            return 0;
          expect('[');
          do {
            check(c.size() < 10000);
            auto p = path(c.size() + 1);
            c.events +=
                static_cast<size_t>((p.end() - p.start() - 3 * step) / step) +
                3;
            check(c.events <= maxEvents);
            c.duration = std::max(c.duration, p.end() + step + 1);
            c.paths.push_back(std::move(p));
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
    auto &paths = c->paths;
    c->style.resize(c->size());
    std::sort(paths.begin(), paths.end(), [](const Path &a, const Path &b) {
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
        if (p.start() - q.start() <= 2 * step)
          check(distance2(p.points.front().pos, q.points.front().pos) >
                1600 * 1600);
      }
      check(freeTrack != nullptr);
      c->style[p.id - 1] = freeTrack == &c->tracks[0] ? 1 : 0;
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
    for (auto &p : c.paths) {
      auto add = [&](TimeNs time, InputPhase phase) {
        auto pos = p.at(time);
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
    std::sort(result.begin(), result.end(), [](auto &a, auto &b) {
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
  TimeNs next = 0;
};
class Rules final : public IGameRules, public IGameFeedback {
  const Chart *chart = nullptr;
  std::array<Cursor, 2> cursors{};
  std::vector<const char *> reasons;
  std::vector<uint8_t> terminal;
  struct Marker {
    TimeNs time = -second;
    bool hit = false;
  };
  std::array<Marker, 2> markers{};
  const Path *current(size_t i) const {
    auto &track = chart->tracks[i];
    auto n = cursors[i].index;
    return n < track.size() ? &chart->paths[track[n]] : nullptr;
  }
  void finish(size_t i, TimeNs t, TimeNs target, const char *reason,
              IJudgmentSink &sink, bool hit = false) {
    auto id = current(i)->id;
    auto &c = cursors[i];
    ++c.index;
    c.held = false;
    markers[i] = {t, hit};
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
        auto d = (!c.held                     ? p->start() + step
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
    if (e.phase != InputPhase::Down)
      return;
    for (size_t i = 0; i < 2; ++i) {
      auto p = current(i);
      if (p && !cursors[i].held && t >= p->start() - step &&
          inside(pos, p->points.front().pos)) {
        auto &c = cursors[i];
        c.held = true;
        c.owner = e.pointerId;
        c.pos = pos;
        c.next = p->start() + 2 * step;
        return;
      }
    }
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
  bool done(EntityId id) const { return terminal[id - 1] != 0; }
  bool holding(EntityId id) const {
    for (size_t i = 0; i < 2; ++i)
      if (cursors[i].held && current(i)->id == id)
        return true;
    return false;
  }
  IGameFeedback *feedback() override { return this; }
  std::string page(size_t index, bool) const override {
    return index < reasons.size() ? reasons[index] : "";
  }
  void clearMarkers() override { markers = {}; }
  void presented(TimeNs) override {}
  void draw(IRenderContext &out, TimeNs t) const override {
    for (size_t i = 0; i < markers.size(); ++i) {
      auto m = markers[i];
      if (t < m.time || t - m.time > 350 * ms)
        continue;
      float x = i ? .1f : .9f;
      Color c = m.hit ? Color{.4f, 1, .7f, 1} : Color{1, .34f, .34f, 1};
      out.sprite({{x, .04f}, {.065f, .01f}, c});
      if (m.hit)
        out.sprite({{x, .04f}, {.01f, .055f}, c});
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
  std::array<Vertex, vertexLimit> vertices{};
  std::array<Segment, vertexLimit / 6> spans{};
  std::array<const Path *, vertexLimit / 6> visible{};
  static constexpr TimeNs horizon = 2 * second;
  static Vertex project(const Path &path, TimeNs t, TimeNs display,
                        Color color) {
    const auto pos = path.at(t);
    float d = static_cast<float>(t - display) / horizon;
    return {.5f + (pos.x / 10000.f - .5f) / (1 + d),
            .5f + (pos.y / 10000.f - .5f) / (1 + d), d, color};
  }
  static void marker(IRenderContext &out, Vertex p, bool held, bool alternate) {
    const Color white{1, .98f, .85f, 1};
    const float r = alternate ? .062f : .044f;
    for (float sign : {-1.f, 1.f}) {
      out.sprite(
          {{p.x + sign * r, p.y}, {.007f, alternate ? .065f : 2 * r}, p.color});
      out.sprite(
          {{p.x, p.y + sign * r}, {alternate ? .065f : 2 * r, .007f}, p.color});
    }
    if (held) {
      out.sprite({{p.x, p.y}, {.035f, .009f}, white});
      out.sprite({{p.x, p.y}, {.009f, .035f}, white});
    }
  }
  // Anchor on the judgment plane while the ribbon approaches in depth.
  static void approach(IRenderContext &out, const Path &p, TimeNs t,
                       Color color, bool alt) {
    const auto start = p.points.front().pos;
    const Vec2 center{start.x / 10000.f, start.y / 10000.f};
    const float radius = alt ? .062f : .044f;
    const float lead =
        std::clamp(static_cast<float>(p.start() - t) / second, 0.f, 1.f);
    const float outer = radius + .135f * lead;
    const Color white{1, .99f, .93f, 1};
    for (float sign : {-1.f, 1.f}) {
      out.sprite({{center.x + sign * (radius + .032f), center.y},
                  {.064f, .009f},
                  white});
      out.sprite({{center.x + sign * outer, center.y},
                  {.006f, alt ? outer : 2 * outer},
                  color});
      out.sprite({{center.x, center.y + sign * outer},
                  {alt ? outer : 2 * outer, .008f},
                  color});
    }
    out.sprite({center, {.012f, .018f}, white});
  }
  Error draw(const Chart &chart, TimeNs t, IRenderContext &out,
             const Rules *rules) {
    if (!out.supportsTriangles())
      return Error::BackendFailure;
    out.clear({.025f, .045f, .10f, 1});
    size_t count = 0, n = 0;
    for (const auto &track : chart.tracks) {
      auto it = std::lower_bound(
          track.begin(), track.end(), t - step,
          [&](size_t i, TimeNs time) { return chart.paths[i].end() < time; });
      for (; it != track.end(); ++it) {
        auto &path = chart.paths[*it];
        if (path.start() > t + horizon)
          break;
        if (rules && rules->done(path.id))
          continue;
        if (count == visible.size())
          return Error::BackendFailure;
        visible[count++] = &path;
      }
    }
    std::sort(visible.begin(), visible.begin() + count,
              [](auto a, auto b) { return a->id < b->id; });
    for (size_t i = 0; i < count; ++i) {
      auto &p = *visible[i];
      const bool alt = chart.style[p.id - 1] != 0;
      Color color = alt ? Color{1, .58f, .23f, 1} : Color{.12f, .9f, .94f, 1};
      Vec2 normal{1, 0};
      for (size_t j = 1; j < p.points.size(); ++j) {
        auto lo = std::max(p.points[j - 1].time, t),
             hi = std::min(p.points[j].time, t + horizon);
        if (lo >= hi)
          continue;
        if (n == spans.size())
          return Error::BackendFailure;
        auto a = project(p, lo, t, color), b = project(p, hi, t, color);
        float dx = b.x - a.x, dy = b.y - a.y,
              len = std::sqrt(dx * dx + dy * dy);
        if (len > 0)
          normal = {-dy / len, dx / len};
        auto edge = [&](Vertex v, float sign) {
          float w = sign * (alt ? .024f : .015f) / (1 + v.depth);
          v.x += normal.x * w;
          v.y += normal.y * w;
          return v;
        };
        auto left = edge(a, -1), right = edge(a, 1), endLeft = edge(b, -1),
             endRight = edge(b, 1);
        auto dst = vertices.data() + 6 * n;
        dst[0] = left;
        dst[1] = right;
        dst[2] = endRight;
        dst[3] = left;
        dst[4] = endRight;
        dst[5] = endLeft;
        spans[n++] = {p.id, lo, hi};
      }
    }
    if (n && !out.triangles(vertices.data(), 6 * n))
      return Error::BackendFailure;
    out.segments(spans.data(), n);
    for (size_t i = 0; i < count; ++i) {
      auto &p = *visible[i];
      bool alt = chart.style[p.id - 1] != 0;
      auto color = alt ? Color{1, .66f, .32f, 1} : Color{.24f, 1, .98f, 1};
      if (p.end() <= t + horizon) {
        auto tail = project(p, std::max(t, p.end()), t, color);
        if (t >= p.end() - step) {
          tail.x = p.points.back().pos.x / 10000.f;
          tail.y = p.points.back().pos.y / 10000.f;
        }
        out.sprite({{tail.x, tail.y}, {.035f, .012f}, {1, .9f, .48f, 1}});
      }
      bool held = rules && rules->holding(p.id);
      auto target =
          project(p, p.start() > t + step && !held ? p.start() : t, t, color);
      if (!held && t >= p.start() - second && t <= p.start() + step) {
        approach(out, p, t, color, alt);
        auto pos = p.points.front().pos;
        marker(out, {pos.x / 10000.f, pos.y / 10000.f, 0, {1, .99f, .93f, 1}},
               false, alt);
        continue;
      }
      if (!held && t >= p.start() - step) {
        const auto start = p.points.front().pos;
        target.x = start.x / 10000.f;
        target.y = start.y / 10000.f;
      }
      if (!held && t < p.start() - step) {
        out.sprite({{target.x, target.y}, {.018f, .018f}, color});
      } else
        marker(out, target, held, alt);
    }
    return Error::Ok;
  }
  void render(const IRuntimeChart &c, TimeNs t, IRenderContext &out) override {
    require(draw(static_cast<const Chart &>(c), t, out, nullptr) == Error::Ok,
            Error::BackendFailure);
  }
  Error scene(const IRuntimeChart &c, TimeNs t, IRenderContext &out,
              const IGameRules &rules) override {
    return draw(static_cast<const Chart &>(c), t, out,
                &static_cast<const Rules &>(rules));
  }
};
} // namespace
std::unique_ptr<IChartLoader> ArcGame::createChartLoader() {
  return std::make_unique<Loader>();
}
std::unique_ptr<IGameRules> ArcGame::createRules() {
  return std::make_unique<Rules>();
}
std::unique_ptr<IGameInput> ArcGame::createInput() {
  return std::make_unique<Auto>();
}
std::unique_ptr<IGameRenderer> ArcGame::createRenderer() {
  return std::make_unique<Renderer>();
}
std::unique_ptr<IScoreSystem> ArcGame::createScoreSystem() {
  return std::make_unique<Scores>();
}
} // namespace hrk::arc
