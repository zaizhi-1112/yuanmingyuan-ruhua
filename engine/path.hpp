#pragma once
#include "roadtrip.hpp"
namespace ru {
// Sparse blocks avoid allocating a second copy of the whole 19-million-cell chart.
// The search runs off the render thread, so looking around always remains available.
struct Pathfinder {
 struct State {int cost;U8 from,closed;};
 struct Chunk{State a[1024];};
 struct Task{int i;float f;};
 Array<Task> todo;Chunk** chunks=nullptr;
 static constexpr int PageCount=(NX/32)*((NY+31)/32);
 int touched=0;
 State* get(int k){
    int x=k%NX,y=k/NX,id=(x>>5)+(y>>5)*(NX>>5);
    auto& entry=chunks[id];
    if(!entry){
       if(touched>=12320)return nullptr;
       entry=(Chunk*)calloc(1,sizeof(Chunk));touched++;
    }
    return entry?entry->a+(x&31)+(y&31)*32:nullptr;
 }
 ~Pathfinder(){if(chunks){for(int i=0;i<PageCount;i++)free(chunks[i]);free(chunks);}}
 bool insert(Task task){
    if(!todo.allocate())return false;
    int i=todo.n-1;
    while(i){int up=(i-1)/2;if(todo[up].f<=task.f)break;todo[i]=todo[up];i=up;}
    todo[i]=task;return true;
 }
 int pop(){
    int id=todo[0].i;auto last=todo[--todo.n];int i=0;
    while(2*i+1<todo.n){
       int a=2*i+1,b=a+1,next=b<todo.n&&todo[b].f<todo[a].f?b:a;
       if(last.f<=todo[next].f)break;
       todo[i]=todo[next];i=next;
    }
    todo[i]=last;return id;
 }
 bool solve(const Roads& r,V2 a,V2 b,bool ship,Array<V2>& output,int* cancel=nullptr){
    int first=cell(a),last=cell(b);
    if(!r.usable(first,ship)||!r.usable(last,ship)||r.band(first,ship)!=r.band(last,ship))return false;
    output.clear();
    int wide=ship?lo(179,lo((int)r.water[first],(int)r.water[last])):156;
    if(r.lane(a,b,ship,wide))return output.add(a)&&output.add(b);
    if(chunks)return false;
    chunks=(Chunk**)calloc(PageCount,sizeof(Chunk*));if(!chunks||!get(first))return false;
    get(first)->cost=1;if(!insert({first,0}))return false;
    constexpr int delta[]={1,-1,NX,-NX,NX+1,NX-1,1-NX,-NX-1};
    int checked=0;
    while(todo.n){
       int k=pop();State* cur=get(k);if(!cur)return false;
       if(cur->closed)continue;
       cur->closed=1;
       if((++checked&1023)==0&&cancel&&__atomic_load_n(cancel,__ATOMIC_RELAXED))return false;
       if(k==last)break;
       for(int j=0;j<8;j++){
          int i=k+delta[j];
          if(!r.usable(i,ship)||abs(i%NX-k%NX)>1)continue;
          if(j>=4&&(!r.usable(k+(i>k?NX:-NX),ship)||!r.usable(k+(i%NX-k%NX),ship)))continue;
          if(!ship&&abs((int)r.ground[i]-r.ground[k])>7)continue;
          State* q=get(i);if(!q)return false;if(q->closed)continue;
          int penalty=ship?hi(0,178-int(r.water[i]))/2:0;
          int reward=cur->cost+(j<4?10:14)+penalty;
          if(q->cost&&q->cost<=reward)continue;
          q->cost=reward;q->from=(U8)j;
          int dx=abs(last%NX-i%NX),dy=abs(last/NX-i/NX);
          float h=1.18f*(hi(dx,dy)*10+lo(dx,dy)*4);
          if(!insert({i,reward+h}))return false;
       }
    }
    if(!get(last)||!get(last)->closed)return false;
    Array<V2> reversed;
    if(!reversed.add(b))return false;
    for(int i=last;i!=first;){
       State* p=get(i);if(!p||p->from>=8)return false;
       i-=delta[p->from];if(!reversed.add(i==first?a:centerOf(i)))return false;
    }
    if(!output.add(a))return false;
    int start=reversed.n-1;
    while(start>0){
       int end=start-1;
       for(int j=2;j<=start&&j<=480;j++){
          int next=start-j;
          int m=ship?lo(176,lo((int)r.water[cell(reversed[start])],(int)r.water[cell(reversed[next])])):156;
          if(!r.lane(reversed[start],reversed[next],ship,m))break;
          end=next;
       }
       if(!r.lane(reversed[start],reversed[end],ship)){
          // Preserve exact endpoints; a short segment to the centre of the current cell
          // is needed at an irregular start or end of a diagonal watercourse.
          V2 p=centerOf(cell(reversed[start])),q=centerOf(cell(reversed[end]));
          if(!r.lane(reversed[start],p,ship)||!r.lane(p,q,ship)||!r.lane(q,reversed[end],ship))return false;
          if(!output.add(p)||!output.add(q))return false;
       }
       if(!output.add(reversed[end]))return false;
       start=end;
    }
    return true;
 }
};
struct Route {
 struct Point{V2 pos;float s;};
 Array<Point> line;
 V2 stops[16]{};int offsets[16]{},n=0;
 bool ship=true;
 void clear(bool water){line.clear();n=0;ship=water;}
 float length()const{return line.n?line[line.n-1].s:0;}
 V2 first()const{return line.n?line[0].pos:V2{};}
 V2 last()const{return line.n?line[line.n-1].pos:V2{};}
 bool push(V2 p){
    float l=line.n?(last()-p).len():0;if(line.n&&l<.00005f)return true;
    Point a={p,length()+l};return line.add(a);
 }
 bool stop(){if(!line.n||n>=16)return false;offsets[n]=line.n-1;stops[n++]=last();return true;}
 void undo(){if(n>0)n--;line.n=n?offsets[n-1]+1:0;}
 bool copy(const Route& r,bool back=false){
    if(&r==this)return false;
    clear(r.ship);
    if(!line.reserve(r.line.n))return false;
    for(int j=0;j<r.line.n;j++)push(r.line[back?r.line.n-1-j:j].pos);
    n=r.n;
    for(int j=0;j<n;j++){
       int i=back?n-1-j:j;
       stops[j]=r.stops[i];offsets[j]=back?r.line.n-1-r.offsets[i]:r.offsets[i];
    }
    return true;
 }
 void original(int id){
    clear(true);const Ride& ride=rides[id];
    for(int i=0;i<ride.n;i++){push(originalRides[ride.first+i]);if(i==0||i==ride.n-1)stop();}
 }
 V2 position(float s)const{
    if(!line.n||s<=0)return first();
    if(s>=length())return last();
    int a=0,b=line.n-1;
    while(b-a>1){int i=(a+b)>>1;if(line[i].s<=s)a=i;else b=i;}
    return line[a].pos+(line[b].pos-line[a].pos)*sat((s-line[a].s)/(line[b].s-line[a].s));
 }
 float yaw(float s)const{return (position(s+1.94f)-position(s-1.47f)).yaw();}
 bool safe(const Roads& r)const{
    for(int i=1;i<line.n;i++)if(!r.lane(line[i-1].pos,line[i].pos,ship))return false;
    return true;
 }
};
struct Planner {
 const Roads* roads=nullptr;Route answer;RideSearch vehicle;
 V2 points[16]{};int size=0;
 pthread_t worker{};int canceled=0,state=0;
 bool alive=false;
 int status()const{return __atomic_load_n(&state,__ATOMIC_ACQUIRE);}
 void stop(){
    if(alive){
       __atomic_store_n(&canceled,1,__ATOMIC_RELEASE);
       pthread_join(worker,nullptr);alive=false;
    }
    state=0;
 }
 ~Planner(){stop();}
 static void* work(void* ptr){
    auto& p=*(Planner*)ptr;
    bool ok=p.answer.push(p.points[0])&&p.answer.stop();
    for(int j=1;j<p.size&&ok;j++){
       Pathfinder path;Array<V2> points;
       if(p.vehicle.attached()){
          ok=p.vehicle.search(path,*p.roads,p.points[j-1],p.points[j],points,&p.canceled);
          if(ok&&points.n>1)p.vehicle.startAngle=(points[points.n-1]-points[points.n-2]).yaw();
       }else ok=path.solve(*p.roads,p.points[j-1],p.points[j],p.answer.ship,points,&p.canceled);
       if(ok){for(V2 v:points)if(!p.answer.push(v)){ok=false;break;}if(ok)ok=p.answer.stop();}
    }
    __atomic_store_n(&p.state,ok?2:-1,__ATOMIC_RELEASE);return nullptr;
 }
 bool start(const Roads* nav,bool ship,const V2* nodes,int n,RideSearch ride={}){
    if(n<2||n>count(points))return false;
    stop();
    roads=nav;vehicle=ride;canceled=0;state=1;answer.clear(ship);size=n;
    memcpy(points,nodes,n*sizeof(V2));
    alive=pthread_create(&worker,nullptr,work,this)==0;
    if(!alive)state=-1;
    return alive;
 }
};
} // namespace ru
