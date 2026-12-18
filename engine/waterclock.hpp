#pragma once
#include "park.hpp"
namespace ru {
// The film's dawn composition is the initial state. Additional trials use
// one nozzle per casting or all twelve. Measurements are in the sculptor's
// frame. The stream is born a little inside the mouth, behind the lip.
struct Outlet {float y,z,r,depth;};
static constexpr Outlet lip[]={
 {.311f,.983f,.0031f,.026f},{.366f,1.006f,.014f,.084f},{.324f,.991f,.019f,.113f},
 {.280f,.973f,.0046f,.031f},{.491f,1.006f,.021f,.124f},{.36f,1.041f,.010f,.063f},
 {.478f,.997f,.010f,.083f},{.35f,.986f,.0042f,.029f},{.263f,.991f,.0088f,.052f},
 {.395f,.987f,.0056f,.046f},{.383f,.989f,.010f,.070f},{.349f,1.003f,.018f,.082f}
};
static constexpr int noon=count(figures);
static_assert(count(lip)==noon);
struct WaterArc{
    V3 source;
    float duration;
    V3 target;
    float width,kind,phase;
    static WaterArc from(int i){
        auto& k=figures[i];auto m=lip[i];
        float pull=.003f; // The shader continues behind the visible lip into the throat.
        V3 target=i==3?V3{570.416f,308.764f,1.055f}:V3{570.541f,309.f,1.055f};
        V3 source=k.at+addZ(k.front*(m.y-pull),m.z-pull*.48f);
        float run=(target.xy()-source.xy()).len();
        float duration=sqrtf((source.z-target.z+.48f*run)/4.905f);
        return {source,duration,target,m.r,1.f+m.depth,.087f+.0691f*i};
    }
};
static_assert(sizeof(WaterArc)==sizeof(float)*10);
} // namespace ru
