// Methods of Travel. Keep the wearer's real pose independent from the
// animation of the saddle, the bearers' shoulders and the hull of a boat.
 bool mounted()const{return mount.riding();}
 bool sitting()const{return mount.resting();}
 int available()const{
    if(kind!=Land||ring>=0||sitting()||mounted()||feet.jumping())return -1;
    for(int j=0;j<count(chairs);j++){
       const Chair& s=chairs[j];V2 gap=body.xy()-s.at.xy();
       if(gap.len()>s.radius||fabsf(body.z-HGT-s.floor)>.51f)continue;
       if(j?gap.y>-.07f:gap.y<-.54f&&fabsf(gap.x)<1.47f)return j;
    }
    return -1;
 }
 bool sit(int j){
    if(j<0||j>=count(chairs))return false;
    const Chair& s=chairs[j];
    if(available()!=j){
       V2 p=j?V2{-733.91f,-179.97f}:V2{-708.21f,-596.f};
       if(!roads.fits(p,s.floor))return false;
       go({addZ(p,s.floor+HGT),j?180.f:0.f,0,0},where(j?"tianguang":"zhengda"));
    }
    seatStart=save();mount={};mount.seat=j;heading=s.heading;
    body=s.at+up*.846f;recenter(heading);fade=1;
    notice.say(time,2.21f,byHand()?"已落座　·　翻掌起身":j?"临窗落座　·　B 或推摇杆起身":"正大光明　·　B 或推摇杆起身");
    return true;
 }
 void leaveVehicle(){
    if(sitting()){
       mount={};body=seatStart.at.p;recenter(seatStart.at.yaw);
       notice.until=0;return;
    }
    if(!mounted())return;
    float floor=roads.step(body.xy());V2 p=body.xy();
    if(!roads.fits(p,floor)){
       int i=roads.snap(p,false,5,0,true);if(i<0)return;
       p=centerOf(i);floor=roads.step(p);
    }
    bool horse=mount.horse();mount={};body=addZ(p,floor+HGT);recenter(centralHeading());
    notice.say(time,1.4f,horse?"已下马":"已下轿");
 }
 bool takeRide(int type,bool court=false){
    if(type<0||type>=count(hulls)||!surface.ensure())return false;
    if(!court&&(kind!=Land||ring>=0||sitting()||feet.jumping()))return false;
    V2 from=court?V2{-720.31f,-632.04f}:body.xy();
    float floor=roads.step(from);float dir=court?17.f:centralHeading();
    if(!court&&fabsf(body.z-(mounted()?mount.eyes():HGT)-floor)>.45f)return false;
    Surface::Ground contact{};V2 result{};float a=dir;
    auto attempt=[&](V2 p,bool many){
       const float guess[]={0,27,-27,54,-54,90};
       for(int k=0;k<(many?6:3);k++){
          a=deg(dir+(many?guess[k]:float(k*45)));
          if(surface.grade(roads,type,p,a,contact)){result=p;return true;}
       }
       return false;
    };
    bool ok=attempt(from,true);
    for(float dist=.63f;!ok&&dist<=(court?7.51f:3.5f);dist+=.59f){
       for(int j=0;j<16&&!ok;j++){
          auto p=from+bearing(dir+22.5f*j)*dist;float z=floor;
          if(!roads.walkLine(from,p,z,false,.31f))continue;
          ok=attempt(p,false);
       }
    }
    if(!ok)return false;
    int siteID=court?where("zhengda"):site;
    go({addZ(result,contact.ground+HGT),a,0,0},siteID,court);
    trail=-1;mount.type=type;heading=a;mount.lift=contact.lift;mount.pitch=contact.pitch;
    body.z=contact.ground+mount.eyes();recenter(a);
    notice.say(time,2.85f,byHand()?"%s　·　左手中指捏住掌方向，翻掌%s":"%s　·　左摇杆掌方向，按 B %s",mounts[type],mount.horse()?"下马":"下轿");
    return true;
 }
 #include "rideguide.hpp"
 void drive(float dt,V2 stick,Response& out,Sound& sound){
    auto& m=mount;auto& r=feet.run;
    bool horse=mount.horse(),key=hands[0].hit(SprintKey)||hands[1].hit(SprintKey);
    if(m.guiding){
       if(!hands[0].tracked&&!hands[1].tracked){stopGuide("追踪中断，已停下");return;}
       if(stick.len()>.23f||key||r.pace)stopGuide("已接手");
       else{followRoad(dt,out,sound);return;}
    }
    if(!walkingHand()){m.rate=m.steer=0;r.stop();return;}
    int start=r.advance(hands[0].stick,time,heading,byHand()?0:book.controls.forward,key);
    if(start){out.tick(0,.21f,27);if(start<0)m.rate=0;}
    if(r.brake)stick={};else if(r.pace)stick.y=1;
    float boost=effort(r.pace==2,dt,horse?.043f:.061f);
    float speedLimit=horse?3.33f+boost*3.78f:1.55f+boost*.96f;
    float target=stick.y*(stick.y<0?(horse?1.67f:.83f):speedLimit);
    float accel=(target*m.rate<0?1.65f:1)*(horse?(target?3.6f:4.11f):(target?1.81f:2.54f));
    int ticks=hi(1,int(ceilf(dt*(hi(fabsf(target),fabsf(m.rate))+2.46f)/.065f)));
    float stepTime=dt/ticks,distance=0;
    for(int k=0;k<ticks;k++){
       m.rate+=limit(target-m.rate,-accel*stepTime,accel*stepTime);
       m.steer=smooth(m.steer,stick.x,stepTime,7.6f);if(fabsf(m.steer)<.003f&&!stick.x)m.steer=0;
       float turnBy=m.steer*stepTime*(horse?85-4.6f*fabsf(m.rate):m.type==3?48:36);
       float d=stepTime*m.rate;if(!d&&!turnBy)continue;
       auto attempt=[&](float angle,float length){
          auto dir=deg(heading+angle);V2 p=body.xy()+bearing(dir)*length;
          Surface::Ground z;
          if(!surface.grade(roads,m.type,p,dir,z,body.z-m.eyes()))return false;
          m.pitch=smooth(m.pitch,z.pitch,stepTime,9.3f);m.lift=z.lift;
          heading=dir;moveTo(addZ(p,z.ground+m.eyes()));
          float stride=fabsf(length)+fabsf(angle)*D2R*(horse?.55f:1.32f);
          m.phase+=(length<0?-1:1)*stride*2*PI/(horse?lo(3.21f,1.54f+fabsf(m.rate)*.226f):1.47f);
          distance+=stride;return true;
       };
       if(attempt(turnBy,d))continue;
       if(turnBy&&d&&attempt(turnBy,0)){m.rate=0;r.stop();continue;}
       if(turnBy&&d&&attempt(0,d)){m.steer=0;continue;}
       m.rate=m.steer=0;r.stop(r.pace>0);if(time-m.blink>1.7f){m.blink=time;out.tick(0,.22f,42);}break;
    }
    clop(distance,sound);
 }
 void setSail(float dt){
    if(!sailing()||!book.sailOn){sailLift=0;return;}
    bool open=fold<.16f&&fabsf(speed)>.04f;
    V2 course=bearing(heading)*(speed<0?-1:1);float lookahead=8+fabsf(speed)*.76f;
    for(float d=-2;d<lookahead;d+=.48f){
       V2 p=body.xy()+course*d;int k=cell(p);
       if(k<0||roads.water[k]<=176||roads.solid(k,.92f,3.94f)){
          if(d<3.3f){sailLift=0;return;}
          open=false;break;
       }
    }
    sailLift=limit(sailLift+dt*(open?.84f:-2.25f),0.f,1.f);
 }
