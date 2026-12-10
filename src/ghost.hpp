#pragma once
#include <algorithm>
#include <vector>
namespace veloz {
// Fixed-rate trace of a run, kept entirely in memory. The idea mirrors the
// ghost files of the reference game, but the format and sampling are original.
struct GhostSample {float z, x; double t;};
class Ghost {
 std::vector<GhostSample> current, best;
 double next=0;
 public:
 void reset(){current.clear(); next=0;}
 void sample(double t,double z,double x){
   if(t+1e-9<next) return;
   current.push_back({float(z),float(x),t});
   next+=1.0/30.0;
 }
 void finish(){if(!current.empty()) best=current;}
 bool empty()const{return best.empty();}
 bool recording()const{return !current.empty();}
 const std::vector<GhostSample>& replay()const{return best;}
 bool sampleAt(double t,double& outZ,double& outX)const{
   if(best.size()<2||t<best.front().t||t>best.back().t) return false;
   std::size_t i=0;
   while(i+1<best.size()&&best[i+1].t<t) ++i;
   const auto&a=best[i], &b=best[std::min(i+1,best.size()-1)];
   double span=b.t-a.t, f=span>1e-9?(t-a.t)/span:0;
   outZ=a.z+(b.z-a.z)*f; outX=a.x+(b.x-a.x)*f;
   return true;
 }
};
}
