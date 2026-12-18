#pragma once
#include "roads.hpp"
namespace ru {
struct Bend{int style,first,n;};
#include "bends.hpp"
// Each tile restores the exact public walking grid and the three independent
// road networks. Asset remains memory mapped. Don't touch it before a ride.
struct Surface{
 struct Tile{U8 height[64],gap[64],pass[3][64];};
 Bytes blob{};const U32* ids=nullptr;
 const Tile* table=nullptr;
 ~Surface(){blob.close();}
 bool ensure(){
    if(table)return true;
    blob.close();blob=asset("riding.bin");Reader r(blob);
    if(r.num()!=0x52545631||r.num()!=Ncell/64)return false;
    int countTiles=int(r.num());if(countTiles<=0||countTiles>Ncell/64)return false;
    auto a=r.take<U32>(Ncell/64);auto b=r.take<Tile>(countTiles);
    if(!r.ok||r.n)return false;
    for(int i=0;i<Ncell/64;i++)if(a[i]>=U32(countTiles))return false;
    ids=a;table=b;return true;
 }
 struct Entry{const Tile* tile;int k;};
 Entry entry(int i)const{
    int x=i%NX,y=i/NX;return {table+ids[(y>>3)*(NX/8)+(x>>3)],(y&7)*8+(x&7)};
 }
 static int style(int type){return type<3?0:type-2;}
 int pass(int i,int type)const{
    if(i<0||i>=Ncell)return 0;
    Entry e=entry(i);return e.tile->pass[style(type)][e.k];
 }
 float height(int i)const{
    Entry e=entry(i);return e.tile->height[e.k]*.0625f;
 }
 float level(V2 p)const{
    int i=cell(p);if(i<NX+1||i>=Ncell-NX-1)return 0;
    float h=height(i);V2 offset=p-centerOf(i);
    if(offset.x>=-.042f)h=hi(h,height(i+1));
    if(offset.x<.042f)h=hi(h,height(i-1));
    if(offset.y>-.042f)h=hi(h,height(i-NX));
    if(offset.y<=.042f)h=hi(h,height(i+NX));
    if(fabsf(offset.x)>=.044f&&fabsf(offset.y)>=.044f)h=hi(h,height(i+(offset.x>0?1:-1)+(offset.y>0?-NX:NX)));
    return h;
 }
 struct Ground{float ground,pitch,lift;};
 bool grade(const Roads& r,int type,V2 p,float heading,Ground& result,float previous=-1,bool precise=true,float rise=0)const{
    if(!table||type<0||type>=count(hulls)||p.x<=-1370||p.x>=1298||p.y<=-1180||p.y>=600)return false;
    bool horse=type<3;
    // A shrub or a shadow under an arch used to discard an entire half-
    // metre riding cell before checking the rider. Only recover cells on
    // a measured pavement, with the final swept hull test still required.
    auto tread=[&](int i){
       auto e=entry(i);
       float z=e.tile->height[e.k]*.0625f;
       if(!e.tile->gap[e.k]){
          if(!precise||!horse)return 0.f;
          return r.paving(i);
       }
       return z;
    };
    if(!tread(cell(p)))return false;
    auto groundAt=[&](V2 at){
       if(!precise||!horse)return level(at);
       int k=cell(at);float z=tread(k);
       if(!z)return level(at);
       if(at.x>=-817.5f&&at.x<=-785.f&&fabsf(at.y+157.34f)<1.85f)return r.step(at);
       return hi(z,level(at));
    };
    V2 dir=bearing(heading),axis{dir.y,-dir.x};
    float reach=horse?1.05f:type==4?2.24f:1.29f;
    float cx=groundAt(p);
    if(previous>=0&&fabsf(cx-previous)>.326f)return false;
    float front=groundAt(p+dir*reach),rear=groundAt(p-dir*reach),slope=(front-rear)/(2*reach);
    if(fabsf(slope)>(horse?.492f:.39f))return false;
    float floor=r.step(p);
    float mid=limit((front+rear+cx)/3,cx-.27f,cx+.27f);
    float sn=fabsf(dir.x),cs=fabsf(dir.y),edge=.25f*(cs+sn);
    float w=(horse?.48f:1.195f)+.034f,l=(horse?1.51f:type==4?2.71f:1.82f)+.034f;
    float dx=w*cs+l*sn,dy=w*sn+l*cs,x=(p.x+1380)*2-.5f,y=(610-p.y)*2-.5f;
    // Separating-axis test on every square intersecting the carriage,
    // including the rear bearers swinging around each tight corner.
    int left=int(ceilf(x-2*dx-.5f)),right=int(floorf(x+2*dx+.5f)),bottom=int(floorf(y+2*dy+.5f));
    for(int a=int(ceilf(y-2*dy-.5f));a<=bottom;a++)for(int b=left;b<=right;b++){
       float u=(b-x)*.5f,v=(y-a)*.5f,t=u*dir.x+v*dir.y;
       if(fabsf(u*dir.y-v*dir.x)>w+edge||fabsf(t)>l+edge)continue;
       int key=a*NX+b;float z=tread(key);
       if(!z){
          // At a bend the corner of the enclosing box may touch the
          // verge. Test that square and keep the actual hoof/body checks.
          if(!horse||!precise||!r.paving(cell(p)))return false;
          V2 q=centerOf(key);z=r.level(q);
          if(z<=0||r.wet(q)||r.barrier(q)||r.wall(q,z+.386f,z+2.63f+rise))return false;
       }
       float d=z-mid-limit(t,-reach,reach)*slope;
       bool over=fabsf(t)>reach+(horse?.05f:.29f);
       if(d>(over?.656f:.596f)||d<-(over?.836f:.596f))return false;
    }
    result={floor,atanf(slope),mid-floor};
    if(!precise)return true;
    if(!r.fits(p,floor)||fabsf(floor-cx)>.38f)return false;
    const auto& hull=hulls[type];
    for(int j=0;j<hull.n;j++){
       const auto& c=checks[hull.first+j];V2 q=p+axis*c.p.x+dir*c.p.y;
       float foot=mid+c.p.y*slope,z=r.level(q);
       if(c.feet&&(r.wet(q)||r.barrier(q)))return false;
       if(!c.feet&&c.base>.62f&&z>foot+c.base-.11f)return false;
       if(r.wall(q,hi(z+.389f,foot+c.base),foot+c.top+rise))return false;
    }
    if(rise>0)for(int j=-1;j<=1;j++){
       if(r.wall(p+axis*(j*.22f),mid+1.52f,mid+2.63f+rise))return false;
    }
    return true;
 }
};
struct Mount{
 int type=-1,seat=-1;
 float phase=0,pitch=0,lift=0,rate=0,steer=0,beat=0,blink=-6;
 bool guiding=false;int goal=0;float progress=0,wait=0;
 // Keep a separate cursor for a passenger's directions. A stop, a second
 // destination or a failed connection never erases the planned itinerary.
 int leg=0;float distance=0;V2 anchor{};
 bool diverted=false,returning=false;
 float rise=0,vertical=0;
 bool sedan()const{return type==3||type==4;}
 bool airborne()const{return rise>0||vertical>0;}
 bool planned()const{return goal>0;}
 bool riding()const{return type>=0;}
 bool resting()const{return seat>=0;}
 bool horse()const{return type>=0&&type<3;}
 float eyes()const{return horse()?2.39f:1.935f;}
};
} // namespace ru
