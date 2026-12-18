#pragma once
#include "objects.hpp"
namespace ru {
struct Equipment{
 static float horse(const Travel& v,Articulation& bones,V3 base,float g){
    auto& m=v.mount;float a=m.phase,t=v.time;
    float bounce=g*(.024f-.035f*cosf(a*2))+.004f*sinf(t*2.1f),lean=-.047f*m.steer*g;
    auto p=ridePivots+rigging[m.type].bone;float yaw=v.heading;
    bones.place(0,base,yaw,{0,0,p[0].z+bounce},g*.021f*sinf(a*2)+m.pitch,lean);
    bones.place(1,base,yaw,p[1]+up*(bounce+p[1].y*m.pitch),
        .044f*g*cosf(a*2-.37f)+.026f*sinf(t*1.32f)+m.pitch,lean,.08f*m.steer+.022f*sinf(t*1.086f));
    bones.place(2,base,yaw,p[2]+up*(bounce+p[2].y*m.pitch),
        -.08f-.24f*g+.059f*sinf(t*2.41f),.18f*sinf(t*1.7f)+.129f*g*sinf(a));
    float tuck=ease(m.rise/.5f),gallop=ease((m.rate-3.6f)/2.45f);
    float trot=sat((fabsf(m.rate)-1.55f)/2.33f);
    for(int j=3;j<15;j+=3){
       // The foot's stance interval shortens with speed. Solve both leg
       // segments against the actual height under each moving hoof.
       float x=p[j].x,y=p[j].y;
       bool front=y>0;
       float cycle=a+(x>0?0:PI*(1-.71f*gallop))+(front?0:PI*(.5f+.5f*trot));
       float q=cycle/(2*PI);q-=floorf(q);
       float ratio=.63f-.19f*trot-.12f*gallop,k=sat((q-ratio)/(1-ratio));
       float drive=q<ratio?1-2*q/ratio:1-2*sq(cosf(k*1.570796f));
       float dy=(.464f+.075f*trot)*drive*g;
       float rise=.5f*(1-cosf(k*PI*2))*g*(.157f+.099f*trot);
       float foot=v.roads.step(base.xy()+V2{x,y+dy}.rot(yaw));
       dy=mix(dy,front?-.16f:-.28f,tuck);
       float low=mix(limit(foot-base.z+m.rise,-.27f,.29f)+.17f+rise,front?.5f:.39f,tuck);
       float h=p[j].z-.036f+bounce+y*m.pitch-x*lean;
       float drop=hi(.42f,h-low),dist=sqrtf(sq(dy)+sq(drop)),stretch=hi(1.f,dist/.979f);
       float l1=.538f*stretch,l2=.442f*stretch;
       float bend=acosf(limit((sq(l1)+sq(dist)-sq(l2))/(2*l1*dist),-.97f,1.f));
       float thigh=atan2f(dy,drop)+(front?1:-1)*bend;
       V3 knee{x,y+l1*sinf(thigh),h-l1*cosf(thigh)};
       bones.place(j,base,yaw,{x,y,h},thigh,0,0,stretch);
       bones.place(j+1,base,yaw,knee,atan2f(y+dy-knee.y,knee.z-low),0,0,stretch);
       bones.place(j+2,base,yaw,{x,y+dy,low},.32f*g*sinf(k*2*PI));
    }
    return bounce;
 }
 static float sedan(const Travel& v,Frame& frame,V3 base,float g){
    auto& m=v.mount;float t=v.time,yaw=v.heading;
    float sway=sinf(m.phase)*g,z=.012f*g*cosf(m.phase*2);
    auto p=ridePivots+rigging[m.type].bone;auto& bones=frame.equipment;
    bones.place(0,base,yaw,p[0]+up*z,m.pitch,.013f*sway);
    for(int j=1;j<=4;j++){
       auto b=p[j];b.z+=z+m.pitch*b.y-.013f*sway*b.x;b.x+=.013f*sway;
       bones.place(j,base,yaw,b,-.167f*g+.083f*sinf(t*3+b.y)+.126f*g*sinf(m.phase+b.y),.126f*sway);
    }
    auto& hull=hulls[m.type];
    for(int j=0;j<hull.rows;j++)for(int sign=-1;sign<=1;sign+=2){
       float x=.825f*sign,y=hull.y[j];
       auto pt=base.xy()+V2{x,y}.rot(yaw);float ground=v.roads.step(pt);
       float phase=m.phase+(sign>0?PI:0)+y*.063f;
       float lift=base.z+z+m.pitch*y-.013f*sway*x;
       Costume::wear(frame,5,addZ(pt,ground),yaw,phase,g,0,false,false,0,0,0,0,sign,limit(lift-ground,-.31f,.31f));
    }
    return z;
 }
 static void boat(const Travel& v,Frame& f){
    if(v.sailLift<=.029f||!v.book.sailOn)return;
    auto& bones=f.equipment;bones.group=5;
    auto data=ridePivots+rigging[5].bone;
    float s=v.sailLift,t=v.clock;
    V3 base=addZ(v.body.xy(),.302f);
    for(int j=0;j<8;j++){
       V3 p=data[j];p.z=.354f+(p.z-.354f)*s;
       if(!j)bones.place(j,base,v.heading,p,0,0,0,s);
       else{
          float set=.54f+.16f*sinf((v.heading-55)*D2R)+.037f*sinf(t*1.4f);
          bones.place(j,base,v.heading,p,.025f*sinf(t*3.7f-(j-1)*.43f),.022f*sinf(t*1.66f),-set,s);
       }
    }
 }
 static void compose(const Travel& v,Frame& frame,const Model& model){
    if(v.ring>=0)return;
    auto& m=v.mount;
    // Hull, mast and rigging share one path for both eyes, saved media
    // and offline previews. A mast can never be emitted in isolation.
    if(v.sailing()){
       frame.boat=true;frame.helm=v.body.xy();frame.course=v.heading;frame.pace=fabsf(v.speed);
       frame.skiff(model);
       boat(v,frame);return;
    }
    if(!m.riding())return;
    float g=sat((fabsf(m.rate)+fabsf(m.steer)*.59f)*1.14f);
    frame.equipment.group=m.type;
    V3 base=addZ(v.body.xy(),v.body.z-m.eyes()+m.lift+m.rise);
    frame.equipment.bob=m.horse()?horse(v,frame.equipment,base,g):sedan(v,frame,base,g);
    frame.contact=addZ(base.xy(),v.body.z-m.eyes());frame.direction=v.heading;
    if(m.horse()&&!m.airborne())for(int i=5;i<15;i+=3){
       auto h=frame.equipment.rows[i];frame.foot({h[3],h[7],h[11]-.17f});
    }
 }
 static void visitor(const Travel& v,Frame& f){
    auto& m=v.mount;
    if(v.mounted()){
       float z=v.body.z-m.eyes()+m.lift+m.rise+f.equipment.bob+(m.horse()?.777f:.344f);
       Costume::wear(f,v.book.role,addZ(v.body.xy(),z),v.heading,m.phase,v.amount,v.head.f.pitch(),false,false,0,0,
          m.horse()?1:2,limit(m.rate*.022f,-.04f,.18f));
    }else if(v.sitting()){
       auto& s=chairs[m.seat];
       Costume::wear(f,v.book.role,addZ(s.at.xy(),s.floor),s.heading,0,0,0,false,false,0,0,m.seat+3,s.at.z-s.floor-.749f);
    }else{
       float dir=v.sailing()?v.heading:v.head.f.yaw();
       float z=v.sailing()?.418f:v.body.z-HGT+v.feet.rise;
       float crouch=v.kind==Land||v.challenge()?limit(v.feet.duck+v.bent(),0.f,.78f):0;
       Costume::wear(f,v.book.role,addZ(v.body.xy(),z),dir,v.step*4.21f,v.amount,v.head.f.pitch(),
          v.flying(),v.sailing(),v.fold,v.clock,crouch>.18f?5:0,crouch);
    }
 }
};
} // namespace ru
