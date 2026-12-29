#include "app/composition.h"
#include "platform/headless/headless.h"
#include "kernel/gameplay/session.h"
#include "kernel/resource/resource.h"
#include "kernel/audio/audio.h"
#include <iostream>
int main(int argc,char** argv){
  using namespace hrk;
  try{
    const bool autoMode=argc==5 && std::string(argv[1])=="--auto";
    const bool explicitReplay=argc==6 && std::string(argv[1])=="--replay";
    if(argc!=4 && !autoMode && !explicitReplay){std::cerr<<"Usage: hrk_headless chart.json audio.wav input.replay | --auto game chart.json audio.wav | --replay game chart.json audio.wav input.replay\n";return 2;}
    NativeFileSystem fs;
    FakeAudioBackend audio;
    Composition app(audio);
    if(autoMode || explicitReplay){
      auto selected=app.selectGame(argv[2]);
      require(selected==Error::Ok,selected);
    }
    const int firstArg=argc==4?1:3;
    auto bytes=fs.read(argv[firstArg]);
    auto e=app.load(std::string(bytes.begin(),bytes.end()),fs.read(argv[firstArg+1]),
                    autoMode?RuntimeMode::AutoPlay:RuntimeMode::Replay,
                    autoMode?std::vector<uint8_t>{}:fs.read(argv[firstArg+2]));
    require(e==Error::Ok,e);
    auto& session=app.session();
    require(session.start(0)==Error::Ok,Error::BackendFailure);
    while(session.state()==SessionState::Playing){audio.advance(16*ms);require(session.update()==Error::Ok,Error::InvalidState);}
    std::cout<<"{\"score\":"<<session.score().value<<",\"perfect\":"<<session.score().perfect<<",\"miss\":"<<session.score().miss<<",\"judgments\":[";
    bool first=true;for(const auto& j:session.judgments()){if(!first)std::cout<<',';first=false;std::cout<<"{\"id\":"<<j.entity<<",\"type\":"<<j.type<<",\"targetTime\":"<<j.targetTime<<",\"inputTime\":"<<j.inputTime<<",\"error\":"<<j.error<<'}';}std::cout<<"]}\n";
  }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}return 0;
}
