#include "app/composition.h"
#include "platform/headless/headless.h"
#include "kernel/resource/resource.h"
#include <iostream>
using namespace hrk;
int main(int argc,char**argv) {
  if(argc!=2)return 1;
  NativeFileSystem fs;
  const auto bytes=fs.read("tests/data/charts/mania_mixed.json");
  const auto pcm=fs.read("src/app/harmony/entry/src/main/resources/rawfile/mania_clicks.wav");
  FakeAudioBackend audio;
  Composition app(audio);
  require(app.selectGame("mania")==Error::Ok,Error::InvalidArgument);
  require(app.load(std::string(bytes.begin(),bytes.end()),pcm,RuntimeMode::Replay,fs.read(argv[1]))==Error::Ok,Error::ReplayInvalid);
  auto &s=app.session();
  require(s.start(0)==Error::Ok,Error::BackendFailure);
  while(s.state()==SessionState::Playing){audio.advance(16*ms);require(s.update()==Error::Ok,Error::InvalidState);}
  for(size_t i=0;i<s.judgments().size();++i)std::cout<<s.feedbackPage(i)<<'\0';
}
