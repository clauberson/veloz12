#pragma once
#include "game.hpp"
#include <array>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
namespace veloz {
// Optional CSV overrides. Missing or invalid files leave the compiled defaults
// untouched, so the game never depends on external data to run.
struct CameraPreset {double focal,horizon,lift;};
inline std::array<CameraPreset,4> cameraPresets{{{790,174,1.45},{790,174,1.45},{690,158,1.9},{830,200,1.15}}};
inline std::vector<std::string> csvLine(const std::string& line,char sep=','){
 std::vector<std::string> out;std::string cur;std::istringstream in(line);
 while(std::getline(in,cur,sep)){if(!cur.empty()&&cur.back()=='\r')cur.pop_back();out.push_back(cur);}
 return out;
}
inline bool applyStageRow(const std::string& line){
 auto f=csvLine(line);if(f.size()<6)return false;
 try{
  int id=std::stoi(f[0]);double len=std::stod(f[1]),den=std::stod(f[2]),cur=std::stod(f[3]),lim=std::stod(f[4]),grip=std::stod(f[5]);
  if(id<0||id>=6||len<100||len>20000||den<=0||den>10||cur<0||cur>5||lim<10||lim>1000||grip<=0||grip>2)return false;
  stages[id].length=len;stages[id].density=den;stages[id].curve=cur;stages[id].limit=lim;stages[id].grip=grip;
  return true;
 }catch(...){return false;}
}
inline bool applyPhysicsRow(const std::string& line){
 auto f=csvLine(line);if(f.size()<4)return false;
 try{
  double a=std::stod(f[0]),b=std::stod(f[1]),c=std::stod(f[2]),d=std::stod(f[3]);
  if(a<=0||a>3||b<=0||b>3||c<=0||c>3||d<=0||d>3)return false;
  physicsTuning={a,b,c,d};return true;
 }catch(...){return false;}
}
inline bool applyCameraRow(const std::string& line){
 auto f=csvLine(line);if(f.size()<4)return false;
 int id=-1;
 if(f[0]=="cockpit")id=0;else if(f[0]=="chase")id=1;else if(f[0]=="far")id=2;else if(f[0]=="low")id=3;
 if(id<0)return false;
 try{
  double fo=std::stod(f[1]),ho=std::stod(f[2]),li=std::stod(f[3]);
  if(fo<300||fo>2000||ho<50||ho>400||li<.2||li>4)return false;
  cameraPresets[id]={fo,ho,li};return true;
 }catch(...){return false;}
}
inline bool applyGameRow(const std::string& line){
 auto f=csvLine(line);if(f.size()<3)return false;
 try{
  int on=std::stoi(f[0]),retries=std::stoi(f[1]);double penalty=std::stod(f[2]);
  if((on!=0&&on!=1)||retries<0||retries>5||penalty<0||penalty>20)return false;
  checkpointSettings={on!=0,retries,penalty};return true;
 }catch(...){return false;}
}
inline bool loadConfigFile(const std::string& path){
 std::ifstream fs(path);if(!fs)return false;
 bool ok=false;std::string line;
 while(std::getline(fs,line)){
  if(line.empty()||line[0]=='#')continue;
  std::size_t slash=path.find_last_of("/\\");
  std::string name=slash==std::string::npos?path:path.substr(slash+1);
  if(name=="stages.csv")ok|=applyStageRow(line);
  else if(name=="physics.csv")ok|=applyPhysicsRow(line);
  else if(name=="camera.csv")ok|=applyCameraRow(line);
  else if(name=="game.csv")ok|=applyGameRow(line);
 }
 return ok;
}
inline bool loadConfig(const std::string& dir){
 bool ok=loadConfigFile(dir+"/stages.csv");
 ok|=loadConfigFile(dir+"/physics.csv");
 ok|=loadConfigFile(dir+"/camera.csv");
 ok|=loadConfigFile(dir+"/game.csv");
 return ok;
}
}
