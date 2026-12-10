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
// Defaults are compiled in; config.hpp can override numeric fields at startup.
inline std::array<Stage,6> stages{{
 {"01 / COSTA DOURADA","LITORAL | INTRODUCAO",2600,1.0,.65,110,1.0,{91,175,205},{237,222,175},{181,166,91},{91,132,103},{255,196,79},false,false},
 {"02 / SERRA VERDE","MONTANHAS | CURVAS",3300,1.20,1.35,135,.96,{127,177,190},{228,232,198},{108,143,77},{51,99,83},{205,230,110},false,false},
 {"03 / ROTA DE COBRE","DESERTO | CAMINHOES",3900,1.40,.8,155,.92,{226,151,105},{255,222,153},{182,111,68},{132,74,61},{255,172,76},false,false},
 {"04 / METRO NEON","CIDADE | NOITE",4500,1.55,1.0,180,.90,{24,26,57},{83,65,111},{41,43,64},{34,36,60},{98,221,245},true,false},
 {"05 / FRENTE FRIA","CHUVA | BAIXA ADERENCIA",4900,1.70,1.4,205,.66,{77,105,126},{163,182,190},{69,100,94},{50,77,83},{124,218,235},false,true},
 {"06 / ULTIMA LUZ","FINAL | TRAFEGO EXTREMO",5500,1.90,1.65,225,.87,{171,93,111},{253,177,116},{116,96,83},{97,62,84},{255,195,76},false,false}
}};
struct PhysicsTuning {double maxSpeed=1, accel=1, brake=1, steer=1;};
inline PhysicsTuning physicsTuning{};
struct CheckpointSettings {bool enabled=true; int retries=2; double penalty=5;};
inline CheckpointSettings checkpointSettings{};
struct Input {bool left=false,right=false,gas=false,brake=false,boost=false;};
// Surface modifiers mirror the *structure* of the original game's surfparm.csv
// (multiplicative speed/brake/grip adjustments). Numbers are original.
enum class Surface {None, Asphalt, Sand, Gravel, Water, Ice, Tar, Maglev, Ramp};
struct SurfaceMod {double speed, accel, brake, grip;};
struct Zone {double from=0,to=0; Surface type=Surface::None; double strength=0;};
inline constexpr SurfaceMod surfaceMod(Surface s){
  switch(s){
    case Surface::Sand:   return {.90,.88,1.0,.78};
    case Surface::Gravel: return {.94,.93,1.0,.86};
    case Surface::Water:  return {.82,.84,.90,.62};
    case Surface::Ice:    return {1.0,1.0,.35,.28};
    case Surface::Tar:    return {.74,.90,1.0,.88};
    case Surface::Maglev: return {1.06,1.08,1.0,1.05};
    default:              return {1.0,1.0,1.0,1.0};
  }
}
inline const char* surfaceName(Surface s){
  switch(s){
    case Surface::Sand: return "AREIA"; case Surface::Gravel: return "CASCALHO";
    case Surface::Water: return "AGUA"; case Surface::Ice: return "GELO";
    case Surface::Tar: return "ASFALTO QUENTE"; case Surface::Maglev: return "MAGLEV";
    case Surface::Ramp: return "RAMPA";
    default: return "ASFALTO";
  }
}
inline std::array<Zone,4> stageZones(int stage){
  switch(stage){
    case 0: return {{{900,1250,Surface::Sand},{1900,2150,Surface::Gravel},{2400,2430,Surface::Ramp,9},Zone{}}};
    case 1: return {{{1100,1700,Surface::Gravel},{2600,2900,Surface::Gravel},{3100,3130,Surface::Ramp,9},Zone{}}};
    case 2: return {{{1200,2400,Surface::Sand},{3000,3400,Surface::Sand},{3500,3535,Surface::Ramp,10},Zone{}}};
    case 3: return {{{2000,2800,Surface::Maglev},{3600,4100,Surface::Maglev},{1300,1330,Surface::Ramp,9},Zone{}}};
    case 4: return {{{800,1500,Surface::Water},{2100,2800,Surface::Water},{3500,4200,Surface::Water},{4400,4700,Surface::Ice}}};
    case 5: return {{{3000,3400,Surface::Maglev},{4200,5000,Surface::Tar},{5000,5040,Surface::Ramp,10},Zone{}}};
    default: return {Zone{},Zone{},Zone{},Zone{}};
  }
}
inline Surface surfaceAt(int stage,double z){
  for(const auto&zn:stageZones(stage)) if(zn.type!=Surface::None&&z>=zn.from&&z<zn.to) return zn.type;
  return Surface::Asphalt;
}
enum class Temper {Cautious, Normal, Aggressive, Blocker};
inline constexpr const char* rivalTags[11]={"ZIG","MURALHA","FURA","LASER","TARTA","VAPOR","GANCHO","RELAMPAGO","BLINDADO","RATO","COMETA"};
struct Car {double z,x,speed,w; int color; bool truck=false,rival=false,alive=true; double target=0, cooldown=0; int id=0;
  double baseSpeed=0, aiTimer=0, lineTimer=0; int lineBias=0; bool nearMissed=false;
  int temper=int(Temper::Normal); const char* tag=""; double signalTimer=0, brakeTimer=0;};
