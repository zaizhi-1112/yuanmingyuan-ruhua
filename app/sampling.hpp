#pragma once
namespace ru {
// Only active in a measured launch. No coordinates, voice, images or user data.
struct WindowStats{
 double start=-1,prev=-1,prep=0,submit=0,slowest=0,requested=0;
 int n=0,gaps=0,stalls=0,nbuttons=0,responded=0,travel=0,tracked[2]{},buckets[129]{};
 int natural=0,grasp[2]{},paddle[2]{},pull[2]{},bothMeshes=0,lesson=-1,peek=0;
 int calls=0,faces=0,minW=10000,maxW=0,site=-2,mode=-1,kind=-1,ring=-2,level=0;
 void add(double t,double pre,double submitWall,double period,int width,int draw,int tris,
          unsigned hands,int actions,int ack,bool moving){
    if(prev<0){start=prev=t;return;}
    double dt=(t-prev)*1000.;
    prev=t;
    if(dt<0)return;
    n++;slowest=hi(slowest,dt);prep+=pre;submit+=submitWall;requested+=period;
    buckets[limit(int(dt+.5),0,128)]++;
    if(period>0&&dt>period*1.5)gaps++;
    if(dt>50)stalls++;
    minW=lo(width,minW);maxW=hi(width,maxW);
    calls+=draw;faces+=tris;
    for(int j=0;j<2;j++)tracked[j]+=(hands>>j)&1;
    nbuttons+=actions;responded+=ack;travel+=moving;
 }
 int p95()const{
    int q=0;for(int i=0;i<129;i++){q+=buckets[i];if(q*100>=n*95)return i;}return 128;
 }
 void flush(int seq)const{
    if(n<1||prev<=start)return;
    logMessage("RUN seq=%d site=%d mode=%d kind=%d ring=%d level=%d n=%d sec=%.3f rate=%.1f budget=%.2f p95=%d max=%.1f gaps=%d stall50=%d prep=%.2f submit=%.2f width=%d..%d calls=%d tri=%d tracked=%d,%d keys=%d buzz=%d move=%d bare=%d grab=%d,%d oars=%d,%d pull=%d,%d doubleMesh=%d lesson=%d peek=%d",
      seq,site,mode,kind,ring,level,n,prev-start,n/(prev-start),requested/n,p95(),slowest,gaps,stalls,prep/n,submit/n,
      minW,maxW,calls/n,faces/n,tracked[0],tracked[1],nbuttons,responded,travel,natural,grasp[0],grasp[1],paddle[0],paddle[1],pull[0],pull[1],bothMeshes,lesson,peek);
 }
};
struct Sampling{
 bool on=false;int seq=0;
 WindowStats stats;
 double begin=0,prepared=0,expires=0;
 unsigned hands=0;int actions=0,ack=0;
 void end(){
    if(!on||stats.prev<0)return;
    stats.flush(++seq);stats=WindowStats{};
 }
 void start(const Input& in){
    begin=seconds();
    if(!expires)expires=begin+720.;
    if(begin>=expires){end();on=false;return;}
    actions=ack=0;hands=0;
    for(int j=0;j<2;j++){
       auto& h=in.hand[j];if(h.tracked)hands|=1u<<j;
       if(h.down)actions++;
    }
 }
 void mark(const Response& out){
    prepared=seconds();
    for(int j=0;j<2;j++)ack+=out.buzz[j]>0;
 }
 template<class G> void sent(G& game,double now,double period,int w,int level){
    auto& v=game.v;
    auto& b=game.painter.garden.main;
    if(stats.site!=v.site||stats.mode!=int(game.mode)||stats.kind!=int(v.kind)||stats.ring!=v.ring){
       const double was=stats.prev;
       end();stats.start=stats.prev=was;
       stats.site=v.site;stats.mode=int(game.mode);stats.kind=int(v.kind);stats.ring=v.ring;
       logMessage("VIEW site=%d mode=%d kind=%d ring=%d",stats.site,stats.mode,stats.kind,stats.ring);
    }
    stats.level=level;
    if(stats.prev>=0){
       stats.natural+=game.physical.natural;stats.peek+=game.pad.peek>0;
       stats.lesson=game.lessonStep();
       for(int j=0;j<2;j++){
          stats.grasp[j]+=game.physical.hand[j].held(Grab);
          stats.paddle[j]+=v.rowing[j];stats.pull[j]+=v.rowing[j]&&v.pull[j].driving;
          stats.bothMeshes+=game.grips.arms[j].on&&game.palms.state[j].active;
       }
    }
    stats.add(now,(prepared-begin)*1000.,(now-prepared)*1000.,period,w,
      v.ring<0?b.calls():0,v.ring<0?b.triangles:0,hands,actions,ack,v.pace>.025f||fabsf(v.speed)>.025f);
    if(now-stats.start>=3.0){
       stats.flush(++seq);stats=WindowStats{};
       stats.start=stats.prev=now;stats.site=v.site;stats.mode=int(game.mode);stats.kind=int(v.kind);stats.ring=v.ring;
    }
 }
};
} // namespace ru
