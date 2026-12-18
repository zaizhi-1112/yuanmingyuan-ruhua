#pragma once
#include "bridle.hpp"
namespace ru {
// A consecutive run of places where a full turn is possible. A gate is a
// straight approach, a shared edge with another row, or an explicit bend
// from the published road data. Only the requested pages are read on Android.
struct RoadIndex{
 struct Row{int start,edge;U16 width,zone;};
 struct Gate{int code;U16 x,y;};
 struct Network{
    const Row* rows=nullptr;const Gate* edges=nullptr;int size=0,links=0;
    int find(int k)const{
       if(k<0||k>=Ncell||!rows||k<rows[0].start)return -1;
       int a=0,b=size;
       while(b-a>1){int i=(a+b)/2;if(rows[i].start<=k)a=i;else b=i;}
       return k<=rows[a].start+rows[a].width?a:-1;
    }
    int zone(int k)const{int id=find(k);return id>=0?rows[id].zone:-1;}
 };
 Bytes file{};Network maps[3]{};
 ~RoadIndex(){file.close();}
 bool ensure(){
    if(maps[0].rows)return true;
    file.close();file=asset("gates.bin");Reader src(file);
    if(src.num()!=0x47524432||src.num()!=Ncell)return false;
    Network temp[3]{};
    for(auto& m:temp){
       m.size=int(src.num());m.links=int(src.num());
       if(m.size<1||m.size>=1048576||m.links<=0||m.links>=8000000)return false;
       m.rows=src.take<Row>(m.size+1);m.edges=src.take<Gate>(m.links);
       if(!m.rows||!m.edges||!src.ok||m.rows[m.size].edge!=m.links||m.rows[m.size].start!=Ncell)return false;
    }
    if(src.n)return false;
    memcpy(maps,temp,sizeof(maps));return true;
 }
 const Network& get(int type)const{return maps[Surface::style(type)];}
 int snap(const Roads& r,const Surface& s,int type,V2 point,float radius,int zone=-1)const{
    if(type<0||type>4||!s.table)return -1;
    auto& map=get(type);int k=cell(point);if(!map.rows||k<0)return -1;
    int last=int(ceilf(radius*2)),found=-1;float best=radius*radius;
    // Expand in rings. Only a handful of nearby points need a full clearance
    // check even when the indicated place is on an island or under an arch.
    auto probe=[&](int x,int y){
       if(x<0||y<0||x>=NX||y>=NY)return;
       int q=y*NX+x;if(s.pass(q,type)!=16)return;V2 p=centerOf(q);
       float d=(p-point).mag2();if(d>=best||(zone>=0&&map.zone(q)!=zone))return;
       Surface::Ground z;
       // Verify a full turn, including the small angle at which the
       // rearmost bearer crosses the corner of a stair or a balustrade.
       for(int j=0;j<16;j++)if(!s.grade(r,type,p,22.5f*j,z))return;
       for(int j=1;j<180;j++)if(!s.grade(r,type,p,2.f*j,z))return;
       found=q;best=d;
    };
    int x=k%NX,y=k/NX;probe(x,y);
    for(int i=1;i<=last&&sq(.5f*i-.25f)<best;i++)for(int j=-i;j<i;j++){
       probe(x+j,y-i);probe(x-j,y+i);probe(x-i,y-j);probe(x+i,y+j);
    }
    return found;
 }
};
// Both the route preview and the motion use the same collision queries. The
// planner tests short sweeps on a worker. The movement also checks each tick.
struct RideSearch{
 const RoadIndex* index=nullptr;const Surface* terrain=nullptr;int type=-1;
 float startAngle=0;bool local=false;
 bool attached()const{return index&&terrain&&type>=0&&type<5;}
 bool sweep(const Roads& r,V2 a,V2 b,float yaw,int* cancel=nullptr)const{
    float length=(b-a).len();if(length<.001f)return true;
    float dir=(b-a).yaw(),diff=turn(dir,yaw);Surface::Ground floor{};
    float prev=-1;
    int spins=hi(1,int(ceilf(fabsf(diff)/2.75f)));
    for(int j=0;j<=spins;j++){
       if(!terrain->grade(r,type,a,yaw+diff*(j/float(spins)),floor))return false;
    }
    int steps=hi(1,int(ceilf(length/(local?.032f:.097f))));prev=floor.ground;
    for(int i=1;i<=steps;i++){
       if((i&15)==0&&cancel&&__atomic_load_n(cancel,__ATOMIC_RELAXED))return false;
       if(!terrain->grade(r,type,a+(b-a)*(float(i)/steps),dir,floor,prev))return false;
       prev=floor.ground;
    }
    return true;
 }
 template<class Queue>bool search(Queue& queue,const Roads& r,V2 a,V2 b,Array<V2>& out,int* cancel=nullptr)const{
    if(!attached())return false;
    // A passenger can point between nodes, or pause along a narrow
    // section. Keep the exact endpoints when the whole hull can pass.
    if(local&&sweep(r,a,b,startAngle,cancel))return out.add(a)&&out.add(b);
    if(local&&(index->get(type).find(cell(a))<0||index->get(type).find(cell(b))<0)){
       int start=index->snap(r,*terrain,type,a,4.f);
       if(start<0)return false;
       int end=index->snap(r,*terrain,type,b,4.f,index->get(type).zone(start));
       if(end<0)return false;
       V2 first=centerOf(start),last=centerOf(end);
       if(!sweep(r,a,first,startAngle,cancel))return false;
       RideSearch link=*this;link.local=false;
       link.startAngle=(first-a).len()>.001f?(first-a).yaw():startAngle;
       Array<V2> inner;
       if(start!=end&&!link.search(queue,r,first,last,inner,cancel))return false;
       float yaw=inner.n>1?(last-inner[inner.n-2]).yaw():link.startAngle;
       if(!sweep(r,last,b,yaw,cancel)||!out.add(a)||!out.add(first))return false;
       for(int j=1;j<inner.n;j++)if(!out.add(inner[j]))return false;
       return out.add(b);
    }
    if(oneWay(queue,r,a,b,out,cancel))return true;
    if(cancel&&__atomic_load_n(cancel,__ATOMIC_RELAXED))return false;
    // The greedy shortcut pass can hug a rail too tightly in one direction.
    // Try the other approach, but validate it in the actual travel direction.
    Array<V2> back;RideSearch reverse=*this;reverse.startAngle=0;
    if(!reverse.oneWay(queue,r,b,a,back,cancel)||back.n<2)return false;
    out.clear();if(!out.add(a))return false;
    float angle=startAngle;
    for(int i=back.n-2;i>=0;i--){
       if(!sweep(r,back[i+1],back[i],angle,cancel)||!out.add(back[i]))return false;
       angle=(back[i]-back[i+1]).yaw();
    }
    return true;
 }
 template<class Queue>bool oneWay(Queue& queue,const Roads& r,V2 a,V2 b,Array<V2>& out,int* cancel)const{
    auto& net=index->get(type);
    int first=cell(a),last=cell(b);
    int s=net.find(first),t=net.find(last);
    out.clear();
    if(s<0||t<0||net.rows[s].zone!=net.rows[t].zone)return false;
    if(sweep(r,a,b,startAngle,cancel))return out.add(a)&&out.add(b);
    struct Node {float cost;int parent,entry,land,edge;};
    struct Way {V2 p;int edge;bool gate;};
    Array<Node> seen;Array<U8> blocked;Array<Way> raw;
    if(!seen.set(net.size)||!blocked.set(net.links))return false;
    memset(blocked.p,0,net.links);
    auto interrupted=[&](){return cancel&&__atomic_load_n(cancel,__ATOMIC_RELAXED);};
    // A steep threshold or a fine prop can invalidate a coarse link. Exclude
    // that crossing and search again rather than walking into the obstacle.
    for(int attempt=0;attempt<6&&!interrupted();attempt++){
       queue.todo.clear();raw.clear();out.clear();
       memset(seen.p,0,seen.n*sizeof(Node));
       auto& start=seen[s];start.cost=1;start.land=first;
       if(!queue.insert({s,0}))return false;
       int visits=0;
       while(queue.todo.n){
          if(((visits++)&511)==0&&interrupted())return false;
          int i=queue.pop();auto& at=seen[i];if(at.cost<=0)continue;
          at.cost=-at.cost;if(i==t)break;
          const int y=at.land/NX,x=at.land%NX;
          for(int e=net.rows[i].edge;e<net.rows[i+1].edge;e++){
             if(blocked[e])continue;
             auto edge=net.edges[e];int j=edge.code&1048575;
             if(j>=net.size)return false;
             auto& next=seen[j];if(next.cost<0)continue;
             int before=edge.x+y*NX,p=edge.y+net.rows[j].start/NX*NX;
             float g=-at.cost;
             if(edge.y&32768){
                int dy=abs(last/NX-y),dx=last%NX-x;
                int q=limit(x+int(roundf(float(dx)/hi(1,dy))),int(edge.x),int(edge.y&32767));
                before=y*NX+q;p=net.rows[j].start/NX*NX+q;
                g+=sqrtf(1+sq(float(q-x)));
             }else g+=abs(before-at.land)+2.f+2.f*(centerOf(p)-centerOf(before)).len();
             if(next.cost&&next.cost<=g)continue;
             next={g,i,before,p,e};
             if(!queue.insert({j,g+2.17f*(centerOf(p)-b).len()}))return false;
          }
       }
       if(seen[t].cost>=0)return false;
       auto add=[&](V2 p,int edge,bool gate){
          if(raw.n&&(raw[raw.n-1].p-p).mag2()<.00001f){
             auto& q=raw[raw.n-1];q.gate|=gate;if(edge>=0)q.edge=edge;return true;
          }
          return raw.add({p,edge,gate});
       };
       if(!add(b,-1,false))return false;
       for(int j=t;j!=s;j=seen[j].parent){
          auto v=seen[j];auto k=net.edges[v.edge];
          int special=k.code>>20;
          if(!add(centerOf(v.land),v.edge,special!=0))return false;
          if(special){
             if(abs(special)>count(turns))return false;
             auto turn=turns[abs(special)-1];if(turn.style!=Surface::style(type))return false;
             for(int m=1;m<turn.n;m++)if(!add(centerOf(detours[turn.first+(special>0?turn.n-1-m:m)]),v.edge,true))return false;
          }else if(!(k.y&32768)&&!add(centerOf(v.entry),v.edge,false))return false;
       }
       if(!add(a,-1,false)||!out.add(a))return false;
       float yaw=startAngle;int i=raw.n-1;
       while(i>0){
          if(interrupted())return false;
          int end=hi(0,i-168);
          for(int j=i-1;j>end;j--)if(raw[j].gate){end=j;break;}
          V2 origin=raw[i].p;
          int best=i;
          if(sweep(r,origin,raw[end].p,yaw,cancel))best=end;
          else{
             int left=end+1,right=i-1;
             while(left<=right&&!interrupted()){
                int mid=(left+right)/2;
                if(sweep(r,origin,raw[mid].p,yaw,cancel)){best=mid;right=mid-1;}else left=mid+1;
             }
          }
          if(best==i){
             int bad=raw[i-1].edge>=0?raw[i-1].edge:raw[i].edge;
             if(bad<0)return false;
             blocked[bad]=1;break;
          }
          if(!out.add(raw[best].p))return false;
          yaw=(raw[best].p-origin).yaw();i=best;
       }
       if(!i)return true;
    }
    return false;
 }
};
} // namespace ru
