#include "../core/esp_math.h"
#include <iostream>
#include <cstdlib>
#include <limits>

int main() {
    using namespace nfsmod::esp;
    unsigned checks=0;
    const auto require=[&](bool condition,const char* message) {
        ++checks;
        if (!condition) { std::cerr<<message<<'\n'; std::exit(1); }
    };
    Matrix identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    // Synthetic perspective: clip.w=z; offset camera tests row order and translation.
    Matrix projection{1,0,0,0,0,1,0,0,0,0,1,1,0,0,-1,0};
    Matrix camera{0,1,0,0,-1,0,0,0,0,0,1,0,20,-10,30,1};
    Matrix view{0,-1,0,0,1,0,0,0,0,0,1,0,10,20,-30,1};
    auto vp=Multiply(view,projection);
    require(ValidCamera(camera,view,projection,vp),"coherent translated camera rejected");
    ScreenPoint point;
    require(WorldToScreen(vp,{20,-10,40},100,50,800,600,point) &&
        std::abs(point.x-500)<0.001f && std::abs(point.y-350)<0.001f,"center projection/viewport origin");
    require(WorldToScreen(vp,{20,-5,40},100,50,800,600,point) &&
        std::abs(point.x-700)<0.001f && std::abs(point.y-350)<0.001f,"row convention and Y inversion");
    require(!WorldToScreen(vp,{20,-10,20},0,0,800,600,point),"behind camera accepted");
    require(!WorldToScreen(vp,{20,-10,30},0,0,800,600,point),"zero clip W accepted");
    require(!WorldToScreen(vp,{20,10,40},0,0,800,600,point),"offscreen accepted");
    require(!WorldToScreen(vp,{20,-10,40},0,0,0,600,point),"zero viewport accepted");
    auto stale=vp; stale[12]+=10;
    require(!ValidCamera(camera,view,projection,stale),"inconsistent VP accepted");
    auto invalid=vp; invalid[4]=std::numeric_limits<float>::quiet_NaN();
    require(!WorldToScreen(invalid,{20,-10,40},0,0,800,600,point),"NaN accepted");
    require(!ValidCamera(camera,view,projection,invalid),"nonfinite camera accepted");
    Matrix empty{};
    require(!ValidTransform(empty),"zero basis accepted");
    require(!ValidCamera(camera,view,empty,empty),"zero projection accepted");
    std::cout<<checks<<" geometry checks passed\n";
}
