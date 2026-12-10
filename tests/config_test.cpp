#include "config.hpp"
#include <iostream>
#include <stdexcept>
using namespace veloz;
void check(bool c,const char*m){if(!c)throw std::runtime_error(m);}
int main(){try{
 auto parts=csvLine("cockpit,790,174,1.45");
 check(parts.size()==4&&parts[0]=="cockpit","csv parsing");
 check(applyStageRow("0,3000,1.5,0.8,120,0.95"),"valid stage row");
 check(stages[0].length==3000&&stages[0].grip==.95,"stage override applied");
 check(!applyStageRow("9,3000,1.5,0.8,120,0.95"),"invalid stage id rejected");
 check(!applyStageRow("0,abc,1.5,0.8,120,0.95"),"invalid number rejected");
 applyStageRow("0,2600,1.0,0.65,110,1.0");
 check(stages[0].length==2600,"restore default stage");
 check(applyPhysicsRow("1.0,1.1,1.0,1.0"),"physics override");
 check(physicsTuning.accel==1.1,"physics applied");
 check(!applyPhysicsRow("0,1,1,1"),"invalid physics rejected");
 applyPhysicsRow("1,1,1,1");
 check(applyCameraRow("far,700,160,1.8"),"camera override");
 check(cameraPresets[2].focal==700,"camera applied");
 check(!applyCameraRow("unknown,700,160,1.8"),"invalid camera mode rejected");
 applyCameraRow("far,690,158,1.9");
 check(applyGameRow("1,2,5")&&checkpointSettings.enabled,"checkpoint config");
 check(!applyGameRow("1,9,5"),"invalid retries rejected");
 applyGameRow("1,2,5");
 check(!loadConfig("/caminho/que/nao/existe"),"missing config is non-fatal");
 check(stages[0].length==2600&&physicsTuning.accel==1.0,"defaults survive missing config");
 std::cout<<"Config checks passed\n";
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
