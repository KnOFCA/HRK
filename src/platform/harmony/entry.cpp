#include "platform/harmony/backend.h"
#include "app/composition.h"
#include "app/calibration.h"
#include "app/runtime_control.h"
#include "kernel/diagnostics/frames.h"
#include <napi/native_api.h>
#include <mutex>
#include <cstring>
#include <sstream>
namespace {
using namespace hrk;using namespace hrk::harmony;
struct ControlObservation {
 GameplaySession& session;InputTrace::Scope scope;Error result=Error::Ok;
 ControlObservation(GameplaySession& s,TraceOperation op,TimeNs target=0):session(s),scope(s.trace(),op,monotonicNow(),target){}
 ~ControlObservation(){
   if (scope.trace && (scope.begin.data.boundary.operation == TraceOperation::SurfaceCreate ||
                       scope.begin.data.boundary.operation == TraceOperation::SurfaceResize))
     scope.trace->platformResult(result);
   session.finishTrace(scope,result);
 }
};
struct State {
 std::mutex control;OHAudioBackend audio;HarmonyInputBackend input;GlesRenderBackend render;
 HarmonyInputBackend trialInput;
 std::unique_ptr<OHAudioBackend> trialAudio;
 Calibration calibration;
 std::atomic<bool> trying{false};
 int visual=0;
 bool complete=false, interrupted=false;
 void endTrial(bool success){
   trying=false;
   trialAudio.reset();
   complete=success;
   interrupted=!success;
 }
 Error startTrial(int offset){
   if(!app.idle() || trying || !component || app.inputTrace().active())return Error::InvalidState;
   complete=interrupted=false;
   calibration={};
   visual=offset;
   audio.stop();
   trialInput.clear();
   try {
     trialAudio=std::make_unique<OHAudioBackend>();
     trialAudio->watchRoute();
     if(trialAudio->load(Calibration::clicks())!=Error::Ok || trialAudio->start()!=Error::Ok){
       endTrial(false);return Error::BackendFailure;
     }
   } catch(...) {endTrial(false);return Error::BackendFailure;}
   calibration.begin(monotonicNow());
   trying=true;
   return Error::Ok;
 }
 void trialFrame(){
   TimeNs host=0,song=0;
   if(trialAudio->takeSignal()!=AudioSignal::None || !trialAudio->clockSample(host,song) ||
      !calibration.synchronize(host,song,monotonicNow())){endTrial(false);return;}
   RawInputEvent raw;
   while(trialInput.poll(raw)){
     if(!calibration.consume(raw)){endTrial(false);return;}
   }
   if(song>=Calibration::duration){endTrial(true);return;}
   if(render.begin()){
     const auto t=std::clamp(song+visual*ms,TimeNs{0},Calibration::duration);
     const auto beat=(t+Calibration::period/2)/Calibration::period;
     const bool pulse=beat>=1 && beat<=20 && std::abs(t-beat*Calibration::period)<55*ms;
     render.clear({.04f,.09f,.15f,1});
     const float size=pulse?.28f:.17f;
     render.sprite({{.5f,.5f},{size,size},beat<=4?Color{1,.72f,.25f,1}:Color{.2f,.88f,.76f,1}});
     render.sprite({{.5f,.88f},{static_cast<float>(song)/Calibration::duration,.012f},{.6f,.9f,1,1}});
     render.end();
   }
 }
 FrameCapture capture;HarmonyFrameScheduler scheduler;
 MonotonicClock progressClock;bool spatial()const{return app.descriptor().id==3 || app.descriptor().id==4;}
 Composition app{audio, &progressClock};
 uint64_t surfaceCreates=0,surfaceDestroys=0,surfaceResizes=0;OH_NativeXComponent* component=nullptr;Error lastError=Error::Ok;std::atomic<uint64_t> skippedFrames{0};
 State(){input.setTrace(&app.inputTrace());render.setTrace(&app.inputTrace());}