enum class PickupType {Shield, Turbo, Slow};
struct Pickup {double z,x; PickupType type; bool active=true;};
enum class State {Menu, Racing, Paused, Crashed, Complete, Won};
inline double clamp(double x,double a,double b){return std::max(a,std::min(b,x));}
inline double lane(int i){return -3.6+2.4*i;}
inline double road(double z,const Stage&s){return s.curve*(3.0*std::sin(z/280.0)+1.6*std::sin(z/113.0));}
inline double slope(double z,const Stage&s){return s.curve*(3.0/280*std::cos(z/280)+1.6/113*std::cos(z/113));}
class Game {
 // Separate AI stream: new decisions must not perturb the traffic seed used
 // by the deterministic campaign test.
 std::mt19937 rng, aiRng; unsigned baseSeed; double spawnAt=0;
 double rand(double a,double b){return std::uniform_real_distribution<double>(a,b)(rng);}
 int ri(int a,int b){return std::uniform_int_distribution<int>(a,b)(rng);}
 double aiRand(double a,double b){return std::uniform_real_distribution<double>(a,b)(aiRng);}
 int aiRi(int a,int b){return std::uniform_int_distribution<int>(a,b)(aiRng);}
 void traffic(double z){int l=ri(0,3); bool truck=rand(0,1)<(stage==2?.45:.22); double sp=rand(23,30);
  cars.push_back({z,lane(l),sp,truck?1.02:.78,ri(0,6),truck,false,true,lane(l),rand(3,9),0,sp,aiRand(2,6),aiRand(4,9),0,false,0,"",0.0,0.0});}
 public:
 int stage=0; State state=State::Menu; double distance=0,speed=0,x=0,vx=0,time=0; int passed=0, eliminated=0, score=0, combo=0, nearMisses=0; double comboTimer=0;
 double boost=0, boostTimer=0; std::string lastEvent; double eventTimer=0;
 int shield=0; double slowTimer=0, invuln=0, pickupAt=0; double jumpV=0, airHeight=0, checkpoint=0; bool airborne=false; int retries=0; std::vector<Pickup> pickups;
 std::vector<Car> cars; std::string reason;
 explicit Game(unsigned seed=20261210):rng(seed),aiRng(seed^0x9E3779B9u),baseSeed(seed){}
 const Stage& cfg()const{return stages[stage];}
 Surface surface()const{return surfaceAt(stage,distance);}
 void start(int index=0){stage=std::clamp(index,0,5);state=State::Racing; distance=0;speed=24;x=lane(1);vx=0;time=0;passed=0;eliminated=0;reason.clear();combo=0;comboTimer=0;nearMisses=0;boost=0;boostTimer=0;lastEvent.clear();eventTimer=0;shield=0;slowTimer=0;invuln=0;pickupAt=320;pickups.clear();jumpV=0;airHeight=0;airborne=false;checkpoint=0;retries=0;cars.clear();spawnAt=130; rng.seed(baseSeed+stage*7919u); aiRng.seed(baseSeed+stage*104729u); for(int i=0;i<11;i++){int l=(i+2)%4; double z=19+i*19; double sp=rand(26,43)+stage*1.1; cars.push_back({z,lane(l),sp,.78,i%7,false,true,true,lane(l),rand(1,5),i+1,sp,aiRand(0,.4),aiRand(2,5),0,false,i%4,rivalTags[i],0.0,0.0});} for(double z=260;z<660;z+=55/cfg().density)traffic(z);spawnAt=660;}
 void newRun(){score=0;start(0);}
 void next(){if(state!=State::Complete)return; if(stage==5)state=State::Won;else start(stage+1);}
 void fail(std::string why){
  if(checkpointSettings.enabled&&retries<checkpointSettings.retries&&(why=="COLISAO - ELIMINADO"||why=="SAIDA DA PISTA")){
   retries++;time+=checkpointSettings.penalty;distance=checkpoint;speed=20;x=lane(1);vx=0;invuln=1.5;
   lastEvent="REINICIO NO CHECKPOINT +"+std::to_string(int(checkpointSettings.penalty))+"s";eventTimer=2.0;return;
  }
  state=State::Crashed;reason=std::move(why);
 }
 int rank()const{int r=1;for(auto&c:cars)if(c.rival&&c.alive&&c.z>distance)r++;return r;}
 int survivors()const{return 12-eliminated;}
 void step(double dt,Input in){if(state!=State::Racing||dt<=0)return;dt=std::min(dt,.05);time+=dt;eventTimer=std::max(0.0,eventTimer-dt);slowTimer=std::max(0.0,slowTimer-dt);invuln=std::max(0.0,invuln-dt);const auto&s=cfg();double prev=distance, oldx=x;
 if(in.boost&&boost>0&&boostTimer<=0){boostTimer=1.2;boost=std::max(0.0,boost-.38);}
 boostTimer=std::max(0.0,boostTimer-dt);
 comboTimer=std::max(0.0,comboTimer-dt);if(comboTimer<=0)combo=0;
 const SurfaceMod sm=surfaceMod(surfaceAt(stage,distance));
 double maxSpeed=(64+stage*2.5)*sm.speed*physicsTuning.maxSpeed*(boostTimer>0?1.22:1.0);
 speed=clamp(speed+(in.gas?12.5*sm.accel*physicsTuning.accel*(boostTimer>0?1.35:1.0): -4.5)*dt-(in.brake?25*sm.brake*physicsTuning.brake:0)*dt,0,maxSpeed);
 double steer=(int(in.right)-int(in.left));double desired=steer*(2.2+speed*.069)*s.grip*sm.grip*physicsTuning.steer;
 vx+=(desired-vx)*std::min(1.0,dt*(in.left||in.right?7.0:9.0)*s.grip*sm.grip);
 x+=vx*dt-slope(distance,s)*speed*dt*.48;distance+=speed*dt;
 if(std::abs(x)>4.90){fail("SAIDA DA PISTA");return;}
 if(!airborne)for(const auto&zn:stageZones(stage))if(zn.type==Surface::Ramp&&prev<zn.to&&distance>=zn.to){airborne=true;airHeight=0;jumpV=zn.strength>0?zn.strength:9;lastEvent="SALTO";eventTimer=1.2;break;}
 if(airborne){airHeight+=jumpV*dt;jumpV-=22*dt;if(airHeight<=0){airHeight=0;jumpV=0;airborne=false;lastEvent="POUSO";eventTimer=1.0;}}
 double mark=std::floor(distance/700.0)*700.0;
 if(mark>checkpoint&&mark<=distance){checkpoint=mark;lastEvent="CHECKPOINT";eventTimer=1.2;}
 while(pickupAt<distance+690){pickups.push_back({pickupAt,lane(aiRi(0,3)),static_cast<PickupType>(aiRi(0,2)),true});pickupAt+=aiRand(300,450);}
 for(auto&p:pickups)if(p.active&&p.z>=prev&&p.z<=distance&&std::abs(p.x-x)<1.2){p.active=false;score+=50;
  if(p.type==PickupType::Shield){shield=1;lastEvent="ESCUDO COLETADO";}
  else if(p.type==PickupType::Turbo){boost=1;lastEvent="TURBO EXTRA";}
  else {slowTimer=2.5;lastEvent="REDUTOR ATIVO";}
  eventTimer=1.5;}
 for(auto&c:cars){if(!c.alive)continue;double oldz=c.z, oldcx=c.x;c.z+=c.speed*dt;c.cooldown-=dt;
 if(c.rival){
  // Light rubber-banding: ease off when far ahead, push when dropped back.
  c.aiTimer-=dt;
  if(c.aiTimer<=0){double gap=c.z-distance,target=c.baseSpeed-(2.2+stage*.35)*clamp(gap/40.0,-1.0,1.0);
    double capped=clamp(target,18.0,58.0+stage*2.0);if(slowTimer>0)capped*=.8;
    c.speed+=(capped-c.speed)*.35;c.aiTimer=.4;}
  // Line intent: left / optimal / right, re-decided every few seconds.
  c.lineTimer-=dt;
  if(c.cooldown<=0){if(c.lineTimer<=0){c.lineBias=aiRi(-1,1);c.lineTimer=aiRand(2.5,5.0);}
    if(c.temper==int(Temper::Aggressive)&&c.z>distance&&c.z-distance<25){int pl=clamp(int(std::round((x+3.6)/2.4)),0,3);c.target=lane(pl);}
    else c.target=lane(clamp(1+c.lineBias,0,3));
    c.cooldown=c.temper==int(Temper::Blocker)?rand(6,10):rand(3,7);}
 }
 // Traffic-aware rival lane changes: avoid occupied target lanes near the car.
 double lookahead=c.temper==int(Temper::Cautious)?24.0:14.0;
 if(c.rival){bool blocked=false;for(const auto&o:cars)if(&o!=&c&&o.alive&&std::abs(o.z-c.z)<lookahead&&std::abs(o.x-c.target)<1.5)blocked=true;if(!blocked)c.x+=clamp(c.target-c.x,-1.6*dt,1.6*dt);}
 if(!c.rival){
  // Traffic signals, changes lane, and brakes when the player closes in.
  c.signalTimer-=dt;c.brakeTimer-=dt;
  if(c.cooldown<=0){int cur=clamp(int(std::round((c.x+3.6)/2.4)),0,3);int next=clamp(cur+(aiRi(0,1)?1:-1),0,3);if(next==cur)next=clamp(cur-1,0,3);c.target=lane(next);c.signalTimer=.8;c.cooldown=aiRand(4,9);}
  if(c.signalTimer>0)c.x+=clamp(c.target-c.x,-1.0*dt,1.0*dt);
  double gap=c.z-distance;
  if(gap>0&&gap<18&&std::abs(c.x-x)<1.6){c.speed*=.985;c.brakeTimer=.25;}
  else if(c.brakeTimer<=0&&c.speed<c.baseSpeed)c.speed=std::min(c.baseSpeed,c.speed+4.0*dt);
 }
 double a=oldz-prev,b=c.z-distance;double t=std::abs(b-a)>1e-9?clamp(-a/(b-a),0,1):0;double dz=a+(b-a)*t;double dx=(oldcx-oldx)+(c.x-x-oldcx+oldx)*t;
 if(!airborne){
  if(std::abs(dz)<(c.truck?5.6:3.3)&&std::abs(dx)<c.w+.78){
   if(invuln>0){}
   else if(shield>0){shield=0;invuln=1.2;speed*=.70;lastEvent="ESCUDO ABSORVEU O IMPACTO";eventTimer=1.8;}
   else {fail("COLISAO - ELIMINADO");return;}
  }
  if(!c.nearMissed&&((a>0&&b<=0)||(a<0&&b>0))&&std::abs(dx)<c.w+2.0){c.nearMissed=true;combo=std::min(combo+1,20);comboTimer=2.5;boost=std::min(1.0,boost+.12+combo*.01);score+=25*combo;nearMisses++;}
 }
 if(a>0&&b<=0)passed++;
 }
 for(auto&c:cars)if(c.rival&&c.alive){for(auto&o:cars)if(&c!=&o&&o.alive&&std::abs(c.z-o.z)<(o.truck?5.6:3.4)&&std::abs(c.x-o.x)<c.w+o.w){c.alive=false;eliminated++;lastEvent=std::string(o.tag&&o.tag[0]?o.tag:"TRAFEGO")+" ELIMINOU "+std::string(c.tag?c.tag:"RIVAL");eventTimer=2.5;break;}}
 cars.erase(std::remove_if(cars.begin(),cars.end(),[&](const Car&c){return !c.rival&&c.z<distance-100;}),cars.end());
 while(spawnAt<distance+690){traffic(spawnAt);spawnAt+=rand(37,80)/s.density;}
 if(distance>=s.length){score+=1000+passed*20+(12-rank())*100+int(std::max(0.0,s.limit-time))*10;state=stage==5?State::Won:State::Complete;return;}
 if(time>=s.limit)fail("TEMPO ESGOTADO");
 }
};
}
