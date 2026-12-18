#pragma once
#include "journey.hpp"
namespace ru {
static inline V3 around(V3 point,V3 a,float angle){
 float cs=cosf(angle);return point*cs+a.cross(point)*sinf(angle)+a*(a.dot(point)*(1-cs));
}
struct Costume{
 static void wear(Frame& frame,int role,V3 floor,float yaw,float stride,float motion,float pitch,bool air,bool seated,float folded,float clock,int passenger=0,float tilt=0,int bearer=0,float carry=0){
    Pose bones[14]{};Pose root=Pose::at(floor,yaw,0);
    const Garment* pieces=clothing+role*14;
    float phase=clock*2.44f,push=seated?motion*(1-folded*.73f):0,pull=cosf(phase)*push;
    float rise=seated?-.443f:air?0:.022f*(1-fabsf(sinf(stride)))*motion;
    float sway=seated?-.016f*pull:air?0:.015f*sinf(stride*2)*motion;
    for(int j=0;j<14;j++){
       auto& b=pieces[j];bool paddle=j>=12;
       if(b.part<0||(paddle&&!seated))continue;
       auto& parent=b.parent<0?root:bones[b.parent];
       auto prev=b.parent<0?V3{}:pieces[b.parent].pivot;
       int side=(j>=2&&j<6)||j==12?-1:1;
       float swing=stride+(side>0?0:PI),leg=motion*sinf(swing),foot=motion*hi(0.f,cosf(swing));
       float x=0,y=0,z=0;V3 delta{};
       if(j==0){
          delta={0,seated?-.408f:0,rise+.0048f*sinf(frame.time*1.88f)+sway};
          x=seated?-.083f*pull:air?-.18f:-.026f*motion;
          if(!seated){y=.03f*motion*sinf(stride);z=.051f*motion*sinf(stride);}
       }else if(j==1){
          x=seated?1.1f:air?.17f:.12f*motion*fabsf(sinf(stride));z=.049f*motion*sinf(stride);
       }else if(j==2||j==6)x=seated?1.455f:air?-.12f+.13f*side:.425f*leg+.247f*foot;
       else if(j==3||j==7)x=seated?-1.59f:air?-.16f:-.46f*foot-.03f*motion;
       else if(j>=4&&j<=9){
          bool arm=j==4||j==8;
          if(seated){
             float reach=.394f-.163f*pull,drop=.305f+.025f*push*sinf(phase);
             float bend=acosf(limit((sq(reach)+sq(drop)-sq(.238f)-sq(.309f))/(2*.238f*.309f),-.95f,.997f));
             x=arm?atan2f(reach,drop)-atan2f(.309f*sinf(bend),.238f+.309f*cosf(bend))+.083f*pull:bend;
             y=arm?-.055f*side:0;
          }else if(arm){x=.046f-leg*.421f+(air?.11f:0);y=-side*(air?1.32f:.071f+.049f*fabsf(leg));}
          else x=air?.17f:.073f+.19f*motion*hi(0.f,-leg);
       }else if(j==10)x=(seated?.04f:0)+.02f*sinf(frame.time*1.29f)+limit(pitch*D2R,-.26f,.23f)*.57f;
       else if(j==11){x=seated?-.043f:lo(0.f,-.12f*motion-.085f*motion*sinf(stride*1.8f));y=.09f*motion*sinf(stride-.65f)+.02f*sinf(frame.time);}
       else if(paddle){
          y=side*(.42f-.29f*folded+.146f*push*sinf(phase));
          z=(.444f*pull*(1-folded)-1.54f*folded)*side;
          delta={-.102f*folded*side,.29f*folded,.011f*folded};
       }
       if(passenger==1||passenger==2){
          bool horse=passenger==1;
          if(!j){delta={0,horse?-.044f:-.182f,.003f*sinf(frame.time*1.88f)};x=horse?-tilt:0;y=horse?.023f*sinf(stride)*motion:0;z=0;}
          if(j==1){x=horse?.887f:1.27f;z=0;}
          if(j==2||j==6){x=horse?.637f:1.44f;y=horse?-.85f*side:0;}
          if(j==3||j==7){x=horse?-.938f:-1.48f;y=horse?.82f*side:0;}
          if(j==4||j==8){x=horse?.38f:.15f;y=-.013f*side;}
          if(j==5||j==9){x=horse?.76f:.853f;y=side*.28f;}
       }else if(bearer){
          if(!j){delta.z=carry+.003f*sinf(frame.time*1.88f);x=y=z=0;}
          if(j==10){z=.025f*sinf(stride);x=.007f*sinf(frame.time);}
          if(j==2||j==6)delta.z-=carry;
          if(side==-bearer){
             if(j==4||j==8){x=.75f;y=0;}
             if(j==5||j==9){x=2.04f;y=0;}
          }
       }else if(passenger==3||passenger==4){
          bool high=passenger==3;x=y=z=0;delta={};
          if(!j){delta.z=tilt+.002f*sinf(frame.time*1.88f);x=high?.012f:.055f;}
          if(j==1){x=high?1.22f:1.41f;delta.z=.025f;}
          if(j==2||j==6)x=high?1.075f:1.307f;
          if(j==3||j==7)x=high?-1.115f:-1.395f;
          if(j==4||j==8){x=high?.31f:.325f;y=high?-.19f*side:.085f*side;}
          if(j==5||j==9){x=high?1.045f:1.01f;y=.22f*side;}
          if(j==10){x=high?-.035f:-.1f;z=.057f*sinf(frame.time*.82f);}
          if(j==11)x=.015f;
       }else if(passenger==5){
          if(!j){delta.z-=tilt*.81f;x=-tilt*.52f;}
          if(j==2||j==6)x+=tilt*1.95f;
          if(j==3||j==7)x-=tilt*2.48f;
          if(j==10)x+=tilt*.175f;
       }
       float A=sinf(x),B=cosf(x),C=sinf(y),D=cosf(y),E=sinf(z),F=cosf(z);
       auto& pose=bones[j];pose.pos=parent.pos+parent.vector(b.pivot-prev+delta);
       pose.r=parent.vector({D*F,D*E,-C});pose.f=parent.vector({A*C*F-B*E,A*C*E+B*F,A*D});
       pose.u=parent.vector({B*C*F+A*E,B*C*E-A*F,B*D});
       Instance p{pose.pos,paddle?2.55f:1.12f,{}};
       auto row=[&](int i,float a,float v,float c,float pos){
          auto m=p.tr.m+i*4;m[0]=a*.0001f;m[1]=v*.0001f;m[2]=c*.0001f;m[3]=pos-3*(a+v+c);
       };
       row(0,pose.r.x,pose.f.x,pose.u.x,pose.pos.x);
       row(1,pose.r.y,pose.f.y,pose.u.y,pose.pos.y);
       row(2,pose.r.z,pose.f.z,pose.u.z,pose.pos.z);
       frame.live.add({b.part,p,0,0});
    }
    if(!seated&&!air&&(!passenger||passenger==5))frame.foot(floor);
 }
};
struct Treasure{const char* label;V3 offset;float width;int first,last;float tilt;const char* notes;};
static constexpr Treasure objects[]={
 {"青花盖碗",{.116f,-2.082f,.042f},.187f,3,7,.38f,"揭盖看茶芽，转一转找折枝梅。"},
 {"紫砂茶壶",{-.066f,-2.338f,.049f},.237f,9,10,.32f,"从壶嘴看到壶把，留意盖上的系绦。"},
 {"山水画卷",{.686f,-2.172f,.022f},.66f,21,22,1.08f,"翻看绫边、题记与两端的轴头。"},
 {"临水书案",{.507f,-2.18f,-.117f},1.805f,0,27,.45f,"俯身看牙板，也能翻过来看横枨。"},
 {"文房清供",{.287f,-2.212f,.121f},.574f,11,20,.58f,"端详笔架和桌上的小器物。"}};
// Bounds measured in the desk's own coordinates, same origin as porcelain.bin.
// The wide table never wins over a small item on it. Tolerance is angular.
struct Desk {
 static constexpr V3 origin{-733.988f,-179.34f,6.49f};
 struct Piece {int id;V3 lo,hi;};
 static constexpr Piece items[]={
    {0,{.035f,-2.162f,0},{.198f,-2.f,.09f}},
    {1,{-.17f,-2.406f,0},{.037f,-2.27f,.1f}},
    {4,{.186f,-2.456f,0},{.299f,-2.332f,.292f}},
    {4,{.216f,-2.305f,0},{.375f,-1.922f,.047f}},
    {2,{.403f,-2.358f,0},{.966f,-1.984f,.062f}},
    {2,{.49f,-2.513f,0},{.958f,-2.358f,.069f}},
    {3,{-.252f,-2.543f,-.22f},{1.291f,-1.805f,.003f}}
 };
 static constexpr const char* labels[]={"拿起青花盖碗","拿起紫砂茶壶","展开画卷","细看临水书案","看看文房清供"};
 static int at(const Pose& ray,float& dist){
    V3 eye=ray.pos-origin;
    float reach=(eye-V3{.5f,-2.17f,0}).len();
    if(reach>7.6f)return -1;
    float margin=limit(.019f*reach,.021f,.065f);
    for(int extra=0;extra<2;extra++){
       float near=8.f;int id=-1;
       for(auto& p:items){
          if(p.id==3&&!extra)continue;
          float m=margin*extra,first=.014f,end=7.6f;
          auto cross=[&](float a,float r,float low,float high){
             if(fabsf(r)<.00001f)return a>=low-m&&a<=high+m;
             float l=(low-m-a)/r,h=(high+m-a)/r;
             first=hi(first,lo(l,h));end=lo(end,hi(l,h));return end>=first;
          };
          if(!cross(eye.x,ray.f.x,p.lo.x,p.hi.x)||!cross(eye.y,ray.f.y,p.lo.y,p.hi.y)||
             !cross(eye.z,ray.f.z,p.lo.z,p.hi.z))continue;
          if((p.id!=3&&first<near)||id<0){id=p.id;near=first;}
       }
       if(id>=0){dist=near;return id;}
    }
    return -1;
 }
};
struct Object{
 Pose item{},initial{},fist{},hold{};
 int id=-1,owner=-1,bronze=-1;
 float scale=1,open=0,span=0,initialScale=1;
 V3 centre{};
 bool lid=false,headOnly=false;
 bool active()const{return id>=0;}
 void shut(){id=-1;owner=-1;bronze=-1;headOnly=false;span=0;}
 void turnBy(float x,float y){
    auto spin=[&](V3 p){return around(around(p,up,x),initial.r,y);};
    item.r=spin(item.r);item.f=spin(item.f);item.u=spin(item.u);
 }
 void select(int k,const Pose& eye){
    bronze=-1;headOnly=false;id=wrap(k,count(objects));scale=1;lid=false;open=0;owner=-1;span=0;
    initial=ahead(eye,.887f,-3,.6f,.4f);
    item={initial.pos,-initial.r,-up.cross(initial.r),up};
    turnBy(.12f,objects[id].tilt);
 }
 void sculpture(int k,const Pose& eye,bool close=true){
    select(2,eye);bronze=wrap(k,count(figures));headOnly=close;
    item={initial.pos,-initial.r,-up.cross(initial.r),up};turnBy(close?.53f:.36f,close?.042f:-.089f);
 }
 void step(int n,const Pose& eye){
    if(bronze>=0)sculpture(bronze+n,eye,headOnly);else select(id+n,eye);
 }
 void change(float f){scale=limit(scale*f,.46f,1.96f);}
 float factor()const{return .403f/objects[id].width*scale;}
 void follow(Travel& v,Response& reply,float dt){
    if(!active())return;
    open=smooth(open,lid?1.f:0,dt,10.5f);
    auto& a=v.hands[0];auto& b=v.hands[1];
    if(a.bare&&b.bare&&a.held(Grab)&&b.held(Grab)){
       V3 mid=(a.handle.pos+b.handle.pos)*.5f;
       float d=hi(.088f,(a.handle.pos-b.handle.pos).len());
       if(span<=0){span=d;initialScale=scale;hold=item;centre=mid;}
       scale=smooth(scale,limit(initialScale*d/span,.46f,1.96f),dt,25.f);
       auto delta=hold.pos+mid-centre-v.head.pos;
       if(delta.len()>.015f)item.pos=v.head.pos+delta.unit()*limit(delta.len(),hi(.355f,scale*.29f),1.42f);
       return;
    }
    if(span>0){
       span=0;owner=a.bare&&a.held(Grab)?0:b.bare&&b.held(Grab)?1:-1;
       if(owner>=0){hold=item;fist=v.hands[owner].handle;}
    }
    for(int k=0;k<2;k++){
       auto& h=v.hands[k];
       if(owner<0&&h.hit(Grab)){
          owner=k;hold=item;fist=h.handle;reply.tick(k,.32f,31);
       }
    }
    if(owner>=0){
       auto& h=v.hands[owner];
       if(h.tracked&&h.held(Grab)){
          auto& p=h.handle;
          auto spin=[&](V3 v){return p.vector(fist.local(v));};
          item={hold.pos+(p.pos-fist.pos)*1.28f,spin(hold.r),spin(hold.f),spin(hold.u)};
          V3 delta=item.pos-v.head.pos;float l=delta.len();
          float a=hi(.355f,scale*.29f);
          if(l<a)item.pos=v.head.pos+(l>.001f?delta.unit():v.head.f)*a;
          if(l>1.42f)item.pos=v.head.pos+delta.unit()*1.42f;
       }else{owner=-1;reply.tick(int(&h-v.hands),.105f,16);}
    }
    if(owner<0){
       item.pos+=(initial.pos-item.pos)*(1-expf(-dt*6));
       auto s=curve(v.hands[1].stick);if(s.mag2()>.0001f)turnBy(-s.x*dt*2.1f,s.y*dt*1.57f);
    }
    float zoom=curve(v.hands[0].stick).y;
    if(fabsf(zoom)>.001f)change(expf(zoom*dt));
 }
};
constexpr char porcelainVS[]=R"GLSL(
layout(location=0)in vec3 q;layout(location=1)in vec3 normal;
layout(location=2)in vec4 rgb;layout(location=3)in float part;
uniform mat3 axes;
uniform vec3 center,offset,separation;
out vec3 N;out vec3 W;flat out vec3 paint;
out vec3 localPoint;flat out int piece;
void main(){
 vec3 v=q-offset;int id=int(part+.5);piece=id;localPoint=q;
 v.z+=id==7?separation.x:id>3&&id<7?separation.y:id==10?separation.z:0.;
 W=center+axes*v;gl_Position=vp(W);N=normalize(axes*normal);paint=rgb.rgb;
}
)GLSL";
constexpr char porcelainFS[]=R"GLSL(
in vec3 N;in vec3 W;flat in vec3 paint;
in vec3 localPoint;flat in int piece;
uniform vec3 separation;
out vec4 color;uniform float porcelain;
void main(){
 vec3 n=normalize(N),e=normalize(eye.xyz-W);
 if(dot(n,e)<0.)n=-n;
 vec3 sun=normalize(vec3(-.42,.33,.93)-forwardAx.xyz*.68-rightAx.xyz*.26);
 float y=max(.0,dot(n,sun));
 vec3 albedo=paint*mix(vec3(.55,.534,.497),vec3(.76,.8,.84),n.z*.5+.5);
 float f=1.-clamp(dot(n,e),0.,1.);vec3 h=normalize(sun+e);
 float cosine=clamp(dot(n,h),0.,1.);
 vec3 view=reflect(-e,n);
 float sky=smoothstep(.11,.9,view.z);
 vec3 tint=mix(vec3(.35,.225,.15),vec3(.519,.701,.84),sky);
 vec3 c=albedo+paint*y*vec3(.44,.409,.366)+vec3(.088)*f*f+vec3(.21,.194,.159)*pow(cosine,54.)*porcelain;
 if(piece>=3&&piece<=7){
    // In the original tea set's coordinates, the lid is slightly ajar.
    vec2 uv=(localPoint.xy-vec2(.116,-2.082))/.04635;
    float r=length(uv);
    float open=smoothstep(0.,.092,separation.x);
    float cover=(1.-open)*(1.-smoothstep(.57,1.22,length(uv-vec2(.212,-.443))));
    float glint=pow(cosine,122.);
    if(piece==6&&paint.r>.64){
       // Warm transmitted light, cool reflections and a narrow raised meniscus.
       float lip=smoothstep(.87,.997,r);
       float edge=smoothstep(.979,1.,r);
       float soft=smoothstep(-.97,.82,dot(uv,vec2(-.63,.77)));
       float water=clamp(.27+.28*r+.32*soft-.29*cover+.14*lip,0.,1.);
       c=mix(vec3(.352,.133,.037),vec3(.939,.688,.236),water);
       c*=1.-.23*edge;
       float ribbon=pow(max(0.,1.-abs(dot(view,normalize(vec3(.73,.6,.43)))-.2)),16.);
       float fresnel=.047+.472*f*f*f;
       c=mix(c,tint,fresnel*(1.-.49*cover));
       c+=vec3(.95,.925,.767)*(.22*ribbon+.31*lip*sky+.62*glint)*(1.-.81*cover);
    }else if(piece==6){
       c=paint*(.72+.31*y-.24*cover)+.06*tint*sky+.042*glint;
    }else{
       float shade=.96;
       if(piece==3)shade-=.32*(1.-smoothstep(.58,1.12,r))*(1.-.79*open);
       if(piece==4||piece==5){
          shade-=.17*(1.-smoothstep(.004,.025,localPoint.z));
          shade-=.124*cover;
       }
       float gold=float(paint.r>.59&&paint.b<.49);
       float gloss=.065+.17*f*f+.093*gold;
       c=paint*(mix(vec3(.541,.503,.462),vec3(.729,.763,.798),n.z*.5+.5)+vec3(.292,.274,.239)*y);
       c=mix(c,tint,gloss);
       c+=vec3(1.,.952,.838)*(.31*glint+.054*pow(cosine,17.))*(.93+gold);
       c*=shade;
    }
 }else if(piece==9||piece==10){
    // A satin clay pot has a broader highlight than the glazed bowl.
    c=paint*(.67+.117*n.z+.33*y)+.032*tint+.102*pow(cosine,19.);
    c*=.80+.20*smoothstep(.0,.016,localPoint.z);
 }
 color=vec4(c,1.);
}
)GLSL";
struct Porcelain{
 Shader shader;
 GLuint vao=0,vbo=0;
 struct Group{int id,begin,length;};
 Group groups[27]{};
 bool load(){
    if(!shader.make(porcelainVS,porcelainFS,space3,space3))return false;
    Bytes blob=asset("porcelain.bin");Reader source(blob);int n=source.num();
    if(n!=count(groups)){blob.close();return false;}
    glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,blob.length,nullptr,GL_STATIC_DRAW);
    int pos=0;
    for(auto& g:groups){
       int id=source.num(),size=source.num();g={id,pos,size};
       auto data=source.take<U8>(20*size);
       if(!source.ok){blob.close();return false;}
       glBufferSubData(GL_ARRAY_BUFFER,pos*20,size*20,data);pos+=size;
    }
    blob.close();
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);
    for(int j=0;j<4;j++)glEnableVertexAttribArray(j);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,20,nullptr);
    glVertexAttribPointer(1,3,GL_BYTE,GL_TRUE,20,(void*)12);
    glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,20,(void*)16);
    glVertexAttribPointer(3,1,GL_UNSIGNED_BYTE,GL_FALSE,20,(void*)15);
    return validGL("茶具");
 }
 void draw(const Eye& eye,const Object& thing,float t){
    if(!thing.active()||thing.bronze>=0||!vao)return;
    auto& q=things(thing.id);
    glDisable(GL_BLEND);glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glClear(GL_DEPTH_BUFFER_BIT);
    glBindVertexArray(vao);shader.start(eye,t);
    float a=thing.factor();auto& p=thing.item;V3 axes[]={p.r*a,p.f*a,p.u*a};
    glUniformMatrix3fv(shader.get("axes"),1,GL_FALSE,(const float*)axes);
    shader.v3("center",p.pos);
    auto shift=q.offset;shift.z+=(thing.id==0?.044f:thing.id==1?.018f:0)*thing.open;
    shader.v3("offset",shift);
    shader.v3("separation",{thing.id==0?.097f*thing.open:0,thing.id==0?.029f*thing.open:0,thing.id==1?.052f*thing.open:0});
    shader.f("porcelain",thing.id<2?1:.18f);
    for(auto& g:groups)if(g.id>=q.first&&g.id<=q.last)glDrawArrays(GL_TRIANGLES,g.begin,g.length);
 }
 static const Treasure& things(int j){return objects[j];}
 void drop(){
    shader.drop();glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);vao=vbo=0;
 }
};
} // namespace ru
