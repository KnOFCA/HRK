#pragma once
#include <atomic>

namespace hrk::harmony {
enum class AudioSignal { None, Interrupt, Error };

class AudioSignals {
  static constexpr unsigned interruptBit = 1, errorBit = 2;
  static_assert(std::atomic<unsigned>::is_always_lock_free);
  std::atomic<unsigned> pending_{0};
public:
  void interrupt() { pending_.fetch_or(interruptBit, std::memory_order_relaxed); }
  void error() { pending_.fetch_or(errorBit, std::memory_order_relaxed); }
  AudioSignal take() {
    const auto bits = pending_.exchange(0, std::memory_order_relaxed);
    if (bits & errorBit) return AudioSignal::Error;
    return bits & interruptBit ? AudioSignal::Interrupt : AudioSignal::None;
  }
};
} // namespace hrk::harmony
