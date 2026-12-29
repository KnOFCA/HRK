#pragma once
#include "interface/game/game.h"

namespace hrk::mania {
struct Note {
  EntityId id;
  uint32_t lane;
  TimeNs start, end;
  bool hold() const { return end != start; }
};

class Chart final : public IRuntimeChart {
public:
  uint32_t lanes = 0;
  std::vector<Note> notes;
  std::array<std::vector<size_t>, 8> tracks;
  TimeNs duration = 0;
  uint64_t digest = 0;
  size_t size() const override { return notes.size(); }
  TimeNs endTime() const override { return duration; }
  uint64_t hash() const override { return digest; }
};

class ManiaGame final : public IGameModule {
public:
  GameDescriptor descriptor() const override { return {2, 1, 2}; }
  std::unique_ptr<IChartLoader> createChartLoader() override;
  std::unique_ptr<IGameRules> createRules() override;
  std::unique_ptr<IGameInput> createInput() override;
  std::unique_ptr<IGameRenderer> createRenderer() override;
  std::unique_ptr<IScoreSystem> createScoreSystem() override;
};
} // namespace hrk::mania