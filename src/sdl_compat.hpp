#pragma once
#if __has_include(<SDL2/SDL.h>)
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#elif __has_include(<SDL.h>)
#define SDL_MAIN_HANDLED
#include <SDL.h>
#else
// Minimal SDL2 ABI declarations for environments with the runtime but no headers.
#include <cstdint>
extern "C" {
using Uint8=uint8_t; using Sint16=int16_t; using Uint16=uint16_t; using Uint32=uint32_t; using Uint64=uint64_t;
using SDL_AudioFormat=Uint16; using SDL_AudioDeviceID=Uint32;
struct SDL_Window; struct SDL_Renderer; struct SDL_Texture; struct SDL_Rect {int x,y,w,h;};
struct SDL_FPoint {float x,y;}; struct SDL_Color {Uint8 r,g,b,a;};
struct SDL_Vertex {SDL_FPoint position; SDL_Color color; SDL_FPoint tex_coord;};
#ifndef SDLCALL
#define SDLCALL
#endif
struct SDL_AudioSpec {int freq; SDL_AudioFormat format; Uint8 channels; Uint8 silence; Uint16 samples; Uint16 padding; Uint32 size;
 void (SDLCALL*callback)(void*,Uint8*,int); void*userdata;};
union SDL_Event {Uint32 type; Uint64 align; Uint8 padding[56];};
int SDL_Init(Uint32); void SDL_Quit(); const char* SDL_GetError(); void SDL_SetMainReady();
SDL_Window* SDL_CreateWindow(const char*,int,int,int,int,Uint32); void SDL_DestroyWindow(SDL_Window*);
SDL_Renderer* SDL_CreateRenderer(SDL_Window*,int,Uint32); void SDL_DestroyRenderer(SDL_Renderer*);
int SDL_RenderSetLogicalSize(SDL_Renderer*,int,int); int SDL_SetRenderDrawColor(SDL_Renderer*,Uint8,Uint8,Uint8,Uint8);
int SDL_RenderClear(SDL_Renderer*); void SDL_RenderPresent(SDL_Renderer*); int SDL_RenderFillRect(SDL_Renderer*,const SDL_Rect*);
int SDL_RenderDrawLine(SDL_Renderer*,int,int,int,int); int SDL_RenderGeometry(SDL_Renderer*,SDL_Texture*,const SDL_Vertex*,int,const int*,int);
int SDL_PollEvent(SDL_Event*); const Uint8* SDL_GetKeyboardState(int*); void SDL_PumpEvents();
Uint64 SDL_GetPerformanceCounter(); Uint64 SDL_GetPerformanceFrequency(); void SDL_Delay(Uint32);
int SDL_RenderReadPixels(SDL_Renderer*,const SDL_Rect*,Uint32,void*,int);
int SDL_InitSubSystem(Uint32);
SDL_AudioDeviceID SDL_OpenAudioDevice(const char*,int,const SDL_AudioSpec*,SDL_AudioSpec*,int);
void SDL_CloseAudioDevice(SDL_AudioDeviceID);
void SDL_PauseAudioDevice(SDL_AudioDeviceID,int);
}
constexpr Uint32 SDL_INIT_VIDEO=0x20, SDL_INIT_AUDIO=0x10, SDL_WINDOW_RESIZABLE=0x20, SDL_WINDOW_HIDDEN=8, SDL_RENDERER_SOFTWARE=1, SDL_RENDERER_ACCELERATED=2, SDL_RENDERER_PRESENTVSYNC=4, SDL_QUIT=0x100;
constexpr SDL_AudioFormat AUDIO_S16SYS=0x8010;
constexpr int SDL_WINDOWPOS_CENTERED=0x2FFF0000;
constexpr int SDL_SCANCODE_A=4,SDL_SCANCODE_C=6,SDL_SCANCODE_D=7,SDL_SCANCODE_V=25,SDL_SCANCODE_M=37,SDL_SCANCODE_P=19,SDL_SCANCODE_R=21,SDL_SCANCODE_S=22,SDL_SCANCODE_W=26,SDL_SCANCODE_F3=60,SDL_SCANCODE_RETURN=40,SDL_SCANCODE_ESCAPE=41,SDL_SCANCODE_SPACE=44,SDL_SCANCODE_RIGHT=79,SDL_SCANCODE_LEFT=80,SDL_SCANCODE_DOWN=81,SDL_SCANCODE_UP=82,SDL_SCANCODE_LSHIFT=225,SDL_SCANCODE_RSHIFT=229;
constexpr Uint32 SDL_PIXELFORMAT_RGB24=0x17101803;
#endif
