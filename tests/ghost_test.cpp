#include "ghost.hpp"
#include <iostream>
#include <stdexcept>
using namespace veloz;
void check(bool c,const char*m){if(!c)throw std::runtime_error(m);}
int main(){try{
 Ghost gh;
 check(gh.empty()&&!gh.recording(),"fresh ghost");
 for(int i=0;i<=90;i++){double t=i/30.0;gh.sample(t,t*40.0,1.2);}
 check(gh.recording(),"recording started");
 check(gh.empty()&&gh.replay().empty(),"no replay before finish");
 gh.finish();
 check(!gh.empty()&&!gh.replay().empty(),"best lap saved");
 double z=0,x=0;
 check(gh.sampleAt(1.0,z,x),"sample lookup");
 check(z>39.0&&z<41.0,"interpolated distance");
 check(x>1.1&&x<1.3,"interpolated lane");
 check(!gh.sampleAt(-1.0,z,x),"lookup before start");
 std::size_t n=gh.replay().size();
 gh.reset();
 check(!gh.recording()&&gh.replay().size()==n,"best lap survives reset");
 std::cout<<"Ghost checks passed\n";
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
