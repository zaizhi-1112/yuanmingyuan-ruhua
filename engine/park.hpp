#pragma once
#include "base.hpp"
namespace ru {
struct Troupe{int start,n,bone,count;};
struct Plinth{int start,length;};
struct Bronze{
 V3 at;V2 front;V3 center;float size;V3 focal;float extent;
 Plinth far,mid,detail,accessory;int replace,torso;
};
struct Chair{V3 at;float floor,heading,radius;};
struct Basin{float level,x0,x1,y0,y1;int first,n;};
struct Probe{V2 p;float base,top;int feet;};
struct Footprint{int first,n,rows;float y[4];};
#include "court_data.hpp"
static constexpr const char* zodiac[]={"子鼠","丑牛","寅虎","卯兔","辰龙","巳蛇","午马","未羊","申猴","酉鸡","戌狗","亥猪"};
static_assert(count(zodiac)==count(figures));
static inline float poolLevel(V2 p){
 if(p.x<371||p.x>776||p.y<231||p.y>337)return 0;
 for(auto& q:fountains){
    if(p.x<q.x0||p.x>q.x1||p.y<q.y0||p.y>q.y1)continue;
    bool wet=false;auto e=poolEdge+q.first;
    for(int i=0,j=q.n-1;i<q.n;j=i++){
       auto a=e[i],b=e[j];
       if((a.y>p.y)!=(b.y>p.y)&&p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x)wet=!wet;
    }
    if(wet)return q.level;
 }
 return 0;
}
static inline bool oldFigure(int k){
 if(k<1346||k>1369)return false;
 for(auto& g:figures)if(g.replace==k)return true;
 return false;
}
static inline bool nearFountain(V3 p,float power=1){return (p-V3{577,309,3}).mag2()<sq(82.f*limit(power,1.f,4.f));}
} // namespace ru
