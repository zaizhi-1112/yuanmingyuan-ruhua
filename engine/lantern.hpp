#pragma once
#include "day.hpp"
namespace ru {
// Axis columns are in metres; the attachment (beam, stone or wrist) is
// the origin. All four kinds therefore use the same draw and light paths.
struct Fixture{
 V3 pin;float size;
 V3 axis;float kind;
 V3 side;float seed;
 V3 top;float intensity;
 V3 glow()const{return pin+top*((kind==0||kind==2?-.532f:.346f)*size);}
 static Fixture post(V3 where,V3 x,float s,int type,float phase,float tilt=0){
    V3 z=(up+x*tilt).unit(),y=up.cross(x).unit();x=y.cross(z);
    return {where,s,x,float(type),y,phase,z,1};
 }
};
static_assert(sizeof(Fixture)==64);
struct MovingLights{
 int n=0;
 Fixture each[56];
 void add(Fixture p){if(n<count(each))each[n++]=p;}
 void boatLamp(const float* m,int take,V3 home){
    V3 ahead{m[1],m[5],m[9]},high{m[2],m[6],m[10]};
    float bow=take==20?3.281f:3.081f;
    auto anchor=home+ahead*bow+high*.414f;
    auto body=Fixture::post(anchor,ahead.unit(),take==17?.438f:.505f,3,home.x+home.y);
    body.top=high.unit();body.axis=ahead.unit();body.side=body.top.cross(body.axis).unit();
    add(body);
 }
 void wrist(V3 contact,V3 centre,int character,float time){
    // The arm capture already supplies the swing. Tilt the bail away from
    // the robe, hanging the paper shade slightly outboard of the sleeve.
    V3 outside=addZ((contact-centre).xy().unit(),0);
    if(outside.mag2()<.4f)return;
    V3 x=up.cross(outside);
    float phase=time*3.93f+character*1.733f;
    float tilt=.257f+.054f*sinf(phase+.67f);
    V3 z=(up-outside*tilt+x*(.096f*sinf(phase))).unit();
    V3 y=V3{outside.x,outside.y,tilt}.unit();x=z.cross(y).unit();y=x.cross(z);
    float s=.452f;
    V3 grip=contact-z*(.08f*1.875f*s)-y*(.017f*1.875f*s);
    add({grip,s,x,2,y,character*2.33f,z,1});
 }
};
constexpr char silkLampVS[]=R"GLSL(
layout(location=0)in vec3 position;
layout(location=1)in vec3 normal;
layout(location=2)in highp uint band;
layout(location=3)in vec2 uv;
uniform vec4 model[160];
out vec3 axis,dir;
out vec4 item;
out vec2 panel;
out float height;
void main(){
 int k=4*gl_InstanceID;
 mat3 pose=mat3(model[k+1].xyz,model[k+2].xyz,model[k+3].xyz);
 vec4 base=model[k];
 vec3 p=base.xyz+pose*(position*base.w);
 dir=p-eye.xyz;axis=pose*normal;panel=uv;
 height=position.z+((model[k+1].w==0.||model[k+1].w==2.)?.532:-.346);
 item=vec4(float(band),model[k+1].w,model[k+2].w,model[k+3].w);
 gl_Position=vp(p);
}
)GLSL";
constexpr char silkLampFS[]=R"GLSL(
in vec3 axis,dir;
in vec4 item;
in vec2 panel;in float height;
uniform vec4 hours;
out vec4 color;
void main(){
 vec3 n=normalize(axis);
 vec3 ray=normalize(dir);
 // Keep the sculpted normal. Flipping interpolated normals at grazing
 // angles split the highlight along a different edge for each eye.
 float lit=item.w;
 float ambient=.47+.15*n.z+.41*max(0.,dot(n,solar.xyz));
 vec3 dim=mix(vec3(.97,.94,.9),vec3(.277,.38,.612),hours.z);
 float edge=max(0.,dot(reflect(ray,n),solar.xyz));
 vec3 value;
 int surface=int(item.x+.5);
 if(surface==4||surface==5){
    vec2 f=vec2(fract(panel.x)-.5,height*3.67);
    float aa=min(.12,max(.004,abs(fwidth(panel.x))*.51));
    float r=length(f);
    float trim=1.-smoothstep(.026,.036+aa,min(.5-abs(f.x),.481-abs(f.y)));
    float rim=1.-smoothstep(.012,.024+aa,abs(r-.284));
    vec2 ray2=f/max(r,.001);
    float flower=abs(r-.156-.051*abs(4.*ray2.x*ray2.y*(ray2.x*ray2.x-ray2.y*ray2.y)));
    float ink=1.-smoothstep(.001,.023+aa,flower);
    float knot=max(1.-smoothstep(.024,.055+aa,r),max(ink,rim));
    float farBlend=smoothstep(.047,.242,aa);
    float textured=1.-(.34*knot+.58*trim)*(1.-farBlend);
    float thread=1.+.03*cos(337.*height)*max(0.,1.-aa*77.);
    vec3 paper=surface==4?vec3(.728,.296,.113):vec3(.815,.624,.346);
    vec3 fire=surface==4?vec3(1.17,.578,.134):vec3(1.18,.718,.228);
    float warmth=exp2(-5.3*r*r);
    fire+=vec3(.086,.334,.338)*warmth;
    value=mix(paper*ambient*dim,fire,lit)*thread*textured;
 }else if(surface==6){
    // The bail is only a palm away from the flame. Include the same
    // bounced amber light here as on the sleeve and the exposed wrist.
    vec3 skin=vec3(.775,.492,.350)*mix(vec3(1.),vec3(1.035,.895,.802),panel.y);
    vec3 flame=vec3(1.,.644,.338)*(.958-.292*n.z);
    value=skin*(dim*ambient+flame*lit)*(.12+.88*panel.x);
 }else{
    vec3 body=surface==2?vec3(.75,.496,.221):surface==3?vec3(.653,.097,.053):vec3(.247,.104,.064);
    value=body*(dim*ambient+vec3(.957,.603,.222)*(.699-.195*n.z)*lit);
    if(surface==1)value+=vec3(.108,.062,.022)*lit*pow(1.-abs(dot(n,ray)),3.);
    if(surface==2)value+=vec3(.82,.481,.195)*(pow(edge,31.)*.6+lit*.141);
 }
 float attenuation=1.-exp2(-.0024*length(dir));
 value=mix(value,mix(vec3(.783,.826,.873),vec3(.106,.169,.277),hours.z),attenuation);
 color=vec4(value,1.);
}
)GLSL";
constexpr char candleVS[]=R"GLSL(
uniform vec4 model[80];out vec2 local;out float intensity;
void main(){
 vec4 p=model[gl_InstanceID*2];vec4 a=model[gl_InstanceID*2+1];
 vec2 side=vec2((gl_VertexID&1)*2-1,((gl_VertexID>>1)&1)*2-1);
 local=side;
 // Keep the halo just in front of the whole cap. Project along this
 // eye's ray so its centre and angular size never slide across the silk.
 vec3 d=p.xyz-eye.xyz;
 float depth=dot(d,forwardAx.xyz);
 float q=clamp(1.-.361*p.w/max(depth,.001),.22,1.);
 vec3 centre=eye.xyz+d*q;
 gl_Position=vp(centre+(rightAx.xyz*side.x+upAx.xyz*side.y)*(.628*p.w*q));
 intensity=a.x*smoothstep(.15,.49,length(d))*smoothstep(.45,.81,depth/p.w);
}
)GLSL";
constexpr char candleFS[]=R"GLSL(
in vec2 local;in float intensity;out vec4 color;
void main(){
 float r=dot(local,local);
 float a=exp2(-8.2*r)*intensity*(1.-smoothstep(.53,1.,r));
 color=vec4(a*vec3(.374,.157,.035),0.);
}
)GLSL";
struct LightGarden{
 struct Span{U32 start,n;};
 struct Site{V3 pin;float size,angle,kind;};
 struct Candidate{int first,n;};
 static_assert(sizeof(Site)==24);
 Span layout[12]{};
 Array<Fixture> buildings;
 Shader globe,aura;
 GLuint field=0,vao=0,vbo=0,ibo=0;
 struct Local{V3 where;float strength;};
 struct Glow{V3 where;float size,strength,pad[3];};
 static_assert(sizeof(Local)==16&&sizeof(Glow)==32);
 struct Drawn{
    Array<Fixture> lamps;
    Array<Glow> shine;
    Array<int> order;
    int from[12]{},num[12]{};
    int triangles=0;
    Local local[6]{};int sources=0;
    bool allocate(int capacity){
       return lamps.reserve(capacity)&&shine.reserve(capacity)&&order.reserve(capacity);
    }
 } gathered;
 bool setup(){
    auto data=asset("lantern.bin");Reader r(data);
    U32 check=r.num(),nv=r.num(),ni=r.num(),spots=r.num();
    if(check!=0x34544c59||spots<1||spots>4096||!buildings.reserve(spots)||!gathered.allocate(spots+64)){data.close();return false;}
    auto parts=r.take<Span>(12);auto points=r.take<U8>(24ull*nv);auto elements=r.take<U32>(ni);
    auto sites=r.take<Site>(spots);auto atlas=r.take<U8>(2688*1800*2);
    if(!r.ok||r.n||!parts||!points||!elements||!sites||!atlas){data.close();return false;}
    for(int k=0;k<12;k++){
       layout[k]=parts[k];
       if(layout[k].start+layout[k].n>ni){data.close();return false;}
    }
    for(unsigned k=0;k<spots;k++){
       auto& p=sites[k];
       buildings.add(Fixture::post(p.pin,{cosf(p.angle),sinf(p.angle),0},p.size,int(p.kind),p.pin.x*.7f+p.pin.y));
    }
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);
    glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,nv*24,points,GL_STATIC_DRAW);
    glGenBuffers(1,&ibo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,ni*4,elements,GL_STATIC_DRAW);
    for(int i=0;i<4;i++)glEnableVertexAttribArray(i);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,24,nullptr);
    glVertexAttribPointer(1,3,GL_BYTE,GL_TRUE,24,(void*)12);
    glVertexAttribIPointer(2,1,GL_UNSIGNED_BYTE,24,(void*)15);
    glVertexAttribPointer(3,2,GL_FLOAT,GL_FALSE,24,(void*)16);
    field=tex2D(13,2688,1800,GL_RG8,GL_RG,GL_UNSIGNED_BYTE,atlas,true);
    data.close();
    return field&&globe.make(silkLampVS,silkLampFS,space3,space3)&&aura.make(candleVS,candleFS,space3)&&validGL("宫灯");
 }
 void drop(){
    globe.drop();aura.drop();glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ibo);
    glDeleteTextures(1,&field);
 }
 void gather(const Eye& eye,const Daylight& sun,const MovingLights& moving,V3 walker,float t,float magnify,float quality){
    auto& g=gathered;g.lamps.clear();g.shine.clear();g.order.clear();g.triangles=g.sources=0;
    for(int k=0;k<12;k++){g.num[k]=0;g.from[k]=0;}
    float ratings[6]{};
    auto enable=[&](V3 at,float power,float rank){
       int k=g.sources;
       if(k==6&&rank>=ratings[5])return;
       k=lo(k,5);while(k&&rank<ratings[k-1]){g.local[k]=g.local[k-1];ratings[k]=ratings[k-1];k--;}
       g.local[k]={at,power};ratings[k]=rank;g.sources=lo(g.sources+1,6);
    };
    if(sun.carry&&sun.lamps>.001f)enable(walker,1.78f,-8.f);
    float range=lo(330.f,(sun.lamps>.01f?180:112)*sqrtf(magnify));
    auto stage=[&](Fixture lamp,bool fixed){
       V3 at=lamp.glow(),d=at-eye.pos;
       float l=d.mag2(),radius=lamp.size*.71f;
       if(l>sq(range+radius))return;
       lamp.intensity=sun.lamps*(.972f+.02f*sinf(t*3.17f+lamp.seed)+.008f*sinf(t*7.91f-lamp.seed));
       if(l<21*21&&sun.lamps>.001f&&!fixed)
          enable(at,lamp.kind==2?1.31f:1.79f,l);
       float f=eye.f.dot(d);
       if(f< -radius||fabsf(eye.r.dot(d))>f*eye.xx+radius*2||fabsf(eye.u.dot(d))>f*eye.yy+radius*2)return;
       float distance=sqrtf(l)*sqrtf(quality)/magnify;
       int lod=distance<(lamp.kind==2?3.4f:19.f)?0:distance<(lamp.kind==2?6.2f:32.f)?1:2;
       int key=3*int(lamp.kind)+lod;
       g.num[key]++;g.triangles+=layout[key].n/3;
       g.lamps.add(lamp);g.order.add(key);
       if(lamp.intensity>.001f)g.shine.add({at,lamp.size,lamp.intensity*(1.f-ease(distance/170.f))});
    };
    for(const auto& site:buildings)stage(site,true);
    for(int j=0;j<moving.n;j++)stage(moving.each[j],false);
    for(int k=1;k<12;k++)g.from[k]=g.from[k-1]+g.num[k-1];
    int cursor[12]{};
    // In-place counting sort keeps the per-eye draw loop free of allocations.
    for(int k=0;k<12;k++)while(cursor[k]<g.num[k]){
       int i=g.from[k]+cursor[k],key=g.order[i],dest=g.from[key]+cursor[key]++;
       if(dest!=i){auto saved=g.lamps[i];g.lamps[i]=g.lamps[dest];g.lamps[dest]=saved;
          g.order[i]=g.order[dest];g.order[dest]=key;}
    }
 }
 void lights(const Shader& world){
    texture(13,field);world.i("lampField",13);world.f("hasField",1);
    world.i("lampCount",gathered.sources);
    if(gathered.sources)glUniform4fv(world.get("lanterns[0]"),gathered.sources,&gathered.local[0].where.x);
 }
 void draw(const Eye& eye,const Daylight& daylight,float time){
    auto& g=gathered;if(!g.lamps.n)return;
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
    glBindVertexArray(vao);globe.start(eye,time,eye.depthStart());daylight.apply(globe);daylight.light(globe,daylight.source);
    for(int j=0;j<12;j++){
       for(int i=g.from[j];i<g.from[j]+g.num[j];i+=40){
          int n=lo(40,g.num[j]+g.from[j]-i);
          glUniform4fv(globe.model,n*4,&g.lamps[i].pin.x);
          glDrawElementsInstanced(GL_TRIANGLES,layout[j].n,GL_UNSIGNED_INT,(void*)(uintptr_t)(4*layout[j].start),n);
       }
    }
    if(g.shine.n){
       glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
       aura.start(eye,time,eye.depthStart());
       for(int i=0;i<g.shine.n;i+=40){
          int n=lo(40,g.shine.n-i);
          glUniform4fv(aura.model,n*2,&g.shine[i].where.x);
          glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,n);
       }
       glDisable(GL_BLEND);glDepthMask(GL_TRUE);
    }
 }
};
} // namespace ru
