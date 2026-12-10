#include "sdl_compat.hpp"
#include "game.hpp"
#include "ghost.hpp"
#include "audio.hpp"
#include "config.hpp"
#include "telemetry.hpp"
#include "records.hpp"
#include <fstream>
#include <iostream>
#include <cstring>
#include <cstdio>
#include <map>
#include <iomanip>
#include <sstream>
using namespace veloz;
constexpr int W=960,H=540; constexpr double HOR=174,FOCAL=790;
enum class Camera {Cockpit,Chase,ChaseFar,Low};
// Camera presets are smoothed every frame instead of switched instantly.
static double camFocal=FOCAL,camHorizon=HOR,camLift=1.45;static int paintOffset=0;static Records records{};static int lastMedal=0;static double medalTimer=0;
struct Pt{float x,y;};
RGB mix(RGB a,RGB b,double t){t=clamp(t,0,1);return {int(a.r+(b.r-a.r)*t),int(a.g+(b.g-a.g)*t),int(a.b+(b.b-a.b)*t)};}
RGB shade(RGB a,double t){return mix(a,{0,0,0},t);}
RGB surfaceTint(Surface s){switch(s){case Surface::Sand:return {214,184,128};case Surface::Gravel:return {152,148,138};
 case Surface::Water:return {92,142,164};case Surface::Ice:return {196,224,238};case Surface::Tar:return {78,66,62};
 case Surface::Maglev:return {84,182,196};case Surface::Ramp:return {228,176,72};default:return {57,60,69};}}
