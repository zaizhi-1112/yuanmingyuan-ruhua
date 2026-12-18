#pragma once
#include "sleeve.hpp"
namespace ru {
constexpr char gripVS[]=
#include "sleeve.inc"
R"GLSL(
layout(location=0)in vec3 pos;
layout(location=1)in vec3 normal;
layout(location=2)in highp uint part;
layout(location=3)in vec4 ink;
uniform mat3 basis;
uniform vec4 origin;
uniform float release,reach;
out float pieceTag;
out vec3 local,world,N,finish;
void main(){
 int piece=int(part);pieceTag=float(part);
 local=pos;vec3 u=pos,n=normal;
 if(piece==0&&release>0.){
    // Unroll the knuckles around the handle. A rotation, even half way
    // through the animation, cannot send a fingertip through the shaft.
    float fold=smoothstep(-.019,.009,u.y)*(1.-smoothstep(-.01,.026,u.z));
    float weight=smoothstep(-.050,-.037,u.x);
    if(u.z<-.014)fold=max(fold,smoothstep(-.035,.003,u.y));
    float a=release*fold*mix(-.47,.91,weight);
    mat2 rot=mat2(cos(a),sin(a),-sin(a),cos(a));
    u.yz=rot*u.yz*(1.+.19*release*fold);n.yz=rot*n.yz;
 }
 if(piece>=1&&piece<=4){
    // Whole-shaft length is independent of measured hand size. Only
    // the grip and rim thicknesses scale with the fingers.
    u*=origin.w;
    float run=clamp((pos.x-.126)/.825,0.,1.);
    u.x+=max(0.,pos.x-.126)*(1.-origin.w)+run*(reach-1.546-.126*(origin.w-1.));
 }else u*=origin.w;
 world=origin.xyz+basis*u;
 N=basis*n;
 if(piece>=5){Fabric cloth=dress(pos,n);world=cloth.position;N=cloth.normalOut;}
 finish=ink.rgb;gl_Position=vp(world);
}
)GLSL";
constexpr char gripFS[]=R"GLSL(
in float pieceTag;
in vec3 local,world,N,finish;
out vec4 color;
uniform sampler2D grains;
uniform vec3 robe,edge,trim,shade;
uniform float night;
void main(){
 int piece=int(pieceTag+.5);
 vec3 norm=normalize(N),v=normalize(eye.xyz-world);
 vec3 key=normalize(upAx.xyz*.6-forwardAx.xyz*.46+vec3(.38,-.12,.89));
 float diffuse=dot(norm,key),rim=1.-clamp(dot(norm,v),0.,1.);
 float gloss=clamp(dot(norm,normalize(key+v)),0.,1.);
 float l=.66+.26*diffuse+.082*norm.z;
 vec3 mat;
 vec3 noise=texture(grains,vec2(local.x+local.z*.29,local.y+local.z*.74)*10.).rgb;
 if(piece==0){
    float ao=finish.r,blush=finish.g,nail=finish.b;
    vec3 skin=mix(vec3(.948,.798,.694),vec3(.90,.516,.443),blush);
    skin+=vec3(.014,-.058,-.05)*max(0.,.94-ao);
    float freeEdge=smoothstep(.949,.998,ao);
    skin=mix(skin,mix(vec3(.943,.643,.611),vec3(.994,.889,.818),freeEdge),nail);
    float grain=.026*(noise.r-.5);
    vec3 ambient=mix(vec3(.575,.545,.559),vec3(.95,.938,.901),smoothstep(-.73,.97,diffuse));
    mat=skin*(ambient+.049*norm.z+grain)+vec3(.077,.058,.049)*rim*rim;
    mat+=pow(gloss,31.)*(.015+nail*.165);
    mat*=ao*mix(.86,1.,smoothstep(-.085,-.062,local.y));
 }else if(piece==1||piece==4){
    float g=texture(grains,vec2(local.x*.32,(local.y+local.z*.84)*7.+.03*noise.g)).r;
    mat=mix(vec3(.40,.201,.093),vec3(.91,.553,.257),g);
    mat*=l*(1.-.41*(1.-smoothstep(.033,.068,abs(local.x+.005))));
    mat+=.18*pow(gloss,49.);
 }else if(piece==2){
    mat=mix(vec3(.40,.196,.052),vec3(1.,.788,.393),.21+.68*l);
    mat+=vec3(.3,.23,.16)*pow(gloss,26.);
 }else if(piece==3)mat=vec3(.358,.173,.07)*l*(1.+.14*cos(local.x*2140.));
 else{
    float d=-local.y;
    mat=mix(shade,robe,smoothstep(.037,.97,l));
    if(piece==6){
       mat=mix(trim,edge,.06+.93*smoothstep(.082,.084,d)*(1.-smoothstep(.101,.102,d)));
       vec2 w=vec2(atan(local.x,local.z-.018)*5.,(d-.092)*223.);
       float vine=abs(sin(w.x)-w.y);
       mat=mix(mat,trim,.69*(1.-smoothstep(.19,.39,vine)));
    }
    mat*=l+.085*(noise.r-.5);
 }
 mat*=mix(vec3(1.),vec3(.67,.68,.79),night);
 color=vec4(mat,1.);
}
)GLSL";
struct OarHands{
 static constexpr float length=2.236f;
 struct Stroke{
    Pose grip{},shoulders{};Sleeve sleeve;
    float scale=1,closed=0,pressure=0,lastY=0,hit=-100,phase=0;
    V2 splash{};
    bool held=false,on=false,aft=false;
    // 'held' is the current input. 'on' means that the handle has reached
    // the palm, not just that the user has started reaching for it.
    static constexpr float seat=.824f;
    float reach()const{return sat(phase/seat);}
    float weight()const{return ease((reach()-.042f)/.606f);}
    float timberScale()const{return mix(1,scale,ease((reach()-.21f)/.68f));}
    Pose wrist()const{
       auto w=grip;w.pos=grip.point(.0012f*scale,-.078f*scale,.01964f*scale);return w;
    }
    // First lift the wood straight out of both narrow forks. Next swing
    // the long blade outboard while it is level, and only then dip it
    // into the lake. Reverse this path on release or a quick re-grip.
    static float glide(float t){
       // Smooth acceleration at each end, constant speed through the
       // middle. The blade traces a much longer arc than the handle.
       constexpr float edge=.185f;
       float v=sat(t),u=lo(v,1-v);
       float s=(u<edge?.5f*u*u/edge:u-.5f*edge)/(1-edge);
       return v<.5f?s:1-s;
    }
    Pose swing(Pose rack,float side)const{
       float t=reach();
       if(t<=0)return rack;
       if(t>=1)return grip;
       V3 forward=-rack.r,outward=rack.f*side;
       float turnTo=atan2f(grip.r.dot(forward),grip.r.dot(outward));
       float yaw=mix(-.5f*PI,turnTo,glide((t-.101f)/.704f));
       V3 across=outward*cosf(yaw)+forward*sinf(yaw);
       float tilt=asinf(grip.r.z)*ease((t-.424f)/.456f);
       V3 shaft=across*cosf(tilt)+up*sinf(tilt);
       // Use a horizontal blade by the hull. Carry the grip's final
       // rotation around its axis only as it enters the fingers.
       V3 blade=up.cross(shaft).unit();
       float mirror=(aft?-1.f:1.f)*side;
       V3 flat=shaft.cross(blade);
       V3 contact=grip.f*mirror;
       float roll=atan2f(flat.dot(contact),blade.dot(contact))*ease((t-.51f)/.46f);
       V3 edge=blade*cosf(roll)+flat*sinf(roll);
       V3 delta=grip.pos-rack.pos;
       V3 centre=rack.pos+forward*(delta.dot(forward)*glide((t-.091f)/(aft?.524f:.628f)))
                     +outward*(delta.dot(outward)*glide((t-.285f)/.525f));
       float lift=ease(t/.148f),step=ease((t-.285f)/.715f);
       centre.z=mix(rack.pos.z,.709f,lift)+.058f*ease((t-.20f)/.21f);
       centre.z=mix(centre.z,grip.pos.z,step);
       // Arc along the outside of the gunwale. Aft-facing hands approach
       // from the other end of the bench, clear of the stowed basket.
       centre+=outward*((aft?.201f:.095f)*ease((t-.10f)/.282f)*(1-ease((t-.41f)/.395f)));
       if(aft){
          // Facing the stern, the end cap passes the elbow before it can
          // turn underneath the grip. Round that corner on the far side.
          float shortReach=ease((1.563f+delta.dot(forward))/.263f);
          centre=centre-forward*(.211f*shortReach*ease((t-.194f)/.36f)*(1-ease((t-.55f)/.289f)));
          centre+=outward*(.11f*ease((t-.24f)/.25f)*(1-ease((t-.48f)/.23f)));
       }
       float raised=ease((grip.pos.z-1.14f)/.26f);
       centre+=grip.f*(.049f*raised*ease((t-.39f)/.275f)*(1-ease((t-.725f)/.16f)));
       return {centre,shaft,edge,shaft.cross(edge)};
    }
 } arms[2]{};
 GLuint vao=0,buf[2]{};int size=0,skin=0,wood=0;
 Shader draw;
 bool setup(){
    auto data=asset("grip.bin");Reader r(data);
    U32 magic=r.num(),nv=r.num();size=int(r.num());skin=int(r.num());
    auto body=r.take<U8>(20ull*nv);auto idx=r.take<U32>(size);
    if(magic!=0x3144494c||!body||!idx||!r.ok||r.n||!nv||skin<=0||size<=skin){data.close();return false;}
    int end=skin;
    for(int k=0;k<size;k+=3){
       if(idx[k]>=nv){data.close();return false;}
       int tag=body[20*idx[k]+15];
       if(tag>=1&&tag<=4)end=k+3;
    }
    if(end<=skin||end>=size){data.close();return false;}
    wood=end-skin;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(2,buf);
    glBindBuffer(GL_ARRAY_BUFFER,buf[0]);glBufferData(GL_ARRAY_BUFFER,20*nv,body,GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,buf[1]);glBufferData(GL_ELEMENT_ARRAY_BUFFER,size*4,idx,GL_STATIC_DRAW);
    data.close();
    for(int i=0;i<4;i++)glEnableVertexAttribArray(i);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,20,nullptr);
    glVertexAttribPointer(1,3,GL_BYTE,GL_TRUE,20,(void*)12);
    glVertexAttribIPointer(2,1,GL_UNSIGNED_BYTE,20,(void*)15);
    glVertexAttribPointer(3,4,GL_UNSIGNED_BYTE,GL_TRUE,20,(void*)16);
    return draw.make(gripVS,gripFS,space3,space3)&&validGL("握桨");
 }
 void drop(){draw.drop();glDeleteBuffers(2,buf);glDeleteVertexArrays(1,&vao);}
 void reset(){for(auto& s:arms)s={};}
 bool rowing()const{return arms[0].held||arms[1].held||arms[0].on||arms[1].on;}
 void ripples(Frame& f){
    for(auto& s:arms)if(s.hit>f.time-1.38f)f.ripple(s.splash,f.time-s.hit,.52f);
 }
 void pose(const Travel& v,bool available,float dt){
    if(!available||!v.sailing()||v.ring>=0||v.glass.on){reset();return;}
    for(int i=0;i<2;i++){
       auto& s=arms[i];auto& h=v.hands[i];
       if(!h.tracked){s={};continue;}
       bool pressed=h.held(Grab);
       float prev=s.phase;
       s.phase=sat(prev+dt*(pressed?1.f/.508f:-1.f/.526f));
       s.closed=sat((s.phase-Stroke::seat)/(1.f-Stroke::seat));
       s.on=s.closed>0;s.held=pressed;
       if(!s.phase)continue;
       float hand=i?1:-1;
       if(pressed)s.aft=v.pullAxis[i]<0;
       if(!pressed&&v.rowing[1-i]&&s.aft!=(v.pullAxis[1-i]<0)){s={};continue;}
       Pose ref=Pose::at(v.body,v.heading+(s.aft?180:0),0);
       V3 p=h.handle.pos;
       if(h.bare){
          const V3* q=h.fingers.at;
          float scale=limit((q[MiddleBase]-q[Wrist]).len()/.097f,.82f,1.19f);
          s.scale=prev?smooth(s.scale,scale,dt,10.f):scale;
          V3 contact=(q[ThumbTip]+q[MiddleTip])*.5f;
          V3 joint=q[Wrist]+h.handle.f*(s.scale*.082f)+h.handle.u*(s.scale*.021f);
          p=joint*.78f+contact*.22f;
       }else s.scale=1;
       // A rigid shaft swings above the gunwale. The pull still comes
       // directly from the tracked hand; only the virtual wrist is kept out
       // of the seat, gunwale and the opposite handle.
       V3 local=ref.local(p-v.body);
       float x=limit(local.x*hand,.108f*s.scale,.534f);
       float y=limit(local.y,.162f,.594f);
       float stroke=sat((s.lastY-y)/hi(.0001f,.586f*dt)+.18f);
       s.pressure=prev?smooth(s.pressure,stroke,dt,23.f):.26f;s.lastY=y;
       float swing=atan2f(.299f-y,hi(.438f,.72f-x));
       swing=mix(swing,.921f,v.fold);
       float tx=cosf(swing),ty=sinf(swing);
       float immerse=mix(-.066f,.115f,s.pressure);
       immerse=mix(immerse,-.254f,v.fold);
       float arm=(.748f-x)/tx;
       float rail=.64f+.045f*ease((fabsf(y+arm*ty)-.48f)/.46f);
       // When the user drops both hands out wide the off-side sleeve
       // must still clear the seat crosspiece and the gunwale.
       float z=hi(p.z,.701f+.168f*ease((x-.33f)/.20f));
       for(int j=0;j<7;j++){
          float fall=limit(z+immerse,.10f,length*.806f);
          float slope=fall/sqrtf(sq(length)-sq(fall));
          float gap=rail+arm*slope;
          if(z>=gap)break;
          z=gap;
       }
       p=addZ((v.body+ref.r*(hand*x)+ref.f*y).xy(),z);
       float down=limit((z+immerse)/length,.045f,.805f);
       // On very narrow waterways feather above the water rather than
       // attempt to push a submerged blade through the bank or rail.
       down=lo(down,(z-rail)/sqrtf(sq(arm)+sq(z-rail)));
       V3 axis=(ref.r*(hand*tx)+ref.f*ty)*sqrtf(1-down*down)-up*down;
       V3 front=ref.f;
       if(h.bare)front=front*.69f+h.handle.f*.31f;
       V3 normal=axis.cross(front).unit()*hand;
       front=normal.cross(axis).unit()*hand;
       s.grip={p,axis,front,normal};
       auto wrist=s.wrist();
       auto shoulders=ref;shoulders.pos=v.head.pos;
       // The seated body faces the stroke, even while looking to the side.
       auto lean=shoulders.pos-v.body;
       shoulders.pos=v.body+ref.r*limit(lean.dot(ref.r),-.086f,.086f)+
          ref.f*limit(lean.dot(ref.f),-.145f,.154f)+up*limit(lean.z,-.18f,.32f);
       s.shoulders=shoulders;
       if(s.on)s.sleeve.fit(wrist,shoulders,hand,s.scale,true,1.f);
       if(s.on&&pressed&&down*length>z+.018f&&v.time-s.hit>.37f){
          s.hit=v.time;s.splash=(p+axis*(z/down)).xy();
       }
    }
 }
 // An unheld oar rests on two bronze supports, out of the lap.
 // Its shaft and blade are the same mesh as in the user's hand.
 int rack(int i)const{
    for(auto& s:arms)if(s.phase>0)return s.aft?1-i:i;
    return i;
 }
 static Pose cradle(const Frame& f,int side){
    auto boat=Pose::at(addZ(f.helm,.666f),f.course,0);
    return {boat.point(side?.506f:-.506f,1.015f,0),-boat.f,boat.r,boat.u};
 }
 Pose timber(const Frame& f,int i)const{
    int side=rack(i);
    return arms[i].swing(cradle(f,side),side?1.f:-1.f);
 }
 void cradles(Brush& brush,const Frame& f){
    for(int j=0;j<2;j++){
       Pose b=cradle(f,j);
       for(int k=0;k<2;k++){
          V3 a=b.pos+b.r*(k?1.415f:.61f);
          auto oak=a-up*(j?.102f:.090f);
          brush.rod(oak,a-up*.026f,.030f,.020f,0xb67b45,0x6c3e26);
          brush.rod(a-up*.030f,a-up*(k?.0193f:.0182f),.031f,.031f,0xdba65c,0x92603b);
          for(int sign=-1;sign<=1;sign+=2){
             auto peg=a+b.f*(sign*.0275f);
             brush.rod(peg-up*.023f,peg+up*.007f,.007f,.006f,0xffcc72,0xa97741);
          }
       }
    }
 }
 void paint(const Eye& c,const Colorway& silk,const Frame& frame){
    if(!frame.boat)return;
    float night=frame.light.night;
    glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
    glBindVertexArray(vao);
    draw.start(c,0,c.depthStart());draw.i("grains",8);draw.f("night",night);draw.f("reach",length);
    draw.v3("robe",rgb(silk.main));draw.v3("edge",rgb(silk.edge));draw.v3("trim",rgb(silk.stone));draw.v3("shade",rgb(silk.deep));
    for(int i=0;i<2;i++){
       auto& s=arms[i];
       Pose p=timber(frame,i);
       V3 basis[]={p.r,p.f,p.u};
       glUniformMatrix3fv(draw.get("basis"),1,GL_FALSE,&basis[0].x);
       if(!s.on){
          Shader::set4(draw.get("origin"),p.pos,s.timberScale());draw.f("release",0.f);
          glDrawElements(GL_TRIANGLES,wood,GL_UNSIGNED_INT,(void*)(uintptr_t)(skin*sizeof(U32)));
          continue;
       }
       s.sleeve.send(draw);
       Shader::set4(draw.get("origin"),p.pos,s.scale);
       draw.f("release",1-ease(s.closed));
       glDrawElements(GL_TRIANGLES,size,GL_UNSIGNED_INT,nullptr);
    }
 }
};
} // namespace ru
