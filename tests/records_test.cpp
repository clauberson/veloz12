#include "records.hpp"
#include <cstdio>
#include <iostream>
#include <stdexcept>
using namespace veloz;
void check(bool c,const char*m){if(!c)throw std::runtime_error(m);}
int main(){try{
 const char* path="/tmp/opencode/veloz12_records_test.csv";
 std::remove(path);
 check(medalFor(0,60)==3&&medalFor(0,80)==2&&medalFor(0,109)==1&&medalFor(0,120)==0,"medal thresholds");
 check(saveStageTo(path,0,62.5,4200),"first record saved");
 Records r=loadRecordsFrom(path);
 check(r.stages[0].bestTime==62.5&&r.stages[0].bestScore==4200&&r.stages[0].medal==3,"record roundtrip");
 check(!saveStageTo(path,0,80.0,1000),"worse run rejected");
 check(saveStageTo(path,0,55.0,5000),"better run saved");
 r=loadRecordsFrom(path);
 check(r.stages[0].bestTime==55.0&&r.stages[0].bestScore==5000,"best values kept");
 check(saveStageTo(path,1,100.0,3000)&&loadRecordsFrom(path).stages[1].bestTime==100.0,"second stage");
 std::remove(path);
 std::cout<<"Records checks passed\n";
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
