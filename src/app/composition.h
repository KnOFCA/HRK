#pragma once
#include "kernel/gameplay/session.h"
#include <memory>
namespace hrk {
class Composition {
  InputTrace trace_;
  TimingSettings settings_{};
  bool monitor_;
  const MonotonicClock* progressClock_;
  IAudioBackend& audio_;
  std::unique_ptr<IGameModule> game_; std::unique_ptr<GameplaySession> session_;
public:
  explicit Composition(IAudioBackend&, const MonotonicClock* progressClock = nullptr);
  Error selectGame(const std::string& name, bool trial=false);
  GameDescriptor descriptor() const { return game_->descriptor(); }
  Error load(const std::string& chart,const std::vector<uint8_t>& audio,RuntimeMode mode,const std::vector<uint8_t>& replay);
  bool idle() const {
    return session_->state()==SessionState::Created ||
      (session_->state()==SessionState::Finished && session_->faultCause()==FaultCause::None);
  }
  TimingSettings settings() const {return settings_;}
  Error setTiming(double input, double visual, bool preview, bool trial=false) {
    auto valid=[](double v){return std::isfinite(v) && v>=-150 && v<=150 && v==std::trunc(v);};
    if(!valid(input) || !valid(visual))return Error::InvalidArgument;
    if(!monitor_ || !idle() || trial)return Error::InvalidState;
    settings_={static_cast<int>(input),static_cast<int>(visual),preview};
    return Error::Ok;
  }
  GameplaySession& session(){return *session_;}
  InputTrace& inputTrace(){return trace_;}
  CaptureError beginCapture(TraceHeader header);
  CaptureError endCapture(){return trace_.endCapture(session_->state()==SessionState::Playing);}
  CaptureError exportCapture(const std::string& path) const{return trace_.exportCapture(path);}
};
}
