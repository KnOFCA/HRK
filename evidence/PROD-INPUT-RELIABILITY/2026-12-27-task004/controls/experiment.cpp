// Run-specific offline experiment. Compile against the TASK-004 source baseline.
#define main trace_cli_main
#include "tools/input-trace/main.cpp"
#undef main
using namespace tracecli;
int main(int argc,char** argv) try {
  if(argc!=5)return 2;
  auto source=readTrace(argv[1]);
  auto chart=readFile(argv[2]), audio=readFile(argv[3]);
  std::filesystem::path out(argv[4]);
  std::filesystem::create_directories(out);
  runTrace(source,chart,audio);
  source.front().at("provenance").at("origin")="synthetic";
  std::map<std::string,int64_t> gaps;
  for(auto& r:source)if(r.at("kind").value=="input" && r.at("error").value=="LateInput")
    gaps[r.at("eventSequence").value]=intValue(r.at("watermarkBefore"))-intValue(r.at("mappedSongTime"));
  for(std::string name:{"raw","sample","both","minus-one","pair","clock-pair"}){
    Records v;
    bool pair=name=="pair" || name=="clock-pair";
    auto ids=name=="pair"?std::set<std::string>{"353","354"}:std::set<std::string>{"734","735"};
    auto actions=name=="pair"?std::set<std::string>{"1","446","968","2673"}:std::set<std::string>{"1","446","1703","1708","2673"};
    for(auto r:source){
      auto kind=r.at("kind").value;
      if(kind=="input"){
        auto id=r.at("eventSequence").value;
        if(pair && !ids.count(id))continue;
        if(!pair && name!="sample" && gaps.count(id) && id!="735")
          r.at("rawHostTime")=std::to_string(intValue(r.at("rawHostTime"))+gaps.at(id)-(name=="minus-one"));
      }else if(pair && kind!="header" && kind!="summary" && !actions.count(r.at("actionSequence").value))continue;
      if(!pair && name!="raw" && r.at("recordSequence").value=="8017")
        r.at("sampleSongTime")=std::to_string(intValue(r.at("sampleSongTime"))+gaps.at("735")-(name=="minus-one"));
      v.push_back(r);
    }
    if(pair){
      std::map<std::string,std::string> mapping;
      v=subset(v,"","",mapping);
      for(auto& m:mapping)std::cout<<name<<" "<<m.first<<" -> "<<m.second<<"\n";
    }
    auto trial=runTrace(v,chart,audio,false);
    auto verified=runTrace(trial.trace,chart,audio);
    writeNew(out/(name+".jsonl"),jsonl(trial.trace));
    writeNew(out/(name+".json"),dump(verified.result)+"\n");
    std::cout<<name<<" "<<dump(trial.trace.back())<<std::endl;
    if(pair)minimize(trial.trace,chart,audio,name=="pair"?"354":"735",out/(name+"-min"));
  }
  return 0;
}catch(const Problem& p){std::cerr<<dump(failure(p));return 1;}

