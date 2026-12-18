#pragma once
#include "base.hpp"
#include "park.hpp"
namespace ru {
constexpr int NX=5376,NY=3600,Ncell=NX*NY,MX=241,MY=373;
inline int cell(V2 p){
 int x=int(floorf((p.x+1380)*2)),y=int(floorf((610-p.y)*2));
 return x<0||x>=NX||y<0||y>=NY?-1:x+y*NX;
}
inline V2 centerOf(int c){return {(c%NX)*.5f-1379.75f,609.75f-(c/NX)*.5f};}
inline int mazeCell(V2 p){
 if(p.x<362||p.x>422||p.y<357||p.y>450)return -1;
 return int(roundf((p.y-357)*4))*MX+int(roundf((p.x-362)*4));
}
inline V2 mazePoint(int i){return {362+(i%MX)*.25f,357+(i/MX)*.25f};}
#include "clearance.hpp"
struct Roads{
 Clearance refined;
 // Each grid has exactly the original layout from the visitor's perspective.
 // Equal 4x4 or 8x8 tiles share storage on disk and in memory.
 template<int side,int lanes=1>struct PlaneData{
    const U32* refs=nullptr;
    const U8* pixels=nullptr;
    bool read(Reader& in){
       constexpr U32 count=Ncell/(side*side);
       U32 n=in.num();if(!n||n>count)return false;
       refs=in.take<U32>(count);pixels=in.take<U8>(n*side*side*lanes);
       if(!in.ok)return false;
       for(U32 k=0;k<count;k++)if(refs[k]>=n)return false;
       return true;
    }
    U8 operator[](int offset)const{
       U32 i=U32(offset)/lanes,x=i%NX,y=i/NX;
       U32 key=(y/side)*(NX/side)+x/side;
       U32 at=refs[key]*(side*side)+(y%side)*side+x%side;
       return pixels[at*lanes+(offset%lanes)];
    }
 };
 struct Column{U32 bits[4];};
 PlaneData<4,2> flooring;PlaneData<4> ground;PlaneData<8> islands,water,basin;
 Bytes blob{};
 const U8* walls=nullptr;
 const U32 *index=nullptr,*entries=nullptr;
 const Column* columns=nullptr;
 Array<int> path;
 ~Roads(){blob.close();}
 bool read(){
    blob=asset("paths.bin");Reader b(blob);
    if(b.num()!=0x54524531||b.num()!=Ncell)return false;
    U32 n=b.num();
    if(!n||n>Ncell||!flooring.read(b)||!ground.read(b)||!islands.read(b)||!water.read(b)||!basin.read(b))return false;
    U32 unique=b.num();if(!unique||unique>n)return false;
    index=b.take<U32>(Ncell/64+1);entries=b.take<U32>(n);columns=b.take<Column>(unique);walls=b.take<U8>(MX*MY);
    if(!b.ok||b.n||index[0]||index[Ncell/64]!=n)return false;
    for(int i=0;i<Ncell/64;i++)if(index[i]>index[i+1]||index[i+1]-index[i]>64)return false;
    for(U32 j=0;j<n;j++)if((entries[j]&0x3ffffffu)>=unique)return false;
    return refined.read()&&mazeMap();
 }
 const Column* column(int k)const{
    int i=index[k>>6],end=index[(k>>6)+1];U32 target=k&63u;
    while(i<end){
       int m=(i+end)>>1;
       U32 value=entries[m],at=value>>26;
       if(at<target)i=m+1;
       else if(at>target)end=m;
       else return &columns[value&0x3ffffffu];
    }
    return nullptr;
 }
 bool solid(int k,float low,float high)const{
    if(k<0||k>=Ncell)return true;
    if(low>=32||high<=0||low>high)return false;
    auto c=column(k);if(!c)return false;
    int l=hi(0,int(floorf(low*4))),h=lo(127,int(floorf(high*4)));
    for(int j=l>>5;j<=h>>5;j++){
       U32 mask=(0xffffffffu<<hi(0,l-32*j))&(0xffffffffu>>hi(0,31+32*j-h));
       if(c->bits[j]&mask)return true;
    }
    return false;
 }
 static float stair(V2 p){
    if(fabsf(p.x+708.21f)>1.068f||p.y< -597.52f||p.y> -596.65f)return 0;
    return p.y< -597.242f?2.151f:p.y< -596.964f?2.286f:2.421f;
 }
 static bool study(V2 p){return fabsf(p.x+733.83f)<5.35f&&fabsf(p.y+179.34f)<4.88f;}
 float paving(int i)const{
    auto c=refined.find(i);return c?c->paving()*.0625f:0;
 }
 float floorAt(int i,V2 p)const{
    // The upper promenade and the water below occupy the same XY cells.
    if(p.x>=-817.5f&&p.x<=-785.f&&fabsf(p.y+157.34f)<1.85f){
       float deck=paving(i);if(deck>0)return deck;
    }
    return flooring[2*i]*.0625f;
 }
 bool wall(V2 p,float low,float high,bool camera=false)const{
    float i=fabsf(p.x+708.21f),j=p.y+594.887f;
    if(camera&&i<1.23f&&j>-.92f&&j<.83f&&low>2.47f&&high<6){
       if(i<=.8f&&fabsf(j)<.51f&&low<3.022f)return true;
       if(i<=.81f&&i>.566f&&fabsf(j)<.5f&&low<3.39f)return true;
       return i<.76f&&j>.29f&&j<.52f&&low<3.79f;
    }
    if(p.x> -735.28f&&p.x< -732.39f&&p.y> -182.97f&&p.y< -180.07f&&low>5.72f&&high<8.34f){
       if(low<6.77f&&high>5.68f&&p.x> -734.25f&&p.x< -732.685f&&p.y> -181.89f&&p.y< -181.14f)return true;
       return low<6.15f&&high>5.68f&&(p-V2{-733.248f,-180.88f}).len()<.202f;
    }
    if(high<6.4f&&low>2.12f&&i<1.09f&&p.y< -596.65f&&p.y> -597.52f)return low<stair(p)-.012f;
    int k=cell(p);if(k<0)return true;
    bool broad=solid(k,low,high);
    if(!broad&&!flooring[2*k+1])return false;
    float h=floorAt(k,p);
    if(low>=h-.005f&&high<h+4){
       if(auto a=refined.find(k))return refined.occupied(*a,p,low-h,high-h);
    }
    return broad;
 }
 static float pond(V2 p){
    float h=poolLevel(p);if(h>0)return h;
    float x=p.x,y=p.y;
    if(x>920.58f&&x<1066.42f&&y>286.78f&&y<331.22f)return .867f;
    if(x<354||x>428)return 0;
    if(x>355.17f&&x<428.84f&&y>211.15f&&y<230.33f&&sq(x-392)+sq(y-230.82f)>sq(2.85f))return .856f;
    if(y>348.39f&&y<354.01f&&fabsf(x-392)>2.29f&&x>358.4f&&x<426)return .853f;
    if(y>358.87f&&y<449.38f&&fabsf(y-393)>1.91f&&fabsf(fabsf(x-392)-31.857f)<1.119f)return .847f;
    return 0;
 }
 float level(V2 p)const{
    if(fabsf(p.x-392)<2.17f&&p.y>346&&p.y<356.5f)return .801f+.627f*sinf(PI*sat((p.y-346.019f)/10.423f));
    float h=stair(p);if(h>0)return h;
    int i=cell(p);float w=pond(p);return i<0?0:w>0?w:floorAt(i,p);
 }
 bool barrier(V2 p)const{
    if(fabsf(p.x-392)<1.95f&&p.y>345.86f&&p.y<356.66f)return false;
    int i=cell(p);if(i<0)return true;
    if(!flooring[i*2+1])return false;
    if(auto c=refined.find(i)){
       if(c->soft())return false;
       return refined.occupied(*c,p,.25f,.92f);
    }
    return true;
 }
 bool wet(V2 p)const{
    int i=cell(p);return i>=0&&((!floorAt(i,p)&&!flooring[i*2+1])||pond(p)>0);
 }
 static V2 foot(int j){constexpr V2 feet[]={{0,0},{.292f,0},{-.292f,0},{0,.292f},{0,-.292f},{.206f,.206f},{.206f,-.206f},{-.206f,.206f},{-.206f,-.206f}};return feet[j];}
 float step(V2 p)const{
    float h=level(p);
    for(int j=1;j<9;j++)h=hi(h,level(p+foot(j)));
    return h;
 }
 float support(V2 p,float feet,float maxStep=.35f,const BodyShape* body=nullptr)const{
    if(feet>5.26f&&feet<6.12f&&study(p))return 5.68f;
    float top=stair(p);if(top&&feet<2.8f&&top<=feet+maxStep+.001f)return top;
    float z=step(p);
    // A column base just outside the shoulders is not a step. Consult
    // the actual footprint only if the wide search found an impossible rise.
    if(body&&z>feet+maxStep){
       z=level(p);
       for(int j=1;j<9;j++)z=hi(z,level(p+body->point(j)));
    }
    for(int j=lo(128,int(floorf((feet+maxStep)*4+.0004f)));j>0&&j*.25f>hi(z+.32f,feet-.51f);j--){
       if(wall(p,j*.25f-.13f,j*.25f-.12f))return j*.25f;
    }
    return z;
 }
 bool hallClear(V2 p)const{int i=mazeCell(p);return i>=0&&!walls[i];}
 bool fits(V2 p,float h,bool air=false,bool maze=false,const BodyShape* body=nullptr)const{
    if(p.x<=-1370||p.x>=1298||p.y<=-1180||p.y>=600||h<-.01f)return false;
    if(maze&&!hallClear(p))return false;
    if(h>32.2f)return true;
    for(int j=0;j<9;j++){
       V2 q=p+(body?body->point(j):foot(j));float z=level(q);
       // A barrier belongs to its own floor. The quay and posts below
       // the upstairs gallery cannot obstruct somebody on that gallery.
       bool upper=study(q)&&h>5.26f&&h<6.12f&&z<h-.49f;
       if(upper)z=5.68f;
       if(stair(q)&&stair(p))z=lo(z,h);
       if(h+.02f<z)return false;
       if(!upper&&h<z+.49f&&((!air&&wet(q))||(!maze&&barrier(q))))return false;
       if(wall(q,hi(h+(air?.105f:.386f),z+.387f),h+(body?body->height:1.977f)))return false;
    }
    return true;
 }
 bool walkLine(V2 a,V2 b,float& at,bool maze=false,float limitStep=.395f,const BodyShape* body=nullptr)const{
    int n=hi(1,(int)ceilf((b-a).len()/.125f));float z=at;
    for(int i=1;i<=n;i++){
       V2 p=a+(b-a)*(float(i)/n);
       float h=support(p,z,limitStep,body);
       if(fabsf(h-z)>limitStep||!fits(p,h,false,maze,body)){
          if(!body||!body->sideways)return false;
          // A low trim can appear to be an extra tread and lift the head
          // into a lintel. Retest on the measured floor within the stride.
          float base=level(p);
          for(int j=1;j<9;j++)base=hi(base,level(p+body->point(j)));
          if(base>=h||h-base>limitStep||fabsf(base-z)>limitStep||!fits(p,base,false,maze,body))return false;
          h=base;
       }
       z=h;
    }
    at=z;return true;
 }
 // South pier. The full-size moored boat extends 2.65 m either side of
 // the mooring centre. The playable skiff must still be able to turn here.
 static float berthSpace(V2 p){
    constexpr auto berth=[](){
       for(auto& a:cast)if(a.kind==3)return V2{a.center.x,a.center.y};
       return V2{};
    }();
    float x=hi(0.f,fabsf(p.x-berth.x)-2.02f),y=p.y-berth.y;
    if(x>9.f||fabsf(y)>9.f)return 9.f;
    return sqrtf(x*x+y*y)-2.56f;
 }
 bool hullClear(V2 p,float heading)const{
    int k=cell(p);
    if(k<0||water[k]<156||berthSpace(p)<.027f)return false;
    if(water[k]>=175)return true;
    // Half-metre navigation samples are at the centre. At a corner the
    // bow can enter the next cell before the centre crosses the boundary.
    V2 f=bearing(heading),side{f.y,-f.x};
    constexpr float width[]={.733f,.718f,.665f,.596f,.465f,.315f};
    for(int t=-5;t<=5;t++){
       auto a=p+f*(t*.316f);
       for(int j=-1;j<=1;j++){
          V2 v=a+side*(width[abs(t)]*j);
          int i=cell(v);
          if(i<0||!water[i]||wall(v,.13f,.82f))return false;
       }
    }
    return true;
 }
 bool usable(int i,bool ship,int width=156)const{
    if(i<0||i>=Ncell)return false;
    V2 c=centerOf(i);
    if(c.x>371&&c.x<776&&c.y>231&&c.y<337&&
       (poolLevel(c)||poolLevel(c+V2{.365f,0})||poolLevel(c-V2{.365f,0})||
        poolLevel(c+V2{0,.365f})||poolLevel(c-V2{0,.365f})))return false;
    return ship?(basin[i]&&water[i]>=width&&berthSpace(c)>.085f):(islands[i]&&ground[i]>0&&ground[i]<128);
 }
 int band(int i,bool ship)const{return i<0||i>=Ncell?0:(ship?basin:islands)[i];}
 int snap(V2 p,bool ship,float meters=8,int area=0,bool goodStep=false)const{
    int k=cell(p);if(k<0)return -1;
    float best=sq(meters)+1e-6f;int out=-1;
    auto test=[&](int dx,int dy){
       int x=k%NX+dx,i=k+dy*NX+dx;
       if(x<0||x>=NX||!usable(i,ship)||(area&&band(i,ship)!=area))return;
       V2 q=centerOf(i);float d=(q-p).mag2();
       if(d>=best)return;
       if(goodStep&&!ship&&!fits(q,step(q)))return;
       best=d;out=i;
    };
    test(0,0);
    for(int r=1;r<=int(ceilf(meters*2))+1&&sq(r*.5f-.26f)<=best;r++){
       for(int a=-r;a<=r;a++){test(a,r);test(a,-r);}
       for(int a=1-r;a<r;a++){test(r,a);test(-r,a);}
    }
    return out;
 }
 // Supercover traversal checks both adjoining cells at every diagonal vertex.
 #include "landing.hpp"
 bool lane(V2 a,V2 b,bool ship,int width=156)const{
    int k=cell(a),end=cell(b);
    if(!usable(k,ship,width)||!usable(end,ship,width))return false;
    int x=k%NX,y=k/NX,u=end%NX,v=end/NX;
    double dx=(double(b.x)-a.x)*2,dy=(double(a.y)-b.y)*2;
    int sx=dx>0?1:dx<0?-1:0,sy=dy>0?1:dy<0?-1:0;
    double ix=sx?1/fabs(dx):1e12,iy=sy?1/fabs(dy):1e12;
    double X=(double(a.x)+1380)*2,Y=(610-double(a.y))*2;
    double tx=sx>0?(x+1-X)*ix:sx?(X-x)*ix:1e12,ty=sy>0?(y+1-Y)*iy:sy?(Y-y)*iy:1e12;
    if((!sx&&x!=u)||(!sy&&y!=v))return false;
    while(x!=u||y!=v){
       int last=k;
       if(x!=u&&y!=v&&fabs(tx-ty)<1e-7){
          if(!usable(k+sx,ship,width)||!usable(k+sy*NX,ship,width))return false;
          x+=sx;y+=sy;tx+=ix;ty+=iy;
       }else if((x!=u&&tx<ty)||y==v){x+=sx;tx+=ix;}
       else {y+=sy;ty+=iy;}
       k=x+y*NX;
       if(!usable(k,ship,width)||(!ship&&abs(int(ground[k])-ground[last])>7))return false;
    }
    return true;
 }
 bool clearBank(V2 berth,V2 q)const{
    int n=int(ceilf((q-berth).len()*5));
    for(int k=1;k<n;k++){
       V2 p=berth+(q-berth)*(float(k)/n);float z=level(p);
       if(z>1.72f||solid(cell(p),hi(1.32f,z+.48f),1.84f))return false;
    }
    return true;
 }
 bool shore(V2 from,V2& dry,V2& berth)const{
    int area=band(cell(from),true);if(!area)return false;
    float best=1e8f;
    for(float r=1;r<=224&&r<best+2;r+=r<12?.46f:r<42?.9f:2.f){
       int n=lo(330,int(ceilf(2*PI*r/.7f)));
       for(int j=0;j<n;j++){
          int i=cell(from+bearing(j*360.f/n)*r);
          if(!usable(i,false)||water[i]||ground[i]>25||islands[i]==255)continue;
          V2 q=centerOf(i);float z=step(q);
          if(z>1.61f||!fits(q,z))continue;
          int k=snap(q,true,7,area);if(k<0)continue;
          V2 b=centerOf(k);if(!lane(from,b,true)||!clearBank(b,q))continue;
          float s=(q-from).len()+fabsf(z-.68f)*.95f+.21f*(b-q).len();
          if(s<best){best=s;dry=q;berth=b;}
       }
    }
    return best<1e7f;
 }
 bool mazeMap(){
    const int nc=MX*MY;
    Array<U8> freeCell,queued,spare;Array<int> costs,queue;
    if(!path.set(nc)||!freeCell.set(nc)||!queued.set(nc)||!costs.set(nc)||!spare.set(nc))return false;
    memset(queued.p,0,nc);memset(spare.p,0,nc);
    auto can=[&](V2 p){float h=step(p);return h>.48f&&h<1.02f&&!wet(p)&&fits(p,h,false,true);};
    for(int i=0;i<nc;i++){
       path[i]=-1;costs[i]=100000000;
       V2 p=mazePoint(i);freeCell[i]=!walls[i]&&can(p);
       if(!freeCell[i])continue;
       float d=(p-V2{392,393}).len();
       if(d>5.78f&&d<6.68f){path[i]=i;costs[i]=0;queue.add(i);queued[i]=1;}
    }
    for(int i=0;i<nc;i++)if(freeCell[i]){
       for(int j=1;j<=5;j++){
          if(i<j*MX||i+j*MX>=nc||!freeCell[i+j]||!freeCell[i-j]||!freeCell[i+j*MX]||!freeCell[i-j*MX])break;
          spare[i]=j;
       }
    }
    constexpr int sides[]={1,-1,MX,-MX},fees[]={35,17,7,3,1,0};
    for(int j=0;j<queue.n;j++){
       int i=queue[j];queued[i]=0;
       for(int dir:sides){
          int k=i+dir;if(k<0||k>=nc||!freeCell[k])continue;
          int c=costs[i]+10+fees[spare[k]];if(c>=costs[k])continue;
          if((!spare[k]||!spare[i])&&!can((mazePoint(i)+mazePoint(k))*.5f))continue;
          costs[k]=c;path[k]=i;if(!queued[k]){queued[k]=1;queue.add(k);}
       }
    }
    return path[mazeCell({392,447.5f})]>=0&&path[mazeCell({392,361.1f})]>=0;
 }
};
} // namespace ru
