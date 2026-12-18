#pragma once
#include "pads.hpp"
namespace ru {
struct Spyglass {
 bool on=false,steady=false,released=false;
 float grasp=0,pupil=.055f,power=2.5f,goal=2.5f,began=-9,stamped=-1;
 Pose axis{};
 void start(const Pose& head,float t){
    on=true;steady=false;released=false;began=t;stamped=-1;
    power=goal=limit(goal,1.5f,12.f);axis=head;
 }
 void end(){on=steady=released=false;}
 float ticks()const{return limit(log2f(power/1.5f)/3.f,0.f,1.f);}
 void update(const Pose& head,const Input& input,Response& reply){
    auto& right=input.hand[1];auto& left=input.hand[0];
    if(!released&&right.stick.mag2()<.07f&&left.stick.mag2()<.07f)released=true;
    bool hold=right.held(Grab)||left.held(Grab);
    if(hold&&!steady){axis=head;reply.tick(right.held(Grab)?1:0,.17f,20);}
    if(!hold)axis=head;
    steady=hold;
    if(steady&&released){
       // The user may rest the telescope and pan very slowly with the other stick.
       V2 adjust=curve(left.stick);
       if(adjust.mag2()>.0001f){
          float scale=36.f*input.dt/power;
          axis=Pose::at(axis.pos,axis.f.yaw()+adjust.x*scale,limit(axis.f.pitch()+adjust.y*scale,-88.f,88.f));
       }
    }
    float y=released?curve(right.stick,.21f).y:0;
    if(right.hit(Click)){goal=2.5f;reply.tick(1,.2f,22);}
    float before=power;
    goal=limit(goal*exp2f(y*input.dt*1.75f),1.5f,12.f);
    power=smooth(power,goal,input.dt,16.f);
    if(fabsf(power-goal)<.002f)power=goal;
    if(int(power)!=int(before))reply.tick(1,.074f,11);
 }
 // Keep the depth precision needed for a few millimetres of gilt on
 // distant plaques. A local wall, floor or tabletop still occludes the lens.
 void focus(const Roads& roads){
    pupil=lo(1.64f,.068f+power*.134f);
    for(float d=.075f;d<=pupil+.086f;d+=.072f){
       for(int j=0;j<5;j++){
          auto p=axis.along(d);
          if(j)p+=((j<3?axis.r:axis.u)*((j&1)?1.f:-1.f))*(.47f*d/power);
          if(p.z<roads.level(p.xy())+.075f||roads.wall(p.xy(),p.z-.07f,p.z+.07f,true)){
             pupil=hi(.055f,d-.134f);return;
          }
       }
    }
 }
 // Divide both the tangent of the field of view and the eye baseline by
 // the same power. Otherwise zoom would multiply binocular disparity.
 Eye view(const Eye& eye,const Pose& center)const{
    auto offset=center.local(eye.pos-center.pos);
    Pose pose=axis;pose.pos+=axis.vector(offset)*(1/power);
    pose.r=axis.vector(center.local(eye.r));pose.u=axis.vector(center.local(eye.u));
    pose.f=axis.vector(center.local(eye.f));
    return {pose,eye.xx/power,eye.yy/power,eye.ox,eye.oy,pupil};
 }
 Eye pair(const Eye& joint)const{
    return {axis,joint.xx/power+.008f,joint.yy/power+.008f,0,0};
 }
 Eye photo()const{return {axis,.49f/power,.275625f/power,0,0,pupil};}
};
} // namespace ru
