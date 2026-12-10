#pragma once
#include "config.hpp"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <cstdlib>
namespace veloz {
struct StageRecord {double bestTime=0; int bestScore=0, medal=0;};
struct Records {std::array<StageRecord,6> stages; int unlocked=7;};
inline int medalFor(int stage,double time){
 double limit=stages[stage].limit;
 if(time<=limit*.60)return 3;
 if(time<=limit*.80)return 2;
 if(time<=limit)return 1;
 return 0;
}
inline const char* medalName(int m){return m==3?"OURO":m==2?"PRATA":m==1?"BRONZE":"SEM MEDALHA";}
inline std::string recordsPath(){
 const char* home=std::getenv("HOME");
 return (home&&*home)?std::string(home)+"/.veloz12/records.csv":"records.csv";
}
inline Records loadRecordsFrom(const std::string& path){
 Records r;std::ifstream f(path);std::string line;
 while(std::getline(f,line)){
  if(line.empty()||line[0]=='#')continue;
  auto p=csvLine(line);if(p.size()<4)continue;
  try{int id=std::stoi(p[0]);if(id<0||id>=6)continue;
   r.stages[id].bestTime=std::stod(p[1]);r.stages[id].bestScore=std::stoi(p[2]);r.stages[id].medal=std::stoi(p[3]);
  }catch(...){}
 }
 for(const auto&rec:r.stages)if(rec.bestTime>0&&rec.medal>=2&&r.unlocked<10)r.unlocked++;
 return r;
}
inline Records loadRecords(){return loadRecordsFrom(recordsPath());}
inline bool saveStageTo(const std::string& path,int stage,double time,int score){
 if(stage<0||stage>=6)return false;
 Records r=loadRecordsFrom(path);auto&rec=r.stages[stage];
 bool improved=false;
 if(rec.bestTime<=0||time<rec.bestTime){rec.bestTime=time;improved=true;}
 if(score>rec.bestScore){rec.bestScore=score;improved=true;}
 rec.medal=std::max(rec.medal,medalFor(stage,time));
 if(!improved)return false;
 std::error_code ec;std::filesystem::path p(path);
 if(p.has_parent_path())std::filesystem::create_directories(p.parent_path(),ec);
 std::ofstream out(path);if(!out)return false;
 for(int i=0;i<6;i++)out<<i<<","<<r.stages[i].bestTime<<","<<r.stages[i].bestScore<<","<<r.stages[i].medal<<"\n";
 return bool(out);
}
inline bool saveStage(int stage,double time,int score){return saveStageTo(recordsPath(),stage,time,score);}
}
