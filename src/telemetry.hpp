#pragma once
#include <chrono>
namespace veloz {
// Lightweight frame instrumentation; F3 toggles the overlay in the game.
struct Telemetry {
 using Clock=std::chrono::steady_clock;
 Clock::time_point mark;
 double stepMs=0,renderMs=0;
 int cars=0;
 bool enabled=false;
 void begin(){mark=Clock::now();}
 double end(){return std::chrono::duration<double,std::milli>(Clock::now()-mark).count();}
};
}
