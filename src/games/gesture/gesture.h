#pragma once
#include "interface/game/game.h"
namespace hrk::gesture {
class GestureGame final : public IGameModule {
public:
  GameDescriptor descriptor() const override { return {4, 1, 2}; }
  std::unique_ptr<IChartLoader> createChartLoader() override;
  std::unique_ptr<IGameRules> createRules() override;
  std::unique_ptr<IGameInput> createInput() override;
  std::unique_ptr<IGameRenderer> createRenderer() override;
  std::unique_ptr<IScoreSystem> createScoreSystem() override;
};
} // namespace hrk::gesture
