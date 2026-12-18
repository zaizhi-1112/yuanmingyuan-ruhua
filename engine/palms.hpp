#pragma once
#include "grip.hpp"
namespace ru {
// Blend neighbouring phalanges in the vertex shader. Controller users get
// relaxed/pointing/grasping poses; tracked hands follow measured landmarks.
constexpr char fingerVS[]=
#include "sleeve.inc"
R"GLSL(
layout(location=0)in vec3 pos;
layout(location=1)in vec3 normal;
layout(location=2)in highp uint part;
layout(location=3)in vec4 ink;
layout(location=4)in highp uvec4 joint;
uniform vec4 model[48];
out float pieceTag;
out vec3 local,world,N,finish;
void main(){
 int a=int(joint.x)*3,b=int(joint.y)*3;
 float t=float(joint.z)/255.;
 vec4 x=mix(model[a],model[b],t),y=mix(model[a+1],model[b+1],t),z=mix(model[a+2],model[b+2],t);
 vec4 p=vec4(pos,1.);
 pieceTag=float(part);
 local=pos-vec3(-.0012,.063,-.022);
 world=vec3(dot(x,p),dot(y,p),dot(z,p));
 N=vec3(dot(x.xyz,normal),dot(y.xyz,normal),dot(z.xyz,normal));
 if(part>=5u){Fabric cloth=dress(local,normal);world=cloth.position;N=cloth.normalOut;}
 finish=ink.rgb;
 gl_Position=vp(world);
}
)GLSL";
struct FingerRig{
 struct Hand{
    bool active=false;Sleeve sleeve;
    // Previous pose in the wrist frame, never in garden coordinates.
    V3 local[26]{};
    U32 known=0;
    float gap[26]{};
    float grip=0,trigger=0,scale=1,lift=0,pointing=0;
    V3 joint[5][4]{};
    float transform[16][12]{};
    void set(int index,V3 a,V3 b,V3 c,V3 origin){
       auto m=transform[index];
       m[0]=a.x;m[1]=b.x;m[2]=c.x;m[3]=origin.x;
       m[4]=a.y;m[5]=b.y;m[6]=c.y;m[7]=origin.y;
       m[8]=a.z;m[9]=b.z;m[10]=c.z;m[11]=origin.z;
    }
    void align(int id,V3 a,V3 b,V3 p,V3 q,const Pose& base,float mirror){
       float span=hi((a-b).len(),.005f);
       V3 v=(q-p).unit();
       if(v.mag2()<.4f)v=base.f;
       V3 x=(base.r-v*v.dot(base.r));
       if(x.mag2()<.023f)x=v.cross(base.u)*mirror;
       x=x.unit();V3 z=x.cross(v)*mirror;
       V3 along=(b-a).unit(),side=along.cross(up).unit(),back=side.cross(along);
       V3 u=base.r*side.x+base.f*side.y;
       // Preserve the roll of the nail around the thumb axis.
       if(id<=3){
          // Transport the transverse axis by the shortest turn from the bind
          // bone. Projecting it onto v's plane flips the nail as the thumb
          // rolls across the palm and the two axes become nearly parallel.
          V3 from=base.vector(along);
          float den=1.f+from.dot(v);
          if(den>.005f){
             V3 across=u-(from+v)*(u.dot(v)/den);
             x=across.unit();z=x.cross(v)*mirror;
          }
       }
       x=x*scale;z=z*scale;v=v*limit((q-p).len()/span,scale*.49f,scale*1.58f);
       auto apply=[&](V3 d){return x*side.dot(d)+v*along.dot(d)+z*back.dot(d);};
       set(id,apply(east),apply(north),apply(up),p-apply(a));
    }
 } state[2];
 V3 bind[5][4]{};
 Shader program;
 GLuint vao=0,vb=0,ib=0;int n=0;
 bool load(){
    auto assetData=asset("fingers.bin");Reader r(assetData);
    U32 magic=r.num(),nv=r.num();n=int(r.num());
    auto points=r.take<V3>(20);
    auto skin=r.take<U8>(24ull*nv);auto idx=r.take<U32>(n);
    if(magic!=0x52474e46||!r.ok||r.n||!points||!skin||!idx||!nv||!n){assetData.close();return false;}
    memcpy(bind,points,sizeof(bind));
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);
    glGenBuffers(1,&vb);glBindBuffer(GL_ARRAY_BUFFER,vb);glBufferData(GL_ARRAY_BUFFER,nv*24,skin,GL_STATIC_DRAW);
    glGenBuffers(1,&ib);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ib);glBufferData(GL_ELEMENT_ARRAY_BUFFER,4*n,idx,GL_STATIC_DRAW);
    for(int k=0;k<5;k++)glEnableVertexAttribArray(k);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,24,nullptr);
    glVertexAttribPointer(1,3,GL_BYTE,GL_TRUE,24,(void*)12);
    glVertexAttribIPointer(2,1,GL_UNSIGNED_BYTE,24,(void*)15);
    glVertexAttribPointer(3,4,GL_UNSIGNED_BYTE,GL_TRUE,24,(void*)16);
    glVertexAttribIPointer(4,4,GL_UNSIGNED_BYTE,24,(void*)20);
    assetData.close();
    return program.make(fingerVS,gripFS,space3,space3)&&validGL("五指");
 }
 void drop(){program.drop();glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&vb);glDeleteBuffers(1,&ib);}
 void reset(){state[0].active=state[1].active=false;}
 // Height of the seat, rail and wicker handle under a palm, with a
 // short soft edge so brushing along a surface is continuous. Metres.
 static float seat(V3 p,float pad){
    float x=fabsf(p.x),y=fabsf(p.y);
    float bench=ease((y+pad-.225f)/.105f);
    float spar=ease((p.x+pad-.201f)/.087f);
    float rail=ease((x+pad-.340f)/.077f);
    float height=hi(.441f+.160f*bench,hi(.441f+.218f*spar,.439f+.254f*rail));
    float basket=ease((-p.y+pad-.766f)/.104f)*ease((.273f+pad-fabsf(p.x+.219f))/.084f);
    return hi(height,.589f+.263f*basket);
 }
 // Keep the controller/ray and the tracked joints intact. The visible
 // fingers make a loose cup as the shaft rises from below the palm.
 // The wrist seam matches both skins at the moment of contact.
 static V3 cup(int digit,int bone){
    const V3 thumb[]={{-.019f,-.059f,.018f},{-.041f,-.046f,.006f},
                      {-.049f,-.042f,-.013f},{-.044f,-.034f,-.033f}};
    if(!digit)return thumb[bone];
    float x=-.030f+.020f*(digit-1);
    float shift=digit==4?-.005f:digit==2?.002f:0.f;
    const V3 point[]={{x,-.002f+shift,.034f+shift*.36f},
                     {x,.025f+shift*.4f,.023f},{x,.032f+shift*.4f,.002f},
                     {x,.030f+shift*.28f,-.022f-shift}};
    return point[bone];
 }
 static V3 between(V3 a,V3 b,float f){return a+(b-a)*f;}
 void track(int i,const Palm& h,bool point,float dt,const Pose& head,const Frame& frame,
            const OarHands::Stroke* landing=nullptr){
    auto& s=state[i];float sign=i?1.f:-1.f;
    float trigger=hi(h.pull,h.held(Select)?1.f:0.f),grip=hi(h.squeeze,h.held(Grab)?1.f:0.f);
    s.pointing=s.active?smooth(s.pointing,point?1.f:0.f,dt,19.f):(point?1.f:0.f);
    s.trigger=s.active?smooth(s.trigger,trigger,dt,27):trigger;
    s.grip=s.active?smooth(s.grip,grip,dt,25):grip;
    Fingers filtered=h.fingers;
    auto& f=filtered;
    V3* q=f.at;
    if(!s.active||!h.bare)s.known=0;
    float size=h.bare?limit((q[MiddleBase]-q[Wrist]).len()/.097f,.77f,1.2f):1;
    s.scale=s.active?smooth(s.scale,size,dt,12):size;
    s.active=true;
    auto base=h.handle;
    if(h.bare){
       base.pos=q[Wrist];
       V3 x=(q[LittleBase]-q[IndexBase]).unit();
       V3 y=(q[MiddleBase]-base.pos).unit();
       base.u=x.cross(y).unit()*sign;
       base.f=base.u.cross(x).unit()*sign;
       base.r=x;
       // Smooth small landmark flicker only. A moving wrist, a camera
       // turn and a teleport must all carry the hand without a frame of lag.
       for(int j=2;j<26;j++){
          U32 bit=1u<<j;
          if(!f.has(j)){
             s.gap[j]+=dt;
             if((s.known&bit)&&s.gap[j]<.095f){
                q[j]=base.pos+base.vector(s.local[j])*s.scale;
                f.valid|=bit;
             }else s.known&=~bit;
             continue;
          }
          V3 next=base.local(q[j]-base.pos)*(1/s.scale);
          if(s.known&bit){
             float span=(next-s.local[j]).len();
             float follow=mix(26.f,137.f,ease((span-.001f)/.015f));
             next=between(s.local[j],next,1.f-expf(-follow*dt));
          }
          s.gap[j]=0;s.known|=bit;s.local[j]=next;
          q[j]=base.pos+base.vector(next)*s.scale;
       }
    }else{
       V3 y=between(base.f,h.aim.f,mix(.61f,.89f,s.pointing)).unit();
       V3 u=base.r.cross(y).unit();
       if(u.mag2()<.74f){y=base.f;u=base.u;}
       V3 x=y.cross(u);
       float bank=mix(.61f,.37f,s.pointing)*sign;
       base.u=x*sinf(bank)+u*cosf(bank);
       base.f=y;base.r=y.cross(base.u)*sign;
       base.pos=h.handle.pos-base.f*.059f+base.u*.014f;
    }
    float take=landing?landing->weight():0;
    Pose originalBase=base;
    Pose wrist=base;
    wrist.pos=wrist.point(0,-.015f*s.scale,-.00236f*s.scale);
    float factor=s.scale,compression=1;
    V3 shift{};
    if(take>0){
       auto p=landing->wrist();
       float t=landing->reach();
       // Let go above the handle, so the wood leaves through the
       // opening between the thumb and index rather than through a nail.
       float settle=ease((t-.742f)/.167f);
       auto side=int(landing->aft!=bool(i));
       auto rod=landing->swing(OarHands::cradle(frame,side),side?1.f:-1.f);
       V3 beneath=rod.pos-landing->grip.pos;
       float low=1-ease((landing->grip.pos.z-.876f)/.161f);
       // Finger reach, cap diameter and the cuff all grow with the
       // measured hand. Reserve room for them before approaching.
       float allowance=hi(0.f,landing->scale-1)*(.069f+low*.094f);
       float room=(.043f+low*.055f+allowance)*(1-ease((t-.515f)/.478f));
       // Correct the small transverse offset only. Following the cap
       // longitudinally would pull the wrist sideways as the oar docks.
       shift=up*room;
       shift+=p.f*((beneath-shift).dot(p.f)*settle);
       p.pos+=shift;
       wrist.pos=between(wrist.pos,p.pos,take);
       wrist.f=between(wrist.f,p.f,take).unit();
       wrist.r=between(wrist.r,p.r,take);
       wrist.u=wrist.r.cross(wrist.f).unit()*sign;
       if(wrist.u.mag2()<.5f){wrist.f=p.f;wrist.u=p.u;}
       wrist.r=wrist.f.cross(wrist.u)*sign;
       float angle=take*.173f;
       base.f=wrist.f*cosf(angle)+wrist.u*sinf(angle);
       base.u=wrist.u*cosf(angle)-wrist.f*sinf(angle);
       base.r=wrist.r;
       compression=mix(1,.735f,take);
       factor=mix(s.scale,landing->scale,take);
       base.pos=wrist.pos+(base.f*(.015f*compression)+base.u*.00236f)*factor;
    }
    s.set(0,base.r*factor,base.f*(factor*compression),base.u*factor,base.pos);
    // The user can look down to their lap without rolling the whole torso.
    V3 r=addZ(head.r.xy(),0).unit();
    if(r.mag2()<.5f)r=head.f.cross(up).unit();
    // Meet pad to pad, rather than placing the centres of both rounded
    // fingertips on the same point. Keep the tracked points for hit testing.
    int pinch=-1;V3 contact{};
    if(h.bare&&take==0&&f.has(4)&&f.has(5)){
       float di=(q[5]-q[IndexTip]).len(),dm=(q[5]-q[MiddleTip]).len();
       int tip=di<=dm?IndexTip:MiddleTip;
       float separation=lo(di,dm)/s.scale;
       if(separation<.032f&&f.has(tip-1)&&f.has(tip)){
          V3 t=(q[5]-q[4]).unit(),a=(q[tip]-q[tip-1]).unit();
          float rt=.00999f*s.scale,rf=(tip==IndexTip?.00771f:.00818f)*s.scale;
          V3 d=q[tip]-a*rf-(q[5]-t*rt);
          if(d.len()>.001f&&t.mag2()>.95f&&a.mag2()>.95f){
             pinch=tip==IndexTip?1:2;
             // Keep the pads separated during the approach. Their slightly
             // elliptical ends roll into contact only at the end of the pinch.
             float roll=mix(.00023f,-.00045f,ease((separation-.011f)/.008f));
             // The thumb rolls further onto its pad when reaching the middle finger.
             if(tip==MiddleTip)roll+=.00060f*ease((.021f-separation)/.007f);
             float correction=limit((d.len()-rt-rf+roll*s.scale)*.5f,-.0055f*s.scale,.0073f*s.scale);
             contact=d.unit()*(correction*ease((.032f-separation)/.018f));
          }
       }
    }
    for(int k=0;k<5;k++){
       const int first=(k?2+k*5:2);
       auto v=bind[k];auto target=s.joint[k];
       // From index to little finger the relaxed hand closes progressively.
       const float rest[]={0,.175f,.237f,.301f,.353f};
       float curl=k==1?lo(.88f,mix(rest[1],.028f,s.pointing)+.60f*s.trigger+.08f*s.grip):
          mix(rest[k],.795f+.027f*k,s.grip);
       float angle[]={.79f,2.09f,2.98f};
       target[0]=originalBase.pos+originalBase.vector(v[0])*s.scale;
       if(h.bare&&f.has(first)){
          // The proximal landmark of a tracked finger may be further out
          // than the sculpted palm. Soften the transition at the knuckle.
          V3 delta=q[first]-target[0];
          float reach=(k?.006f:.011f)*s.scale;
          target[0]+=delta*lo(1.f,reach/hi(delta.len(),.0001f));
       }
       for(int m=1;m<=3;m++){
          V3 d=v[m]-v[m-1];
          if(h.bare&&f.has(first+m)){
             // Unreliable knuckles should not kink the shaft in a missing
             // segment. Interpolate to the visible tip inside the same ray.
             V3 limb=q[first+m]-target[m-1];
             float length=limb.len(),natural=d.len()*s.scale;
             if(length>natural*.22f&&length<natural*2.23f){
                // The tracked knuckles sometimes coincide or swap places.
                // Limit stretch and keep non-thumb joints on a flexion arc.
                auto axis=limb*(1/length);
                if(k&&m>1){
                   auto prev=(target[m-1]-target[m-2]).unit();
                   float cosine=axis.dot(prev);
                   if(cosine<-.10f){
                      auto tangent=(axis-prev*cosine).unit();
                      axis=tangent.mag2()>.9f?(tangent*.995f-prev*.10f):prev;
                   }
                }
                target[m]=target[m-1]+axis*limit(length,natural*.56f,natural*(k?1.49f:1.68f));
                continue;
             }
          }
          if(h.bare&&m<3&&f.has(first+3)){
             V3 end=q[first+3]-target[m-1];
             V3 along=end.unit();
             V3 back=originalBase.u-along*originalBase.u.dot(along);
             float span=(v[3]-v[m-1]).len();
             float part=limit(d.len()/hi(.001f,span),.15f,.82f);
             if(end.len()>.005f){
                float arch=lo(.018f*s.scale,hi(0.f,span*s.scale-end.len())*.45f);
                target[m]=target[m-1]+end*part+back*arch;
                continue;
             }
          }
          if(!k){
             float across=.094f+.682f*s.grip;
             V3 a={-.005f+.017f*(m-1),.020f,-.016f};
             d=(d*(1-across)+a*across).unit()*d.len();
          }else{
             float c=angle[m-1]*curl;
             // In a loose grip the four rays converge towards the scaphoid.
             float adduct=(.051f-.042f*k)*ease(curl/.43f);
             d.x+=adduct*d.y;
             d={d.x*(1-.75f*curl),d.y*cosf(c)+d.z*sinf(c),-d.y*sinf(c)+d.z*cosf(c)};
          }
          target[m]=target[m-1]+originalBase.vector(d)*s.scale;
       }
       if(pinch>=0&&(k==0||k==pinch)){
          V3 move=k==0?contact:contact*(-1);
          target[1]+=move*.18f;target[2]+=move;target[3]+=move;
       }
       if(h.bare&&!k){
          // A long last thumb landmark is common in a tight pinch. Take up the
          // excess at the knuckle instead of clamping the tip short of contact.
          V3 last=target[3]-target[2];
          float length=last.len(),reach=(v[3]-v[2]).len()*s.scale*1.36f;
          if(length>reach)target[2]+=last*((length-reach)/length);
       }
       if(take>0){
          for(int m=0;m<4;m++){
             auto& gp=landing->grip;
             auto goal=gp.pos+gp.vector(cup(k,m))*landing->scale+shift;
             target[m]=between(target[m],goal,take);
          }
       }
       for(int j=0;j<3;j++)s.align(1+3*k+j,v[j],v[j+1],target[j],target[j+1],base,sign);
    }
    // Constrain only the drawn hand. Preserve the measured palm pose,
    // pinch distances, hit point and movement of the actual controller.
    s.lift=0;
    if(frame.boat){
       auto boat=Pose::at(addZ(frame.helm,0),frame.course,0);
       auto required=[&](V3 p,float radius){
          auto loc=boat.local(p-boat.pos);
          float z=seat(loc,radius);
          if(landing){
             float start=landing->reach();
             float clear=ease((fabsf(loc.x)+radius-.36f)/.078f);
             z+=.105f*clear*ease(start/.155f)*(1-ease((start-.46f)/.34f));
          }
          return z+radius-loc.z;
       };
       s.lift=hi(0.f,required(wrist.pos,.080f*s.scale));
       for(auto& finger:s.joint)for(int k=0;k<4;k++)
          s.lift=hi(s.lift,required(finger[k],(k?.021f:.039f)*s.scale));
       if(s.lift>0){
          wrist.pos.z+=s.lift;
          for(auto& digit:s.joint)for(auto& q:digit)q.z+=s.lift;
          for(auto& m:s.transform)m[11]+=s.lift;
       }
    }
    Pose shoulders={head.pos,r,up.cross(r),up};
    if(take>0){
       auto p=landing->shoulders;
       shoulders.pos=between(shoulders.pos,p.pos,take);
       shoulders.r=between(r,p.r,take).unit();
       if(shoulders.r.mag2()<.5f)shoulders.r=p.r;
       shoulders.f=up.cross(shoulders.r);
    }
    s.sleeve.fit(wrist,shoulders,sign,factor,frame.boat,take);
 }
 void paint(const Eye& eye,const Colorway& silk,float dark){
    if(!state[0].active&&!state[1].active)return;
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
    glBindVertexArray(vao);program.start(eye,0,eye.depthStart());program.i("grains",8);program.f("night",dark);
    program.v3("robe",rgb(silk.main));program.v3("edge",rgb(silk.edge));program.v3("trim",rgb(silk.stone));program.v3("shade",rgb(silk.deep));
    for(const auto& h:state)if(h.active){
       glUniform4fv(program.model,48,h.transform[0]);h.sleeve.send(program);
       glDrawElements(GL_TRIANGLES,n,GL_UNSIGNED_INT,nullptr);
    }
 }
};
} // namespace ru
