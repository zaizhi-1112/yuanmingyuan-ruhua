// Methods of Travel. body is the eye at standing height on the walking
// surface. Only the rig gets the extra displacement, once per frame.
 float bent()const{return limit(rig.hub.z-raw.pos.z,-.33f,.98f);}
 BodyShape stance(V2 along={},float duck=-1.f)const{
    float yaw=head.f.yaw();
    V2 local=along.rot(-yaw);
    float lean=fabsf((head.pos.xy()-body.xy()).rot(-yaw).x);
    bool side=fabsf(local.x)>1.18f*fabsf(local.y)||lean>.13f||feet.tight;
    return {limit(HGT+.123f-bent()-(duck>=0?duck:feet.duck),.605f,2.17f),yaw,side};
 }
 bool canStep(V2 a,V2 b,float& floor)const{
    for(int i=0;i<nPeople;i++){
       auto& guest=company[i];
       if(guest.at.z<floor-.62f||guest.at.z>floor+2.53f)continue;
       float d=(guest.at.xy()-b).mag2();
       if(d<sq(guest.radius)&&d+1e-7f<(guest.at.xy()-a).mag2())return false;
    }
    auto shape=stance(b-a);
    if(roads.walkLine(a,b,floor,challenge(),.395f,&shape))return true;
    // Turn the shoulders into the passage without rotating the camera.
    // The same collision samples still cover the whole path and full height.
    if((b-a).mag2()<1e-10f||challenge())return false;
    shape.angle=(b-a).yaw()+90.f;
    shape.sideways=true;
    return roads.walkLine(a,b,floor,false,.395f,&shape);
 }
 bool safeHeight(float extra,float crouched)const{
    auto shape=stance({},crouched);float h=body.z-HGT;
    for(int j=0;j<=8;j++){
       V2 p=body.xy()+shape.point(j);
       if(roads.wall(p,h+.394f,h+shape.height+extra))return false;
    }
    return true;
 }
 void slowDown(bool brake=false){
    feet.run.stop(brake);velocity={};boost=0;
 }
 void jump(Response& out,int source){
    if(mounted()||sitting()||feet.jumping()||time-feet.lastJump<.39f||book.jumpOnly)return;
    if(feet.low||feet.duck>.12f){feet.low=false;return;}
    if(!safeHeight(.087f,feet.duck)){
       out.tick(source,.12f,18);return;
    }
    feet.lastFloor=body;feet.jumpSpeed=3.03f;feet.lastJump=time;
    out.tick(source,.27f,27);
 }
 void posture(float dt,V2 axis,Response& out,bool active){
    if(flying()||touring()||mounted()||sitting()||ring>=0)return;
    float down=axis.y;
    if(fabsf(down)<.26f)feet.tilted=false;
    if(active){
       bool request=hands[0].hit(CrouchKey)||hands[1].hit(CrouchKey);
       bool tilt=!feet.tilted&&fabsf(down)>.73f&&fabsf(down)>fabsf(axis.x)*1.2f;
       if((request||tilt)&&!feet.jumping()){
          feet.low=request?!feet.low:down<0;
          feet.tilted=true;out.tick(hands[0].hit(CrouchKey)?0:1,.125f,20);
       }
       if(hands[0].hit(JumpKey)||hands[1].hit(JumpKey))jump(out,hands[0].hit(JumpKey)?0:1);
    }
    // Lower the viewpoint only by the amount that physical crouching did
    // not already supply. Never compound the two into a below-floor pose.
    float goal=feet.low?hi(0.f,.766f-hi(0.f,bent())):0;
    float next=smooth(feet.duck,goal,dt,12.5f);
    if(fabsf(next-goal)<.003f)next=goal;
    if(next<=feet.duck||safeHeight(0,next))feet.duck=next;
    if(feet.jumping()){
       float elapsed=dt;
       while(elapsed>.00001f){
          float d=lo(.0125f,elapsed);elapsed-=d;
          float z=feet.rise+d*(feet.jumpSpeed-5.36f*d);
          feet.jumpSpeed-=10.72f*d;
          if(z>feet.rise&&!safeHeight(z,feet.duck)){feet.jumpSpeed=0;break;}
          if(z<=0){
             feet.rise=feet.jumpSpeed=0;
             auto box=stance();
             if(!roads.fits(body.xy(),body.z-HGT,false,challenge(),&box)){
                moveTo(feet.lastFloor);slowDown();fade=.45f;
             }
             out.tick(1,.18f,31);break;
          }
          feet.rise=z;
       }
    }
 }
 void runIntent(V2& stick,float dt,Response& out){
    auto& r=feet.run;
    if(book.jumpOnly||!walkingHand()){
       slowDown();stick={};return;
    }
    bool key=hands[0].hit(SprintKey)||hands[1].hit(SprintKey);
    int edge=r.advance(hands[0].stick,time,head.f.yaw(),byHand()?0:book.controls.forward,key);
    if(edge<0){velocity={};out.tick(0,.17f,25);}
    if(edge>0){
       out.tick(book.controls.swap?1:0,.27f,39);
       notice.say(time,1.46f,edge==2?"持续跑　·　回拨摇杆停下":"持续走　·　回拨摇杆停下");
    }
    if(r.brake)stick={};
    if(r.pace){
       if(byHand()){
          // Follow where the wearer looks while cruising. Ignore unstable
          // azimuth when looking straight down at a hand or straight up.
          if(head.f.xy().mag2()>.09f){
             float desired=head.f.yaw()+stick.x*82.f;
             float steer=turn(desired,r.course);
             r.course=deg(r.course+limit(steer*(1-expf(-10*dt)),-150*dt,150*dt));
          }
       }else{
          if(stick.y>.18f)r.course=head.f.yaw();
          r.course=deg(r.course+stick.x*dt*85);
       }
       stick=bearing(turn(r.course,head.f.yaw()));
    }
    if(feet.low||bent()>.37f){
       if(r.pace)slowDown();
       boost=0;return;
    }
    // Manual sprint is pressure-controlled. It never latches on release.
    V2 input=hands[0].stick;
    bool forward=!r.pace&&!r.brake&&input.y>.54f&&input.y>fabsf(input.x)*.78f;
    float demand=forward?ease((input.len()-.72f)/.19f):0;
    if(demand>0)stick=stick.unit()*mix(stick.len(),1.f,demand);
    effort(r.pace==2||demand>0,dt,.078f,r.pace==2?1.f:demand);
 }
 float effort(bool fast,float dt,float cost,float demand=1.f){
    if(fast&&!book.unlimited&&!tired){
       energy=hi(0.f,energy-cost*dt*demand);restAt=time+.93f;
       if(energy<=.0001f)tired=true;
    }
    if(fast&&tired){
       if(feet.run.pace==2)feet.run.pace=1;
       notice.say(time,1.9f,"慢走歇一歇　·　出行里可开无限体力");
    }
    float goal=fast&&!tired?demand*limit(energy*12,.1f,1.f):0;
    boost=smooth(boost,goal,dt,goal>boost?6.7f:9.8f);return boost;
 }
 bool leapStep(V2 q,V2 dest,float& z){
    if(!feet.jumping()||feet.rise<.155f)return false;
    auto shape=stance(dest-q);float base=body.z-HGT;
    int n=hi(1,int(ceilf((dest-q).len()/.075f)));
    for(int i=1;i<=n;i++){
       V2 p=q+(dest-q)*(float(i)/n);
       if(challenge()&&!roads.hallClear(p))return false;
       for(int j=0;j<9;j++){
          V2 test=p+shape.point(j);
          if(roads.wet(test)||roads.level(test)>base+feet.rise+.027f||
             roads.wall(test,base+feet.rise+.055f,base+feet.rise+shape.height))return false;
       }
    }
    z=base;return true;
 }
