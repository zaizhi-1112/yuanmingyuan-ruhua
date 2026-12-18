#pragma once
#include "garden.hpp"
#include "court.hpp"
#include "day.hpp"
#include "lantern.hpp"
#include "joinery.hpp"
namespace ru {
constexpr char treeVertex[]=R"GLSL(
layout(location=0)in highp uvec4 vertex;
uniform vec4 model[126];
uniform sampler2D palette;
uniform vec3 walker;
out vec3 world;out vec4 paint;out vec3 shadePos;
out vec2 sprig;
out vec2 sprigBase;
#ifndef SUN
 out float cover;
#endif
void main(){
 int k=gl_InstanceID*3;
 vec4 v=vec4(vertex.xyz,1.);
 vec3 w=vertex.w>=65536u?uintBitsToFloat(vertex.xyz):vec3(dot(model[k],v),dot(model[k+1],v),dot(model[k+2],v));
 if(vertex.w<65536u&&model[k+2].x>=1024.){
    vec4 row=model[k+2];
    float z=dot(row.zw,v.zw),h=z-row.y;
    w.z=z+(row.x-1024.)*smoothstep(.04,1.2,h)*(1.-smoothstep(3.,10.,h));
 }
 int tag=int(vertex.w&65535u);sprig=vec2(0.);sprigBase=vec2(-1.);
 if(tag>32767){
    int a=(tag>>11)&7;
    vec2 corner=vec2(float((tag>>9)&1),float((tag>>10)&1));
    sprig=corner;sprigBase=vec2(float(a&3),float(a>>2));
    tag=tag&511;
    float bend=sin(w.y*.63+w.x*.37+w.z*.35+eye.w*.96);
    w.xy+=clamp((w.z-.65)*.24,0.,1.)*bend*vec2(.033,.017);
    vec3 gap=w-walker;
    float reach=1.-smoothstep(.05,.92,dot(gap.xy,gap.xy)+.27*gap.z*gap.z);
    w.xy+=gap.xy*inversesqrt(.021+dot(gap.xy,gap.xy))*(.54*reach);
    w.z-=.21*reach;
 }
#ifdef SUN
 gl_Position=vec4(sunCoord(w),1.);
#else
 cover=float((tag>>9)&63)/63.;
 world=w;paint=texelFetch(palette,ivec2(tag&511,0),0);
 if((tag&511)==263)paint.a=8./255.;
 gl_Position=vp(w);shadePos=sunCoord(w)*.5+.5;
#endif
}
)GLSL";
struct Frame {
 float time=0,magnify=1;
 GLuint ring=0;
 int clockFace=3,previousFace=-1;
 float valveTime=-20;
 void changeTime(const GardenTime& h){
    if(!h.rate){previousFace=-1;valveTime=-20;}
    else if(clockFace!=h.face()){
       previousFace=clockFace;valveTime=time;
    }
    clockFace=h.face();
 }
 Daylight light;MovingLights lights;
 bool fountain=true,boat=false,wet=false;
 V3 jar{},walker{},contact{};float direction=0;
 V2 helm{};float course=0,pace=0;
 Articulation equipment;
 Array<Part> live;
 int nf=0,nr=0,nw=0;
 float feet[30]{},ripples[24]{},wakes[16]{};
 void newFrame(float t){lights.n=0;time=t;boat=false;jar={};equipment.group=-1;live.clear();nf=nr=nw=0;}
 void foot(V3 v){if(nf<10){feet[3*nf]=v.x;feet[3*nf+1]=v.y;feet[3*nf+2]=v.z;nf++;}}
 void ripple(V2 p,float age,float power){if(nr<6&&age>=0&&age<2.3f){ripples[4*nr]=p.x;ripples[4*nr+1]=p.y;ripples[4*nr+2]=age;ripples[4*nr+3]=power;nr++;}}
 void wake(V2 p,V2 d){if(nw<4){wakes[4*nw]=p.x;wakes[4*nw+1]=p.y;wakes[4*nw+2]=d.x;wakes[4*nw+3]=d.y;nw++;}}
 void skiff(const Model& model){
    if(!boat)return;
    float a=course*D2R,sa=sinf(a),ca=cosf(a);
    if(light.lamps>.012f){
       auto at=addZ(helm+V2{sa,ca}*1.547f,.799f);
       lights.add(Fixture::post(at,{sa,ca,0},.387f,3,3.333f));
    }
    if(pace>.035f)wake(helm,{sa,ca});
    for(int id:boatHull){
       const Mesh& m=model.mesh[id];if(!m.n)continue;
       Instance p=model.transforms[m.first];p.center=addZ(helm,.418f);auto v=p.tr.m;
       for(int j=0;j<4;j++){
          float w=j==3?1.f:0.f,dx=(v[j]+979.26178f*w)*.594f,dy=(v[j+4]+191.86687f*w)*.915f;
          v[j]=dx*sa-dy*ca+helm.x*w;v[j+4]=dx*ca+dy*sa+helm.y*w;
       }
       live.add({id,p,id==cargoId?model.passengerCargo:0,0});
    }
 }
};
struct Painter{
 Garden garden;Court court;LightGarden lamps;SkiffTrim trim;
 Daylight light;
 V3 shadowAxis{},reflectionAxis{};float mirrorDark=0;
 bool nearby=false;
 Shader land,solid,depth,sky,lake,spray,sphere,fine;
 GLuint vao=0,nozzle[2+noon]{},streams=0;
 Target shade,mirror;
 Eye opposite{};V3 sunAt{};float sunSize=0,refreshed=-200;
 bool reflected=false;
 int reflections=0,casters=0;
 bool setup(){
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);
    char shadow[4096];snprintf(shadow,sizeof(shadow),"#define SUN\n%s",space3);
    if(!land.make(treeVertex,gardenFragment,space3,"#define BAKE\n")||!depth.make(treeVertex,shadowFragment,shadow)||
       !solid.make(treeVertex,gardenFragment,space3,"#define BAKE\n#define SOLID_ONLY\n")||
       !sky.make(fullVS,farSky)||!lake.make(waterVS,lakeFragment)||
       !spray.make(fallsVS,fallsFS)||!fine.make(threadVS,threadFS)||!sphere.make(fullVS,sphereLens))return false;
    if(!garden.init()||!court.setup()||!lamps.setup()||!trim.setup())return false;
    glGenVertexArrays(count(nozzle),nozzle);glGenBuffers(1,&streams);
    // Keep every non-zodiac jet, replace the film's fixed rabbit emitter.
    static_assert(jetFirst[2]*10==count(jets)&&jets[jetFirst[1]*10+8]==1);
    WaterArc cycle[noon];
    for(int i=0;i<noon;i++)cycle[i]=WaterArc::from(i);
    glBindBuffer(GL_ARRAY_BUFFER,streams);glBufferData(GL_ARRAY_BUFFER,sizeof(jets)+sizeof(cycle),nullptr,GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(jets),jets);
    glBufferSubData(GL_ARRAY_BUFFER,sizeof(jets),sizeof(cycle),cycle);
    for(int k=0;k<count(nozzle);k++){
       int offset=k<2?jetFirst[k]+k:jetFirst[2]+k-2;
       glBindVertexArray(nozzle[k]);
       for(int a=0;a<3;a++){
          glEnableVertexAttribArray(a);glVertexAttribDivisor(a,1);
          glVertexAttribPointer(a,a==2?2:4,GL_FLOAT,GL_FALSE,40,(void*)(uintptr_t)(offset*40+a*16));
       }
    }
    glBindVertexArray(vao);
    if(!shade.init(2048,2048,true)||!mirror.init(512,400))return false;
    texture(9,mirror.tex);texture(1,shade.tex);
    return validGL("绘制上下文");
 }
 void reset(){sunSize=0;reflected=false;refreshed=-200;garden.bias=1;}
 void set(const Shader& s,const Eye& c,float t){
    // At altitude a longer near plane preserves depth precision on the surface of the lake.
    float near=c.depthStart();
    s.start(c,t,near);
    light.apply(s);light.light(s,((&s==&land||&s==&solid)&&sunSize>0)?shadowAxis:light.source);
    s.i("noiseTex",8);s.f("hazy",garden.horizon(c.pos.z));s.f("opticalPower",garden.magnify);
    s.v3("airTone",{1,.997f,.986f});
 }
 void drawLand(const Eye& c,const Batch& batch,const Frame& f,bool flip,int pass=0){
    const Shader& land=pass==1?solid:this->land;
    set(land,c,f.time);land.v3("walker",f.walker);
    lamps.lights(land);
    Shader::set4(land.shadow,sunAt,hi(1.f,sunSize));
    land.i("twig",12);land.i("palette",0);land.i("sunMap",1);land.i("reflected",flip?1:0);
    land.f("quality",!flip&&garden.quality<1.16f?1:0);
    land.i("footCount",flip?0:f.nf);
    int type=f.equipment.group;
    Shader::set4(land.get("vehicle"),f.contact,!flip&&type>=0&&type<5?(type<3?1.f:type==4?2.6f:1.85f):0.f);
    auto a=bearing(f.direction);glUniform2f(land.get("travelAxis"),a.x,a.y);
    if(f.nf>0)glUniform3fv(land.get("foot[0]"),f.nf,f.feet);
    batch.draw(garden.model,land,garden.vao,pass);
 }
 void horizon(const Eye& c,float t){
    set(sky,c,t);glBindVertexArray(vao);
    glDepthMask(GL_FALSE);glDepthFunc(GL_LEQUAL);
    glDrawArrays(GL_TRIANGLES,0,3);glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);
 }
 void prepare(Eye center,const Frame& f){
    garden.magnify=f.magnify;light=f.light;
    glBindVertexArray(vao);
    glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDisable(GL_SCISSOR_TEST);
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glClearColor(.746f,.837f,.855f,1);
    texture(0,garden.model.palette);texture(8,garden.noise);texture(12,garden.twig);
    if(f.ring)return;
    lamps.gather(center,light,f.lights,f.walker+center.f*.38f,f.time,f.magnify,garden.quality);
    const float z=center.pos.z,sz=limit(31.f+z*1.75f,34.f,115.f);
    if(z<107&&(sunSize==0||light.source.dot(shadowAxis)<.99932f||fabsf(sz-sunSize)>sz*.29f||(center.pos.xy()-sunAt.xy()).len()>.36f*sz)){
       sunSize=sz;shadowAxis=light.source;sunAt=addZ(center.pos.xy(),3);
       shade.bind();glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.17f,1.93f);
       glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
       garden.gather(garden.aux,center,2,sz,f.live);
       depth.start(center,f.time);light.light(depth,shadowAxis);depth.v3("walker",f.walker);depth.i("twig",12);Shader::set4(depth.shadow,sunAt,sz);
       garden.aux.draw(garden.model,depth,garden.vao);casters=garden.aux.triangles;
       glDisable(GL_POLYGON_OFFSET_FILL);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    }
    texture(1,shade.tex);
    if(!f.wet||z>100||center.f.z>.74f)reflected=false;
    else if(!reflected||light.source.dot(reflectionAxis)<.999f||fabsf(mirrorDark-light.lamps)>.052f||opposite.f.xy().x*center.f.x+opposite.f.y*center.f.y-opposite.f.z*center.f.z<.982f||
          fabsf(center.pos.z+opposite.pos.z)>.35f||
          (f.time-refreshed>(garden.quality>1.5f?.48f:.24f)&&((center.pos.xy()-opposite.pos.xy()).mag2()>.06f||f.time-refreshed>1.1f))){
       opposite=center;opposite.pos.z*=-1;opposite.r.z*=-1;opposite.u.z*=-1;opposite.f.z*=-1;
       opposite.xx=hi(1.4f,center.xx*1.205f);opposite.yy=hi(1.3f,center.yy*1.21f);
       reflected=true;reflectionAxis=light.source;mirrorDark=light.lamps;refreshed=f.time;mirror.bind();
       garden.gather(garden.aux,opposite,1,0,f.live);
       drawLand(opposite,garden.aux,f,true);reflections=garden.aux.triangles;
       horizon(opposite,f.time);lamps.draw(opposite,light,f.time);
    }
    texture(9,mirror.tex);
    nearby=nearFountain(center.pos,garden.magnify);garden.gather(garden.main,center,0,0,f.live);
 }
 void pool(const Eye& c,const Frame& f){
    glBindVertexArray(vao);set(lake,c,f.time);
    lake.i("glass",9);lake.i("mirrorReady",reflected?1:0);
    if(reflected){
       lake.v3("bankEye",opposite.pos);
       lake.v3("bankX",opposite.r*(1/opposite.xx));lake.v3("bankY",opposite.u*(1/opposite.yy));lake.v3("bankZ",opposite.f);
    }
    lake.i("wakeCount",f.nw);lake.i("touches",f.nr);
    glUniform4fv(lake.get("wakes[0]"),4,f.wakes);glUniform4fv(lake.get("entry[0]"),6,f.ripples);
    glDrawArrays(GL_TRIANGLES,0,6);
 }
 void waterworks(const Eye& c,float t,int pixels,int face,int previous=-1,float age=20){
    constexpr V3 falls[]={{735,321.887f,1.046f},{570.416f,308.764f,1.055f}};
    for(int j=0;j<3;j++){
       V3 d=falls[j==0?0:1]-c.pos;float l=d.len(),a=c.f.dot(d);
       if(l>147*lo(4.f,garden.magnify)||a<-.02f*l-17||fabsf(c.r.dot(d))>a*c.xx+24)continue;
       set(spray,c,t);spray.f("px",pixels/hi(.1f,c.xx));
       spray.i("animal",j==2?1:0);
       bool change=j==2&&previous>=0&&age<1.96f;
       Shader::set4(spray.get("valves"),{float(previous),float(face),age},change?1:0);
       int bank=j<2?j:2+((face==noon||change)?0:limit(face,0,noon-1));
       glBindVertexArray(nozzle[bank]);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
       int n=j<2?jetFirst[j+1]-jetFirst[j]-j:(face==noon||change)?noon:1;
       for(int mode=0;mode<4;mode++){
          if((l>47||(garden.quality>1.55f&&l>25))&&mode)break;
          int segments=l>42?15:l>16?28:44;
          bool points=mode==1||mode==2;
          spray.f("segments",segments);spray.i("mode",mode);
          glDrawArraysInstanced(points?GL_POINTS:GL_TRIANGLE_STRIP,0,points?(l>25?15:mode==1?44:32):2*(segments+1),n);
       }
       glDisable(GL_BLEND);glDepthMask(GL_TRUE);
    }
 }
 void details(const Eye& c,const Frame& f){
    const bool steam=(c.pos-V3{-733.865f,-181.399f,6.56f}).mag2()<5.7f*5.7f;
    if(!steam&&(f.jar.mag2()<.01f||(c.pos-f.jar).mag2()>49.f*49.f))return;
    glBindVertexArray(vao);fine.start(c,f.time,c.depthStart());
    fine.i("subject",steam?0:1);
    if(steam){
       glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
       glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,72,3);
       glDepthMask(GL_TRUE);glDisable(GL_BLEND);
    }else{
       fine.v3("jar",f.jar);glDrawArrays(GL_TRIANGLE_STRIP,0,802);
    }
 }
 void draw(const Eye& c,const Frame& f,int pixels){
    glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
    glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glBindVertexArray(vao);
    if(f.ring){
       glDisable(GL_DEPTH_TEST);
       sphere.start(c,f.time);sphere.i("atlas",10);texture(10,f.ring);
       glDrawArrays(GL_TRIANGLES,0,3);glEnable(GL_DEPTH_TEST);
    }else{
       drawLand(c,garden.main,f,false,1);
       if(f.boat)trim.draw(c,f.helm,f.course,light);
       court.draw(c,f.equipment,f.time,nearby,f.magnify,&light,f.walker);
       pool(c,f);
       drawLand(c,garden.main,f,false,2);
       horizon(c,f.time);lamps.draw(c,light,f.time);
       if(f.fountain)waterworks(c,f.time,pixels,f.clockFace,f.previousFace,f.time-f.valveTime);
       details(c,f);
    }
    glBindVertexArray(vao);
 }
 void drop(){
    land.drop();solid.drop();depth.drop();sky.drop();lake.drop();sphere.drop();spray.drop();fine.drop();
    trim.drop();lamps.drop();court.drop();garden.drop();shade.drop();mirror.drop();glDeleteVertexArrays(1,&vao);
    glDeleteVertexArrays(count(nozzle),nozzle);glDeleteBuffers(1,&streams);
 }
};
} // namespace ru