 Error dispatch(TraceOperation op, std::optional<TimeNs> target = std::nullopt) {
   if(trying){
     if(op==TraceOperation::Background || op==TraceOperation::Stop || op==TraceOperation::SurfaceDestroy)
       endTrial(false);
     else return Error::InvalidState;
   }
   if(spatial() && (op==TraceOperation::Start || op==TraceOperation::Resume) &&
      (!component || !render.supportsTriangles()))return lastError=Error::BackendFailure;
   lastError = runControl(app.session(), input, op, monotonicNow(), target, [&] {
     if (op == TraceOperation::SurfaceDestroy) {
       render.destroy();
       component = nullptr;
       ++surfaceDestroys;
       return Error::Ok;
     }
     if (op == TraceOperation::Measure) {
       capture.start(monotonicNow());
       return Error::Ok;
     }
     if (!component) return Error::InvalidArgument;
     OH_NativeXComponent_ExpectedRateRange range{120,120,120};
     return OH_NativeXComponent_SetExpectedFrameRateRange(component, &range) ==
            OH_NATIVEXCOMPONENT_RESULT_SUCCESS ? Error::Ok : Error::BackendFailure;
   });
   return lastError;
 }
};
State& state(){static State value;return value;}
void frame(OH_NativeXComponent*,uint64_t timestamp,uint64_t){
 auto& v=state();std::unique_lock<std::mutex> guard(v.control,std::try_to_lock);if(!guard.owns_lock()){++v.skippedFrames;return;}
 if(v.trying){v.trialFrame();return;}
 auto& s=v.app.session();v.capture.observe(static_cast<TimeNs>(timestamp));
 const auto signal = v.audio.takeSignal();
 if (signal != AudioSignal::None)
   v.dispatch(signal == AudioSignal::Error ? TraceOperation::AudioError : TraceOperation::AudioInterrupt);
 for(;;){InputEnvelope event;if(!v.input.pollTraced(event))break;InputTrace::Transfer action(&v.app.inputTrace());v.app.inputTrace().platformPoll(event);if(s.state()==SessionState::Playing){auto error=s.pushTraced(event);if(error!=Error::Ok && error!=Error::InvalidState)v.lastError=error;}else v.app.inputTrace().cleared(event,TraceReason::InactiveDrain);}
 if(s.state()==SessionState::Playing){
   const auto error=s.update(&v.input.queue());
   if(error!=Error::Ok)v.lastError=error;
 }
 if(v.spatial() && (!v.component || !v.render.width() || !v.render.height()))return;
 const auto draw=s.render(v.render,static_cast<TimeNs>(timestamp),&v.render.submission);
 if(v.spatial() && draw!=Error::Ok){
   if(s.state()!=SessionState::Finished){s.stop();v.input.clear();}
   if(v.app.inputTrace().active())v.app.inputTrace().issue(CaptureError::TraceIncomplete);
   v.lastError=draw;
 }
}
void created(OH_NativeXComponent* component,void* window){
 auto& v=state();std::lock_guard<std::mutex> guard(v.control);uint64_t w=0,h=0;
 ControlObservation observe(v.app.session(),TraceOperation::SurfaceCreate);
 v.component=component;
 if(OH_NativeXComponent_GetXComponentSize(component,window,&w,&h)!=OH_NATIVEXCOMPONENT_RESULT_SUCCESS || !v.render.create(window,static_cast<uint32_t>(w),static_cast<uint32_t>(h))){v.lastError=Error::BackendFailure;observe.result=v.lastError;return;}
 ++v.surfaceCreates;OH_NativeXComponent_ExpectedRateRange range{60,60,60};
 if(OH_NativeXComponent_SetExpectedFrameRateRange(component,&range)!=OH_NATIVEXCOMPONENT_RESULT_SUCCESS || OH_NativeXComponent_RegisterOnFrameCallback(component,frame)!=OH_NATIVEXCOMPONENT_RESULT_SUCCESS){v.lastError=Error::BackendFailure;observe.result=v.lastError;}
}
void changed(OH_NativeXComponent* component,void* window){auto& v=state();std::lock_guard<std::mutex> guard(v.control);ControlObservation observe(v.app.session(),TraceOperation::SurfaceResize);++v.surfaceResizes;uint64_t w=0,h=0;if(OH_NativeXComponent_GetXComponentSize(component,window,&w,&h)!=OH_NATIVEXCOMPONENT_RESULT_SUCCESS){
   w=h=0;observe.result=v.lastError=Error::BackendFailure;
 }
 if(v.spatial()){
   v.input.clear();
   if((!w || !h) && v.app.session().state()==SessionState::Playing)v.dispatch(TraceOperation::Pause);
 }
 v.render.resize(static_cast<uint32_t>(w),static_cast<uint32_t>(h));}
void destroyed(OH_NativeXComponent* component,void*) {
 OH_NativeXComponent_UnregisterOnFrameCallback(component);
 auto& v=state();
 std::lock_guard<std::mutex> guard(v.control);
 v.dispatch(TraceOperation::SurfaceDestroy);
}
void touched(OH_NativeXComponent* c,void* w){
 auto& v=state();
 std::lock_guard<std::mutex> guard(v.control);
 if(!v.trying && v.spatial()){
   if(c==v.component && v.render.supportsTriangles())v.input.touch(c,w,v.render.width(),v.render.height());
 }else (v.trying.load()?v.trialInput:v.input).touch(c,w);
}
napi_value string(napi_env env,const std::string& text){napi_value v=nullptr;napi_create_string_utf8(env,text.c_str(),text.size(),&v);return v;}
std::string readString(napi_env env,napi_value v,size_t limit=16*1024*1024){size_t n=0;require(napi_get_value_string_utf8(env,v,nullptr,0,&n)==napi_ok && n<=limit,Error::InvalidArgument);std::string s(n+1,'\0');require(napi_get_value_string_utf8(env,v,s.data(),s.size(),&n)==napi_ok,Error::InvalidArgument);s.resize(n);return s;}
std::vector<uint8_t> readBuffer(napi_env env,napi_value v){void* p=nullptr;size_t n=0;require(napi_get_arraybuffer_info(env,v,&p,&n)==napi_ok && n<=128*1024*1024,Error::InvalidArgument);if(!n)return {};return {static_cast<uint8_t*>(p),static_cast<uint8_t*>(p)+n};}
napi_value setTiming(napi_env env,napi_callback_info info){
 size_t count=4;napi_value args[4];double b=0,d=0;bool preview=false;
 if(napi_get_cb_info(env,info,&count,args,nullptr,nullptr)!=napi_ok || count!=3 ||
    napi_get_value_double(env,args[0],&b)!=napi_ok || napi_get_value_double(env,args[1],&d)!=napi_ok ||
    napi_get_value_bool(env,args[2],&preview)!=napi_ok)return string(env,"InvalidArgument");
 auto& v=state();std::lock_guard<std::mutex> guard(v.control);
 return string(env,errorName(v.app.setTiming(b,d,preview,v.trying)));
}
napi_value trial(napi_env env,napi_callback_info info){
 size_t count=2;napi_value args[2];double visual=0;
 if(napi_get_cb_info(env,info,&count,args,nullptr,nullptr)!=napi_ok || count>1)
   return string(env,"InvalidArgument");
 auto& v=state();std::lock_guard<std::mutex> guard(v.control);
 if(!count){
   if(v.trying)v.endTrial(false);
   v.complete=v.interrupted=false;
   return string(env,"Ok");
 }
 if(napi_get_value_double(env,args[0],&visual)!=napi_ok || !std::isfinite(visual) ||
    std::trunc(visual)!=visual || std::abs(visual)>150)return string(env,"InvalidArgument");
 return string(env,errorName(v.startTrial(static_cast<int>(visual))));
}
napi_value timingStatus(napi_env env,napi_callback_info){
 auto& v=state();std::lock_guard<std::mutex> guard(v.control);
 const auto settings=v.app.settings();
 const auto& c=v.calibration;
 const auto result=c.result();
 std::ostringstream out;out.imbue(std::locale::classic());out<<std::boolalpha
   <<"{\"input\":"<<settings.inputMs<<",\"visual\":"<<settings.visualMs<<",\"preview\":"<<settings.preview
   <<",\"running\":"<<v.trying.load()<<",\"complete\":"<<v.complete<<",\"interrupted\":"<<v.interrupted
   <<",\"valid\":"<<c.valid<<",\"duplicates\":"<<c.duplicates<<",\"outside\":"<<c.outside
   <<",\"mad\":"<<result.mad<<",\"suggestion\":"<<result.suggestion
   <<",\"usable\":"<<(v.complete && result.usable)<<"}";
 return string(env,out.str());
}
napi_value selectGame(napi_env env,napi_callback_info info){
 try{
  size_t count=1;napi_value args[1];
  require(napi_get_cb_info(env,info,&count,args,nullptr,nullptr)==napi_ok && count==1,Error::InvalidArgument);
  const auto name=readString(env,args[0],32);
  auto& v=state();std::lock_guard<std::mutex> guard(v.control);
  v.lastError=v.app.selectGame(name,v.trying.load());
  if(v.lastError==Error::Ok)v.input.clear();
  return string(env,errorName(v.lastError));
 }catch(const std::exception& e){return string(env,e.what());}
}
napi_value initialize(napi_env env,napi_callback_info info){
 try{size_t count=5;napi_value args[5];require(napi_get_cb_info(env,info,&count,args,nullptr,nullptr)==napi_ok && count>=4,Error::InvalidArgument);
  bool enabled=true;
  if(count==5)require(napi_get_value_bool(env,args[4],&enabled)==napi_ok,Error::InvalidArgument);
  auto chart=readString(env,args[0]);auto bytes=readBuffer(env,args[1]);auto replay=readBuffer(env,args[3]);int32_t mode=0;require(napi_get_value_int32(env,args[2],&mode)==napi_ok && mode>=0 && mode<=2,Error::InvalidArgument);
  auto& v=state();std::lock_guard<std::mutex> guard(v.control);
  if(v.trying)return string(env,"InvalidState");
  ControlObservation observe(v.app.session(),TraceOperation::Load);v.app.session().stop();v.input.clear();v.lastError=v.spatial() && !v.render.supportsTriangles()?Error::BackendFailure:v.app.load(chart,bytes,static_cast<RuntimeMode>(mode),replay);
  if(v.lastError==Error::Ok)v.app.session().showFeedback(enabled);
  observe.result=v.lastError;return string(env,errorName(v.lastError));
 }catch(const std::exception& e){return string(env,e.what());}
}
napi_value command(napi_env env,napi_callback_info info){
 try{size_t count=2;napi_value args[2];require(napi_get_cb_info(env,info,&count,args,nullptr,nullptr)==napi_ok && count>=1,Error::InvalidArgument);auto name=readString(env,args[0]);
  auto& v=state();
  std::lock_guard<std::mutex> guard(v.control);
  const auto op = commandOperation(name);
  std::optional<TimeNs> target;
  if (op == TraceOperation::Seek && count == 2) {
    double value = 0;
    if (napi_get_value_double(env,args[1],&value) == napi_ok && std::isfinite(value) &&
        value >= 0 && value <= 86400)
      target = static_cast<TimeNs>(value * second);
  }
  return string(env, errorName(v.dispatch(op, target)));
 }catch(const std::exception& e){return string(env,e.what());}
}
napi_value status(napi_env env,napi_callback_info){
 auto& v=state();std::lock_guard<std::mutex> guard(v.control);auto& s=v.app.session();auto score=s.score();auto d=s.diagnostics();
 std::ostringstream out;out.imbue(std::locale::classic());out<<"{\"time\":"<<seconds(s.time())<<",\"state\":"<<static_cast<int>(s.state())<<",\"score\":"<<score.value<<",\"perfect\":"<<score.perfect<<",\"miss\":"<<score.miss<<",\"fps\":"<<d.fps<<",\"frames\":"<<d.frames<<",\"inputs\":"<<d.inputs<<",\"rejected\":"<<d.rejectedInputs<<",\"pendingPeak\":"<<d.pendingPeak<<",\"previewDropped\":"<<d.previewDropped<<",\"maxInputDelayMs\":"<<milliseconds(d.maxInputDelay)<<",\"overflow\":"<<v.input.dropped()+s.overflowCount()<<",\"error\":\""<<errorName(v.lastError)<<"\""
   <<",\"faultCause\":\""<<faultName(s.faultCause())<<"\""
   <<",\"pauseFailed\":"<<(s.pauseFailed()?"true":"false")<<"}";
 return string(env,out.str());
}
napi_value replayBuffer(napi_env env,const GameplaySession& session){
 const auto bytes=serializeReplay(session.replay());
 void* buffer=nullptr;
 napi_value result=nullptr;
 require(napi_create_arraybuffer(env,bytes.size(),&buffer,&result)==napi_ok,Error::InvalidArgument);
 std::memcpy(buffer,bytes.data(),bytes.size());
 return result;
}
napi_value exportReplay(napi_env env,napi_callback_info){
 try{auto& v=state();std::lock_guard<std::mutex> guard(v.control);return replayBuffer(env,v.app.session());
 }catch(const std::exception& e){napi_throw_error(env,nullptr,e.what());return nullptr;}
}
napi_value resultText(napi_env env,State& v){
 auto& s=v.app.session();auto score=s.score();
 std::ostringstream out;out<<"{";
 if(v.spatial()){
   out<<"\"reasons\":[";
   for(size_t i=0;i<s.judgments().size();++i){if(i)out<<',';out<<'"'<<s.feedbackPage(i)<<'"';}
   out<<"],";
 }
 if(v.app.descriptor().replayVersion==2){
   out<<"\"committedRecords\":\""<<s.committedRecords()<<"\",\"watermark\":\""<<s.committedTime()<<"\",";
 }
 out<<"\"score\":"<<score.value<<",\"perfect\":"<<score.perfect<<",\"miss\":"<<score.miss<<",\"judgments\":[";
 bool first=true;for(const auto& j:s.judgments()){if(!first)out<<',';first=false;out<<"{\"id\":"<<j.entity<<",\"type\":"<<j.type<<",\"targetTime\":"<<j.targetTime<<",\"inputTime\":"<<j.inputTime<<",\"error\":"<<j.error<<'}';}out<<"]}";return string(env,out.str());
}
napi_value exportResult(napi_env env,napi_callback_info){
 auto& v=state();std::lock_guard<std::mutex> guard(v.control);
 return resultText(env,v);
}
napi_value exportSnapshot(napi_env env,napi_callback_info){
 try{
  auto& v=state();
  std::lock_guard<std::mutex> guard(v.control);
  auto& session=v.app.session();
  require(session.state()!=SessionState::Created && session.state()!=SessionState::Loading,Error::InvalidState);
  napi_value snapshot=nullptr;
  require(napi_create_object(env,&snapshot)==napi_ok &&
          napi_set_named_property(env,snapshot,"replay",replayBuffer(env,session))==napi_ok &&
          napi_set_named_property(env,snapshot,"result",resultText(env,v))==napi_ok,Error::BackendFailure);
  return snapshot;
 }catch(const std::exception& e){napi_throw_error(env,nullptr,e.what());return nullptr;}
}
napi_value feedbackPage(napi_env env,napi_callback_info info){
 try{
  size_t count=1;napi_value arg;uint32_t index=0;
  require(napi_get_cb_info(env,info,&count,&arg,nullptr,nullptr)==napi_ok && count==1 &&
          napi_get_value_uint32(env,arg,&index)==napi_ok,Error::InvalidArgument);
  auto& v=state();std::lock_guard<std::mutex> guard(v.control);
  auto& s=v.app.session();
  if(s.state()!=SessionState::Finished || !s.feedback())return string(env,"");
  if(v.spatial() && index<s.judgments().size()){
    auto j=s.judgments()[index];
    const auto code=s.feedbackPage(index);
    const char* reason=code=="InsufficientGesture"?"甩动距离或方向不足":code=="Hit"?(v.app.descriptor().id==4?"命中":"跟踪完成"):code=="StartTimeout"?"错过起点":
      code=="TrackingLost"?"偏离轨迹":code=="EarlyUp"?"提前松开":code=="OffTarget"?"松开位置偏离":
      code=="Cancel"?"触摸取消":code=="EndTimeout"?"未及时松开":"操作中断";
    return string(env,(v.app.descriptor().id==4?"对象 ":"轨迹 ")+std::to_string(j.entity)+(j.type==1?" · PERFECT · ":" · MISS · ")+reason);
  }
  return string(env,s.feedbackPage(index));
 }catch(const std::exception&){return string(env,"判定反馈不可用");}
}
napi_value exportMetrics(napi_env env,napi_callback_info){
 auto& v=state();std::lock_guard<std::mutex> guard(v.control);std::ostringstream out;out.imbue(std::locale::classic());
 out<<"{\"complete\":"<<(v.capture.complete()?"true":"false")<<",\"durationSeconds\":"<<v.capture.elapsed()<<",\"preStartFrames\":"<<v.capture.beforeStart()<<",\"maxLeadMs\":"<<v.capture.maxLeadMs()<<",\"intervals\":"<<v.capture.count()<<",\"p95Ms\":"<<v.capture.p95ms()<<",\"lowestFps\":"<<v.capture.lowestFps()<<",\"skippedFrames\":"<<v.skippedFrames.load()<<",\"surfaceCreates\":"<<v.surfaceCreates<<",\"surfaceDestroys\":"<<v.surfaceDestroys<<",\"surfaceResizes\":"<<v.surfaceResizes<<",\"width\":"<<v.render.width()<<",\"height\":"<<v.render.height()<<",\"maxGapMs\":"<<v.capture.maxGapMs()<<",\"fpsBuckets\":[";bool first=true;for(auto fps:v.capture.buckets()){if(!first)out<<',';first=false;out<<fps;}out<<"]}";return string(env,out.str());
}
// Metadata is supplied by the diagnostic caller before initialize/load. No device
// or revision identity is guessed here, and the requested refresh rate is not used.
napi_value beginCapture(napi_env env,napi_callback_info info){
 try{
  size_t count=1;napi_value args[1];require(napi_get_cb_info(env,info,&count,args,nullptr,nullptr)==napi_ok && count==1,Error::InvalidArgument);
  auto field=[&](const char* name){napi_value value=nullptr;require(napi_get_named_property(env,args[0],name,&value)==napi_ok,Error::InvalidArgument);return readString(env,value,256);};
  TraceHeader h;h.runId=field("runId");h.sourceRevision=field("sourceRevision");h.specRevision=field("specRevision");h.policyVersion=field("policyVersion");h.buildMode=field("buildMode");h.deviceModel=field("deviceModel");h.osVersion=field("osVersion");h.chartSha256=field("chartSha256");h.audioSha256=field("audioSha256");h.origin=field("origin");
  napi_value refresh=nullptr;napi_valuetype type=napi_undefined;require(napi_get_named_property(env,args[0],"actualRefreshHz",&refresh)==napi_ok && napi_typeof(env,refresh,&type)==napi_ok,Error::InvalidArgument);
  if(type!=napi_null)require(napi_get_value_double(env,refresh,&h.actualRefreshHz)==napi_ok && h.actualRefreshHz>0,Error::InvalidArgument);
  auto& v=state();std::lock_guard<std::mutex> guard(v.control);if(v.trying)return string(env,"CaptureInvalidState");h.inputDeliveryGrace=v.audio.inputDeliveryGrace();return string(env,captureErrorName(v.app.beginCapture(h)));
 }catch(const std::exception&){return string(env,captureErrorName(CaptureError::CaptureInvalidState));}
}
napi_value endCapture(napi_env env,napi_callback_info){auto& v=state();std::lock_guard<std::mutex> guard(v.control);return string(env,captureErrorName(v.app.endCapture()));}
napi_value exportCapture(napi_env env,napi_callback_info info){
 try{size_t count=1;napi_value args[1];require(napi_get_cb_info(env,info,&count,args,nullptr,nullptr)==napi_ok && count==1,Error::InvalidArgument);const auto path=readString(env,args[0],4096);auto& v=state();std::lock_guard<std::mutex> guard(v.control);return string(env,captureErrorName(v.app.exportCapture(path)));}
 catch(const std::exception&){return string(env,captureErrorName(CaptureError::CaptureExportFailed));}
}
napi_value init(napi_env env,napi_value exports){
 napi_property_descriptor properties[]={
   {"feedbackPage",nullptr,feedbackPage,nullptr,nullptr,nullptr,napi_default,nullptr},
   {"setTiming",nullptr,setTiming,nullptr,nullptr,nullptr,napi_default,nullptr},
   {"exportSnapshot",nullptr,exportSnapshot,nullptr,nullptr,nullptr,napi_default,nullptr},
   {"selectGame",nullptr,selectGame,nullptr,nullptr,nullptr,napi_default,nullptr},
   {"trial",nullptr,trial,nullptr,nullptr,nullptr,napi_default,nullptr},
   {"timingStatus",nullptr,timingStatus,nullptr,nullptr,nullptr,napi_default,nullptr},
   {"initialize",nullptr,initialize,nullptr,nullptr,nullptr,napi_default,nullptr},{"command",nullptr,command,nullptr,nullptr,nullptr,napi_default,nullptr},{"status",nullptr,status,nullptr,nullptr,nullptr,napi_default,nullptr},{"exportReplay",nullptr,exportReplay,nullptr,nullptr,nullptr,napi_default,nullptr},{"exportResult",nullptr,exportResult,nullptr,nullptr,nullptr,napi_default,nullptr},{"exportMetrics",nullptr,exportMetrics,nullptr,nullptr,nullptr,napi_default,nullptr},{"beginCapture",nullptr,beginCapture,nullptr,nullptr,nullptr,napi_default,nullptr},{"endCapture",nullptr,endCapture,nullptr,nullptr,nullptr,napi_default,nullptr},{"exportCapture",nullptr,exportCapture,nullptr,nullptr,nullptr,napi_default,nullptr}};
 napi_define_properties(env,exports,sizeof(properties)/sizeof(properties[0]),properties);
 napi_value object=nullptr;OH_NativeXComponent* component=nullptr;
 if(napi_get_named_property(env,exports,OH_NATIVE_XCOMPONENT_OBJ,&object)==napi_ok && napi_unwrap(env,object,reinterpret_cast<void**>(&component))==napi_ok && component){
  static OH_NativeXComponent_Callback callbacks{created,changed,destroyed,touched};OH_NativeXComponent_RegisterCallback(component,&callbacks);
 }
 return exports;
}
}
static napi_module module={1,0,nullptr,init,"hrk_entry",nullptr,{nullptr,nullptr,nullptr,nullptr}};
extern "C" __attribute__((constructor)) void RegisterHRK(){napi_module_register(&module);}
