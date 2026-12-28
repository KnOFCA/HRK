#pragma once
#include "kernel/time/time.h"
#include <algorithm>

namespace hrk {
class Calibration {
  std::array<TimeNs,16> offsets_{};
  std::array<bool,16> filled_{};
  static double median(std::array<double,16> values, size_t n) {
    std::sort(values.begin(),values.begin()+n);
    return (values[(n-1)/2]+values[n/2])/2;
  }
public:
  static constexpr TimeNs period=500*ms, duration=21*period;
  void begin(TimeNs now) {
    *this=Calibration{};
    lastProgress_=now;
    mapper_.anchor(now,0);
  }
  bool synchronize(TimeNs host,TimeNs song,TimeNs now) {
    if(host<0 || !validTime(song) || song<lastSong_)return false;
    if(song>lastSong_){lastSong_=song;lastProgress_=now;}
    if(now-lastProgress_>=500*ms)return false;
    mapper_.synchronize(host,song);
    return true;
  }
  bool consume(const RawInputEvent& raw) {
    if(raw.phase!=InputPhase::Down)return true;
    TimeNs mapped=0;
    if(mapper_.map(raw.hostTime,mapped)!=Error::Ok)return false;
    record(mapped);
    return true;
  }
  int valid=0, duplicates=0, outside=0;
  struct Result { int suggestion; double mad; bool usable; };
  void record(TimeNs song) {
    const auto beat=(song+period/2)/period;
    const auto delta=song-beat*period;
    if(beat<1 || beat>20 || std::abs(delta)>200*ms){++outside;return;}
    if(beat<=4)return;
    const size_t index=static_cast<size_t>(beat-5);
    if(filled_[index]){++duplicates;return;}
    filled_[index]=true;
    offsets_[valid++]=delta;
  }
  Result result() const {
    if(!valid)return {0,0,false};
    std::array<double,16> values{};
    for(int i=0;i<valid;++i)values[i]=static_cast<double>(offsets_[i]);
    const double center=median(values,valid);
    for(int i=0;i<valid;++i)values[i]=std::abs(values[i]-center);
    const int rounded=static_cast<int>(std::round(center/ms));
    return {rounded,median(values,valid)/ms,valid>=12 && std::abs(rounded)<=150};
  }
  static Pcm clicks() {
    Pcm pcm;
    pcm.samples.resize(21*24000*2);
    for(int beat=1;beat<=20;++beat){
      for(int n=0;n<1440;++n){
        const double phase=6.283185307179586*n*(beat<=4?660:990)/48000;
        const auto sample=static_cast<int16_t>(10000*std::sin(phase)*(1.-n/1440.));
        const size_t index=2*(beat*24000+n);
        pcm.samples[index]=pcm.samples[index+1]=sample;
      }
    }
    return pcm;
  }
private:
  ClockMapper mapper_;
  TimeNs lastProgress_=0, lastSong_=0;
};
}
