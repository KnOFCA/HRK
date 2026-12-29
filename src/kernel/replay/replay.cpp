#include "kernel/replay/replay.h"
#include <cstring>
#include <limits>
static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559,
              "Replay requires IEEE754 float32");
namespace hrk {
void validateReplay(const Replay &r, uint64_t hash, GameId game, uint32_t rule,
                    uint32_t format) {
  require((r.header.formatVersion == 1 || r.header.formatVersion == 2) &&
              r.header.kernelVersion == 1,
          Error::UnsupportedVersion);
  require(r.interruptions.size() <=
              (r.header.formatVersion == 2 ? maxInterruptions : 0),
          Error::ReplayInvalid);
  require(r.events.size() <= maxEvents, Error::ReplayInvalid);
  TimeNs previous = 0;
  for (const auto &e : r.events) {
    require(validTime(e.songTime) && e.songTime >= previous &&
                validPosition(e.position) &&
                static_cast<uint32_t>(e.phase) <= 3,
            Error::ReplayInvalid);
    previous = e.songTime;
  }
  size_t count = 0;
  previous = 0;
  for (const auto &c : r.interruptions) {
    require(c.inputsBefore >= count && c.inputsBefore <= r.events.size() &&
                validTime(c.time) && c.time >= previous &&
                (!c.inputsBefore ||
                 r.events[c.inputsBefore - 1].songTime <= c.time) &&
                (c.inputsBefore == r.events.size() ||
                 r.events[c.inputsBefore].songTime >= c.time),
            Error::ReplayInvalid);
    count = c.inputsBefore;
    previous = c.time;
  }
  require(r.header.formatVersion == format && r.header.gameId == game &&
              r.header.ruleVersion == rule,
          Error::ReplayIncompatible);
  require(r.header.chartHash == hash, Error::ReplayChartMismatch);
}
std::vector<uint8_t> serializeReplay(const Replay &r) {
  validateReplay(r, r.header.chartHash, r.header.gameId, r.header.ruleVersion,
                 r.header.formatVersion);
  std::vector<uint8_t> bytes;
  bytes.reserve(32 + r.size() * (r.header.formatVersion == 2 ? 28 : 24));
  auto put = [&](uint64_t value, size_t count) {
    for (size_t i = 0; i < count; ++i)
      bytes.push_back(static_cast<uint8_t>(value >> (i * 8)));
  };
  bytes.insert(bytes.end(), {'H', 'R', 'K', 'R'});
  put(r.header.formatVersion, 4);
  put(r.header.kernelVersion, 4);
  put(r.header.gameId, 4);
  put(r.header.chartHash, 8);
  put(r.header.ruleVersion, 4);
  put(r.size(), 4);
  ReplayCursor cursor;
  while (cursor.due(r, maxTime)) {
    if (cursor.control(r)) {
      put(1, 4);
      put(r.interruptions[cursor.controls++].time, 8);
      put(0, 8);
      put(0, 8);
      continue;
    }
    if (r.header.formatVersion == 2)
      put(0, 4);
    const auto &e = r.events[cursor.inputs++];
    put(static_cast<uint64_t>(e.songTime), 8);
    put(e.pointerId, 4);
    put(static_cast<uint32_t>(e.phase), 4);
    uint32_t x, y;
    std::memcpy(&x, &e.position.x, 4);
    std::memcpy(&y, &e.position.y, 4);
    put(x, 4);
    put(y, 4);
  }
  return bytes;
}
Replay deserializeReplay(const std::vector<uint8_t> &b) {
  require(b.size() >= 32 && std::memcmp(b.data(), "HRKR", 4) == 0,
          Error::ReplayInvalid);
  size_t offset = 4;
  auto get = [&](size_t n) {
    uint64_t v = 0;
    for (size_t i = 0; i < n; ++i)
      v |= uint64_t(b[offset++]) << (8 * i);
    return v;
  };
  Replay r;
  r.header.formatVersion = static_cast<uint32_t>(get(4));
  r.header.kernelVersion = static_cast<uint32_t>(get(4));
  require((r.header.formatVersion == 1 || r.header.formatVersion == 2) &&
              r.header.kernelVersion == 1,
          Error::UnsupportedVersion);
  r.header.gameId = static_cast<uint32_t>(get(4));
  r.header.chartHash = get(8);
  r.header.ruleVersion = static_cast<uint32_t>(get(4));
  const auto count = get(4);
  const bool v2 = r.header.formatVersion == 2;
  require(count <= maxEvents + (v2 ? maxInterruptions : 0) &&
              b.size() == 32 + count * (v2 ? 28 : 24),
          Error::ReplayInvalid);
  r.events.reserve(static_cast<size_t>(count));
  for (size_t i = 0; i < count; ++i) {
    const auto kind = v2 ? get(4) : 0;
    if (kind == 1) {
      const auto t = get(8);
      require(t <= static_cast<uint64_t>(maxTime) && get(8) == 0 &&
                  get(8) == 0 && r.interruptions.size() < maxInterruptions,
              Error::ReplayInvalid);
      r.interruptions.push_back({static_cast<TimeNs>(t), r.events.size()});
      continue;
    }
    require(kind == 0 && r.events.size() < maxEvents, Error::ReplayInvalid);
    InputEvent e;
    const auto time = get(8);
    require(time <= static_cast<uint64_t>(maxTime), Error::ReplayInvalid);
    e.songTime = static_cast<TimeNs>(time);
    e.pointerId = static_cast<uint32_t>(get(4));
    e.phase = static_cast<InputPhase>(get(4));
    const auto x = static_cast<uint32_t>(get(4)),
               y = static_cast<uint32_t>(get(4));
    std::memcpy(&e.position.x, &x, 4);
    std::memcpy(&e.position.y, &y, 4);
    r.events.push_back(e);
  }
  validateReplay(r, r.header.chartHash, r.header.gameId, r.header.ruleVersion,
                 r.header.formatVersion);
  return r;
}
} // namespace hrk
