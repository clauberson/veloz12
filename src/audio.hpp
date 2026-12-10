#pragma once
#include "sdl_compat.hpp"
#include <atomic>
#include <cmath>
namespace veloz {
// Everything is synthesised at runtime: the game ships no sound files.
class Audio {
 SDL_AudioDeviceID dev=0;
 std::atomic<int> speedKmh{0};
 std::atomic<int> flags{0}; // 1 = impact, 2 = last lap, 4 = muted, 8 = boost, 16 = item, 32 = airborne
 static constexpr double FREQ=22050.0;
 static void SDLCALL mix(void* user,Uint8* raw,int len){
  Audio* self=static_cast<Audio*>(user);
  auto* out=reinterpret_cast<Sint16*>(raw);
  int frames=len/4;
  int sp=self->speedKmh.load(), fl=self->flags.load();
  static double phase=0,bassPhase=0,elapsed=0,stepTime=0,envelope=0;
  static int step=0,lastFlags=0; static unsigned lcg=12345u;
  static const double notes[8]={55,65.41,73.42,65.41,58.27,73.42,65.41,49};
  if((fl&1)&&!(lastFlags&1)) envelope=1.0;
  lastFlags=fl;
  double volume=(fl&4)?0.0:0.16;
  double engineFreq=55.0+sp*0.45;
  for(int i=0;i<frames;i++){
   phase+=engineFreq/FREQ; if(phase>=1.0)phase-=1.0;
   double engine=(phase*2.0-1.0)*0.45+std::sin(phase*6.283185)*0.55;
   stepTime+=1.0/FREQ;
   if(stepTime>=0.27){stepTime-=0.27;step=(step+1)&7;}
   bassPhase+=notes[step]*(fl&2?1.5:1.0)/FREQ;
   if(bassPhase>=1.0)bassPhase-=1.0;
   double bass=std::sin(bassPhase*6.283185)*0.35;
   lcg=lcg*1664525u+1013904223u;
   double noise=(int(lcg>>16)%2048)/1024.0-1.0;
   elapsed+=1.0/FREQ;
   double beep=(fl&2)?std::sin(elapsed*6.283185*880.0)*0.10*bool(int(elapsed*2)&1):0.0;
   double whoosh=(fl&8)?noise*0.22:0.0;
   double chime=(fl&16)?std::sin(elapsed*6.283185*1320.0)*0.10:0.0;
   double airTone=(fl&32)?std::sin(elapsed*6.283185*(440.0+sp*4.0))*0.08:0.0;
   double v=(engine*volume+bass*volume*0.6+noise*envelope*0.45+beep*volume+whoosh+chime+airTone)*32767.0;
   if(v>32767) v=32767;
   else if(v<-32767) v=-32767;
   out[2*i]=out[2*i+1]=Sint16(v);
   envelope*=0.9994;
  }
 }
 public:
 bool open(){
  SDL_InitSubSystem(SDL_INIT_AUDIO);
  SDL_AudioSpec want{};
  want.freq=int(FREQ); want.format=AUDIO_S16SYS; want.channels=2; want.samples=1024;
  want.callback=&Audio::mix; want.userdata=this;
  dev=SDL_OpenAudioDevice(nullptr,0,&want,nullptr,0);
  if(dev) SDL_PauseAudioDevice(dev,0);
  return dev!=0;
 }
 void close(){if(dev){SDL_PauseAudioDevice(dev,1);SDL_CloseAudioDevice(dev);dev=0;}}
 void update(double speed,bool impact,bool lastLap,bool muted,bool boosting=false,bool item=false,bool airborne=false){
  speedKmh.store(int(speed*3.6));
  int f=impact?1:0; if(lastLap)f|=2; if(muted)f|=4; if(boosting)f|=8; if(item)f|=16; if(airborne)f|=32;
  flags.store(f);
 }
 bool ready()const{return dev!=0;}
};
}
