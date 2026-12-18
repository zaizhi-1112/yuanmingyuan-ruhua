#pragma once
#include "pads.hpp"
namespace ru {
// Tracking reports positions rather than button releases. A lost tip or a
// newly visible closed hand must never finish an interrupted interaction.
struct Pinches{
 Pose ray{},grip{},basis{};
 bool visible=false,opening=false,raised=false;
 float clear=0,palm=0,debounce=0,settle=0;
 U32 candidate=0,held=0;
 V3 start{};
 void reset(){*this={};}
 bool sample(Palm& out,int side,const Fingers& f,const Pose* aim,const Pose& head,float dt){
    constexpr U32 need=(1<<0)|(1<<1)|(1<<ThumbTip)|(1<<IndexBase)|(1<<IndexTip)|(1<<MiddleBase)|(1<<MiddleTip)|(1<<LittleBase);
    const V3* q=f.at;
    if((f.valid&need)!=need){reset();return false;}
    auto wrist=q[1],centre=q[0];
    float size=(q[MiddleBase]-wrist).len();
    if(!(size>.037f&&size<.183f&&(centre-head.pos).len()<1.48f)){
       reset();return false;
    }
    float scale=limit(size/.097f,.793f,1.215f);
    V3 across=(q[IndexBase]-q[LittleBase])*(side?1:-1),along=q[MiddleBase]-wrist;
    V3 normal=across.cross(along).unit();
    if(normal.mag2()<.88f||(q[IndexTip]-wrist).len()>.315f||(q[ThumbTip]-wrist).len()>.267f){reset();return false;}
    V3 forward=along.unit(),outward=forward.cross(normal).unit();
    float index=(q[ThumbTip]-q[IndexTip]).len()/scale,middle=(q[ThumbTip]-q[MiddleTip]).len()/scale;
    float d=lo(index,middle);
    float close=.0235f,release=.0385f;
    // Use the system's stabilized aim pose on PICO. Where the interaction
    // profile is absent derive a ray from shoulder and knuckles, not the
    // moving fingertip, to keep buttons still while the index finger curls.
    V3 pinch=q[IndexBase]*.59f+q[MiddleBase]*.29f+q[ThumbTip]*.12f+forward*.033f;
    V3 shoulder=head.pos+east.rot(head.f.yaw())*(side?.162f:-.162f)-up*.245f;
    V3 direction=(pinch-shoulder).unit();
    if(aim&&aim->f.mag2()>.92f&&aim->f.mag2()<1.09f&&(aim->pos-wrist).mag2()<.18f){
       direction=aim->f;pinch=aim->pos;
    }
    if(direction.mag2()<.88f){reset();return false;}
    if(visible&&(centre-grip.pos).len()>.152f){reset();return false;}
    if(!visible){
       reset();visible=true;ray=Pose::at(pinch,direction.yaw(),direction.pitch());
       grip={centre,outward,forward,normal};
    }
    V3 target=(head.pos-centre).unit();
    bool flat=(q[IndexTip]-wrist).len()>size*1.30f&&(q[MiddleTip]-wrist).len()>size*1.34f&&
              f.has(RingTip)&&(q[RingTip]-wrist).len()>size*1.24f;
    bool facing=flat&&normal.dot(target)>.725f&&d>.043f&&forward.z>.22f&&
        centre.z>head.pos.z-.49f&&(centre-head.pos).dot(head.f)>.192f;
    if(!opening){
       clear=d>.041f?clear+dt:0;
       if(clear>=.064f)opening=true;
    }
    if(!facing){palm=hi(0.f,palm-3.f*dt);if(palm<=0)raised=false;}
    else if(!held&&opening)palm=lo(.36f,palm+dt);
    bool flip=palm>=.34f&&!raised&&facing;
    if(flip)raised=true;
    U32 finger=0;
    if(held){
       if((held==Select?index:middle)<release)finger=held;
    }else if(opening&&!facing&&d<close){
       // A fist that closes on several fingers does not operate a control.
       if(index+.006f<middle)finger=Select;
       if(middle+.006f<index)finger=Grab;
    }
    if(candidate!=finger){candidate=finger;debounce=0;}
    debounce+=dt;
    if(finger!=held&&debounce>=(held?.021f:.024f)){
       held=finger;
       if(!held){opening=false;clear=0;}
       else{
          start=centre;basis=Pose::at(centre,head.f.yaw(),0);settle=.068f;palm=0;
       }
    }
    settle=hi(0.f,settle-dt);
    float amount=(direction-ray.f).len();
    float spring=16.f+64.f*sat((amount-.009f)/.127f);
    if((candidate&&!held)||settle>0)spring*=.17f;
    float k=1.f-expf(-spring*dt);
    direction=(ray.f+(direction-ray.f)*k).unit();
    ray=Pose::at(ray.pos+(pinch-ray.pos)*k,direction.yaw(),direction.pitch());
    float a=1.f-expf(-45.f*dt);
    auto front=(grip.f+(forward-grip.f)*a).unit();
    auto right=front.cross(grip.u+(normal-grip.u)*a).unit();
    grip={grip.pos+(centre-grip.pos)*a,right,front,right.cross(front)};
    out={};out.tracked=out.gripped=out.bare=true;out.aim=ray;out.handle=grip;
    out.fingers=f;out.fingers.facing=facing?sat(palm/.34f):0;
    out.buttons=held|(flip?U32(PalmKey):0u);
    out.pull=sat((.049f-index)/.032f);out.squeeze=sat((.049f-middle)/.032f);
    if(held==Grab){
       V3 shift=basis.local(grip.pos-start);
       // Horizontal motion needs only a small wrist movement. Ignore
       // incidental height changes while turning, retain deliberate crouch.
       V2 axis{shift.x/(side?.066f:.080f),side?shift.z/.109f:shift.y/.080f};
       if(side&&fabsf(axis.x)>fabsf(axis.y)*.88f)axis.y=0;
       out.stick=axis*(1.f/hi(1.f,axis.len()));
    }
    return true;
 }
};
} // namespace ru
