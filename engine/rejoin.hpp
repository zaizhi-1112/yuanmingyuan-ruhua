// Travel keeps the original route immutable. The short approach uses the
// passenger planner, which is idle on water. Map edits have their own planner.
 bool hasCourse()const{return touring()&&scheduled&&!arrival;}
 bool onCourse()const{return hasCourse()||mount.planned()||mount.guiding||mount.leg;}
 bool cruising()const{return mount.guiding||(hasCourse()&&(!manual||temporary||joining));}
 void pauseCourse(){
    paused=true;speed=slew=power=torque=0;temporary=false;
    rowing[0]=rowing[1]=false;
 }
 void stopApproach(){
    if(joining)porter.stop();
    joining=temporary=false;idle=0;
 }
 void approachFailed(){
    stopApproach();manual=true;pauseCourse();
    notice.say(time,3,"水路不通，划到开阔水面再回原路线");
 }
 void rejoin(){
    if(!hasCourse()||!sailing())return;
    stopApproach();pauseCourse();paused=false;
    // Find the closest forward point. Never skip a scheduled stop or
    // jump to a distant stretch where the route doubles back.
    V2 p=body.xy();float best=(current.position(at)-p).mag2();
    float cap=lo(current.length(),at+sqrtf(best)*1.6f+1.f);
    for(int i=1;i<current.n;i++){
       float s=current.line[current.offsets[i]].s;
       if(s>at+.001f){cap=lo(cap,s);break;}
    }
    joinAt=at;
    for(int i=1;i<current.line.n;i++){
       auto a=current.line[i-1],b=current.line[i];
       if(a.s>=cap)break;
       if(b.s<at)continue;
       V2 d=b.pos-a.pos;
       float t=sat(((p.x-a.pos.x)*d.x+(p.y-a.pos.y)*d.y)/hi(d.mag2(),.0000001f));
       float s=limit(a.s+(b.s-a.s)*t,at,cap);
       float dist=(p-current.position(s)).mag2();
       if(dist<best){best=dist;joinAt=s;}
    }
    if(best<.000004f){at=joinAt;manual=false;return;}
    // Merge ahead rather than spinning broadside for a few centimetres.
    float lead=lo(cap,joinAt+lo(2.4f,1.16f+sqrtf(best)));
    if(lead>joinAt&&roads.lane(p,current.position(lead),true,178))joinAt=lead;
    V2 pair[]={p,current.position(joinAt)};
    joining=true;joinProgress=0;manual=false;
    if(roads.lane(p,pair[1],true)){
       excursion.clear(true);
       if(!excursion.push(p)||!excursion.push(pair[1])){approachFailed();return;}
    }else if(!porter.start(&roads,true,pair,2)){approachFailed();return;}
    notice.say(time,1.7f,"正在接回原路线");
 }
 void approach(float dt){
    if(porter.alive){
       int status=porter.status();if(status==1)return;
       porter.stop();
       if(status!=2||porter.answer.line.n<2||!excursion.copy(porter.answer)){approachFailed();return;}
    }
    float left=hi(0.f,excursion.length()-joinProgress);
    float aim=left>.005f?excursion.yaw(joinProgress):current.yaw(joinAt);
    float delta=turn(aim,heading),yaw=deg(heading+limit(delta,-46*dt,46*dt));
    if(!roads.hullClear(body.xy(),yaw)){approachFailed();return;}
    heading=yaw;
    if(fabsf(delta)>6){speed=0;return;}
    if(left<=.005f){
       at=joinAt;joining=false;speed=0;
       notice.say(time,1.65f,"已回到原路线");return;
    }
    speed=lo(speed+dt*1.8f,lo(1.48f,sqrtf(3*left)));
    float s=lo(excursion.length(),joinProgress+speed*dt);
    auto p=excursion.position(s);
    if(!roads.hullClear(p,heading)||!roads.lane(body.xy(),p,true)){approachFailed();return;}
    joinProgress=s;moveTo(addZ(p,1.24f));
 }
 void toggleCourse(){
    if(!touring()||arrival)return;
    if(manual&&hasCourse())rejoin();
    else if(paused)paused=false;
    else pauseCourse();
 }
