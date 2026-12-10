#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <vector>
#include <string>
namespace veloz {
struct RGB {int r,g,b;};
struct Stage {const char* name; const char* subtitle; double length, density, curve, limit, grip; RGB sky, horizon, terrain, hills, accent; bool night, rain;};
inline constexpr std::array<Stage,6> stages{{
 {"01 / COSTA DOURADA","LITORAL | INTRODUCAO",2600,1.0,.65,110,1.0,{91,175,205},{237,222,175},{181,166,91},{91,132,103},{255,196,79},false,false},
 {"02 / SERRA VERDE","MONTANHAS | CURVAS",3300,1.20,1.35,135,.96,{127,177,190},{228,232,198},{108,143,77},{51,99,83},{205,230,110},false,false},
 {"03 / ROTA DE COBRE","DESERTO | CAMINHOES",3900,1.40,.8,155,.92,{226,151,105},{255,222,153},{182,111,68},{132,74,61},{255,172,76},false,false},
 {"04 / METRO NEON","CIDADE | NOITE",4500,1.55,1.0,180,.90,{24,26,57},{83,65,111},{41,43,64},{34,36,60},{98,221,245},true,false},
 {"05 / FRENTE FRIA","CHUVA | BAIXA ADERENCIA",4900,1.70,1.4,205,.66,{77,105,126},{163,182,190},{69,100,94},{50,77,83},{124,218,235},false,true},
 {"06 / ULTIMA LUZ","FINAL | TRAFEGO EXTREMO",5500,1.90,1.65,225,.87,{171,93,111},{253,177,116},{116,96,83},{97,62,84},{255,195,76},false,false}
}};
struct Input {bool left=false,right=false,gas=false,brake=false;};
struct Car {double z,x,speed,w; int color; bool truck=false,rival=false,alive=true; double target=0, cooldown=0; int id=0;};
enum class State {Menu, Racing, Paused, Crashed, Complete, Won};
inline double clamp(double x,double a,double b){return std::max(a,std::min(b,x));}
inline double lane(int i){return -3.6+2.4*i;}
inline double road(double z,const Stage&s){return s.curve*(3.0*std::sin(z/280.0)+1.6*std::sin(z/113.0));}
inline double slope(double z,const Stage&s){return s.curve*(3.0/280*std::cos(z/280)+1.6/113*std::cos(z/113));}
class Game {
 std::mt19937 rng; unsigned baseSeed; double spawnAt=0;
 double rand(double a,double b){return std::uniform_real_distribution<double>(a,b)(rng);}
 int ri(int a,int b){return std::uniform_int_distribution<int>(a,b)(rng);}
 void traffic(double z){int l=ri(0,3); bool truck=rand(0,1)<(stage==2?.45:.22); cars.push_back({z,lane(l),rand(23,30),truck?1.02:.78,ri(0,6),truck,false,true,lane(l),rand(3,9),0});}
 public:
 int stage=0; State state=State::Menu; double distance=0,speed=0,x=0,vx=0,time=0; int passed=0, eliminated=0, score=0; std::vector<Car> cars; std::string reason;
 explicit Game(unsigned seed=20261210):rng(seed),baseSeed(seed){}
 const Stage& cfg()const{return stages[stage];}
 void start(int index=0){stage=std::clamp(index,0,5);state=State::Racing; distance=0;speed=24;x=lane(1);vx=0;time=0;passed=0;eliminated=0;reason.clear();cars.clear();spawnAt=130; rng.seed(baseSeed+stage*7919u); for(int i=0;i<11;i++){int l=(i+2)%4; double z=19+i*19; cars.push_back({z,lane(l),rand(26,43)+stage*1.1,.78,i%7,false,true,true,lane(l),rand(1,5),i+1});} for(double z=260;z<660;z+=55/cfg().density)traffic(z);spawnAt=660;}
 void newRun(){score=0;start(0);}
 void next(){if(state!=State::Complete)return; if(stage==5)state=State::Won;else start(stage+1);}
 void fail(std::string why){state=State::Crashed;reason=std::move(why);}
 int rank()const{int r=1;for(auto&c:cars)if(c.rival&&c.alive&&c.z>distance)r++;return r;}
 int survivors()const{return 12-eliminated;}
 void step(double dt,Input in){if(state!=State::Racing||dt<=0)return;dt=std::min(dt,.05);time+=dt;const auto&s=cfg();double prev=distance, oldx=x;
 double maxSpeed=64+stage*2.5;
 speed=clamp(speed+(in.gas?12.5: -4.5)*dt-(in.brake?25:0)*dt,0,maxSpeed);
 double steer=(int(in.right)-int(in.left));double desired=steer*(2.2+speed*.069)*s.grip;
 vx+=(desired-vx)*std::min(1.0,dt*(in.left||in.right?7.0:9.0)*s.grip);
 x+=vx*dt-slope(distance,s)*speed*dt*.48;distance+=speed*dt;
 if(std::abs(x)>4.90){fail("SAIDA DA PISTA");return;}
 for(auto&c:cars){if(!c.alive)continue;double oldz=c.z, oldcx=c.x;c.z+=c.speed*dt;c.cooldown-=dt;
 if(c.rival&&c.cooldown<=0){int l=ri(0,3); c.target=lane(l);c.cooldown=rand(3,7);}
 // Traffic-aware rival lane changes: avoid occupied target lanes near the car.
 if(c.rival){bool blocked=false;for(const auto&o:cars)if(&o!=&c&&o.alive&&std::abs(o.z-c.z)<11&&std::abs(o.x-c.target)<1.5)blocked=true;if(!blocked)c.x+=clamp(c.target-c.x,-1.6*dt,1.6*dt);}
 double a=oldz-prev,b=c.z-distance;double t=std::abs(b-a)>1e-9?clamp(-a/(b-a),0,1):0;double dz=a+(b-a)*t;double dx=(oldcx-oldx)+(c.x-x-oldcx+oldx)*t;
 if(std::abs(dz)<(c.truck?5.6:3.3)&&std::abs(dx)<c.w+.78){fail("COLISAO - ELIMINADO");return;}
 if(a>0&&b<=0)passed++;
 }
 for(auto&c:cars)if(c.rival&&c.alive){for(auto&o:cars)if(&c!=&o&&o.alive&&std::abs(c.z-o.z)<(o.truck?5.6:3.4)&&std::abs(c.x-o.x)<c.w+o.w){c.alive=false;eliminated++;break;}}
 cars.erase(std::remove_if(cars.begin(),cars.end(),[&](const Car&c){return !c.rival&&c.z<distance-100;}),cars.end());
 while(spawnAt<distance+690){traffic(spawnAt);spawnAt+=rand(37,80)/s.density;}
 if(distance>=s.length){score+=1000+passed*20+(12-rank())*100+int(std::max(0.0,s.limit-time))*10;state=stage==5?State::Won:State::Complete;return;}
 if(time>=s.limit)fail("TEMPO ESGOTADO");
 }
};
}
