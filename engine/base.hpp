#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <limits.h>
#include <zlib.h>
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif
namespace ru {
using U8=uint8_t;using U16=uint16_t;using U32=uint32_t;using I16=int16_t;
constexpr float PI=3.1415926535898f,D2R=PI/180.f,R2D=180.f/PI,HGT=1.64f;
template<class T,size_t N> constexpr int count(const T(&)[N]){return int(N);}
template<class T> constexpr T lo(T a,T b){return a<b?a:b;}
template<class T> constexpr T hi(T a,T b){return a>b?a:b;}
template<class T> constexpr T limit(T v,T a,T b){return v<a?a:v>b?b:v;}
static inline float sat(float x){return limit(x,0.f,1.f);}
static inline float ease(float x){x=sat(x);return x*x*(3-2*x);}
static inline float sq(float a){return a*a;}
static inline float mix(float a,float b,float t){return a+(b-a)*t;}
static inline float deg(float x){return x-360.f*floorf(x/360.f);}
static inline float turn(float a,float b){return deg(a-b+180.f)-180.f;}
static inline int wrap(int x,int n){return n>0?(x%n+n)%n:0;}
static inline float smooth(float a,float b,float dt,float k){return mix(a,b,1-expf(-hi(dt,0.f)*k));}
static inline double seconds(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static inline bool same(const char*a,const char*b){return a&&b&&!strcmp(a,b);}
struct V2 {
 float x,y;
 V2 operator+(V2 b)const{return {x+b.x,y+b.y};}
 V2 operator-(V2 b)const{return {x-b.x,y-b.y};}
 V2 operator*(float f)const{return {x*f,y*f};}
 float mag2()const{return x*x+y*y;}
 float len()const{return sqrtf(mag2());}
 V2 unit()const{return *this*(1.f/hi(len(),.00001f));}
 float yaw()const{return atan2f(x,y)*R2D;}
 V2 rot(float a)const{a*=D2R;return {cosf(a)*x+sinf(a)*y,-sinf(a)*x+cosf(a)*y};}
};
struct V3 {
 float x,y,z;
 V3 operator+(V3 b)const{return {x+b.x,y+b.y,z+b.z};}
 V3 operator-(V3 b)const{return {x-b.x,y-b.y,z-b.z};}
 V3 operator*(float f)const{return {x*f,y*f,z*f};}
 V3 operator-()const{return {-x,-y,-z};}
 V3& operator+=(V3 b){*this=*this+b;return *this;}
 float dot(V3 b)const{return x*b.x+y*b.y+z*b.z;}
 V3 cross(V3 b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
 float mag2()const{return dot(*this);}
 float len()const{return sqrtf(mag2());}
 V3 unit()const{return *this*(1.f/hi(len(),.000001f));}
 V2 xy()const{return {x,y};}
 V3 rot(float a)const{V2 b=xy().rot(a);return {b.x,b.y,z};}
 float yaw()const{return xy().yaw();}
 float pitch()const{return R2D*atan2f(z,xy().len());}
};
constexpr V3 east{1,0,0},north{0,1,0},up{0,0,1};
static inline V3 addZ(V2 a,float z){return {a.x,a.y,z};}
static inline V2 bearing(float yaw){return V2{0,1}.rot(yaw);}
static inline V3 gaze(float a,float p){return addZ(bearing(a)*cosf(p*D2R),sinf(p*D2R));}
static inline V3 rgb(U32 col){return {int((col>>16)&255)/255.f,int((col>>8)&255)/255.f,int(col&255)/255.f};}
struct Pose {
 V3 pos,r,f,u;
 static Pose at(V3 p,float a,float angle){V3 r=east.rot(a),f=gaze(a,angle);return {p,r,f,r.cross(f)};}
 V3 point(float x,float y,float z)const{return pos+r*x+f*y+u*z;}
 V3 vector(V3 s)const{return r*s.x+f*s.y+u*s.z;}
 V3 local(V3 v)const{return {r.dot(v),f.dot(v),u.dot(v)};}
 V3 along(float d)const{return pos+f*d;}
 Pose rotate(float a)const{return {pos.rot(a),r.rot(a),f.rot(a),u.rot(a)};}
};
struct Eye:Pose {
 float xx,yy,ox,oy;
 float nearClip=.055f;
 float depthStart()const{return pos.z>46.f?hi(nearClip,limit((pos.z-39)*.17f,.075f,52.f)):nearClip;}
 static Eye look(V3 loc,float yaw,float pitch,float x=1,float y=1){return {Pose::at(loc,yaw,pitch),x,y,0,0};}
};
struct Rect {float x,y,w,h;
 bool hit(float u,float v)const{return u>=x&&u<x+w&&v>=y&&v<y+h;}
};
struct Plane:Pose {
 float w,h;
 V3 uv(float s,float t)const{return pos+r*((s-.5f)*w)+u*((.5f-t)*h);}
 bool aim(const Pose& ray,V2& st,float& d,bool infinite=false)const{
    float depth=ray.f.dot(f);if(depth<.035f)return false;
    d=(pos-ray.pos).dot(f)/depth;if(d<.025f)return false;
    V3 edge=ray.along(d)-pos;st={edge.dot(r)/w+.5f,.5f-edge.dot(u)/h};
    return infinite||(st.x>=0&&st.x<=1&&st.y>=0&&st.y<=1);
 }
};
static inline Plane ahead(const Pose& head,float distance,float slope,float w,float h,float side=0){
 auto a=Pose::at(head.pos,head.f.yaw(),slope);
 a.pos=a.along(distance)+a.r*side;return {a,w,h};
}
static inline float sphereHit(Pose ray,V3 center,float radius){
 V3 d=center-ray.pos;float f=d.dot(ray.f),a=radius*radius-d.mag2()+f*f;
 return f>0&&a>0?hi(.04f,f-sqrtf(a)):1e6f;
}
struct Bytes {
 const U8* data=nullptr;size_t length=0;void* token=nullptr;
 void close();
};
Bytes asset(const char* path);
void logMessage(const char* fmt,...);
struct Reader {
 const U8* p;size_t n;bool ok=true;
 explicit Reader(const Bytes& b):p(b.data),n(b.length){}
 template<class T>const T* take(size_t count=1){
    if(!ok||count>n/sizeof(T)){ok=false;return nullptr;}
    size_t s=(sizeof(T)*count+3)&~size_t(3);if(s>n){ok=false;return nullptr;}
    auto a=(const T*)p;p+=s;n-=s;return a;
 }
 U32 num(){const auto q=take<U32>();return q?*q:0;}
 float scalar(){const auto q=take<float>();return q?*q:0.f;}
};
template<class T> struct Array {
 T* p=nullptr;int n=0,cap=0;
 Array()=default;Array(const Array&)=delete;Array& operator=(const Array&)=delete;
 ~Array(){free(p);}
 bool reserve(int c){
    if(c<=cap)return true;
    const int k=hi(16,hi(c,cap*2));void* a=realloc(p,sizeof(T)*k);if(!a)return false;
    p=(T*)a;cap=k;return true;
 }
 bool set(int count){if(!reserve(count))return false;n=count;return true;}
 T* allocate(int m=1){if(!reserve(n+m))return nullptr;n+=m;return p+n-m;}
 void clear(){n=0;}
 bool add(const T& item){auto a=allocate();if(!a)return false;*a=item;return true;}
 T& operator[](int i){return p[i];}const T& operator[](int i)const{return p[i];}
 T* begin(){return p;}T* end(){return p?p+n:nullptr;}
 const T* begin()const{return p;}const T* end()const{return p?p+n:nullptr;}
};
struct Visit{V3 p;float yaw,pitch;int air;};
struct Spot{const char *key,*name,*region,*heading,*story,*hint;V2 center;Visit at;int number,type,ring,image;};
struct Art{const char* key,*name;int id;Visit at;};
struct Vista{const char* key,*name,*hint;int id,first,np;Visit at;};
struct Pin{const char* name;float yaw,pitch;int action,arg;};
struct Chapter{int time;const char* name;int id;};
struct Walk{const char* name;int n,stops[13];};
struct Cue{const char* id;int pos,n;};
struct Pier{int site,area;V2 wet,dry;};
struct Ride{const char* title;int site,first,n;};
struct Colorway{const char* name,*embroider;U32 main,deep,edge,stone;};
struct Garment{int part,parent;V3 pivot;};
struct Actor{const char* name;int take,kind;V3 center;V2 back,rad;float spin,phase,speed,period,angle,circuit;int loop,spiral,lift,land;};
#include "places.hpp"
static inline int where(const char* k){for(int j=0;j<count(places);j++)if(same(places[j].key,k))return j;return -1;}
static inline int nearest(V2 p){float d=1e10f;int id=0;for(int j=0;j<count(places);j++){float q=(places[j].center-p).mag2();if(q<d){d=q;id=j;}}return id;}
static_assert(count(places)==72&&count(art)==105&&count(panoramas)==11&&count(cast)==43&&count(hotspots)==35);
} // namespace ru
