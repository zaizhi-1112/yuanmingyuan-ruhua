#pragma once
#include "park.hpp"
#include "gpu.hpp"
#include "day.hpp"
namespace ru {
// One GPU submission per articulated mount. Independent model spaces avoid
// per-vertex CPU skinning and keep normal and patina coordinates stable.
struct Articulation{
 float rows[15][12]{};
 int group=-1;float bob=0;
 void set(int joint,const Pose& p){
    float* t=rows[joint];
    t[0]=p.r.x;t[1]=p.f.x;t[2]=p.u.x;t[3]=p.pos.x;
    t[4]=p.r.y;t[5]=p.f.y;t[6]=p.u.y;t[7]=p.pos.y;
    t[8]=p.r.z;t[9]=p.f.z;t[10]=p.u.z;t[11]=p.pos.z;
 }
 void place(int j,V3 where,float heading,V3 pivot,float pitch=0,float roll=0,float yaw=0,float stretch=1){
    auto base=Pose::at(where,heading,0);
    float a=heading*D2R+yaw,h=cosf(a),u=sinf(a),c=cosf(pitch),s=sinf(pitch),v=cosf(roll),w=sinf(roll);
    V3 x{h*v,-u*v,-w},y{h*w*s+u*c,-u*w*s+h*c,v*s},z{h*w*c-u*s,-u*w*c-h*s,v*c};
    set(j,{base.pos+base.vector(pivot),x,y,z*stretch});
 }
};
static constexpr char courtVS[]=R"GLSL(
layout(location=0)in vec3 vertex;
layout(location=1)in vec3 normal;
layout(location=2)in highp uint bone;
layout(location=3)in vec4 color;
uniform vec4 model[45];
out vec3 surface,world,relative;out vec4 pigmentTag;out vec3 localN;
void main(){
 int k=3*int(bone);
 vec3 x=vertex;vec4 v=vec4(x,1.);
 world=vec3(dot(model[k],v),dot(model[k+1],v),dot(model[k+2],v));
 surface=vec3(dot(model[k].xyz,normal),dot(model[k+1].xyz,normal),dot(model[k+2].xyz,normal));
 relative=x;localN=normal;pigmentTag=color;gl_Position=vp(world);
}
)GLSL";
static constexpr char courtFS[]=R"GLSL(
in vec3 surface,world,relative;in vec4 pigmentTag;in vec3 localN;
out vec4 color;
uniform sampler2D grains;uniform vec4 hours;uniform vec4 lantern;uniform sampler2D lampField;
float tone(vec2 uv){return texture(grains,uv/64.).r;}
void main(){
 vec3 pigment=pigmentTag.rgb;
 vec3 w=relative,dir=normalize(world-eye.xyz);
 vec3 norm=cross(dFdx(world),dFdy(world));
 vec3 n=dot(surface,surface)>.012?normalize(surface):norm*inversesqrt(max(dot(norm,norm),1.e-24));
 if(dot(n,dir)>0.)n=-n;
 vec3 reflected=reflect(dir,n);
 float energy=max(0.,dot(n,solar.xyz)),daylight=1.,light=energy*.69+.285+.15*n.z;
 int family=int(pigmentTag.a*255.+.5);
 vec2 uv=abs(n.z)>.72?w.xy:w.zy+w.x*.47;
 vec3 col=pigment*(vec3(.565,.59,.618)+.146*n.z+vec3(.726,.663,.54)*energy);
 col*=.96+.065*tone(uv*47.);
 if(family==7)col+=vec3(.49,.375,.17)*pow(max(0.,dot(reflected,solar.xyz)),36.);
)GLSL"
#include "bronze.inc"
#include "patina.inc"
R"GLSL(
 vec3 sh=vec3(1.)-hours.y*vec3(.043,.143,.222);
 col*=mix(sh,vec3(.336,.457,.675),hours.z);
 if(hours.w>.001){
    vec3 v=lantern.xyz-world;
    float intensity=lantern.w/(.86+dot(v,v));
    float edge=.38+.62*max(0.,dot(n,normalize(v)));
    vec3 bronze=family==16?vec3(.346,.252,.189):pigment;
    vec2 field=textureLod(lampField,(world.xy+vec2(1376.,1152.))/vec2(2688.,1800.),0.).rg;
    float spill=field.r*(1.-smoothstep(2.,4.,abs(field.g*24.-world.z)));
    col+=hours.w*vec3(.989,.589,.248)*bronze*(.17+.1*n.z+intensity*edge+spill*(.92-.295*n.z));
    if(family==16)col+=vec3(.38,.174,.086)*hours.w*spill*pow(1.-clamp(-dot(n,dir),0.,1.),2.);
    if(family==16||family==7)col+=vec3(1.,.52,.183)*hours.w*intensity*pow(max(.0,dot(reflected,normalize(v))),42.)*.61;
 }
 color=vec4(mix(col,mix(vec3(.762,.849,.883),vec3(.106,.169,.277),hours.z),1.-exp2(-.00143*length(eye.xyz-world))),1.);
}
)GLSL";
struct Court{
 GLuint vao=0,buffers[2]{};
 Shader finish;
 bool setup(){
    Bytes src=asset("court.bin");Reader r(src);
    U32 magic=r.num(),nv=r.num(),ni=r.num();
    auto v=r.take<U8>(20ull*nv);auto indices=r.take<U32>(ni);
    if(!r.ok||r.n||!nv||!ni||magic!=0x32363137||!v||!indices){src.close();return false;}
    auto valid=[&](Plinth x){return x.start>=0&&x.length>0&&U32(x.start)+U32(x.length)<=ni;};
    for(const auto& s:figures)if(!valid(s.far)||!valid(s.mid)||!valid(s.detail)||!valid(s.accessory)
        ||s.torso<0||s.torso>=count(bases)||!valid(bases[s.torso])){src.close();return false;}
    for(const auto& p:rigging)if(U32(p.start+p.n)>ni||p.count>15){src.close();return false;}
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);
    glGenBuffers(2,buffers);
    glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);glBufferData(GL_ARRAY_BUFFER,20*nv,v,GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,buffers[1]);glBufferData(GL_ELEMENT_ARRAY_BUFFER,4*ni,indices,GL_STATIC_DRAW);
    src.close();for(int i=0;i<4;i++)glEnableVertexAttribArray(i);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,20,nullptr);
    glVertexAttribPointer(1,3,GL_BYTE,GL_TRUE,20,(void*)12);
    glVertexAttribIPointer(2,1,GL_UNSIGNED_BYTE,20,(void*)15);
    glVertexAttribPointer(3,4,GL_UNSIGNED_BYTE,GL_TRUE,20,(void*)16);
    return finish.make(courtVS,courtFS,space3,space3)&&validGL("海晏堂与出行");
 }
 void start(const Eye& eye,float t){
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);glBindVertexArray(vao);
    finish.start(eye,t,eye.depthStart());finish.i("grains",8);finish.i("lampField",13);Shader::set4(finish.get("hours"),{1,0,0},0);Shader::set4(finish.sun,{-.445f,-.36f,.821f},1);
 }
 void put(const Articulation& rig,int n,int start,int length){
    glUniform4fv(finish.model,3*n,rig.rows[0]);
    glDrawElements(GL_TRIANGLES,length,GL_UNSIGNED_INT,(void*)(uintptr_t)(start*4));
 }
 void draw(const Eye& eye,const Articulation& rig,float t,bool nearby,float magnify=1,const Daylight* time=nullptr,V3 walker={}){
    if(!nearby&&rig.group<0)return;
    start(eye,t);
    if(time){
       time->apply(finish);time->light(finish,time->source);
       Shader::set4(finish.get("lantern"),walker,time->carry?1.51f:0.f);
    }
    if(rig.group>=0){auto& group=rigging[rig.group];put(rig,group.count,group.start,group.n);}
    if(!nearby)return;
    Articulation item;
    for(const auto& p:figures){
       V3 look=addZ(p.front,0),offset=p.at+up*.95f-eye.pos;
       if(offset.dot(eye.f)<-1.1f)continue;
       float d=offset.len()/hi(1.f,magnify);
       item.set(0,{p.at,up.cross(look),look,up});
       auto part=d<2.15f?p.detail:d<6.6f?p.mid:p.far;
       put(item,1,part.start,part.length);
       if(d<37.f)put(item,1,p.accessory.start,p.accessory.length);
    }
 }
 void inspect(const Eye& c,int id,const Pose& p,float scale,float time,bool close=false){
    start(c,time);glClear(GL_DEPTH_BUFFER_BIT);
    auto& k=figures[id];float s=.435f*scale/(close?k.extent:k.size);Articulation obj;
    Pose held={p.pos,-p.r*s,p.f*s,p.u*s};
    held.pos=held.pos-held.vector(close?k.focal:k.center);
    obj.set(0,held);auto& seat=bases[k.torso];
    if(!close){put(obj,1,seat.start,seat.length);put(obj,1,k.accessory.start,k.accessory.length);}
    put(obj,1,k.detail.start,k.detail.length);
 }
 void drop(){
    finish.drop();glDeleteBuffers(2,buffers);glDeleteVertexArrays(1,&vao);vao=0;buffers[0]=buffers[1]=0;
 }
};
} // namespace ru
