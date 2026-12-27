#include "../tools/input-trace/runner.h"
#include <iostream>

int main(int argc,char** argv){
  using namespace tracecli;
  if(argc!=4)return 2;
  try{
    auto source=readTrace(argv[1]);
    const auto chart=readFile(argv[2]),audio=readFile(argv[3]);
    auto old=runTrace(source,chart,audio);
    auto& header=source.front();
    header.at("captureConfig").at("policy")="v0.1.1-reorder";
    header.at("provenance").at("policyVersion")="v0.1.1-reorder";
    header.at("provenance").at("origin")="synthetic";
    auto derived=runTrace(source,chart,audio,false);
    auto verified=runTrace(derived.trace,chart,audio);
    if(!(verified.result==derived.result))return 1;
    std::cout<<dump(old.result)<<'\n'<<dump(derived.result)<<'\n';
    for(const auto& r:derived.trace)
      if(r.at("kind").value=="input" || r.at("kind").value=="update")
        std::cout<<dump(r)<<'\n';
  }catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';
    return 1;
  }
}
