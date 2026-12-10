// A deterministic model-predictive test driver, not part of the shipped game.
// It exercises the same public input and fixed time step as the human player.
#include "game.hpp"
#include <iostream>
using namespace veloz;
constexpr double dt=1.0/120.0;
Input control(const Game& g,int l,int throttle) {
    double error=lane(l)-g.x-g.vx*.24;
    return {error<-.13,error>.13,throttle==1,throttle==-1};
}
int main() {
    Game g;
    g.newRun();
    for(int st=0;st<6;st++) {
        int decisions=0;
        while(g.state==State::Racing) {
            double best=-1e99;
            int bestLane=1,bestThrottle=0;
            for(int l=0;l<4;l++) for(int th:{1,0,-1}) {
                Game sim=g;
                double margin=20;
                for(int n=0;n<432&&sim.state==State::Racing;n++) {
                    sim.step(dt,control(sim,l,th));
                    for(auto&c:sim.cars) if(c.alive&&std::abs(c.z-sim.distance)<24) {
                        double dz=std::abs(c.z-sim.distance)-(c.truck?5.6:3.3);
                        double dx=std::abs(c.x-sim.x)-c.w-.78;
                        margin=std::min(margin,std::max(dz*.28,dx));
                    }
                }
                double val=(sim.distance-g.distance)*1.1+sim.speed*.2+margin*5.0-std::abs(lane(l)-g.x)*1.2;
                if(sim.state==State::Crashed) val=-10000+sim.time-g.time;
                if(sim.state==State::Complete||sim.state==State::Won) val+=10000;
                if(val>best) {best=val;bestLane=l;bestThrottle=th;}
            }
            for(int n=0;n<24&&g.state==State::Racing;n++) g.step(dt,control(g,bestLane,bestThrottle));
            if(++decisions>1600) break;
        }
        std::cout<<"Stage "<<st+1<<": "<<g.distance<<" m, "<<g.time<<" s, rank "<<g.rank()<<", "<<g.reason<<'\n';
        if(g.state==State::Complete) g.next();
        else if(g.state!=State::Won) return 1;
    }
    return g.state==State::Won?0:1;
}
