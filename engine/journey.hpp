#pragma once
#include "controls.hpp"
#include "stride.hpp"
#include "bridle.hpp"
#include "spyglass.hpp"
#include "path.hpp"
#include "sound.hpp"
#include "bookmark.hpp"
namespace ru {
enum Experience{Crossing,Stroke,Carp,Waterworks,Maze,Sky,Meeting,Lid,Ring,FramePhoto,Reel,Itinerary,NumMoments};
static constexpr const char* impressions[]={"上船","亲手划桨","唤锦鲤","唤醒水法","黄花寻亭","俯瞰三园","问候园中人","揭开茶盖","重回原景","留下照片","看短片","自定路线"};
struct Passport{
 Journal journal{};
 void store(char (&out)[Journal::capacity])const{encode(out);journal.attach(out);}
 bool restore(const char* text){
    journal={};
    if(!text||strlen(text)>=Journal::capacity)return false;
    auto suffix=strchr(text,'|');
    if(!suffix)return parse(text);
    char original[144]{};
    if(suffix-text>=int(sizeof(original)))return false;
    memcpy(original,text,suffix-text);
    if(!parse(original))return false;
    Journal saved{};
    if(saved.load(text,suffix))journal=saved;
    return true;
 }
 bool seen[72]{},unlocked[NumMoments]{};
 int role=5,tempo=1,quality=0,angle=1,last=31;
 bool jumpOnly=false,shade=true,labels=true,sound=true,buzz=true,briefed=false;
 bool handsDone=false,dirty=false,guided=false,unlimited=false,sailOn=true;
 Bindings controls;GardenTime gardenTime;
 int total()const{int n=0;for(bool b:seen)n+=b;return n;}
 int moments()const{int n=0;for(bool b:unlocked)n+=b;return n;}
 bool earn(int i){if(i<0||i>=NumMoments||unlocked[i])return false;unlocked[i]=dirty=true;return true;}
 void tag(int n){if(n>=0&&n<72){if(!seen[n]||last!=n)dirty=true;seen[n]=true;last=n;}}
 float pace()const{return tempo==0?.63f:tempo==1?1.f:1.46f;}
 float turnRate()const{return angle==0?55:angle==1?90:135;}
 void encode(char* s)const{
    int n=0;s[n++]='G';s[n++]='5';
    for(bool v:seen)s[n++]=v?'1':'0';
    for(bool v:unlocked)s[n++]=v?'1':'0';
    int opt[]={role,tempo,quality,angle,last/10,last%10,jumpOnly,shade,labels,sound,buzz,briefed};
    for(auto x:opt)s[n++]=char('0'+x);
    s[n++]='0'+guided;controls.encode(s+n);n+=Bindings::bytes;
    s[n++]='0'+controls.forward;s[n++]='0'+unlimited;s[n++]='0'+sailOn;s[n++]='0'+handsDone;
    int m=gardenTime.minute();
    for(int k=1000;k;k/=10)s[n++]='0'+(m/k)%10;
    s[n++]='0'+gardenTime.rate;s[n++]='0'+gardenTime.carry;s[n]=0;
 }
 bool parse(const char* s){
    constexpr int oldLength=2+72+NumMoments+12;
    if(!s||s[0]!='G')return false;
    bool old=s[1]=='1'&&strlen(s)==oldLength;
    bool clocked=s[1]=='5'&&strlen(s)==oldLength+11+Bindings::bytes;
    bool bare=clocked||(s[1]=='4'&&strlen(s)==oldLength+5+Bindings::bytes);
    bool live=bare||(s[1]=='3'&&strlen(s)==oldLength+4+Bindings::bytes);
    if(!old&&!live&&!(s[1]=='2'&&strlen(s)==oldLength+1+Bindings::bytes))return false;
    for(int j=2;s[j];j++)if(s[j]<'0'||s[j]>'9')return false;
    int n=2;for(bool& v:seen)v=s[n++]=='1';for(bool& v:unlocked)v=s[n++]=='1';
    role=limit(s[n++]-48,0,5);tempo=limit(s[n++]-48,0,2);quality=limit(s[n++]-48,0,2);
    angle=limit(s[n++]-48,0,2);int x=(s[n++]-48)*10;last=limit(x+s[n++]-48,0,71);
    jumpOnly=s[n++]=='1';shade=s[n++]=='1';labels=s[n++]=='1';sound=s[n++]=='1';buzz=s[n++]=='1';briefed=s[n++]=='1';
    guided=!old&&s[n++]=='1';controls=Bindings{};
    if(!old&&!controls.load(s+n))controls=Bindings{};
    if(live){
       n+=Bindings::bytes;controls.forward=limit(s[n++]-'0',0,2);
       unlimited=s[n++]=='1';sailOn=s[n++]=='1';handsDone=bare&&s[n++]=='1';
    }
    gardenTime={};
    if(clocked){
       int value=0;for(int j=0;j<4;j++)value=value*10+s[n++]-48;
       if(value<1440)gardenTime.minutes=value;
       gardenTime.rate=limit(s[n++]-48,0,3);gardenTime.carry=s[n++]=='1';
    }
    return true;
 }
};
struct Notice{
 char line[512]{};float until=0;
 template<class... A> void say(float time,float seconds,const char* fmt,A...args){
    phrase(line,sizeof(line),fmt,args...);
    until=time+seconds;
 }
};
struct Stamp{Visit at{};int site=-1;};
enum Kind{Land,Air,Boat,Challenge,OnRoute};
struct Travel{
 Passport book;Notice notice;
 Roads roads;Footwork feet;Surface surface;RoadIndex network;Mount mount;Spyglass glass;
 float sailLift=0,energy=1,boost=0,restAt=0;bool tired=false;
 Route current,draft,excursion;int transport=-1;Planner plan,porter;Rig rig;
 V3 body{},velocity{};
 Pose raw{},head{};
 Palm hands[2]{};
 float time=0,fade=0,speed=0,pace=0,amount=0,walked=0,slew=0;
 float angularSpeed=0,clock=0,fold=0,heading=0,at=0,power=0,torque=0,lastPull=-5,lastGlide=-5,lastCall=-4,step=0,cruise=1,nextMark=0;
 bool centered=false,won=false,light=false,manual=false,paused=false,changed=false,arrival=false;
 bool scheduled=false,temporary=false,joining=false;
 float idle=0,joinProgress=0,joinAt=0;
 bool rowing[2]{};float pullAxis[2]{1,1};float felt[2]{-5,-5};
 struct Pull{
    V3 last{};
    float distance=0;
    bool driving=false;
    float sample(V3 p,V3 along,float dt,bool continuing){
       float delta=(last-p).dot(along);
       last=p;
       if(!continuing||dt<=.001f||fabsf(delta)>=lo(.145f,5.f*dt)){
          distance=0;driving=false;return 0;
       }
       if(!driving){
          // A sustained draw catches the water, even if each frame moves
          // only a millimetre. Opposite jitter cancels and slow drift fades.
          distance=hi(0.f,distance*expf(-3.3f*dt)+delta);
          if(distance<.022f)return 0;
          driving=true;
       }else{
          // Only pay out the part beyond the previous furthest draw.
          // Moving back over the same few millimetres adds no thrust.
          distance+=delta;
          if(distance<-.017f){driving=false;distance=0;}
          if(distance<=0)return 0;
       }
       float stroke=distance;distance=0;
       return stroke;
    }
 } pull[2]{};
 struct Guest{V3 at;float radius;};Guest company[count(cast)]{};int nPeople=0;
 int site=-1,door=0,ring=-1,track=-1,trail=-1,stage=0;
 Kind kind=Land;
 Stamp previous{},start{},memory{},seatStart{};
 #include "carriage.hpp"
 bool flying()const{return kind==Air;}
 bool sailing()const{return kind==Boat;}
 bool challenge()const{return kind==Challenge;}
 bool touring()const{return sailing()||kind==OnRoute;}
 Stamp save()const{
    if(sitting())return seatStart;
    V3 pos=body;if(mounted())pos.z+=HGT-mount.eyes();
    return {{pos,head.f.yaw(),0.f,flying()?1:0},site};
 }
 const char* label()const{
    if(ring>=0)return panoramas[ring].name;
    if(mounted())return mounts[mount.type];
    if(sitting())return mount.seat?"上下天光 · 临窗":"正大光明 · 御座";
    if(challenge())return won?"黄花阵 · 石亭":door?"黄花阵 · 南门":"黄花阵 · 北门";
    if(sailing())return manual?"自在泛舟":track>=0?rides[track].title:"自定船路";
    if(kind==OnRoute)return "沿路漫步";
    if(site<0)return flying()?"三园上空":"三园漫步";
    return places[site].name;
 }
 void mark(int i){site=i;book.tag(i);}
 bool walkingHand()const{
    return hands[0].bare||hands[1].bare?hands[0].tracked||(feet.run.pace&&hands[1].tracked):hands[book.controls.swap?1:0].tracked;
 }
 bool byHand()const{return hands[0].bare||hands[1].bare;}
 void stopMotion(){
    feet.run.stop();mount.rate=mount.steer=0;boost=0;
    velocity={};speed=pace=power=torque=slew=angularSpeed=0;
    rowing[0]=rowing[1]=false;
 }
 void sync(const Input& in){
    raw=in.head;head=rig.pose(raw);
    for(int k=0;k<2;k++)hands[k]=rig.map(in.hand[k]);
 }
 void recenter(float yaw){
    glass.end();feet={};rig.zero(raw,body,yaw);head=rig.pose(raw);
    fade=1;changed=true;stopMotion();
 }
 void go(const Visit& whereTo,int id,bool keep=true){
    if(keep&&centered&&!touring()&&!challenge())previous=ring>=0?memory:save();
    porter.stop();mount={};nPeople=0;sailLift=0;ring=-1;mark(id);body=whereTo.p;centered=true;
    kind=whereTo.air?Air:Land;track=-1;won=false;paused=false;light=false;manual=false;
    scheduled=temporary=joining=false;idle=0;at=clock=fold=walked=0;arrival=false;nextMark=time+2.65f;
    recenter(whereTo.yaw);start=save();
    if(flying())book.earn(Sky);
    if(book.labels)notice.say(time,2.52f,"%s%s",label(),flying()?byHand()?"　右手中指捏住，上下升降":"　向下看，右摇杆升降":"");
 }
 void visit(int id,bool fromTour=false){
    if(!fromTour)trail=-1;
    if(id>=0&&id<count(places))go(places[id].at,id);
 }
 void journey(int route,int index){
    if(route<0||route>=count(tours))return;
    trail=route;stage=wrap(index,tours[trail].n);
    visit(tours[trail].stops[stage],true);
    notice.say(time,2.6f,"%s　%d / %d　%s",tours[trail].name,stage+1,tours[trail].n,label());
 }
 void restore(){
    trail=-1;auto old=previous;
    if(old.at.p.z>.6f)go(old.at,old.site);else visit(where("pengdao"));
 }
 void view(int i){
    if(i<0||i>=68)return;
    trail=-1;go(art[i].at,art[i].id);
 }
 void panorama(int i){
    if(i<0||i>=count(panoramas))return;
    if(ring<0)memory=save();
    porter.stop();mount={};sailLift=0;auto& v=panoramas[i];ring=i;body=v.at.p;mark(v.id);book.earn(Ring);
    recenter(v.at.yaw);notice.say(time,4.4f,byHand()?"%s　·　翻掌选走入或返回":"%s　·　按 A 走入　·　B 返回",v.name);
 }
 void stepInside(){
    if(ring<0||ring>=count(panoramas))return;
    auto& from=panoramas[ring];
    for(int j=0;j<68;j++)if(same(art[j].key+2,from.key+2)){
       auto target=art[j].at;target.yaw=head.f.yaw();trail=-1;go(target,from.id);return;
    }
    visit(from.id);
 }
 void leave(){
    if(ring<0)return;
    ring=-1;body=memory.at.p;mark(memory.site);recenter(memory.at.yaw);
    notice.say(time,1.7f,"回到%s",label());
 }
 void dismount(){
    if(sailing()){
       V2 dry{},wet{};
       if(roads.shore(body.xy(),dry,wet)){
          mark(nearest(dry));go({addZ(dry,roads.step(dry)+HGT),(dry-wet).yaw(),0,0},site,false);
          notice.say(time,2,"已在附近靠岸");return;
       }
       int close=-1;float best=1.e10f;
       for(int i=0;i<count(ports);i++)if(ports[i].area==roads.band(cell(body.xy()),true)){
          float dist=(ports[i].wet-body.xy()).mag2();if(dist<best){best=dist;close=i;}
       }
       if(close>=0){
          auto q=ports[close];go({addZ(q.dry,roads.step(q.dry)+HGT),(q.dry-q.wet).yaw(),0,0},q.site,false);
          notice.say(time,2.7f,"已在%s附近上岸",label());return;
       }
       notice.say(time,3,"附近没有可上岸的地方，请换一处水岸");return;
    }
    if(kind==OnRoute){kind=Land;track=-1;stopMotion();notice.say(time,1.6f,"已停步，可以自行走动");}
 }
 bool landAt(V2 p,float radius=46){
    V2 v{};float facing=head.f.yaw();
    if(!roads.landing(p,facing,radius,v,facing)){notice.say(time,3,"附近没有开阔的落脚处，请靠近岸边");return false;}
    int id=nearest(v);
    if((v-places[id].center).len()>102)id=-1;
    go({addZ(v,roads.step(v)+HGT),facing,0,0},id);return true;
 }
 void fly(){
    if(challenge()){notice.say(time,2,"先离开黄花阵再登高");return;}
    if(ring>=0){leave();return;}
    if(sailing()){
       for(int j=0;j<=8;j++){
          V2 q=body.xy()+Roads::foot(j);
          if(roads.level(q)>.57f||roads.solid(cell(q),.27f,4.53f)){
             notice.say(time,2.32f,"先把船划到开阔水面再升空");return;
          }
       }
       V2 p=body.xy();float dir=head.f.yaw();
       go({addZ(p,6.12f),dir,0,1},site,false);
       notice.say(time,2.53f,byHand()?"右手中指捏住，上下升降　·　翻掌落地":"右摇杆升降　·　落回开阔水面能继续划船");return;
    }
    if(touring()){dismount();return;}
    if(flying()){
       auto p=body.xy();int k=cell(p);
       if(roads.usable(k,true)&&roads.wet(p)&&!roads.solid(k,.28f,body.z+.1f)&&board(p,head.f.yaw()))return;
       landAt(p,145);return;
    }
    go({addZ(body.xy(),hi(32.5f,body.z+24)),head.f.yaw(),-39,1},site);
 }
 void puzzle(int side){
    trail=-1;V2 p{392,side?361.1f:447.5f};
    go({addZ(p,roads.step(p)+HGT),side?21.f:232.f,0,0},where("maze"));
    kind=Challenge;door=side;light=false;
    notice.say(time,3.6f,byHand()?"找中心石亭　·　游园册有引路":"找中心石亭　·　按 B 查看引路");
 }
 void hint(){
    light=!light;
    notice.say(time,2.3f,light?"沿脚边的金点走向石亭":"已收起引路");
 }
 void testMaze(){
    if(!challenge()||won)return;
    int k=mazeCell(body.xy());
    if((body.xy()-V2{392,393}).len()<6.89f||(k>=0&&roads.path[k]==k)){
       won=true;light=false;book.earn(Maze);
       notice.say(time,5.6f,"寻亭成功　·　走了 %d 米",int(walked+.5f));
    }
 }
 void moveTo(V3 p,bool jump=false){
    V3 shift=p-body;
    float d=shift.xy().len();walked+=d;
    if(!jump){
       rig.world+=shift;
       if(!flying()&&!sailing())step+=d;
    }else{
       float stanceZ=rig.hub.z;rig.place(raw,p);rig.hub.z=stanceZ;rig.world.z+=feet.lift();feet.applied=feet.lift();fade=1;stopMotion();
    }
    body=p;head=rig.pose(raw);testMaze();
 }
 bool teleport(V2 v){
    if(flying()||touring()||mounted()||sitting()||ring>=0||feet.jumping())return false;
    float z=body.z-HGT;
    if(!canStep(body.xy(),v,z))return false;
    moveTo(addZ(v,z+HGT),true);
    return true;
 }
 void nearTick(){
    if(time<nextMark||touring()||challenge()||ring>=0)return;
    nextMark=time+.53f;
    V2 v=body.xy();int j=nearest(v);
    float d=(places[j].center-v).len(),old=site>=0?(places[site].center-v).len():1e5f;
    if(j!=site&&d<(places[j].type==2?50.f:30.f)&&d<old-6&&body.z<78){
       mark(j);if(book.labels)notice.say(time,1.82f,"行至　%s",label());
    }else if(site>=0&&old>hi(118.f,body.z*1.6f))site=-1;
 }

