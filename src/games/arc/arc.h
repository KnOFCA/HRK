#pragma once
#include "interface/game/game.h"
namespace hrk::arc {
struct Position {
  int x, y;
};
struct Point {
  TimeNs time;
  Position pos;
};
struct Path {
  EntityId id;
  std::vector<Point> points;
  TimeNs start() const { return points.front().time; }
  TimeNs end() const { return points.back().time; }
  Position at(TimeNs t) const;
};
struct Chart final : IRuntimeChart {
  std::vector<Path> paths;
  std::vector<uint8_t> style;
  std::array<std::vector<size_t>, 2> tracks;
  TimeNs duration = 0;
  size_t events = 0;
  uint64_t digest = 0;
  size_t size() const override { return paths.size(); }
  TimeNs endTime() const override { return duration; }
  uint64_t hash() const override { return digest; }
};
class ArcGame final : public IGameModule {
public:
  GameDescriptor descriptor() const override { return {3, 1, 2}; }
  std::unique_ptr<IChartLoader> createChartLoader() override;
  std::unique_ptr<IGameRules> createRules() override;
  std::unique_ptr<IGameInput> createInput() override;
  std::unique_ptr<IGameRenderer> createRenderer() override;
  std::unique_ptr<IScoreSystem> createScoreSystem() override;
};
} // namespace hrk::arc
