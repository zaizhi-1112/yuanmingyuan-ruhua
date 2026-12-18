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
    if(mount.sedan())sedanTip();
    else notice.say(time,3.f,byHand()?"%s出发　·　翻掌可以停下":"%s出发　·　推左摇杆接手，按 B 停下",mounts[mount.type]);
    return true;
 }
 void sedanTip(){
    notice.say(time,4.3f,byHand()?(mount.planned()?"食指捏合指路　·　翻掌切回原路线":"食指捏合指路　·　翻掌下轿"):mount.planned()?"扳机指路　·　A 暂停或回原路线　·　B 停轿":"扳机点地指路　·　B 停轿，再按下轿");
 }
 void stopGuide(const char* message){
    if(!mount.guiding)return;
    porter.stop();mount.guiding=false;mount.rate=mount.steer=0;
    feet.run.stop();
    notice.say(time,2.26f,"%s",message);
 }
 // The map planner owns draft; the passenger's planner owns excursion.
 // While it computes we hold still, regardless of stick input.
 bool pointSedan(V2 target,bool returning=false){
    auto& m=mount;if((!m.sedan()&&!(returning&&m.horse()))||!network.ensure())return false;
    if((target-body.xy()).len()<(returning?.001f:.02f))return false;
    if(m.guiding)stopGuide("已停下");
    V2 pair[]={body.xy(),target};
    if(!porter.start(&roads,false,pair,2,{&network,&surface,m.type,heading,true}))return false;
    if(m.planned()&&!m.diverted){m.anchor=body.xy();m.diverted=true;}
    m.leg=0;m.distance=0;m.returning=returning;m.guiding=true;
    notice.say(time,1.7f,returning?"正在接回原路线":"正在检查沿途的路宽和转弯…");
    return true;
 }
 void switchSedan(){
    auto& m=mount;if(!m.sedan()&&!(m.horse()&&m.planned()))return;
    feet.run.stop();m.rate=m.steer=0;
    if(m.diverted&&m.planned()&&(!m.returning||!m.guiding)){
       if((body.xy()-m.anchor).len()>.001f){
          if(!pointSedan(m.anchor,true))stopGuide("换个落点");
          return;
       }
       porter.stop();m.diverted=m.returning=m.guiding=false;m.leg=0;
    }
    if(m.guiding){stopGuide("已停下");return;}
    if(!m.planned()&&!m.leg){sedanTip();return;}
    m.guiding=true;if(m.sedan())sedanTip();else notice.say(time,1.8f,"已回到原路线");
 }
 void clop(float d,Sound& sound){
    bool horse=mount.horse();
    if(mount.airborne())return;
    mount.beat+=d;
    if(mount.beat>(horse?.53f:1.36f)){
       mount.beat=0;
       if(sound.enabled)sound.mixdown.queue(cue(horse?"wood0":"silk0")+sound.dice()%5,
           horse?.19f:.105f,sinf(mount.phase)*.2f,horse?2950:4350,horse?.79f:.96f);
    }
 }
 void followRoad(float dt,Response& out,Sound& sound){
    auto& m=mount;
    if(!m.guiding)return;
    if(porter.alive){
       int status=porter.status();if(status==1)return;
       porter.stop();
       if(status!=2||porter.answer.line.n<2||!excursion.copy(porter.answer)){
          m.returning=false;stopGuide(m.horse()?"前方太窄，已停下。可接手或换一条路":"轿子过不去，点一处开阔的路面");return;
       }
       m.leg=1;m.distance=0;
       notice.say(time,1.75f,m.returning?"正在接回原路线":"轿夫正往这里走");
    }
    bool side=m.leg!=0;
    const Route& path=side?excursion:current;
    int& goal=side?m.leg:m.goal;float& progress=side?m.distance:m.progress;
    if(goal<=0||goal>=path.line.n){stopGuide("已停下");return;}
    if(!side&&m.wait>0){m.wait-=dt;return;}
    bool horse=m.horse();
    V2 a=path.line[goal-1].pos,b=path.line[goal].pos;
    float length=(b-a).len(),angle=(b-a).yaw();
    int ticks=hi(1,int(ceilf(dt/.014f)));float tick=dt/ticks;
    Surface::Ground floor{};
    for(int j=0;j<ticks;j++){
       float diff=turn(angle,heading),change=limit(diff,-tick*(horse?81:42),tick*(horse?81:42));
       bool aligned=fabsf(diff)<.008f;
       float yaw=aligned?angle:heading+change;
       float stepLength=0;V2 p=body.xy();
       if(aligned){
          float remaining=hi(0.f,length-progress);
          float acceleration=horse?2.44f:1.33f;
          float cruiseSpeed=(horse?3.68f:1.67f)*book.pace();
          float brake=sqrtf(2*acceleration*remaining);
          m.rate=lo(m.rate+acceleration*tick,lo(cruiseSpeed,hi(.072f,brake)));
          stepLength=lo(remaining,m.rate*tick);
          p=remaining-stepLength<.00005f?b:a+(b-a)*((progress+stepLength)/length);
       }else m.rate=0;
       if(!surface.grade(roads,m.type,p,yaw,floor,body.z-m.eyes(),true,m.airborne()?.65f:0)){
          stopGuide("前方太窄，已停下。可接手或换一条路");out.tick(0,.17f,35);return;
       }
       progress+=stepLength;m.pitch=smooth(m.pitch,floor.pitch,tick,9.3f);m.lift=floor.lift;
       heading=deg(yaw);moveTo(addZ(p,floor.ground+m.eyes()));
       float d=stepLength+fabsf(change)*D2R*(horse?.55f:1.32f);
       m.phase+=d*2*PI/(horse?lo(3.21f,1.54f+m.rate*.226f):1.47f);clop(d,sound);
       if(aligned&&progress+.00005f>=length){
          int reached=goal++;progress=0;m.rate=0;
          if(goal>=path.line.n){
             goal=0;
             if(side){
                if(m.returning){
                   m.diverted=m.returning=false;
                   notice.say(time,1.85f,"已回到原路线");
                }else stopGuide(m.planned()?(byHand()?"食指捏合指路　·　翻掌切回原路线":"扳机指路　·　A 暂停或回原路线　·　B 停轿"):"已到达，再点地面继续");
                out.tick(0,.19f,32);return;
             }
             stopGuide(byHand()?"已到终点　·　翻掌可下马或下轿":horse?"已到终点　·　按 B 下马":"已到终点　·　按 B 下轿");
             out.tick(0,.24f,39);return;
          }
          for(int i=1;i<path.n-1;i++)if(reached==path.offsets[i]){
             m.wait=1.12f;notice.say(time,1.56f,"第 %d 站　·　稍停后继续",i+1);out.tick(0,.15f,24);
          }
          return;
       }
    }
 }
