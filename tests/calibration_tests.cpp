#include "app/calibration.h"
#include "app/composition.h"
#include "platform/headless/scripted_audio.h"
#include "../tools/input-trace/runner.h"
#include <iostream>

namespace {
using namespace hrk;
using Audio=testing::ScriptedAudio;
#define CHECK(x) do { if(!(x)) throw std::runtime_error(#x); } while(false)
struct Host : MonotonicClock {
  TimeNs t=second;
  TimeNs now() const override {return t;}
};
struct Render : NullRenderBackend {
  int marks=0;
  float note=-1;
  bool visible=true;
  bool begin() override {marks=0;note=-1;return visible;}
  void sprite(const SpriteDrawCommand& cmd) override {
    if(cmd.size.x==.046f)++marks;
    if(cmd.size.x==.065f && note<0)note=cmd.position.y;
  }
};
void calibration(){
  Calibration trial;
  trial.begin(second);
  CHECK(trial.synchronize(4*second,2500*ms,4*second));
  CHECK(trial.consume({1,InputPhase::Move,{},4*second}) && !trial.valid);
  CHECK(trial.consume({1,InputPhase::Down,{},4*second}) && trial.valid==1);
  CHECK(!trial.consume({1,InputPhase::Down,{},second-1}));
  CHECK(!trial.synchronize(4*second,2500*ms,4500*ms));
  trial.begin(5*second);
  CHECK(!trial.valid && !trial.synchronize(-1,0,5*second));
  auto clicks=Calibration::clicks();
  CHECK(clicks.duration()==10500*ms);
  for(int k=1;k<=20;++k)CHECK(clicks.samples[k*48000+2]!=0);
  Calibration c;
  for(int k=1;k<=4;++k)c.record(k*500*ms);
  c.record(2300*ms-1);c.record(2300*ms);c.record(2700*ms);
  c.record(2700*ms+1);c.record(3200*ms);
  CHECK(c.valid==2 && c.duplicates==1 && c.outside==2);
  CHECK(c.result().mad==200 && !c.result().usable);
  for(int sign:{-1,1}){
    Calibration set;
    for(int j=0;j<16;++j){
      set.record((5+j)*500*ms+sign*(j%2?31:30)*ms);
      if(j==10)CHECK(!set.result().usable);
      if(j==11 || j==15){
        CHECK(set.result().suggestion==sign*31 && set.result().mad==.5 && set.result().usable);
      }
    }
    Calibration over;
    for(int j=5;j<=20;++j)over.record(j*500*ms+sign*151*ms);
    CHECK(!over.result().usable);
  }
}
const auto chart=tracecli::readFile("tests/data/charts/simple_sequence.json");
const auto wav=tracecli::readFile("tests/data/audio/short_test.wav");
const std::vector<uint8_t> bytes(wav.begin(),wav.end());
struct Fixture {
  Host host;
  Audio audio{host.t};
  Composition app{audio,&host};
  GameplaySession& s=app.session();
  Render render;
  void load(int b,int v,bool preview,bool capture=false){
    CHECK(app.setTiming(b,v,preview)==Error::Ok);
    CHECK(app.setTiming(0,0,false,true)==Error::InvalidState);
    CHECK(app.setTiming(1.5,0,false)==Error::InvalidArgument);
    CHECK(app.setTiming(NAN,0,false)==Error::InvalidArgument);
    CHECK(app.setTiming(0,-151,false)==Error::InvalidArgument);
    CHECK(app.setTiming(0,INFINITY,false)==Error::InvalidArgument);
    if(capture){
      TraceHeader h;
      h.policyVersion="v0.1.3-timing";
      h.runId=h.deviceModel=h.osVersion=h.specRevision=h.sourceRevision="host";
      h.origin="synthetic";
      h.buildMode="Debug";
#ifdef NDEBUG
      h.buildMode="Release";
#endif
      h.chartSha256=tracecli::sha256(chart);
      h.audioSha256=tracecli::sha256(wav);
      CHECK(app.beginCapture(h)==CaptureError::Ok);
    }
    CHECK(app.load(chart,bytes,RuntimeMode::Play,{})==Error::Ok);
    CHECK(app.setTiming(0,0,false)==Error::InvalidState);
    CHECK(s.start(host.t)==Error::Ok);
    CHECK(app.setTiming(0,0,false)==Error::InvalidState);
  }
  void frame(TimeNs t,Error expected=Error::Ok){
    host.t=second+t;
    audio.frame(host.t,std::min(t,audio.duration()),Audio::Sample{host.t,t});
    const auto actual=s.update();
    if(actual!=expected)throw std::runtime_error("update "+std::to_string(t)+" "+
      errorName(actual)+" expected "+errorName(expected));
  }
  void push(TimeNs m,InputPhase phase=InputPhase::Down,uint32_t id=1){
    CHECK(s.push({id,phase,{.25f,.8f},second+m})==Error::Ok);
  }
  void draw(bool ok,int expected){
    FrameSubmission f{ok,ok?monotonicNow():0};
    if(!ok)app.inputTrace().failedFrame();
    s.render(render,host.t,&f);
    CHECK(render.marks==expected);
  }
};
void replayMatrix(const GameplaySession& source){
  reference::ReferenceGame game;
  auto c=game.createChartLoader()->load(chart);
  auto pcm=decodeWav(bytes);
  auto replay=deserializeReplay(serializeReplay(source.replay()));
  FakeAudioBackend audio;
  GameplaySession s(game,audio);
  for(int hz:{30,60,90,120})for(int n=0;n<100;++n){
    CHECK(s.load(c,pcm,RuntimeMode::Replay,&replay,{n%2?150:-150,70,true})==Error::Ok);
    CHECK(s.start(0)==Error::Ok);
    TimeNs elapsed=0;
    for(int frame=1;s.state()==SessionState::Playing;++frame){
      CHECK(elapsed<=pcm.duration());
      auto now=frame*second/hz;
      audio.advance(now-elapsed);
      elapsed=now;
      CHECK(s.update()==Error::Ok);
    }
    CHECK(s.judgments()==source.judgments());
    CHECK(s.score().perfect==source.score().perfect && s.score().miss==source.score().miss &&
          s.score().value==source.score().value);
  }
}
void checkTrace(Fixture& f){
  using namespace tracecli;
  CHECK(f.app.endCapture()==CaptureError::Ok && f.app.inputTrace().summary().complete);
  Scratch scratch;
  auto file=scratch.path/"play.jsonl";
  CHECK(f.app.exportCapture(file.string())==CaptureError::Ok);
  auto records=readTrace(file);
  auto verified=runTrace(records,chart,wav,true,{},true);
  CHECK(verified.result.at("score").at("value").value=="100");
  auto reject=[&](Records invalid,const char* code){
    try{validateTrace(invalid,true);}catch(const Problem& p){CHECK(p.code==code);return;}
    throw std::runtime_error("accepted malformed timing trace");
  };
  auto bad=records;
  bad.front().at("captureConfig").object.erase("inputOffsetMs");
  reject(bad,"TraceInvalidSchema");
  bad=records;bad.front().at("provenance").at("policyVersion")="v0.1.2-runtime";
  reject(bad,"TraceUnsupportedVersion");
  bad=records;
  for(auto& r:bad)if(r.at("kind").value=="input" && !r.at("mappedSongTime").null()){
    r.at("correctedSongTime")="12";break;
  }
  reject(bad,"TraceInvalidValue");
  bad=records;
  for(auto& r:bad)if(r.at("kind").value=="timing"){
    r.at("eventSequence")="999999";break;
  }
  reject(bad,"TraceMissingReference");
  bad=records;
  for(auto& r:bad)if(r.at("kind").value=="timing" && r.at("metric").value=="preview"){
    r.at("submitHostTime")="1";break;
  }
  reject(bad,"TraceInvalidValue");
  bad=records;bad.back().at("previewDropped")="1";
  reject(bad,"TraceIncomplete");
}
auto play(int b,int v,bool preview){
  Fixture f;
  f.load(b,v,preview,preview);
  f.frame(250*ms);
  f.draw(true,0);
  CHECK(std::abs(f.render.note-(.8f-.35f*(250-v)/1000))<.00001f);
  const auto m=(500+b)*ms;
  const auto due=(540+std::max(b,0))*ms;
  f.push(m);f.push(m,InputPhase::Up);f.push(m);f.push(m,InputPhase::Down,2);
  f.frame(m);
  f.render.visible=false;
  f.draw(false,0);
  f.render.visible=true;
  f.draw(false,preview?3:0);
  f.draw(true,preview?3:0);
  f.draw(true,0);
  f.frame(due-1);
  CHECK(f.s.replay().events.empty());
  f.frame(due);
  CHECK(f.s.replay().events.size()==4 && f.s.score().perfect==1);
  for(auto& event:f.s.replay().events)CHECK(event.songTime==500*ms);
  f.push(m-1);f.frame(due+1,Error::LateInput);f.draw(true,0);
  // The previous frame advanced W by one nanosecond.
  f.push(m+1);f.frame(due+2);
  CHECK(f.s.replay().events.size()==5);
  f.draw(true,preview?1:0);
  const auto d=f.audio.duration();
  for(auto dt:{-1,0,1})f.push(d+b*ms+dt);
  if(b>0){
    f.host.t=second+d;
    f.audio.frame(f.host.t,d,Audio::Sample{f.host.t,maxTime+1});
    CHECK(f.s.update()==Error::Ok && f.s.state()==SessionState::Playing);
    f.frame(d+40*ms);
  }
  f.frame(d+(40+std::max(0,b))*ms);
  CHECK(f.s.state()==SessionState::Finished && f.s.replay().events.size()==7);
  CHECK(f.s.replay().events.back().songTime==d);
  f.draw(true,0);
  if(preview)checkTrace(f);
  if(b && !v && preview)replayMatrix(f.s);
  return std::make_tuple(f.audio.calls(),serializeReplay(f.s.replay()),f.s.judgments());
}
void shortSongs(){
  reference::ReferenceGame game;
  auto c=game.createChartLoader()->load(R"({"bpm":120,"notes":[]})");
  for(int length:{100,150})for(int offset:{-150,150}){
    Audio audio(second);
    GameplaySession s(game,audio);
    Pcm pcm;
    pcm.samples.resize(length*96);
    CHECK(s.load(c,pcm,RuntimeMode::Play,nullptr,{offset,0,true})==Error::Ok);
    CHECK(s.start(second)==Error::Ok);
    CHECK(s.push({1,InputPhase::Down,{},second+(offset>0?pcm.duration():0)})==Error::Ok);
    const auto end=pcm.duration()+(40+std::max(0,offset))*ms;
    audio.frame(second+end,pcm.duration(),Audio::Sample{second+end,end});
    CHECK(s.update()==(length<150 && offset>0?Error::InvalidArgument:Error::Ok));
    CHECK(s.replay().events.size()==(length==150?1u:0u));
    CHECK(s.state()==SessionState::Finished);
  }
}
void edges(){
  Fixture f;
  CHECK(f.app.setTiming(150,0,true)==Error::Ok);
  CHECK(f.app.load("",bytes,RuntimeMode::Play,{})!=Error::Ok);
  CHECK(f.app.settings().inputMs==150);
  f.load(150,0,true);
  f.push(150*ms-1);f.push(150*ms);
  f.frame(150*ms,Error::InvalidArgument);
  CHECK(f.s.replay().events.size()==1 && f.s.replay().events[0].songTime==0);
  f.draw(true,1);
  f.push(400*ms);CHECK(f.s.pause()==Error::Ok);
  CHECK(f.app.setTiming(0,0,false)==Error::InvalidState);
  f.draw(true,0);
  CHECK(f.s.resume(f.host.t)==Error::Ok);
  f.push(400*ms);CHECK(f.s.seek(150*ms,f.host.t)==Error::Ok);
  f.draw(true,0);
  f.push(150*ms-1);f.frame(200*ms,Error::StaleInput);
  f.draw(true,0);
  f.push(450*ms);f.s.stop();f.draw(true,0);
  Fixture fault;
  fault.load(150,0,true);
  fault.push(800*ms);
  fault.audio.failNext(Audio::Stage::Pause);
  CHECK(fault.s.pause()==Error::BackendFailure);
  fault.draw(true,0);
  CHECK(fault.app.setTiming(0,0,false)==Error::InvalidState);
  CHECK(f.app.setTiming(0,0,false)==Error::Ok);
  Fixture g;
  g.load(-150,0,true);
  g.push(maxTime-150*ms+1);g.frame(1,Error::InvalidArgument);g.draw(true,0);
  g.push(maxTime-150*ms-1);g.push(maxTime-150*ms);g.frame(2);g.draw(true,2);
  g.s.stop();
  Fixture timeout;
  timeout.load(-150,0,true);
  timeout.frame(timeout.audio.duration());
  timeout.host.t+=140*ms;
  CHECK(timeout.s.update()==Error::BackendFailure);
  CHECK(timeout.s.faultCause()==FaultCause::EofTimeout);
  Fixture full;
  full.load(-150,0,true);
  for(int n=0;n<2047;++n)full.push(500*ms);
  full.frame(499*ms);
  CHECK(full.s.diagnostics().pendingPeak==2047);
  full.push(500*ms);
  full.frame(500*ms);
  full.push(501*ms);
  full.frame(501*ms,Error::QueueFull);
  CHECK(full.s.diagnostics().reorderDropped==1 && full.s.diagnostics().previewDropped==1);
  full.draw(true,2048);
  full.draw(true,0);
  full.frame(690*ms);
  CHECK(full.s.replay().events.size()==2048);
  Fixture changed;
  changed.load(30,0,true,true);
  changed.s.stop();
  CHECK(changed.app.setTiming(0,0,false)==Error::Ok);
  CHECK(changed.app.load(chart,bytes,RuntimeMode::Play,{})==Error::Ok);
  CHECK(changed.app.endCapture()==CaptureError::Ok && !changed.app.inputTrace().summary().complete);
}
}
int main(){
  try{
    calibration();shortSongs();edges();
    for(int b:{-150,0,150})for(int v:{-150,0,150}){
      auto off=play(b,v,false);
      CHECK(play(b,v,true)==off);
    }
    std::cout<<"Calibration, timing, feedback and Replay PASS\n";
  }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
