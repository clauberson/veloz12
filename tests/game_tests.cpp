#include "game.hpp"
#include <iostream>
#include <stdexcept>
using namespace veloz;
void check(bool c,const char*m){if(!c)throw std::runtime_error(m);}
int main(){try{Game g;check(g.state==State::Menu,"menu");g.newRun();check(g.cars.size()>11&&g.rank()==12&&g.survivors()==12,"12 racers");double s=g.speed;g.step(.01,{false,false,true,false});check(g.speed>s,"acceleration");s=g.speed;g.step(.01,{false,false,false,true});check(g.speed<s,"brake");g.state=State::Paused;double z=g.distance;g.step(.02,{false,false,true,false});check(g.distance==z,"pause");g.start(0);g.cars.clear();g.cars.push_back({g.distance+3,g.x,0,.8,0});g.step(.01,{});check(g.state==State::Racing&&g.retries==1,"checkpoint absorbs first crash");g.fail("COLISAO - ELIMINADO");g.fail("COLISAO - ELIMINADO");check(g.state==State::Crashed,"one crash elimination");g.start(0);g.x=5;g.step(.01,{});check(g.state==State::Racing&&g.retries==1,"off road retry");g.fail("SAIDA DA PISTA");g.fail("SAIDA DA PISTA");check(g.state==State::Crashed,"off road");g.start(0);g.time=g.cfg().limit;g.step(.01,{});check(g.state==State::Crashed,"timeout");g.newRun();for(int i=0;i<6;i++){check(g.stage==i,"stage progression");g.cars.clear();g.distance=g.cfg().length-.1;g.speed=40;g.step(.01,{});check(g.state==(i==5?State::Won:State::Complete),"finish state");if(i<5)g.next();}check(g.score>=6000,"campaign score");g.newRun();check(g.score==0&&g.stage==0,"new campaign");g.cars.clear();g.cars.push_back({100,0,0,.8,0,false,true,true,0,4,1});g.cars.push_back({100,0,0,.8,0});g.step(.01,{});check(g.eliminated==1&&g.survivors()==11,"AI elimination");// Fase 1: surfaces and adaptive rivals.
check(surfaceAt(0,1000)==Surface::Sand&&surfaceAt(4,1000)==Surface::Water,"surface zones");
check(surfaceMod(Surface::Water).grip<surfaceMod(Surface::Asphalt).grip,"water reduces grip");
Game surf; surf.start(0); surf.distance=1000; check(surf.surface()==Surface::Sand,"game surface state");
Game rb; rb.start(0); rb.cars.clear();
Car ahead{}; ahead.z=rb.distance+55; ahead.x=lane(0); ahead.speed=ahead.baseSpeed=35; ahead.rival=true; ahead.alive=true; ahead.aiTimer=0; ahead.lineTimer=10; ahead.w=.78; ahead.id=1;
Car behind{}; behind.z=rb.distance-55; behind.x=lane(3); behind.speed=behind.baseSpeed=35; behind.rival=true; behind.alive=true; behind.aiTimer=0; behind.lineTimer=10; behind.w=.78; behind.id=2;
rb.cars.push_back(ahead); rb.cars.push_back(behind);
for(int i=0;i<12;i++) rb.step(1./120,{});
check(rb.cars[0].speed<rb.cars[1].speed,"rubber-banding by relative gap");
Game cb; cb.start(0); cb.cars.clear();
Car near{}; near.z=cb.distance+18; near.x=cb.x+2.0; near.speed=10; near.w=.78; near.alive=true; near.id=0; near.cooldown=100;
cb.cars.push_back(near);
for(int i=0;i<300;i++) cb.step(1./120,{});
check(cb.combo>0&&cb.boost>0&&cb.nearMisses>0,"near miss builds combo and boost");
double before=cb.speed;
for(int i=0;i<30;i++) cb.step(1./120,{false,false,true,false,true});
check(cb.speed>before,"boost accelerates");
Game tr; tr.start(0); tr.cars.clear();
Car t{}; t.z=tr.distance+60; t.x=lane(1); t.speed=t.baseSpeed=20; t.w=.78; t.alive=true; t.target=lane(1); t.cooldown=0;
tr.cars.push_back(t);
double oldTarget=tr.cars[0].target;tr.step(1./120,{});
check(tr.cars[0].target!=oldTarget&&tr.cars[0].signalTimer>0,"traffic signals and changes lane");
Game rr; rr.start(0); rr.cars.clear();
Car ag{}; ag.z=rr.distance+15; ag.x=lane(3); ag.speed=ag.baseSpeed=30; ag.w=.78; ag.alive=true; ag.rival=true; ag.temper=int(Temper::Aggressive); ag.cooldown=0; ag.aiTimer=1; ag.id=1;
rr.cars.push_back(ag);rr.step(1./120,{});
check(rr.cars[0].target==lane(1),"aggressive rival targets the player lane");
Game pk; pk.start(0); pk.cars.clear();
pk.pickups.push_back({pk.distance+5,pk.x,PickupType::Shield,true});
for(int i=0;i<120&&pk.shield==0;i++) pk.step(1./120,{false,false,true,false});
check(pk.shield==1,"shield pickup collected");
Car hit{}; hit.z=pk.distance+2; hit.x=pk.x; hit.speed=0; hit.w=.78; hit.alive=true;
pk.cars.push_back(hit);pk.step(1./120,{});
check(pk.state==State::Racing&&pk.shield==0&&pk.invuln>0,"shield absorbs one impact");
pk.pickups.push_back({pk.distance+5,pk.x,PickupType::Slow,true});
for(int i=0;i<120&&pk.slowTimer==0;i++) pk.step(1./120,{false,false,true,false});
check(pk.slowTimer>0,"slow pickup collected");
Game jp; jp.start(0); jp.cars.clear(); jp.distance=2429.99; jp.speed=40;
jp.step(1./120,{false,false,true,false});jp.cars.clear();
check(jp.airborne,"ramp launches the kart");
Car inAir{};inAir.z=jp.distance+2;inAir.x=jp.x;inAir.speed=0;inAir.w=.78;inAir.alive=true;inAir.cooldown=100;
jp.cars.push_back(inAir);jp.step(1./120,{});
check(jp.state==State::Racing,"airborne clears traffic");
jp.airHeight=.01;jp.jumpV=-1;jp.airborne=true;
for(int i=0;i<20&&jp.state==State::Racing;i++){jp.cars[0].z=jp.distance+1;jp.cars[0].x=jp.x;jp.step(1./120,{});}
check(jp.state==State::Racing&&jp.retries==1,"landing crash triggers checkpoint retry");jp.fail("COLISAO - ELIMINADO");jp.fail("COLISAO - ELIMINADO");check(jp.state==State::Crashed,"landing on a car eliminates");
Game cp; cp.start(0); cp.cars.clear(); cp.checkpoint=300; cp.time=10;
cp.fail("COLISAO - ELIMINADO");
check(cp.state==State::Racing&&cp.retries==1&&cp.time>=15&&cp.distance==300,"checkpoint retry with penalty");
cp.fail("COLISAO - ELIMINADO");cp.fail("COLISAO - ELIMINADO");
check(cp.state==State::Crashed,"retries exhausted eliminates");
std::cout<<"All game rules passed\n";}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
