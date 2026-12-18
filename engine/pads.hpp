#pragma once
#include "base.hpp"
namespace ru {
enum Button:U32{Select=1,Grab=2,First=4,Second=8,Click=16,MenuKey=32,AlignKey=64,MapKey=128,CaptureKey=256,AirKey=512,NextKey=1024,SettingsKey=2048,ContextKey=4096,JumpKey=8192,SprintKey=16384,CrouchKey=32768,ScopeKey=65536,TripKey=131072,PalmKey=262144};
enum JointId{PalmCenter=0,Wrist=1,ThumbTip=5,IndexBase=7,IndexTip=10,MiddleBase=12,MiddleTip=15,RingTip=20,LittleBase=22,LittleTip=25};
struct Fingers{
 // OpenXR joint order. Local to this frame, never serialized or sent to the recorder.
 V3 at[26]{};
 U32 valid=0;
 bool has(int joint)const{return valid&(1u<<joint);}
 float facing=0;
};
struct Palm{
 Pose aim{},handle{};
 bool tracked=false,gripped=false,bare=false;
 Fingers fingers{};
 V2 stick{};float pull=0,squeeze=0;
 U32 buttons=0,down=0,released=0;
 bool hit(Button b)const{return down&b;}
 bool upEdge(Button b)const{return released&b;}
 bool held(Button b)const{return buttons&b;}
};
struct Input{
 Eye eyes[2]{};
 Pose head{};
 Palm hand[2]{};
 float dt=0;
 // Only frames accepted by the runtime, never refresh-rate guesses.
 int rate=0,eyeWidth=0,eyeHeight=0;
 bool focused=false,reset=false,back=false,natural=false,canSeeRoom=false,controllerLesson=false;
 void combine(){
    auto a=eyes[0],b=eyes[1];
    V3 f=(a.f+b.f).unit(),u=(a.u+b.u).unit(),r=f.cross(u).unit();
    head={(a.pos+b.pos)*.5f,r,f,r.cross(f)};
 }
};
struct Response{
 float buzz[2]{},ms[2]{};
 bool quit=false;
 void tick(int hand,float strength=.23f,float duration=32){
    if(hand>=0&&hand<2&&strength>buzz[hand]){buzz[hand]=sat(strength);ms[hand]=duration;}
 }
};
// No held button on a resumed or reconnected controller may cause an action.
struct Debounce{
 U32 last[2]{},wait[2]{63,63};
 bool awake[2]{},neutral[2]{},natural[2]{};
 void arm(){for(int i=0;i<2;i++){awake[i]=false;neutral[i]=false;wait[i]=63;last[i]=0;}}
 void apply(Input& in){
    if(!in.focused||in.reset)arm();
    for(int i=0;i<2;i++){
       auto& p=in.hand[i];bool live=in.focused&&p.tracked;
       if(!live){p={};awake[i]=neutral[i]=false;last[i]=0;wait[i]=63;continue;}
       if(!awake[i]||natural[i]!=p.bare){
          wait[i]=p.buttons;awake[i]=true;neutral[i]=false;last[i]=0;natural[i]=p.bare;
       }
       wait[i]&=p.buttons;p.buttons&=~wait[i];
       p.down=p.buttons&~last[i];p.released=last[i]&~p.buttons;
       last[i]=p.buttons;
       if(p.stick.mag2()<.055f)neutral[i]=true;
       if(!neutral[i])p.stick={};
    }
 }
};
static inline V2 curve(V2 v,float dead=.18f){
 float r=v.len();
 if(r<=dead)return {};
 float t=sat((r-dead)/(1-dead));return v*(t*(.54f+.46f*t)/r);
}
// Stage Y is vertical in OpenXR. Engine Z is vertical and north points along -Z of the stage.
struct Rig{
 V3 hub{},world{};float spin=0;
 Pose pose(const Pose& source)const{
    Pose r=source.rotate(spin);r.pos=world+(source.pos-hub).rot(spin);return r;
 }
 Eye map(const Eye& c)const{return {pose(c),c.xx,c.yy,c.ox,c.oy};}
 Pose zero(const Pose& raw,V3 point,float heading){
    hub=raw.pos;world=point;spin=turn(heading,raw.f.yaw());return pose(raw);
 }
 void pivot(const Pose& raw,float delta){
    V3 p=pose(raw).pos;world.x=p.x;world.y=p.y;hub.x=raw.pos.x;hub.y=raw.pos.y;
    spin=turn(spin+delta,0);
 }
 void place(const Pose& raw,V3 target){
    world=target;hub=raw.pos;
 }
 Palm map(const Palm& p)const{
    Palm q=p;if(q.tracked){q.aim=pose(q.aim);q.handle=pose(q.handle);
       if(p.bare)for(int i=0;i<26;i++)if(p.fingers.has(i))q.fingers.at[i]=world+(p.fingers.at[i]-hub).rot(spin);
    }return q;
 }
 Eye joint(const Input& in)const{
    float x=0,y=0;Pose mid=pose(in.head);
    for(auto& view:in.eyes){
       for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
          auto d=in.head.local(view.f+view.r*((i+view.ox)*view.xx)+view.u*((j+view.oy)*view.yy));
          x=hi(x,fabsf(d.x)/hi(.12f,d.y));y=hi(y,fabsf(d.z)/hi(.12f,d.y));
       }
    }
    return {mid,x+.055f,y+.055f,0,0};
 }
};
} // namespace ru
