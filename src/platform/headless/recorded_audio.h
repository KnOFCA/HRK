#pragma once
#include "interface/platform/platform.h"
namespace hrk {
// Host-only exact public-query playback. Never advances or extrapolates a
// clock.
struct RecordedQuery {
  bool position = false, success = false;
  TimeNs host = 0, song = 0, value = 0;
};
struct RecordedControl {
  std::string method;
  Error result;
  AudioFailureStage stage;
  bool retrySafe;
};
class RecordedAudioBackend : public IAudioBackend {
  std::vector<RecordedQuery> queries_;
  mutable size_t cursor_ = 0;
  mutable bool mismatch_ = false;
  TimeNs duration_ = 0, grace_ = 0;
  bool reorder_;
  std::vector<RecordedControl> controls_;
  size_t index_ = 0;
  bool runtime_ = false;
  Error call(const char *method);
  Error control_ = Error::Ok;
  const RecordedQuery *next(bool position) const;

public:
  explicit RecordedAudioBackend(TimeNs grace, bool reorder = false)
      : grace_(grace), reorder_(reorder) {}
  bool reorderInputs() const override { return reorder_; }
  void action(std::vector<RecordedQuery> queries, Error control = Error::Ok);
  void script(std::vector<RecordedControl> controls) {
    runtime_ = true;
    controls_ = std::move(controls);
    index_ = 0;
  }
  AudioFailureStage failureStage() const override {
    return index_ ? controls_[index_ - 1].stage : AudioFailureStage::Other;
  }
  bool launchFailureRetrySafe() const override {
    return index_ && controls_[index_ - 1].retrySafe;
  }
  bool matched() const {
    return !mismatch_ && index_ == controls_.size() &&
           cursor_ == queries_.size();
  }
  Error load(const Pcm &pcm) override {
    duration_ = pcm.duration();
    return call("load");
  }
  Error start() override { return call("start"); }
  Error pause() override { return call("pause"); }
  Error resume() override { return call("resume"); }
  Error seek(TimeNs) override { return call("seek"); }
  void stop() override { call("stop"); }
  TimeNs position() const override;
  bool clockSample(TimeNs &host, TimeNs &song) const override;
  TimeNs duration() const override { return duration_; }
  TimeNs inputDeliveryGrace() const override { return grace_; }
};
} // namespace hrk
