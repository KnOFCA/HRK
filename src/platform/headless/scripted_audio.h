#pragma once
#include "interface/platform/platform.h"
#include <optional>
#include <stdexcept>

namespace hrk::testing {

// Host-only model of the destructive release/create/restart sequence.
class ScriptedAudio final : public IAudioBackend {
public:
  enum class Stage { Create, Start, Resume, Restart, Pause, Release, Position, Sample };
  struct Sample {
    TimeNs host, song;
    bool operator==(const Sample& other) const { return host == other.host && song == other.song; }
  };
  struct Call {
    Stage stage;
    bool success, live, running;
    TimeNs host, position;
    std::optional<Sample> sample;
    bool operator==(const Call& c) const {
      return stage == c.stage && success == c.success && live == c.live &&
             running == c.running && host == c.host && position == c.position &&
             sample == c.sample;
    }
  };

  explicit ScriptedAudio(TimeNs initialHost) : host_(initialHost) {}
  TimeNs host() const { return host_; }
  bool live() const { return live_; }
  bool running() const { return running_; }
  const std::vector<Call>& calls() const { return calls_; }

  // Fail the next matching control stage. Unconsumed failures are test errors.
  void failNext(Stage stage) {
    if (failure_ || stage == Stage::Release || stage == Stage::Position || stage == Stage::Sample)
      throw std::logic_error("invalid control injection");
    failure_ = stage;
  }
  bool pendingFailure() const { return failure_.has_value(); }

  void advanceHost(TimeNs host) {
    if (host < host_) throw std::logic_error("host clock regressed");
    host_ = host;
  }

  // Position and clockSample are independent public queries. A missing position
  // timestamp retains the last value. A valid frozen position is also possible.
  void frame(TimeNs host, std::optional<TimeNs> position, std::optional<Sample> sample) {
    if (!running_ || (position && (*position < position_ || *position > duration_)))
      throw std::logic_error("invalid virtual frame");
    advanceHost(host);
    positionValid_ = position.has_value();
    if (position) position_ = *position;
    sample_ = sample;
  }
  Error load(const Pcm& pcm) override {
    stop();
    duration_ = pcm.duration();
    return create();
  }
  Error start() override { return launch(Stage::Start); }
  Error resume() override { return launch(Stage::Resume); }
  AudioFailureStage failureStage() const override {
    switch (calls_.back().stage) {
      case Stage::Create: return AudioFailureStage::Create;
      case Stage::Start: return AudioFailureStage::Start;
      case Stage::Resume: return AudioFailureStage::Resume;
      case Stage::Restart: return AudioFailureStage::Restart;
      case Stage::Pause: return AudioFailureStage::Pause;
      default: return AudioFailureStage::Other;
    }
  }
  bool retrySafe = true;
  bool launchFailureRetrySafe() const override { return retrySafe && live_ && !running_; }
  Error pause() override {
    const bool ok = running_ && succeeds(Stage::Pause);
    if (ok) running_ = false;
    record(Stage::Pause, ok);
    return ok ? Error::Ok : Error::BackendFailure;
  }
  Error seek(TimeNs target) override {
    if (!validTime(target) || target > duration_) return Error::InvalidArgument;
    const bool restart = running_;
    stop();
    position_ = target;
    const Error result = create();
    if (result != Error::Ok || !restart) return result;
    return launch(Stage::Restart);
  }
  void stop() override {
    running_ = false;
    if (live_) {
      live_ = false;
      record(Stage::Release, true);
    }
    position_ = 0;
    positionValid_ = true;
    sample_.reset();
  }
  TimeNs position() const override {
    record(Stage::Position, positionValid_);
    return position_;
  }
  bool clockSample(TimeNs& host, TimeNs& song) const override {
    const bool ok = running_ && sample_.has_value();
    record(Stage::Sample, ok);
    if (!ok) return false;
    host = sample_->host;
    song = sample_->song;
    return true;
  }
  TimeNs duration() const override { return duration_; }
  bool reorderInputs() const override { return true; }
  TimeNs inputDeliveryGrace() const override { return 40 * ms; }

private:
  bool succeeds(Stage stage) {
    if (failure_ != stage) return true;
    failure_.reset();
    return false;
  }
  void record(Stage stage, bool ok) const {
    calls_.push_back({stage, ok, live_, running_, host_, position_,
                      stage == Stage::Sample && ok ? sample_ : std::nullopt});
  }
  Error create() {
    live_ = succeeds(Stage::Create);
    record(Stage::Create, live_);
    return live_ ? Error::Ok : Error::BackendFailure;
  }
  Error launch(Stage stage) {
    running_ = live_ && succeeds(stage);
    record(stage, running_);
    return running_ ? Error::Ok : Error::BackendFailure;
  }

  TimeNs host_, position_ = 0, duration_ = 0;
  bool live_ = false, running_ = false, positionValid_ = true;
  std::optional<Stage> failure_;
  std::optional<Sample> sample_;
  mutable std::vector<Call> calls_;
};

} // namespace hrk::testing
