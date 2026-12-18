#pragma once
#include "render.hpp"
#include "roads.hpp"
namespace ru {
static inline Instance moved(const float* M,const Instance& a){
 Instance o{};o.radius=a.radius;
 for(int i=0;i<3;i++){
    auto m=M+i*4;float* b=o.tr.m+i*4;
    V3 axis{m[0],m[1],m[2]};
    float q=axis.dot(a.center)+m[3];
    if(i==0)o.center.x=q;else if(i==1)o.center.y=q;else o.center.z=q;
    for(int k=0;k<4;k++)b[k]=m[0]*a.tr.m[k]+m[1]*a.tr.m[4+k]+m[2]*a.tr.m[8+k]+(k==3?m[3]:0);
 }
 return o;
}
struct Motion{
 struct Joint{
    int n,first;float scale,unit;const I16* keys;
    float frame(int a,int b,float t,int j)const{return mix(keys[a*12+j],keys[b*12+j],t)/((j&3)==3?unit:scale);}
 };
 struct Link{
    int part,n,w;
    const Instance* at;
    const float* amount;const I16* phase;const int8_t* modes;
 };
 struct Clip{
    int n,joints,first,steps;const U32* contact;
 };
 struct Here{
    bool on=false,submerged=false;
    int mark=-1,avoid=0;V2 give{};float updated=-1;
    V3 p{},bucket{};V2 splash{};
    float ring=-100,step=-100,greet=-100,nod=0;
 };
 Here people[count(cast)];
 Bytes blob{};
 Array<Clip> clips;Array<Joint> joints;Array<Link> links;
 Array<Vertex16> cloth;
 GLuint buffer=0;
 int nearby=0;
 bool read(const Model& model){
    blob=asset("motion.bin");Reader input(blob);int n=input.num();if(n!=23||!clips.set(n))return false;
    for(auto& c:clips){
       c.n=input.num();c.joints=input.num();c.first=joints.n;c.steps=input.num();c.contact=input.take<U32>(c.steps);
       if(c.n<2||c.n>1024||c.joints>56||!input.ok)return false;
       for(int k=0;k<c.joints;k++){
          Joint p{};p.n=input.num();p.first=links.n;p.scale=input.scalar();p.unit=input.scalar();p.keys=input.take<I16>(12*c.n);
          if(!input.ok||p.scale<=0||p.unit<=0||p.n>1024||!joints.add(p))return false;
          for(int j=0;j<p.n;j++){
             Link x{};x.part=input.num();bool soft=input.num()!=0;x.at=input.take<Instance>();
             if(x.part<0||x.part>=model.mesh.n||!model.mesh[x.part].nv)return false;
             if(soft){
                x.n=input.num();x.w=input.num();
                if(!model.skin[x.part]||(U32)x.n!=model.mesh[x.part].nv||x.w<=0||x.w>9)return false;
                x.amount=input.take<float>(x.w);x.phase=input.take<I16>(x.w*c.n);x.modes=input.take<int8_t>(x.n*x.w*3);
             }
             if(!input.ok||!links.add(x))return false;
          }
       }
    }
    if(input.n||!cloth.reserve(60000))return false;
    glGenBuffers(1,&buffer);
    return buffer&&validGL("衣料");
 }
 void drop(){
    blob.close();
    if(buffer)glDeleteBuffers(1,&buffer);
    buffer=0;
 }
 static void deform(Vertex16* out,const Vertex16* templateV,const Link& link,int a,int b,float t){
    float v[9];
    for(int j=0;j<link.w;j++)v[j]=mix(link.phase[a*link.w+j],link.phase[b*link.w+j],t)*link.amount[j];
    for(int i=0;i<link.n;i++){
       float x=480,y=480,z=480;
       for(int j=0,r=i*3;j<link.w;j++,r+=link.n*3){
          x+=v[j]*link.modes[r];y+=v[j]*link.modes[r+1];z+=v[j]*link.modes[r+2];
       }
       auto u=templateV[i];
       out[i]={U16(int(u.x+x+.5f)),U16(int(u.y+y+.5f)),U16(int(u.z+z+.5f)),u.tag};
    }
 }
 static float laneOffset(const char* name){
    if(same(name,"随侍6"))return -.52f;
    if(same(name,"值守5"))return -.22f;
    if(same(name,"随侍3.001"))return -.175f;
    if(same(name,"蓬岛瑶台 · 殿前"))return -.23f;
    return 0;
 }
 static V2 sidestep(const Roads& r,const Actor& s,Here& live,V3 home,V2 hip,V3 visitor,float angle,float radius,float t){
    if(fabsf(visitor.z-home.z)>1.77f||(hip-visitor.xy()).mag2()>sq(radius+1.48f)){
       live.avoid=0;live.give={};live.updated=t;return {};
    }
    V2 axis{cosf(angle),sinf(angle)};
    if(fabsf(s.back.y)>fabsf(s.back.x))axis=V2{-axis.y,axis.x}*(s.back.y<0?-1.f:1.f);
    V2 gap=hip-visitor.xy();float d=gap.len();
    V2 across{-axis.y,axis.x};
    float x=gap.x*axis.x+gap.y*axis.y,y=gap.x*across.x+gap.y*across.y;
    if(!live.avoid)live.avoid=y<0?-1:1;
    float fraction=ease((radius+1.05f-fabsf(x))/1.28f);
    V2 step{};int choices[]={live.avoid,-live.avoid,0};
    for(int sign:choices){
       V2 shift=sign?across*(sign*fraction*hi(0.f,radius-sign*y)):
          (d<.01f?across:gap.unit())*hi(0.f,radius-d);
       if((gap+shift).len()<lo(radius-.055f,d)-.005f)continue;
       if(shift.len()<.002f)break;
       int n=int(ceilf(shift.len()/.19f));bool clear=true;
       for(int j=1;j<=n;j++){
          V2 p=hip+shift*(float(j)/n);
          if(!r.fits(p,home.z+.058f)){clear=false;break;}
       }
       if(clear){if(sign)live.avoid=sign;step=shift;break;}
    }
    float dt=t-live.updated;live.updated=t;
    float follow=(dt>.23f||dt<0||!live.on||d<radius*.52f)?1.f:1-expf(-16.5f*dt);
    live.give=live.give+(step-live.give)*follow;return live.give;
 }
 // Offset passing traffic on its own course. Never rotate the visitor
 // or remove a boat when two courses cross.
 static V2 passingBoat(const Roads& r,Here& live,V2 home,float spin,const Frame& f){
    V2 delta=home-f.helm;float d=delta.len();
    if(!f.boat||d>12.f){live.avoid=0;live.give={};live.updated=f.time;return {};}
    float dt=f.time-live.updated;live.updated=f.time;
    V2 side{cosf(spin),sinf(spin)};
    float y=side.x*delta.x+side.y*delta.y;
    if(!live.avoid)live.avoid=y<0?-1:1;
    float width=4.82f;V2 offset{};float cost=1e6f;
    if(d<10.8f)for(int n=0;n<16;n++){
       V2 axis=n==0?side*live.avoid:n==1?side*(-live.avoid):n==2?
          (d>.01f?delta.unit():side):bearing((n-3)*360.f/13.f);
       float along=delta.x*axis.x+delta.y*axis.y;
       float amount=hi(0.f,width-along)*ease((10.8f-d)/5.7f);
       if(amount>6.1f)continue;
       V2 wish=axis*amount;
       if((delta+wish).len()<lo(width-.04f,d+.3f)&&d<width)continue;
       if(!r.usable(cell(home+wish),true,172))continue;
       float rank=(wish-live.give).len()+n*.35f;
       if(rank<cost){offset=wish;cost=rank;}
       if(!n&&fabsf(along)<width)break;
    }
    float k=dt<=0||dt>.35f||!live.on?1.f:1.f-expf(-4.66f*dt);
    live.give=live.give+(offset-live.give)*k;
    if((delta+live.give).len()<width-.27f&&(delta+offset).len()>width-.27f)live.give=offset;
    return live.give;
 }
 void animate(Frame& f,const Model& model,const Eye& lens,float density,const Roads* road=nullptr,V3 visitor={},float radius=.795f){
    float now=f.time;cloth.clear();nearby=0;
    for(int j=0;j<count(cast);j++){
       auto& s=cast[j];auto& live=people[j];auto& clip=clips[s.take];
       V3 home=s.center;home.y+=laneOffset(s.name);
       float range=(home-lens.pos).len();
       if(range>(s.kind==5?260:s.kind==6?165:s.kind==4?30:151)*lo(3.f,sqrtf(f.magnify))){
          live.on=false;live.mark=-1;continue;
       }
       float time=now*s.speed/s.period+s.phase,u=time-floorf(time),spin=s.spin;
       bool reverse=int(floorf(time))&1;
       if(s.kind==0&&reverse){home+=addZ(s.back.rot(-spin*R2D),0);spin+=PI;}
       if(s.kind==5){
          float t=(now/s.circuit+s.phase)*2*PI;
          V2 offset{s.rad.x*cosf(t),s.rad.y*sinf(t)};
          home+=addZ(offset.rot(-s.angle*R2D),0);
          spin+=s.angle+atan2f(s.rad.x*sinf(t),s.rad.y*cosf(t));
          if(road)home+=addZ(passingBoat(*road,live,home.xy(),spin,f),0);
          f.wake(home.xy(),{-sinf(spin),cosf(spin)});
       }
       if(!s.loop){if(reverse)u=1-u;u+=.029f*(sinf(u*2*PI)-.14f*sinf(u*4*PI));}
       float at=sat(u)*(clip.n-!s.loop);
       int a=limit(int(at),0,clip.n-1),b=s.loop?(a+1)%clip.n:lo(clip.n-1,a+1);float t=at-a;
       if(s.spiral){
          float along=joints[clip.first].frame(a,b,t,3);
          float d=(reverse?s.back.x-along:along)-s.back.x*.5f;
          float est=1+d/(2*PI*14.868f);
          float step=1+d/hypotf(2*PI*(19.611f-4.743f*(1+est)*.5f),4.743f);
          float r=19.611f-4.743f*step,dr=r*2*PI,c=cosf(step*2*PI),v=sinf(step*2*PI);
          spin=atan2f(4.743f*v-dr*c,4.743f*c+dr*v)+(reverse?PI:0);
          home={830.996f-r*c-cosf(spin)*along,309-r*v-sinf(spin)*along,.796f+step*8/3};
       }
       float sn=sinf(spin),cs=cosf(spin);
       if(road&&(s.kind==0||(s.kind==1&&radius>1))&&range<32){
          const auto& root=joints[clip.first];
          float x=root.frame(a,b,t,3),y=root.frame(a,b,t,7);
          auto hip=home.xy()+V2{cs*x-sn*y,sn*x+cs*y};
          home+=addZ(sidestep(*road,s,live,home,hip,visitor,spin,radius,now),0);
       }
       // Turn only the neck joint. The original body, feet, tray and sleeves
       // keep following the captured walk, also when it reverses direction.
       float age=now-live.greet;
       bool respond=s.kind<2&&age>=0&&age<2.32f;
       live.nod=respond?.258f*ease((age-.28f)/.413f)*ease((1.26f-age)/.47f):0;
       bool draw=true;
       // Captured left hands have a separate link. Tea trays, tools,
       // buckets and oars always keep their original two-handed animation.
       bool carry=f.light.watch>.075f&&(s.take==0||s.take==4||s.take==5||s.take==7||s.take==8||s.take==9||
          s.take==11||s.take==13||s.take==14||s.take==15||s.take==16);
       bool bow=f.light.lamps>.012f&&(s.kind==5||s.kind==3);
       for(int bi=0;bi<clip.joints;bi++){
          auto& bone=joints[clip.first+bi];float m[12];
          for(int k=0;k<12;k++)m[k]=bone.frame(a,b,t,k);
          for(int k=0;k<4;k++){
             float x=m[k],y=m[k+4];m[k]=cs*x-sn*y;m[k+4]=sn*x+cs*y;
          }
          m[3]+=home.x;m[7]+=home.y;m[11]+=home.z;
          if(!bi){
             live.p={m[3],m[7],m[11]};
             float d=(live.p-lens.pos).len();
             float visible=0;Bounds bound{live.p,s.kind==5||s.kind==3?4.f:2.83f};
             draw=bound.visible(lens,195*lo(3.f,sqrtf(f.magnify)),0,visible)||d<16;
             if(d<31){
                nearby++;
                if(s.kind<3)f.foot({live.p.x,live.p.y,home.z});
             }
          }
          if(draw&&bow&&!bi)f.lights.boatLamp(m,s.take,live.p);
          if(draw&&carry&&bi==(s.take==15?3:4)){
             f.lights.wrist({m[3],m[7],m[11]},live.p,j,now);
             continue;
          }
          if(respond&&bi==(s.take==15?12:1)){
             V2 d={cs*s.back.x-sn*s.back.y,sn*s.back.x+cs*s.back.y};
             if(d.mag2()<.04f){
                d=V2{m[3],m[7]}-live.p.xy();
                if(d.mag2()<.0004f)d={cs,sn};
             }
             float turnTo=turn((lens.pos.xy()-live.p.xy()).yaw(),d.yaw());
             float follow=ease(age/.45f)*ease((2.32f-age)/.81f);
             float yaw=limit(turnTo,-49.f,49.f)*follow;
             auto front=addZ(d.unit().rot(yaw),0);
             auto axis=front.cross(up);
             for(int k=0;k<3;k++){
                auto col=V3{m[k],m[4+k],m[8+k]}.rot(yaw);
                float c=cosf(live.nod),s=sinf(live.nod);
                auto z=col*c-axis.cross(col)*s+axis*((1-c)*axis.dot(col));
                m[k]=z.x;m[4+k]=z.y;m[8+k]=z.z;
             }
          }
          for(int q=0;q<bone.n;q++){
             auto& v=links[bone.first+q];
             if(v.part==1097||v.part==1116){
                bool under=m[11]<.003f;
                if(live.on&&under&&!live.submerged){
                   live.splash={m[3]-m[11]*m[2]/hi(.15f,m[10]),m[7]-m[11]*m[6]/hi(.15f,m[10])};live.ring=now;
                }
                live.submerged=under;
             }
             if(v.part==1430)f.jar=live.bucket={m[3],m[7],m[11]};
             if(!draw)continue;
             Part part{v.part,moved(m,*v.at),0,0};
             if(v.n){
                if(range<34/sqrtf(density)){
                   part.custom=buffer;part.offset=U32(cloth.n)*sizeof(Vertex16);
                   auto out=cloth.allocate(v.n);if(!out)continue;
                   deform(out,model.skin[v.part],v,a,b,t);
                }else{
                   for(int k=0;k<3;k++){auto row=part.instance.tr.m+k*4;row[3]+=480*(row[0]+row[1]+row[2]);}
                }
             }
             f.live.add(part);
          }
       }
       if(live.mark>=0&&live.mark!=a){
          auto past=[&](int frame){
             int d=wrap(a-live.mark,clip.n);
             return frame>=0&&d<clip.n*.31f&&wrap(a-frame,clip.n)<d;
          };
          if(s.kind==6&&(past(s.lift)||past(s.land))){live.splash=s.center.xy();live.ring=now;}
          for(int k=0;k<clip.steps;k++)if(past(clip.contact[k]))live.step=now;
       }
       live.mark=a;live.on=true;
       if(live.ring>now-2.3f)f.ripple(live.splash,now-live.ring,.87f);
    }
    if(cloth.n){
       glBindBuffer(GL_ARRAY_BUFFER,buffer);glBufferData(GL_ARRAY_BUFFER,cloth.n*sizeof(Vertex16),cloth.p,GL_STREAM_DRAW);
    }
 }
};
} // namespace ru
