#pragma once
#include "paper.hpp"
namespace ru {
constexpr char brushVS[]=R"GLSL(
layout(location=0)in vec3 vertex;layout(location=1)in vec4 rgba;
out vec4 paint;
void main(){gl_Position=vp(vertex);paint=rgba;}
)GLSL";
constexpr char brushFS[]=R"GLSL(
in vec4 paint;out vec4 color;
void main(){color=paint;}
)GLSL";
struct Brush{
 struct Dot{V3 p;U32 rgba;};
 GLuint vao=0,vbo=0;Shader stroke;
 Array<Dot> points;
 int lastGround=0,lastHand=0;
 bool ready(){
    if(!stroke.make(brushVS,brushFS,space3))return false;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);
    glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Dot),nullptr);
    glVertexAttribPointer(1,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(Dot),(void*)12);
    return validGL("水纹")&&points.reserve(18500);
 }
 void clear(){points.clear();lastGround=lastHand=0;}
 void tri(V3 a,V3 b,V3 c,U32 col,float opacity=1){
    auto d=points.allocate(3);if(!d)return;
    U32 color=colorBytes(col,opacity);
    d[0]={a,color};d[1]={b,color};d[2]={c,color};
 }
 void quad(V3 a,V3 b,V3 c,V3 d,U32 col,float opacity=1){
    tri(a,b,c,col,opacity);tri(a,c,d,col,opacity);
 }
 void crystal(V3 p,V3 r,V3 f,V3 u,U32 c,float alpha=1){
    V3 q[]={p+r,p+f,p-r,p-f};for(int i=0;i<4;i++){
       tri(q[i],q[(i+1)&3],p+u,c,alpha);
       tri(q[i],q[(i+1)&3],p-u,c,alpha);
    }
 }
 void bead(V3 p,float size,U32 c,float alpha=1){crystal(p,east*size,north*size,up*size,c,alpha);}
 void hoop(V3 p,V3 x,V3 y,float radius,float width,U32 c,float alpha=1,int steps=42,float part=1){
    V3 a=x;
    for(int j=1;j<=steps;j++){
       float t=j*part*2*PI/steps;V3 b=x*cosf(t)+y*sinf(t);
       quad(p+a*radius,p+b*radius,p+b*(radius+width),p+a*(radius+width),c,alpha);a=b;
    }
 }
 void rod(V3 a,V3 b,float start,float end,U32 light,U32 dark,float alpha=1){
    auto dir=(b-a).unit(),axis=dir.cross(fabsf(dir.z)>.91f?east:up).unit(),alt=dir.cross(axis);
    V3 q=axis;int n=start<.005f?5:10;
    for(int j=1;j<=n;j++){
       auto normal=axis*cosf(j*2*PI/n)+alt*sinf(j*2*PI/n);
       quad(a+q*start,b+q*end,b+normal*end,a+normal*start,normal.z>.4f||normal.x>.57f?light:dark,alpha);
       if(start>.006f){tri(a+q*start,a+normal*start,a,light,alpha);tri(b+q*end,b+normal*end,b,light,alpha);}
       q=normal;
    }
 }
 void guide(const Travel& v){
    if(!v.challenge()||!v.light||v.won)return;
    int k=mazeCell(v.body.xy());
    for(int j=0;j<75&&k>=0;j++){
       if(j>1&&j%3==0){
          auto p=mazePoint(k);
          float r=.041f+.022f*(.5f+.5f*sinf(v.time*3.6f-j*.37f));
          V3 x=addZ(p,v.roads.level(p)+.069f);
          bead(x,r,0xffcf55);
          hoop(x-up*.055f,east,north,r,.018f,0xffde93,.84f,15);
       }
       if(v.roads.path[k]==k)break;
       k=v.roads.path[k];
    }
 }
 void ray(const Pose& aim,float d,U32 core,bool clicked){
    d=limit(d,.061f,32.f);float w=limit(d*.00235f,.003f,.039f);
    rod(aim.along(.032f),aim.along(d),.0024f,w*.46f,core,core,clicked?.87f:.47f);
    V3 end=aim.along(d-.007f);
    bead(end,w*(clicked?2.26f:1.7f),0xffffff);
    hoop(end,aim.r,aim.u,w*3.5f,w*1.48f,core,.98f,26);
 }
 void seal(){
    if(!points.n)return;
    glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,points.n*sizeof(Dot),points.p,GL_STREAM_DRAW);
 }
 void pass(const Eye& eye,int start,int end,bool ground=false,bool solid=false){
    if(end<=start)return;
    if(solid){glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glClear(GL_DEPTH_BUFFER_BIT);}
    else if(ground)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(solid?GL_TRUE:GL_FALSE);
    stroke.start(eye,0,ground?eye.depthStart():.025f);glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES,start,end-start);glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
 }
 void drop(){
    stroke.drop();glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&vbo);
 }
};
struct Ripples{
 struct Hit{V3 p;float time;bool fish;};
 Hit taps[10]{};int n=0;
 void pluck(V3 point,float now,bool carp){
    for(int i=0;i<n;i++)if(carp&&taps[i].fish&&(taps[i].p-point).len()<.8f)taps[i].fish=false;
    if(n==count(taps)){memmove(taps,taps+1,(n-1)*sizeof(Hit));n--;}
    taps[n++]={point,now,carp};
 }
 static void koi(Brush& b,V3 p,float angle,float t,float size,int i,float alpha){
    auto f=addZ(bearing(angle),0),r=f.cross(up);
    auto pose=[&](float u,float x,float z){
       float flick=.057f*u*u*sinf(t*8.55f-5.3f*u);
       return p+f*((.41f-u)*size*.457f)+r*((x+flick)*size)+up*(z*size);
    };
    static constexpr float girth[]={.018f,.045f,.064f,.071f,.072f,.064f,.046f,.029f,.018f,.011f};
    V3 prev[8]{},next[8]{};
    for(int j=0;j<count(girth);j++){
       float w=girth[j];
       for(int k=0;k<8;k++){
          float a=PI*k*.25f;
          next[k]=pose(j/12.f,w*sinf(a),w*.64f*cosf(a));
       }
       if(j)for(int k=0;k<8;k++){
          bool mark=(j==2&&i!=1)||(j==3&&k>3)||(j>=5&&j<=7&&k<4)||(j==7&&k>6);
          U32 pigment=mark?(i==0?0xffdec4:0xf14c1c):i==0?0xee3e21:i==1?0xffb144:0xfff1c6;
          int m=(k+1)&7;
          b.quad(prev[k],prev[m],next[m],next[k],pigment,alpha);
       }
       memcpy(prev,next,sizeof(prev));
    }
    for(int s=-1;s<=1;s+=2){
       auto tail=pose(1,.069f*s,.008f);
       b.tri(pose(.71f,.011f*s,.003f),tail,pose(.91f,0,.006f),0xffc989,alpha);
       b.tri(pose(.32f,.048f*s,.021f),pose(.55f,.099f*s,.018f),pose(.48f,.043f*s,.022f),0xffb07b,alpha);
       b.bead(pose(.13f,.037f*s,.035f),.008f*size,0x371d14,alpha);
    }
 }
 void paint(Brush& brush,Frame& frame,const Roads& roads){
    int used=0;
    for(int i=n-1;i>=0;i--){
       auto h=taps[i];float age=frame.time-h.time;
       if(age<0||age>=8.7f)continue;
       if(h.p.z<.14f)frame.ripple(h.p.xy(),age,1);
       if(age<1.83f){
          float wave=age*.47f;
          brush.hoop(h.p+up*.018f,east,north,.045f+wave,.016f,0xfff5d2,.7f*sat(1.2f-age*.69f),43);
          brush.hoop(h.p+up*.018f,east,north,.061f+wave*.58f,.009f,0xb6ffee,.86f*sat(1-age),31);
       }
       if(!h.fish||used++>=3)continue;
       for(int j=0;j<3;j++){
          float u=age-.33f*j;if(u<0)continue;
          float a=h.time+2.125f*j+u*(.69f+.14f*sinf(.86f*u+j));
          float radius=.376f+.067f*j+hi(0.f,2.42f-u)*.55f+hi(0.f,u-5.28f)*.66f;
          V3 s=h.p+V3{cosf(a)*radius,sinf(a)*radius,.004f+sinf(age*5+j)*.009f};
          if(!roads.wet(s.xy()))continue;
          float turn=u<2.4f?.94f:u<5.27f?.015f:-.78f;
          koi(brush,s,(-a-turn)*R2D,u,.86f+.18f*cosf(j*4.39f),j,sat(lo(1.65f*u,8.6f-age))*.89f);
       }
    }
 }
};
} // namespace ru
