// Travel's mounted map controls. A planned trip never rotates the user's
// head with a horse or a carrying pole. Only an explicit recenter changes yaw.
 int rideType(int mode)const{
    if(mode==3)return mount.horse()?mount.type:0;
    return mode==4||mode==5?mode-1:-1;
 }
 int addRideStop(V2 p,float radius=23){
    if(plan.alive)return -3;
    if(draft.n>=count(draft.stops))return -4;
    int t=transport;
    if(t<0||t>=5||!surface.ensure()||!network.ensure())return -1;
    int zone=draft.n?network.get(t).zone(cell(draft.last())):-1;
    int k=network.snap(roads,surface,t,p,radius,zone);
    if(k<0)return -1;
    p=centerOf(k);
    if(!draft.n)return draft.push(p)&&draft.stop()?1:-1;
    if((draft.last()-p).len()<1)return -2;
    V2 pair[]={draft.last(),p};
    float angle=draft.line.n>1?(draft.last()-draft.line[draft.line.n-2].pos).yaw():0;
    return plan.start(&roads,false,pair,2,{&network,&surface,t,angle})?0:-1;
 }
 bool guideRide(){
    if(transport<0||transport>=5||!surface.table||draft.ship||draft.n<2||draft.line.n<2||
        (plan.alive&&plan.status()!=2))return false;
    V2 p=draft.first();float dir=(draft.line[1].pos-p).yaw();
    Surface::Ground z;
    if(!surface.grade(roads,transport,p,dir,z)||!current.copy(draft))return false;
    go({addZ(p,z.ground+HGT),dir,0,0},nearest(p));
    mount={};mount.type=transport;mount.goal=1;mount.guiding=true;
    mount.pitch=z.pitch;mount.lift=z.lift;trail=-1;
    heading=dir;body.z=z.ground+mount.eyes();recenter(dir);
    book.earn(Itinerary);
    notice.say(time,3.f,byHand()?"%s出发　·　翻掌可以停下":"%s出发　·　推左摇杆接手，按 B 停下",mounts[mount.type]);
    return true;
 }
 void stopGuide(const char* message){
    if(!mount.guiding)return;
    mount.guiding=false;mount.rate=mount.steer=0;mount.wait=0;feet.run.stop();
    notice.say(time,2.26f,"%s",message);
 }
 void clop(float d,Sound& sound){
    bool horse=mount.horse();
    mount.beat+=d;
    if(mount.beat>(horse?.53f:1.36f)){
       mount.beat=0;
       if(sound.enabled)sound.mixdown.queue(cue(horse?"wood0":"silk0")+sound.dice()%5,
           horse?.19f:.105f,sinf(mount.phase)*.2f,horse?2950:4350,horse?.79f:.96f);
    }
 }
 void followRoad(float dt,Response& out,Sound& sound){
    auto& m=mount;
    if(!m.guiding||m.goal<=0||m.goal>=current.line.n){stopGuide("已停下，可以自行掌方向");return;}
    if(m.wait>0){m.wait-=dt;return;}
    bool horse=m.horse();
    V2 a=current.line[m.goal-1].pos,b=current.line[m.goal].pos;
    float length=(b-a).len(),angle=(b-a).yaw();
    int ticks=hi(1,int(ceilf(dt/.014f)));float tick=dt/ticks;
    Surface::Ground floor{};
    for(int j=0;j<ticks;j++){
       float diff=turn(angle,heading),change=limit(diff,-tick*(horse?81:42),tick*(horse?81:42));
       bool aligned=fabsf(diff)<.008f;
       float yaw=aligned?angle:heading+change;
       float stepLength=0;V2 p=a;
       if(aligned){
          float remaining=hi(0.f,length-m.progress);
          float acceleration=horse?2.44f:1.33f;
          float cruiseSpeed=(horse?3.68f:1.67f)*book.pace();
          float brake=sqrtf(2*acceleration*remaining);
          m.rate=lo(m.rate+acceleration*tick,lo(cruiseSpeed,hi(.072f,brake)));
          stepLength=lo(remaining,m.rate*tick);
          p=remaining-stepLength<.00005f?b:a+(b-a)*((m.progress+stepLength)/length);
       }else m.rate=0;
       if(!surface.grade(roads,m.type,p,yaw,floor,body.z-m.eyes())){
          stopGuide("前方太窄，已停下。可接手或换一条路");out.tick(0,.17f,35);return;
       }
       m.progress+=stepLength;m.pitch=smooth(m.pitch,floor.pitch,tick,9.3f);m.lift=floor.lift;
       heading=deg(yaw);moveTo(addZ(p,floor.ground+m.eyes()));
       float d=stepLength+fabsf(change)*D2R*(horse?.55f:1.32f);
       m.phase+=d*2*PI/(horse?lo(3.21f,1.54f+m.rate*.226f):1.47f);clop(d,sound);
       if(aligned&&m.progress+.00005f>=length){
          int reached=m.goal++;m.progress=0;m.rate=0;
          if(m.goal>=current.line.n){
             stopGuide(byHand()?"已到终点　·　翻掌可下马或下轿":horse?"已到终点　·　按 B 下马":"已到终点　·　按 B 下轿");
             out.tick(0,.24f,39);return;
          }
          for(int i=1;i<current.n-1;i++)if(reached==current.offsets[i]){
             m.wait=1.12f;notice.say(time,1.56f,"第 %d 站　·　稍停后继续",i+1);out.tick(0,.15f,24);
          }
          return;
       }
    }
 }
