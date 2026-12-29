#pragma once
#include "kernel/base/base.h"
namespace hrk {
struct ReplayHeader {
  uint32_t formatVersion = 1, kernelVersion = 1;
  GameId gameId = 1;
  uint64_t chartHash = 0;
  uint32_t ruleVersion = 1;
};
constexpr size_t maxInterruptions = 100000;
struct Interruption {
  TimeNs time;
  size_t inputsBefore;
};
struct Replay {
  ReplayHeader header;
  std::vector<InputEvent> events;
  std::vector<Interruption> interruptions;
  size_t size() const { return events.size() + interruptions.size(); }
};
// The input count preserves the exact order even at equal timestamps.
struct ReplayCursor {
  size_t inputs = 0, controls = 0;
  bool control(const Replay &r) const {
    return controls < r.interruptions.size() &&
           r.interruptions[controls].inputsBefore == inputs;
  }
  bool due(const Replay &r, TimeNs t) const {
    return control(r)
               ? r.interruptions[controls].time <= t
               : inputs < r.events.size() && r.events[inputs].songTime <= t;
  }
};
void validateReplay(const Replay &replay, uint64_t chartHash, GameId gameId,
                    uint32_t ruleVersion, uint32_t formatVersion = 1);
std::vector<uint8_t> serializeReplay(const Replay &replay);
Replay deserializeReplay(const std::vector<uint8_t> &bytes);
} // namespace hrk