 void endPlan(){plan.stop();}
 int harbor(int id=-1)const{
    V2 p=body.xy();int found=-1;float best=1e12f;
    for(int j=0;j<count(ports);j++){
       if(id>=0&&ports[j].site!=id)continue;
       auto d=(ports[j].wet-p).mag2();
       if(d<best){best=d;found=j;}
    }
    return found;
 }
 int resolve(V2 p,bool water,int area=0)const{return roads.snap(p,water,water?38.f:36.f,area,!water);}
 int append(V2 point,bool water){
    if(plan.alive)return -3;
    if(draft.n==16)return -4;
    if(draft.ship!=water)draft.clear(water);
    int band=draft.n?roads.band(cell(draft.last()),water):0;
    int k=resolve(point,water,band);
    if(k<0)return -1;
    V2 p=centerOf(k);
    if(!draft.n){
       if(!draft.push(p)||!draft.stop())return -1;
       return 1;
    }
    if((draft.last()-p).len()<1)return -2;
    V2 pair[]={draft.last(),p};
    if(!plan.start(&roads,water,pair,2))return -1;
    return 0;
 }
 int checkPlan(){
    if(!plan.alive)return 0;
    int state=plan.status();if(state==1)return 0;
    if(state==2&&plan.answer.n==2&&draft.line.reserve(draft.line.n+plan.answer.line.n)){
       for(auto v:plan.answer.line)draft.push(v.pos);
       draft.stop();
    }else state=-1;
    plan.stop();return state;
 }
 bool launch(const Route& path,bool free=false,int special=-1,float yaw=0,bool reverse=false){
    if(!path.line.n||(!path.ship&&path.length()<.2f)||!current.copy(path,reverse))return false;
    auto origin=current.first();
    if(!roads.usable(cell(origin),current.ship))return false;
    if(!current.ship&&!roads.fits(origin,roads.step(origin)))return false;
    trail=-1;
    float dir=current.length()>.1f?current.yaw(0):yaw;
    if(current.ship&&!roads.hullClear(origin,dir))return false;
    int primary=special>=0?rides[special].site:nearest(origin);
    if((origin-places[primary].center).len()>143)primary=-1;
    go({addZ(origin,current.ship?1.24f:roads.step(origin)+HGT),dir,0,0},primary);
    kind=current.ship?Boat:OnRoute;manual=free||!current.length();scheduled=!manual;track=special;
    cruise=1;heading=dir;fold=kind==Boat?ease((184.f-roads.water[cell(origin)])/22.f):0;
    if(sailing())book.earn(Crossing);
    if(special<0&&current.length()>0)book.earn(Itinerary);
    notice.say(time,3.6f,byHand()?(sailing()?"中指捏住向后划　·　翻掌上岸":"已出发　·　翻掌可停步"):manual?"推左摇杆，或握住两侧握把向后划":sailing()?"已离岸　·　A 暂停或继续，B 上岸":"已出发　·　按 B 停步");
    return true;
 }
 bool takeBoat(int index,bool free=false){
    if(index<0||index>=count(rides))return false;
    Route q;q.original(index);return launch(q,free,index);
 }
 bool board(V2 point,float yaw){
    int k=resolve(point,true);
    if(k<0){notice.say(time,2.5f,"这里水浅，请指向开阔水面");return false;}
    Route q;q.clear(true);q.push(centerOf(k));q.stop();
    return launch(q,true,-1,yaw);
 }
 bool dockside(int siteId=-1){
    int i=harbor(siteId);if(i<0)i=harbor();
    if(i<0)return false;
    auto& port=ports[i];float angle=(port.wet-port.dry).yaw();float len=0;
    for(int j=-6;j<6;j++){
       V2 u=bearing((port.wet-port.dry).yaw()+j*29.f);float d=0;
       for(float n=.5f;n<9&&roads.usable(cell(port.wet+u*n),true);n+=.5f)d=n;
       d*=1-.027f*abs(j);
       if(d>len){angle=u.yaw();len=d;}
    }
    return board(port.wet,angle);
 }
 void reverseRoute(){
    if(!touring()||manual||joining||current.line.n<=1)return;
    stopApproach();
    Route q;q.copy(current,true);
    at=q.length()-at;current.copy(q);
    heading=current.yaw(at);paused=false;arrival=false;
    // Preserve the visitor's real head direction on automatic return.
    fade=1;notice.say(time,2.25f,sailing()?"已掉头　·　开册可看向船头":"沿原路返回");
 }
 void row(const Input& in,Response& response,Sound& sound){
    V3 f=addZ(bearing(heading),0);
    V3 course=f.rot(-rig.spin);
    float dt=in.dt;
    // Both hands share the same bench. Looking over a shoulder as the
    // second hand joins cannot put both blades over one gunwale.
    float facing=head.f.dot(f)<-.25f?-1.f:1.f;
    for(int k=0;k<2;k++)if(rowing[k]&&hands[k].tracked&&hands[k].held(Grab))facing=pullAxis[k];
    for(int k=0;k<2;k++){
       auto& h=hands[k];
       if(!h.tracked||!h.held(Grab)){rowing[k]=false;continue;}
       // Measure in tracking space. A snap turn, boat translation or
       // rounding a bend must never count as motion of the visitor's arms.
       if(!rowing[k])pullAxis[k]=facing;
       bool wasDriving=rowing[k]&&pull[k].driving;
       float stroke=pull[k].sample(in.hand[k].handle.pos,course*pullAxis[k],dt,rowing[k]);
       rowing[k]=true;
       if(stroke<=0)continue;
       idle=0;power=lo(1.31f,power+stroke*2.82f);
       torque=limit(torque+(k?-1.f:1.f)*pullAxis[k]*stroke*1.12f,-.82f,.82f);
       if(wasDriving)continue;
       // One catch, one pulse. Neither an automatic glide nor continuing
       // to pull the handle can consume the next stroke's recognition.
       book.earn(Stroke);
       if(time-felt[k]>.37f){felt[k]=time;response.tick(k,.42f,46);}
       if(time-lastPull>.37f){
          lastPull=time;sound.effect("paddle",.38f,k?.57f:-.57f);
       }
    }
 }
 #include "rejoin.hpp"
 void takeOver(bool brief=false){
    if(!sailing())return;
    stopApproach();temporary=brief&&hasCourse();if(arrival)scheduled=false;
    manual=true;paused=false;arrival=false;slew=0;
    if(temporary){notice.say(time,2,"松开后自动回原路线");return;}
    notice.say(time,2.45f,byHand()?"自己掌舵　·　双手划桨，单手转向":"自己掌舵　·　开册看向船头　·　B 上岸");
 }
 void sail(const Input& in,V2 stick,Response& reply,Sound& sound,bool reading=false){
    float dt=in.dt;
    if(sailing()&&!reading)row(in,reply,sound);
    else rowing[0]=rowing[1]=false;
    if(!reading&&hasCourse()&&(hands[0].hit(JumpKey)||hands[1].hit(JumpKey))){
       toggleCourse();return;
    }
    if(!manual&&(stick.mag2()>.025f||power>.06f)){
       if(!sailing()){dismount();return;}
       takeOver(true);
    }
    if(manual&&paused&&(stick.mag2()>.05f||power>.05f))paused=false;
    if(paused){speed=0;setSail(dt);return;}
    clock+=dt;
    if(joining)approach(dt);
    else if(manual){
       if(temporary){
          if(stick.mag2()>.012f)idle=0;
          else if((idle+=dt)>=1.6f){rejoin();return;}
       }
       speed=smooth(speed,limit(stick.y*1.64f+power*1.85f,-1.14f,2.19f)*book.pace(),dt,3.24f);
       slew=smooth(slew,limit(stick.x+torque,-1.f,1.f)*46,dt,6.5f);
       power*=expf(-1.45f*dt);torque*=expf(-3.21f*dt);
       float turnTo=deg(heading+dt*slew);
       if(roads.hullClear(body.xy(),turnTo))heading=turnTo;
       else slew=0;
       float gap=roads.berthSpace(body.xy());
       if(gap<1.34f&&roads.berthSpace(body.xy()+bearing(heading)*(speed*.13f))<gap)
          speed=limit(speed,-hi(.23f,gap*1.43f),hi(.23f,gap*1.43f));
       V2 end=body.xy()+bearing(heading)*(dt*speed);
       if(fabsf(speed)<.014f)speed=0;
       else if(roads.lane(body.xy(),end,true)&&roads.hullClear(end,heading))moveTo(addZ(end,1.24f));
       else{
          speed=power=0;
          if(time-lastCall>2.8f){
             notice.say(time,2.4f,gap<1.f?"前方泊船　·　转向或倒划":byHand()?"水浅　·　倒划或翻掌上岸":"前面水浅　·　倒划、转向，或按 B 上岸");
             lastCall=time;reply.tick(0,.41f,58);
          }
       }
    }else{
       float len=current.length(),nominal=(sailing()?1.37f:1.12f)*cruise;
       speed=smooth(speed,nominal*limit(sqrtf(hi(.001f,len-at)),.24f,1.f),dt,4);
       float s=lo(len,at+speed*dt);
       V2 p=current.position(s);float target=current.yaw(s);
       heading=deg(heading+limit(turn(target,heading),-42*dt,42*dt));
       if(sailing()){
          if(!roads.usable(cell(p),true)||!roads.hullClear(p,heading)){paused=true;speed=0;notice.say(time,3,byHand()?"前方水浅，向后划桨接管":"前方不可通行，推左摇杆接管");return;}
          moveTo(addZ(p,1.24f));
       }else{
          float z=body.z-HGT;
          if(!roads.walkLine(body.xy(),p,z)){
             paused=true;notice.say(time,3,byHand()?"前方有台阶或障碍，翻掌停步换路":"前方有台阶或障碍，请按 B 停下换路");return;
          }
          moveTo(addZ(p,z+HGT));
       }
       at=s;
       if(at>=len-.0005f){
          paused=arrival=true;speed=0;mark(nearest(p));
          notice.say(time,3.25f,byHand()?(sailing()?"已抵达　·　翻掌上岸":"已抵达　·　翻掌后选停步"):sailing()?"已抵达　·　按 B 上岸，或从游园册返航":"已抵达　·　推左摇杆继续走");
       }
    }
    if(sailing()){
       int k=cell(body.xy());
       float close=k<0?1.f:hi(ease((184.f-roads.water[k])/22.f),ease((2.41f-roads.berthSpace(body.xy()))*.78f));
       fold=smooth(fold,close,dt,10.4f);setSail(dt);
       if(fabsf(speed)>.34f&&time-hi(lastPull,lastGlide)>.95f&&!rowing[0]&&!rowing[1]){
          sound.effect("oar",.18f,.25f*sinf(clock*2.5f));lastGlide=time;
       }
    }
 }
 #include "footwork.hpp"
 void walk(float dt,V2 stick,float climb){
    if(book.jumpOnly&&!flying())stick={};
    float yaw=head.f.yaw();
    V2 dir=stick.rot(yaw);
    float flyRate=limit(body.z*.34f,3.25f,39.f);
    float rate=flying()?flyRate*book.pace():mix(1.37f*book.pace(),3.08f,boost);
    if(!flying()&&(feet.low||bent()>.36f))rate=lo(1.06f,rate*.75f);
    V3 wish=addZ(dir,flying()?climb*.74f:0)*rate;
    velocity+=(wish-velocity)*(1-expf(-dt*(flying()?7.3f:stick.mag2()<.0001f?32.f:12.f)));
    if(velocity.mag2()<.00041f){velocity={};return;}
    V3 delta=velocity*dt;
    if(flying()){
       int n=hi(1,int(ceilf(delta.len()/.135f)));
       for(int i=0;i<n;i++){
          V3 p=body+delta*(1.f/n);
          p.z=limit(p.z,hi(roads.level(p.xy())+HGT+.125f,1.84f),604.f);
          if(p.z-body.z>hi(.45f,delta.z/n+.2f)||!roads.fits(p.xy(),p.z-HGT,true)){
             velocity={};break;
          }
          moveTo(p);
       }
    }else{
       V2 q=body.xy();
       auto slide=[&](V2 v){
          if(v.mag2()<1e-10f)return false;
          float z=body.z-HGT;
          bool supported=canStep(q,q+v,z);
          if(!supported&&!leapStep(q,q+v,z))return false;
          if(supported&&feet.jumping())feet.lastFloor=addZ(q+v,z+HGT);
          if(supported)feet.tight=!roads.fits(q+v,z,false,challenge());
          moveTo(addZ(q+v,z+HGT));
          return true;
       };
       V2 d=delta.xy();bool x=fabsf(d.x)>fabsf(d.y);
       if(!slide(d)&&!slide(x?V2{d.x,0}:V2{0,d.y})&&!slide(x?V2{0,d.y}:V2{d.x,0})){
          slowDown(feet.run.pace>0);
       }
    }
 }
 void begin(const Input& in){
    changed=false;time+=in.dt;
    if(book.unlimited){energy=1;tired=false;}
    else if(time>restAt){energy=lo(1.f,energy+in.dt*(amount<.15f?.086f:.052f));if(energy>.21f)tired=false;}
    float old=centralHeading();
    if(!centered){
       raw=in.head;visit(book.briefed?book.last:where("wanfang"));
    }else if(in.reset&&in.focused){raw=in.head;recenter(old);}
    sync(in);
    fade=hi(0.f,fade-in.dt*5.55f);
 }
 float centralHeading()const{return centered?head.f.yaw():0;}
 void tick(const Input& in,Response& out,Sound& sound,bool suspend,bool reading=false){
    float dt=in.dt;V2 stick=curve(hands[0].stick,byHand()?.115f:.18f),right=curve(hands[1].stick,byHand()?.14f:.19f);
    float last=step;V3 p=body;
    posture(dt,right,out,!suspend&&in.focused);
    if(!suspend&&in.focused&&reading){
       // The page owns both sticks and the trigger. Keep guidance running.
       angularSpeed=0;
       if(mounted())drive(dt,{},out,sound,true);
       else if(touring())sail(in,{},out,sound,true);
       nearTick();
    }else if(!suspend&&in.focused){
       // Smooth yaw about the eyes. Returning to centre stops it immediately.
       float axis=right.x;
       if(fabsf(axis)<.015f || fabsf(axis)<fabsf(right.y)*.53f)axis=0;
       if(!axis)angularSpeed=0;
       else{
          if(angularSpeed*axis<=0){
             angularSpeed=0;
             if(!byHand()&&fabsf(axis)>.48f)out.tick(book.controls.swap?0:1,.10f,16);
          }
          float elapsed=lo(.04f,dt);
          angularSpeed=smooth(angularSpeed,axis*book.turnRate(),elapsed,24.f);
          float turnBy=angularSpeed*elapsed;
          rig.pivot(raw,turnBy);feet.run.course=deg(feet.run.course+turnBy);
          sync(in);
       }
       if(ring<0){
          if(sitting()){if(stick.len()>.32f)leaveVehicle();}
          else if(mounted())drive(dt,stick,out,sound);
          else if(touring())sail(in,stick,out,sound);
          else{
             if(!flying())runIntent(stick,dt,out);
             walk(dt,stick,fabsf(right.y)>fabsf(right.x)?right.y:0);
          }
          nearTick();
       }
    }else{angularSpeed=0;slowDown();mount.steer=mount.rate=0;boost=0;power=torque=0;rowing[0]=rowing[1]=false;}
    pace=step-last;
    float shift=(body-p).len();
    amount=smooth(amount,dt>0?sat(shift/dt*.78f):0,dt,9.f);
    // Smooth virtual stairs, but preserve all physical vertical movement.
    if(!changed&&(kind==Land||kind==Challenge||kind==OnRoute))
       rig.world.z=smooth(rig.world.z-(body.z-p.z)-feet.applied,body.z,dt,15.6f)+feet.lift();
    if(!changed&&mounted())rig.world.z+=mount.rise;
    feet.applied=feet.lift()+(!changed&&mounted()?mount.rise:0);
    sync(in);
 }
};
} // namespace ru