class Draw {
 SDL_Renderer*r;
 public: explicit Draw(SDL_Renderer* rr):r(rr){}
 void rect(int x,int y,int w,int h,RGB c){if(w<=0||h<=0)return;SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255);SDL_Rect z{x,y,w,h};SDL_RenderFillRect(r,&z);}
 void line(int x,int y,int xx,int yy,RGB c){SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255);SDL_RenderDrawLine(r,x,y,xx,yy);}
 void poly(std::initializer_list<Pt> p,RGB c){std::vector<SDL_Vertex> v;for(auto a:p)v.push_back({{a.x,a.y},{(Uint8)c.r,(Uint8)c.g,(Uint8)c.b,255},{0,0}});std::vector<int> idx;for(int i=1;i+1<(int)v.size();i++){idx.push_back(0);idx.push_back(i);idx.push_back(i+1);}if(!idx.empty())SDL_RenderGeometry(r,nullptr,v.data(),int(v.size()),idx.data(),int(idx.size()));}
 void circle(int x,int y,int radius,RGB c){for(int k=-radius;k<=radius;k++){int d=int(std::sqrt(radius*radius-k*k));rect(x-d,y+k,2*d+1,1,c);}}
 void ring(int x,int y,int rad,int thick,RGB c){for(int i=0;i<180;i++){double a=i*6.283185/180;line(x+int((rad-thick)*cos(a)),y+int((rad-thick)*sin(a)),x+int(rad*cos(a)),y+int(rad*sin(a)),c);}}
 void text(int x,int y,const std::string&s,int scale,RGB c){static const std::map<char,std::array<int,7>> font={
  {'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},{'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},{'F',{31,16,16,30,16,16,16}},{'G',{14,17,16,23,17,17,15}},{'H',{17,17,17,31,17,17,17}},{'I',{31,4,4,4,4,4,31}},{'J',{7,2,2,2,18,18,12}},{'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},{'M',{17,27,21,21,17,17,17}},{'N',{17,25,21,19,17,17,17}},{'O',{14,17,17,17,17,17,14}},{'P',{30,17,17,30,16,16,16}},{'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},{'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},{'U',{17,17,17,17,17,17,14}},{'V',{17,17,17,17,17,10,4}},{'W',{17,17,17,21,21,27,17}},{'X',{17,17,10,4,10,17,17}},{'Y',{17,17,10,4,4,4,4}},{'Z',{31,1,2,4,8,16,31}},
  {'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},{'2',{14,17,1,2,4,8,31}},{'3',{30,1,1,14,1,1,30}},{'4',{2,6,10,18,31,2,2}},{'5',{31,16,16,30,1,1,30}},{'6',{14,16,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},{'8',{14,17,17,14,17,17,14}},{'9',{14,17,17,15,1,1,14}},{'/',{1,2,2,4,8,8,16}},{'-',{0,0,0,31,0,0,0}},{':',{0,4,4,0,4,4,0}},{'.',{0,0,0,0,0,12,12}},{'|',{4,4,4,4,4,4,4}},{'+',{0,4,4,31,4,4,0}},{'%',{17,2,4,8,16,17,0}}};for(char a:s){auto it=font.find(a);if(it!=font.end())for(int i=0;i<7;i++)for(int j=0;j<5;j++)if(it->second[i]&(1<<(4-j)))rect(x+j*scale,y+i*scale,scale,scale,c);x+=6*scale;}}
 void center(int y,const std::string&s,int scale,RGB c){text((W-int(s.size())*6*scale)/2,y,s,scale,c);}
};
struct Projection{float x,y,k;};
Projection project(const Game&g,double z,double x=0){double k=camFocal/z;double offset=road(g.distance+z,g.cfg())-road(g.distance,g.cfg())-slope(g.distance,g.cfg())*z;return {float(W/2+(x-g.x+offset)*k),float(camHorizon+camLift*k),float(k)};}
void band(Draw&d,Projection a,Projection b,double l,double r,RGB c){d.poly({{a.x+float(l*a.k),a.y},{a.x+float(r*a.k),a.y},{b.x+float(r*b.k),b.y},{b.x+float(l*b.k),b.y}},c);}
void landscape(Draw&d,const Game&g){const auto&s=g.cfg();for(int y=0;y<180;y+=3)d.rect(0,y,W,3,mix(s.sky,s.horizon,y/180.));if(!s.rain){d.circle(s.night?780:735,82,s.night?18:37,s.night?RGB{211,220,239}:RGB{255,233,174});}
  for(int i=0;i<12;i++){int x=(i*151-int(g.distance*.035))%1100-70;int y=55+(i*31)%65;if(s.night){d.circle((i*211)%W,20+(i*17)%85,1,{221,220,234});}else if(!s.rain){RGB cloud=mix(s.horizon,{255,255,255},.45);d.poly({{float(x),float(y+13)},{float(x+21),float(y+6)},{float(x+38),float(y+7)},{float(x+55),float(y)},{float(x+80),float(y+9)},{float(x+115),float(y+12)},{float(x+93),float(y+19)},{float(x+12),float(y+19)}},cloud);}}
  for(int layer=0;layer<2;layer++){RGB c=layer? s.hills:mix(s.hills,s.horizon,.42);for(int i=-1;i<12;i++){double x=i*115-std::fmod(g.distance*(layer?.16:.065),115.);float h=float((layer?45:72)+((i+17)*29%49));d.poly({{float(x-60),180},{float(x+36),180-h},{float(x+70),180-h*.73f},{float(x+150),180}},c);}}
  if(s.night||g.stage==5){for(int i=0;i<28;i++){int x=i*38-int(std::fmod(g.distance*.18,38.)),h=25+(i*53)%105;RGB c=mix(s.hills,s.night?RGB{15,20,39}:RGB{53,47,65},.65);d.rect(x,174-h,33,h,c);for(int y=180-h;y<168;y+=12)for(int a=4;a<28;a+=9)if((i+y+a)%3!=0)d.rect(x+a,y,4,5,s.night?RGB{244,198,101}:mix(s.accent,c,.4));}}
  d.rect(0,int(camHorizon),W,H-int(camHorizon),s.terrain);
  for(double z=650;z>3.2;){double near=std::max(3.2,z-std::max(1.0,z*.055));auto a=project(g,z),b=project(g,near);int stripe=int((g.distance+z)/13);RGB asphalt=stripe%2?RGB{54,57,67}:RGB{57,60,69};Surface sz=surfaceAt(g.stage,g.distance+z);if(sz!=Surface::Asphalt)asphalt=mix(asphalt,surfaceTint(sz),.38);if(s.rain)asphalt=mix(asphalt,{62,92,106},.34);d.poly({{0,a.y},{W,a.y},{W,b.y},{0,b.y}},stripe%2?s.terrain:shade(s.terrain,.045));band(d,a,b,-5.65,5.65,shade(s.terrain,.23));band(d,a,b,-5.12,5.12,asphalt);band(d,a,b,-5.1,-4.98,{237,219,166});band(d,a,b,4.98,5.1,{237,219,166});if(int((g.distance+z)/9)%2==0)for(int i=1;i<4;i++){double l=-4.8+i*2.4;band(d,a,b,l-.045,l+.045,{217,219,215});}if(int((g.distance+z)/7)%2==0){band(d,a,b,-5.52,-5.13,s.accent);band(d,a,b,5.13,5.52,s.accent);}z=near;}
  for(double z=std::floor((g.distance+330)/26)*26-g.distance;z>7;z-=26){for(int side:{-1,1}){auto p=project(g,z,side*6.1);float k=p.k;d.poly({{p.x-k*.045f,p.y},{p.x+k*.045f,p.y},{p.x+k*.045f,p.y-k*.65f},{p.x-k*.045f,p.y-k*.65f}},{212,214,206});d.rect(int(p.x-k*.07),int(p.y-k*.65),std::max(1,int(k*.14)),std::max(1,int(k*.13)),s.accent);if(g.stage==1||g.stage==0||g.stage==4){auto t=project(g,z,side*(8+int(z)%5));d.poly({{t.x-k*.11f,t.y},{t.x+k*.11f,t.y},{t.x+k*.08f,t.y-k*1.6f},{t.x-k*.08f,t.y-k*1.6f}},shade(s.hills,.55));d.poly({{t.x-k*.7f,t.y-k*.8f},{t.x,t.y-k*2.8f},{t.x+k*.7f,t.y-k*.8f}},shade(s.hills,.22));}}}
}
const std::array<RGB,10> paints{{{236,90,64},{244,188,65},{46,161,170},{220,221,214},{74,103,190},{122,174,98},{182,108,170},{240,142,196},{96,214,182},{196,164,244}}};
void vehicle(Draw&d,const Game&g,const Car&c,bool ghost=false){double z=c.z-g.distance;if(z<3.3||z>650)return;auto p=project(g,z,c.x);float k=p.k,w=float(c.w*k),h=float((c.truck?2.8:1.25)*k);RGB base=paints[c.color%7];if(ghost)base=mix(base,g.cfg().terrain,.58);d.poly({{p.x-w*1.2f,p.y},{p.x+w*1.2f,p.y},{p.x+w*.94f,p.y+k*.22f},{p.x-w*.94f,p.y+k*.22f}}, ghost?mix(base,{40,44,52},.5):RGB{31,34,39});d.rect(int(p.x-w*.9f),int(p.y-k*.37f),std::max(1,int(w*.28)),std::max(1,int(k*.42)),{20,23,28});d.rect(int(p.x+w*.62f),int(p.y-k*.37f),std::max(1,int(w*.28)),std::max(1,int(k*.42)),{20,23,28});if(c.truck){d.poly({{p.x-w,p.y-k*.16f},{p.x+w,p.y-k*.16f},{p.x+w,p.y-h},{p.x-w,p.y-h}},base);d.line(int(p.x),int(p.y-h),int(p.x),int(p.y-k*.18),shade(base,.3));d.poly({{p.x-w,p.y-h},{p.x+w,p.y-h},{p.x+w*.84f,p.y-h-k*.20f},{p.x-w*.84f,p.y-h-k*.20f}},mix(base,{255,255,255},.25));}else{d.poly({{p.x-w,p.y-k*.16f},{p.x+w,p.y-k*.16f},{p.x+w*.96f,p.y-h*.52f},{p.x+w*.67f,p.y-h},{p.x-w*.67f,p.y-h},{p.x-w*.96f,p.y-h*.52f}},base);d.poly({{p.x-w*.68f,p.y-h*.82f},{p.x+w*.68f,p.y-h*.82f},{p.x+w*.83f,p.y-h*.53f},{p.x-w*.83f,p.y-h*.53f}}, ghost?base:RGB{39,56,69});d.poly({{p.x-w*.88f,p.y-h*.5f},{p.x+w*.88f,p.y-h*.5f},{p.x+w*.97f,p.y-h*.4f},{p.x-w*.97f,p.y-h*.4f}},mix(base,{255,255,255},.2));}for(int side:{-1,1}){int xx=int(p.x+side*w*.74f-w*.16f);d.rect(xx,int(p.y-k*.36f),std::max(1,int(w*.32f)),std::max(1,int(k*.11f)),{255,66,69});}
  if(c.brakeTimer>0)for(int side:{-1,1}){int xx=int(p.x+side*w*.74f-w*.16f);d.rect(xx,int(p.y-k*.36f),std::max(1,int(w*.32f)),std::max(1,int(k*.09f)),{255,32,32});}
  if(c.signalTimer>0){int side=c.target>c.x?1:-1;d.rect(int(p.x+side*w*.95f),int(p.y-k*.30f),std::max(1,int(w*.14f)),std::max(1,int(k*.10f)),{255,180,48});}d.rect(int(p.x-w*.23f),int(p.y-k*.28f),std::max(1,int(w*.46f)),std::max(1,int(k*.10f)),{224,219,188});if(c.rival&&z<105&&!ghost){d.rect(int(p.x-9),int(p.y-h-12),18,9,{24,28,36});d.text(int(p.x-5),int(p.y-h-11),std::to_string(c.id),1,{255,224,122});}}
void cockpit(Draw&d,const Game&g){RGB dark{25,29,39},mid{48,52,65},light{76,80,92};d.poly({{0,0},{W,0},{W,31},{0,49}},dark);d.poly({{0,29},{51,33},{179,391},{128,422},{0,210}},dark);d.poly({{14,42},{30,41},{160,395},{147,401}},light);d.poly({{W,22},{W-23,24},{W-124,393},{W,410}},dark);d.poly({{0,408},{130,391},{360,363},{647,366},{W,405},{W,H},{0,H}},dark);d.poly({{145,391},{363,364},{649,367},{840,393},{802,421},{160,421}}, {171,65,48});d.poly({{0,422},{185,398},{762,398},{W,425},{W,H},{0,H}},mid);d.poly({{0,440},{260,421},{709,421},{W,444},{W,456},{0,454}},light);d.rect(293,436,224,87,{28,32,42});for(int i=0;i<2;i++){int x=350+i*106;d.circle(x,478,36,{17,22,29});d.ring(x,478,35,3,{105,115,126});for(int j=0;j<=8;j++){double a=(135+j*33)*3.14159/180;d.line(x+int(cos(a)*27),478+int(sin(a)*27),x+int(cos(a)*31),478+int(sin(a)*31),{218,224,214});}double a=(135+(i==0?g.speed/76: g.speed/76*.87)*264)*3.14159/180;d.line(x,478,x+int(cos(a)*25),478+int(sin(a)*25),{255,104,76});d.circle(x,478,3,{215,220,218});}d.rect(620,445,185,55,{26,30,39});d.rect(632,455,108,22,{13,38,39});d.text(642,461,"VELOCIDADE",1,{97,207,170});for(int i=0;i<4;i++)d.rect(633+i*35,483,27,7,{77,84,96});d.circle(775,465,12,{97,105,116});d.circle(775,465,8,dark);d.rect(842,459,64,11,{22,27,35});d.rect(842,475,64,11,{22,27,35});
  int cx=403,cy=536;d.ring(cx,cy,80,15,{17,20,28});d.ring(cx,cy,77,3,{110,114,123});double steer=g.vx*.06;for(int i=0;i<3;i++){double a=steer+i*2.094-1.57;float dx=cos(a)*65,dy=sin(a)*65;d.poly({{float(cx-9),float(cy-9)},{float(cx+9),float(cy+9)},{float(cx+dx+8),float(cy+dy+6)},{float(cx+dx-8),float(cy+dy-6)}},{30,34,44});}d.circle(cx,cy,29,dark);for(int side:{-1,1}){int x=cx+side*61;d.poly({{float(x-20),540},{float(x+20),540},{float(x+side*4+15),496},{float(x+side*4-15),496}}, {186,85,50});d.circle(x+side*4,494,14,{223,169,121});}
  d.rect(665,42,171,56,dark);d.rect(671,48,159,44,{116,147,156});d.poly({{671,92},{830,92},{769,63},{731,63}},{66,70,79});d.line(750,65,750,91,{228,220,184});for(auto&c:g.cars)if(c.alive&&c.z<g.distance&&c.z>g.distance-75){double z=g.distance-c.z;int x=int(750+(g.x-c.x)*90/(z+8));int y=int(65+150/(z+8));d.rect(std::clamp(x,674,818),std::clamp(y,51,82),std::max(3,int(60/(z+8))),5,paints[c.color%7]);}}
void minimap(Draw&d,const Game&g){int x=792,y=176,w=154,h=92;d.rect(x-3,y-3,w+6,h+6,{20,24,34});double len=g.cfg().length;for(int i=1;i<56;i++){double z0=len*(i-1)/55,z1=len*i/55;d.line(x+int(w*(i-1)/55),y+h/2-int(road(z0,g.cfg())*5.5),x+int(w*i/55),y+h/2-int(road(z1,g.cfg())*5.5),g.cfg().accent);}int cx=x+int(w*clamp(g.distance/len,0,1)),cy=y+h/2-int(road(g.distance,g.cfg())*5.5);d.circle(cx,cy,3,{255,240,181});}
void render(Draw&d,const Game&g,Camera cam,const Car* ghost=nullptr,double ghostDelta=1e9){landscape(d,g);
  for(const auto&p:g.pickups)if(p.active){double z=p.z-g.distance;if(z>3.3&&z<650){auto q=project(g,z,p.x);float k=q.k,r=std::max(2.f,k*.42f);RGB col=p.type==PickupType::Shield?RGB{110,180,255}:(p.type==PickupType::Turbo?RGB{255,176,64}:RGB{180,120,255});d.poly({{q.x,q.y-r},{q.x+r,q.y},{q.x,q.y+r},{q.x-r,q.y}},col);}}
  std::vector<const Car*> sorted;for(auto&c:g.cars)if(c.alive)sorted.push_back(&c);if(ghost)sorted.push_back(ghost);std::sort(sorted.begin(),sorted.end(),[](auto a,auto b){return a->z>b->z;});for(auto c:sorted)vehicle(d,g,*c,c==ghost);if(cam==Camera::Cockpit)cockpit(d,g);else {d.poly({{405,473},{555,473},{540,409},{420,409}},paints[7+(paintOffset%3)]);d.poly({{425,424},{535,424},{518,400},{442,400}},{45,61,75});d.rect(411,467,26,10,{255,59,53});d.rect(523,467,26,10,{255,59,53});}
  if(g.cfg().rain)for(int i=0;i<65;i++){int x=(i*97+int(g.time*320))%W,y=(i*63+int(g.time*510))%380;d.line(x,y,x-8,y+19,{160,185,199});}
  RGB white{239,240,229},accent=g.cfg().accent,black{20,24,34};d.rect(19,49,282,63,black);d.text(30,59,g.cfg().name,2,accent);d.text(30,80,g.cfg().subtitle,1,white);d.rect(30,96,260,6,{68,74,83});d.rect(30,96,int(260*clamp(g.distance/g.cfg().length,0,1)),6,accent);d.rect(19,121,204,48,black);d.text(30,130,"POS "+std::to_string(g.rank())+"/12",2,white);d.text(30,151,"VIVOS "+std::to_string(g.survivors())+"/12",1,accent);d.rect(19,188,150,28,black);d.text(29,196,"TEMPO "+std::to_string(int(std::ceil(std::max(0.0,g.cfg().limit-g.time)))),2,white);
  d.rect(19,220,150,10,black);d.rect(19,220,int(150*clamp(g.boost,0,1)),10,g.boost>=.99?accent:white);if(g.combo>1)d.text(19,234,"COMBO "+std::to_string(g.combo),1,accent);
  if(g.shield)d.text(19,248,"ESCUDO",1,{110,180,255});
  if(g.slowTimer>0)d.text(100,248,"REDUTOR",1,{180,120,255});
  if(checkpointSettings.enabled)d.text(19,262,"RETRIES "+std::to_string(checkpointSettings.retries-g.retries)+"/"+std::to_string(checkpointSettings.retries),1,accent);
  d.rect(776,114,164,50,black);d.text(788,123,std::to_string(int(g.speed*3.6))+" KM/H",2,white);d.text(788,146,std::to_string(int(std::max(0.0,g.cfg().length-g.distance)))+" M RESTANTES",1,accent);
  d.text(320,60,"PISO "+std::string(surfaceName(g.surface())),1,accent);
  if(g.airborne)d.text(320,116,"AR",2,accent);
  if(medalTimer>0)d.center(120,std::string(medalName(lastMedal))+"!",3,accent);
  if(records.stages[g.stage].bestTime>0)d.text(776,280,"BEST "+std::to_string(records.stages[g.stage].bestTime).substr(0,5)+"S",1,white);
  if(g.eventTimer>0)d.text(320,150,g.lastEvent,1,accent);
  if(ghostDelta<1e8)d.text(320,80,std::string("GHOST ")+(ghostDelta>=0?"+":"-")+std::to_string(int(std::abs(ghostDelta)))+" M",1,accent);
  d.text(20,520,"WASD / SETAS  |  SHIFT TURBO  |  P PAUSA  |  C CAMERA  |  V PINTURA  |  M SOM",1,white);
  minimap(d,g);
  if(g.state!=State::Racing){d.rect(184,146,592,252,black);d.rect(184,146,592,5,accent);std::string title,sub,action;if(g.state==State::Menu){title="VELOZ / 12";sub="12 PILOTOS. UMA COLISAO E VOCE SAI.";action="ENTER PARA CORRER";}if(g.state==State::Paused){title="PAUSA";sub="A ESTRADA PODE ESPERAR";action="P OU ENTER PARA VOLTAR";}if(g.state==State::Crashed){title="ELIMINADO";sub=g.reason;action="R OU ENTER PARA TENTAR DE NOVO";}if(g.state==State::Complete){title="FASE CONCLUIDA";sub="PONTOS "+std::to_string(g.score)+"  |  POS "+std::to_string(g.rank())+"/12";action="ENTER PARA PROXIMA FASE";}if(g.state==State::Won){title="CAMPEAO DA ROTA";sub="6 FASES CONCLUIDAS  |  PONTOS "+std::to_string(g.score);action="ENTER PARA NOVA CAMPANHA";}d.center(175,title,4,accent);d.center(224,sub,2,white);d.center(271,action,2,accent);d.center(314,"ACELERE W / FREIE S / DESVIE A D",1,white);d.center(333,"6 FASES  |  MODO SOLO  |  SEM SEGUNDA CHANCE",1,white);d.center(353,"ESC PARA SAIR",1,white);}}
// Scripted driver used only by --demo; picks the clearest lane ahead.
Input demoInput(const Game&g){
 int best=1;double bestScore=-1e9;
 for(int l=0;l<4;l++){
  double nearest=1e9;
  for(const auto&c:g.cars)if(c.alive&&c.z>g.distance&&c.z-g.distance<90&&std::abs(c.x-lane(l))<c.w+1.1)nearest=std::min(nearest,c.z-g.distance);
  double score=nearest-2.2*std::abs(lane(l)-g.x);
  if(score>bestScore){bestScore=score;best=l;}
 }
 double err=lane(best)-g.x-g.vx*.18;
 return {err<-.12,err>.12,true,false,g.boost>.55};
}
int main(int argc,char**argv){bool preview=argc>=3&&std::string(argv[1])=="--preview";bool demo=argc>=3&&std::string(argv[1])=="--demo";int demoSeconds=demo?std::clamp(std::atoi(argv[2]),1,60):0;SDL_SetMainReady();if(SDL_Init(SDL_INIT_VIDEO)!=0){std::cerr<<SDL_GetError()<<'\n';return 1;}auto win=SDL_CreateWindow("VELOZ / 12 - Corrida de sobrevivencia",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,(preview||demo)?SDL_WINDOW_HIDDEN:SDL_WINDOW_RESIZABLE);if(!win){std::cerr<<SDL_GetError()<<'\n';SDL_Quit();return 1;}auto r=SDL_CreateRenderer(win,-1,(preview||demo)?SDL_RENDERER_SOFTWARE:SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);if(!r)r=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);if(!r){std::cerr<<SDL_GetError()<<'\n';SDL_DestroyWindow(win);SDL_Quit();return 1;}SDL_RenderSetLogicalSize(r,W,H);Draw d(r);Game g;g.start(demo?4:(preview&&argc>=4?std::clamp(std::atoi(argv[3])-1,0,5):0));g.state=(preview||demo)?State::Racing:State::Menu;
  if(!loadConfig("config")) loadConfig("../config");
  Ghost ghost;Audio audio;Telemetry tele;bool muted=false;Camera cam=Camera::Cockpit;State prevState=g.state;
  records=loadRecords();
  if(demo){
   std::vector<unsigned char> pixels(W*H*3);int frames=demoSeconds*30;
   for(int f=0;f<frames;f++){
    Camera shot=Camera((f*4/frames)%4);const auto&p=veloz::cameraPresets[int(shot)];
    camFocal=p.focal;camHorizon=p.horizon;camLift=p.lift;
    for(int k=0;k<4;k++){if(g.state!=State::Racing)g.start(g.stage);g.step(1./120,demoInput(g));}
    render(d,g,shot);
    if(SDL_RenderReadPixels(r,nullptr,SDL_PIXELFORMAT_RGB24,pixels.data(),W*3)!=0){std::cerr<<SDL_GetError()<<'\n';return 2;}
    std::fwrite(pixels.data(),1,pixels.size(),stdout);
   }
   std::fflush(stdout);
  }
  else if(preview){g.speed=47;g.distance=0;g.x=-.9;render(d,g,cam);std::vector<unsigned char> pixels(W*H*3);if(SDL_RenderReadPixels(r,nullptr,SDL_PIXELFORMAT_RGB24,pixels.data(),W*3)!=0){std::cerr<<SDL_GetError()<<'\n';return 2;}std::ofstream out(argv[2],std::ios::binary);out<<"P6\n"<<W<<" "<<H<<"\n255\n";out.write((char*)pixels.data(),pixels.size());if(!out)return 3;}
  else {audio.open();bool running=true;std::array<bool,512> before{};auto last=SDL_GetPerformanceCounter();double acc=0;while(running){SDL_Event ev;while(SDL_PollEvent(&ev))if(ev.type==SDL_QUIT)running=false;const auto*k=SDL_GetKeyboardState(nullptr);auto edge=[&](int i){return k[i]&&!before[i];};if(edge(SDL_SCANCODE_ESCAPE))running=false;if(edge(SDL_SCANCODE_C))cam=Camera((int(cam)+1)%4);if(edge(SDL_SCANCODE_M))muted=!muted;if(edge(SDL_SCANCODE_V))paintOffset=(paintOffset+1)%3;if(edge(SDL_SCANCODE_F3))tele.enabled=!tele.enabled;if(edge(SDL_SCANCODE_P)){if(g.state==State::Racing)g.state=State::Paused;else if(g.state==State::Paused)g.state=State::Racing;}if(edge(SDL_SCANCODE_RETURN)){switch(g.state){case State::Menu:case State::Won:ghost.reset();g.newRun();break;case State::Crashed:ghost.reset();g.start(g.stage);break;case State::Complete:ghost.reset();g.next();break;case State::Paused:g.state=State::Racing;break;default:break;}}if(edge(SDL_SCANCODE_R)&&g.state==State::Crashed){ghost.reset();g.start(g.stage);}for(int i:{SDL_SCANCODE_ESCAPE,SDL_SCANCODE_C,SDL_SCANCODE_M,SDL_SCANCODE_V,SDL_SCANCODE_F3,SDL_SCANCODE_P,SDL_SCANCODE_RETURN,SDL_SCANCODE_R})before[i]=k[i];auto now=SDL_GetPerformanceCounter();double frame=std::min(.15,double(now-last)/SDL_GetPerformanceFrequency());acc+=frame;last=now;const CameraPreset& preset=veloz::cameraPresets[int(cam)];double tf=preset.focal,th=preset.horizon,tl=preset.lift;if(g.boostTimer>0)tf*=.90;if(g.airborne){th-=std::min(8.0,g.airHeight*.8);tl+=std::min(1.0,g.airHeight*.05);}double s=std::min(1.0,frame*6.0);camFocal+=(tf-camFocal)*s;camHorizon+=(th-camHorizon)*s;camLift+=(tl-camLift)*s;medalTimer=std::max(0.0,medalTimer-frame);Input in{bool(k[SDL_SCANCODE_LEFT]||k[SDL_SCANCODE_A]),bool(k[SDL_SCANCODE_RIGHT]||k[SDL_SCANCODE_D]),bool(k[SDL_SCANCODE_UP]||k[SDL_SCANCODE_W]),bool(k[SDL_SCANCODE_DOWN]||k[SDL_SCANCODE_S]||k[SDL_SCANCODE_SPACE]),bool(k[SDL_SCANCODE_LSHIFT]||k[SDL_SCANCODE_RSHIFT])};tele.begin();while(acc>=1./120){if(g.state==State::Racing)ghost.sample(g.time,g.distance,g.x);g.step(1./120,in);bool finished=prevState==State::Racing&&g.state!=State::Racing;if(finished)ghost.finish();if(finished&&(g.state==State::Complete||g.state==State::Won)){lastMedal=medalFor(g.stage,g.time);saveStage(g.stage,g.time,g.score);records=loadRecords();medalTimer=3.0;}prevState=g.state;acc-=1./120;}tele.stepMs=tele.end();double gz=0,gx=0,gd=1e9;Car gc{};const Car*gp=nullptr;if(ghost.sampleAt(g.time,gz,gx)){gc.z=gz;gc.x=gx;gc.w=.78;gc.color=2;gc.alive=true;gp=&gc;gd=g.distance-gz;}tele.begin();render(d,g,cam,gp,gd);tele.renderMs=tele.end();tele.cars=int(g.cars.size());
 if(tele.enabled){RGB t{233,236,220};d.text(320,100,"STEP "+std::to_string(tele.stepMs).substr(0,5)+" MS",1,t);
  d.text(320,116,"DRAW "+std::to_string(tele.renderMs).substr(0,5)+" MS",1,t);
  d.text(320,132,"CARS "+std::to_string(tele.cars),1,t);}
 audio.update(g.speed,g.state==State::Crashed,g.state==State::Racing&&g.distance>g.cfg().length-300,muted,g.boostTimer>0,g.shield>0||g.slowTimer>0,g.airborne);SDL_RenderPresent(r);SDL_Delay(1);}audio.close();}
  SDL_DestroyRenderer(r);SDL_DestroyWindow(win);SDL_Quit();return 0;}
