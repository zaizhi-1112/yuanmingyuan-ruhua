#pragma once
#include "brush.hpp"
namespace ru {
// One rotation-minimizing frame per 32 mm of cloth. The rim attaches to
// the measured wrist. Elbows and shoulders are inferred, never XR inputs.
struct Sleeve{
 static constexpr int sections=21;
 struct Cross{V3 width;float nx;V3 height;float ny;V3 centre;float nz;};
 static_assert(sizeof(Cross)==48);
 Cross ring[sections];
 void fit(Pose wrist,const Pose& body,float hand,float size,bool onBoat,float catchWeight=0){
    V3 outward=body.r*hand;
    float scale=.42f*size+.58f;
    V3 shoulder=body.pos+outward*(.183f*scale)-body.f*.135f-up*(.233f*scale);
    if(onBoat)shoulder.z=hi(shoulder.z,.93f);
    // People draw the shoulder slightly back when a palm comes in close.
    // Keep some space between the cuff and upper arm on that folded pose.
    float close=ease((.36f*scale-(shoulder-wrist.pos).len())/(.195f*scale));
    shoulder+=(outward*.018f-body.f*.084f)*close;
    V3 chord=shoulder-wrist.pos;
    float distance=hi(.001f,chord.len());
    V3 along=chord*(1.f/distance);
    if(distance<.002f)along=-body.f;
    // Solve for a 27 cm forearm and 31 cm upper arm. A small bend keeps
    // frame-to-frame motion stable as the player reaches or changes grip.
    float a=.270f*scale,b=.314f*scale;
    float run=limit((sq(distance)+sq(a)-sq(b))/(2*distance),.26f*distance,.463f*distance);
    float rise=sqrtf(hi(0.f,sq(a)-sq(run))+.0011f);
    V3 down=outward*.72f-up*.94f-body.f*.08f;
    V3 bend=down-along*down.dot(along);
    if(bend.mag2()<.0025f)bend=-body.f+along*body.f.dot(along);
    V3 elbow=wrist.pos+along*run+bend.unit()*rise;
    elbow+=(outward*.067f-up*.053f)*close;
    if(onBoat){
       float out=(elbow-body.pos).dot(outward);
       elbow+=outward*(limit(out,.162f,.434f)-out);
       // On the return stroke the elbow folds beside the ribs, behind
       // the wrist. Otherwise the loose fabric can roll over the handle.
       float lead=(elbow-wrist.pos).dot(body.f)+.064f*size;
       elbow=elbow-body.f*(catchWeight*hi(0.f,lead));
       elbow.z=hi(elbow.z,.792f);
    }
    V3 fore=elbow-wrist.pos,upper=shoulder-elbow;
    V3 start=-wrist.f;
    V3 first=fore.unit();
    float bias=.29f+.39f*ease((start.dot(first)-.15f)/.32f);
    first=(start*bias+first*(1-bias)).unit();
    float before=fore.len(),after=upper.len();
    V3 path[sections],directions[sections];float step[sections]{};
    V3 prev=start;
    for(int i=0;i<sections;i++){
       bool near=i<=9;
       float t=near?i/9.f:(i-9)/11.f,u=1.f-t;
       V3 p=near?wrist.pos:elbow,q=near?elbow:shoulder;
       V3 p1=p+(near?first*(before*.33f):along*(after*.276f));
       V3 q1=q-(near?along*(before*.284f):upper*.31f);
       V3 centre=p*(u*u*u)+(p1*u+q1*t)*(3*u*t)+q*(t*t*t);
       V3 tangent=((p1-p)*sq(u)+(q1-p1)*(2*u*t)+(q-q1)*sq(t)).unit();
       if(i==1){centre=wrist.pos+start*(.028f*size);tangent=start;}
       if(!i||tangent.mag2()<.5f)tangent=prev;
       path[i]=centre;directions[i]=tangent;prev=tangent;
       if(i)step[i]=(path[i]-path[i-1]).len();
    }
    // Align the seam to the wrist first. Round the bend over neighbouring
    // sections so a short reach cannot invert the inside of the cuff.
    auto neck=path[1];
    path[1]=neck*.72f+(path[0]+path[2])*.14f;
    path[2]=path[2]*.4f+(neck+path[3])*.3f;
    for(int pass=0;pass<6;pass++){
       auto last=directions[0];
       for(int i=1;i<sections-1;i++){
          auto old=directions[i];
          directions[i]=(old*.52f+(last+directions[i+1])*.24f).unit();
          last=old;
       }
    }
    static constexpr float radius[]={0,.051f,.057f,.065f,.071f,.076f,.08f,.083f,.084f,.084f,
       .085f,.086f,.088f,.092f,.093f,.096f,.096f,.096f,.096f,.096f,.096f};
    static_assert(count(radius)==sections);
    V3 width=wrist.r,high=wrist.u;prev=start;
    for(int i=0;i<sections;i++){
       V3 tangent=directions[i];
       V3 centre=path[i];
       if(i){
          float r=radius[i]*size;
          float run=limit(step[i],.012f,.066f);
          V3 diff=tangent-prev;
          float amount=lo(.66f,.90f*run/r);
          tangent=(prev+diff*lo(1.f,amount/hi(.0001f,diff.len()))).unit();
          // A pair of tilted sections must stay on opposite sides of
          // their cutting planes even at the widest edge of a pleat.
          auto travel=centre-ring[i-1].centre;
          float need=(tangent-prev).len()*r+.1f*run;
          float room=lo(travel.dot(prev),travel.dot(tangent));
          if(room<need)centre+=(prev+tangent)*((need-room)/(1+prev.dot(tangent)));
          // For a wrist near the face, also cap lateral shear. Pull excess
          // slack towards the bisector without reducing the clearance.
          auto mid=(prev+tangent).unit();
          auto shift=centre-ring[i-1].centre;
          auto across=shift-mid*shift.dot(mid);
          float shear=across.len();
          float maxShear=.041f*scale;
          if(shear>maxShear)centre+=across*((maxShear-shear)/shear);
          if(shift.dot(mid)>.065f)centre+=mid*(.065f-shift.dot(mid));

          // Carry the section along the curve without introducing a sudden
          // roll when a wrist is upright or the two shafts face opposite ways.
          V3 axis=prev+tangent;
          float h=1+prev.dot(tangent);
          if(h>.001f)width=(width-axis*(width.dot(tangent)/h)).unit();
          else width=(width-tangent*width.dot(tangent)).unit();
          high=tangent.cross(width).unit()*hand;
       }
       // Cloth sits closer to the upper arm when the elbow is fully bent.
       float span=size*(1.f-.158f*close*ease((i-8.f)/6.f)*ease((20.f-i)/2.f));
       ring[i]={width*span,-tangent.x,high*span,-tangent.y,centre,-tangent.z};
       prev=tangent;
    }
 }
 void send(const Shader& program)const{
    glUniform4fv(program.get("silkPose"),sections*3,&ring[0].width.x);
 }
};
} // namespace ru
