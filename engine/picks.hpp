#pragma once
namespace ru {
inline void UI::openFilm(int at){
 if(docked(Watch)){
    raiseWindow(family(Watch));
    if(at==0&&!film.local)return;
 }
 if(!film.show(library.platform,v.head,at,v.book.sound)){
    v.notice.say(v.time,3,"短片没能打开，请回到册中再试");return;
 }
 show(Watch);if(at>=0)v.book.earn(Reel);
}
inline void UI::holdObject(int i){
 tea.select(i,v.head);show(Inspect);sound.effect("cup",.25f);
}
inline void UI::ringClick(int k){
 if(k<0||k>=count(hotspots)||v.ring<0)return;
 auto& p=hotspots[k];
 switch(p.action){
 case 0:
    if(places[p.arg].ring>=0)waiting=places[p.arg].ring;
    else v.visit(p.arg);
    break;
 case 1:v.stepInside();break;
 case 2:holdObject(0);break;
 case 3:v.puzzle(0);break;
 case 4:v.takeBoat(p.arg);break;
 case 5:v.view(p.arg);break;
 case 6:openFilm(p.arg);break;
 case 7:waiting=p.arg;break;
 case 8:
    leaf=p.arg;zoom=1;offset={};artSet=1;shelf=(leaf-shelves[1])/8;
    show(Print);break;
 }
}
inline void UI::selectCamera(int k){
 photo=wrap(k,count(cameras));
 if(v.ring>=0)photo=0;
 else{
    rememberPhoto=photo;
    if(clip.active()&&clip.lens.mode!=photo){clip.lens.mode=photo;clip.lens.anchored=false;}
 }
 if(!camera.phase||(camera.preview&&camera.phase==1))camera.request(photo,v,false);
}
inline void UI::press(Action key,const Hit& target,int side,Response& reply){
 int n=key.arg;float now=v.time;
 auto& book=v.book;
 auto& device=library.platform;
 if(key.op!=Empty)reply.tick(side,.224f,29);
 switch(key.op){
 case WindowRoute:courseAction();break;
 case WindowClose:close();break;
 case WindowPin:parkWindow();break;
 case WindowSize:
    if(small){largeWindow();needSync=true;}
    else parkWindow();
    break;
 case WindowMore:moreWindows();break;
 case DragBar:case GoOn:case Empty:break;
 case GuideKeys:
    if(mode==Welcome){
       pad.reference=!pad.reference;pad.grasp=-1;pad.released=false;pad.skipSide=-1;
       armed=-1;drag={};guardSticks=true;v.stopMotion();needSync=true;
    }
    break;
 case LookRoom:
    if(mode==Welcome&&showLook()){
       pad.peek=8;pad.grasp=-1;pad.released=false;drag={};armed=-1;pad.skipSide=-1;
       v.stopMotion();guardSticks=true;needSync=true;
    }
    break;
 case DialTime:turnDial(target.pixel,side,reply,true);break;
 case TimeSet:book.gardenTime.set(n);book.dirty=needSync=true;break;
 case TimeRate:book.gardenTime.speed(n);book.dirty=needSync=true;break;
 case CarryLamp:book.gardenTime.carry=!book.gardenTime.carry;book.dirty=needSync=true;break;
 case HandChoice:barePractice(n,side,reply);break;
 case SelectKey:case Rebind:case PairWith:case SwitchOption:case ResetKeys:
 case GuideStart:case PrevStep:case SkipStep:preference(key,side,reply);break;
 case Open:
    if(n==Saves&&!book.journal.recent.valid())checkpoint(true);
    if(n==Home){if(windowed()&&mode!=Home)moreWindows();else home();}
    else{
       if(n==Chart&&!docked(Chart)){chart.mode=0;chart.chosen=false;chart.change(0,{});}
       show(Page(n));
       if(n==Portrait)selectCamera(v.ring>=0?0:rememberPhoto);
    }
    break;
 case Begin:case Close:close();break;
 case Back:back();break;
 case PickLanguage:
    if(n>=0&&n<count(localeNames)){
       localeIndex=book.journal.language=n;book.dirty=true;v.notice.until=0;
       device.saveBook(book);back();
    }
    break;
 case MuteNotes:
    book.journal.hidden=book.journal.hidden==Journal::edition?0:Journal::edition;
    book.dirty=needSync=true;device.saveBook(book);break;
 case EnterGarden:
    if(!frontDoor)close();
    enterPark(n==1,n==0);checkpoint(true);break;
 case ReadSlot:{
    auto saved=n?book.journal.manual:book.journal.recent;
    if(saved.valid()){close();returnTo(saved);checkpoint(true);}
    break;
 }
 case WriteSlot:{
    if(book.journal.manual.valid()&&confirmSlot<=now){
       confirmSlot=now+4;needSync=true;break;
    }
    auto current=location();
    if(!current.valid()){v.notice.say(now,2,"请换个位置再保存");break;}
    confirmSlot=-1;book.journal.manual=current;book.dirty=needSync=true;
    checkpoint(true);v.notice.say(now,2,book.dirty?"保存失败，请重试":"已保存当前位置");break;
 }
 case Exit:checkpoint(true);quitting=!book.dirty;if(!quitting)v.notice.say(now,2,"保存失败，请重试");break;
 case ShowPage:
    if(mode==Gallery)shelf=wrap(shelf+n,(shelves[artSet+1]-shelves[artSet]+7)/8);
    else index=wrap(index+n,mode==Catalog?5:2);
    break;
 case Go:close();v.visit(n);break;
 case About:chosen=n;show(Details);break;
 case Recall:close();v.restore();break;
 case Recenter:close();v.recenter(v.centralHeading());v.notice.say(now,2,"视角已校准");break;
 case Ascend:close();v.fly();break;
 case ChooseTrail:close();v.journey(n,0);break;
 case NextStop:close();v.journey(v.trail,v.stage+n);break;
 case Immersive:close();waiting=n;v.notice.say(now,2,"正在展开原环景");break;
 case Leave:waiting=-1;close();v.leave();break;
 case EnterWorld:close();v.visit(n);break;
 case Play:openFilm(n);break;
 case Seek:{
    int start=n<0?int(sat((target.pixel.x-491)/590)*hi(0,film.length-80)):films[n].time*1000;
    film.command(device,true,start);break;
 }
 case Run:film.command(device,!film.playing,film.ended?0:-1);break;
 case ShowHere:{int id=films[film.chapter].id;close();v.visit(id);break;}
 case PageOf:artSet=n;shelf=0;break;
 case Look:
    leaf=n;offset={};zoom=1;
    for(int i=0;i<4;i++)if(leaf>=shelves[i]&&leaf<shelves[i+1])artSet=i;
    show(Print);break;
 case Flip:{
    int a=shelves[artSet],b=shelves[artSet+1];
    leaf=a+wrap(leaf-a+n,b-a);zoom=1;offset={};shelf=(leaf-a)/8;break;
 }
 case ToCamera:close();v.view(n);break;
 case MakeLarge:zoom=zoom>1?1:2.33f;offset={};break;
 case Hang:{
    hanging=n;auto basis=Pose::at(v.head.pos,v.head.f.yaw()+26,-1);
    pinned=ahead(basis,1.75f,-1,1.29f,.87f);
    close();v.notice.say(now,2,"画已挂在右侧，点画可收起");break;
 }
 case Unhang:hanging=-1;break;
 case PickUp:holdObject(n);break;
 case Observe:tea.sculpture(n,v.head);show(Inspect);sound.effect("cup",.15f);break;
 case Piece:tea.step(n,v.head);sound.effect("cup",.14f);break;
 case TapObject:case OpenLid:
    if(tea.id<2){
       tea.lid=!tea.lid;book.earn(Lid);sound.effect(tea.lid?"lid":"cup",.242f);reply.tick(side,.37f,51);
    }else tea.turnBy(.45f,.18f);
    break;
 case RestoreObject:tea.step(0,v.head);break;
 case ViewBody:if(tea.bronze>=0)tea.sculpture(tea.bronze,v.head,!tea.headOnly);break;
 case PlayClock:{
    close();v.trail=-1;fountain=frame.fountain=true;
    if(n>=0&&n<=noon){book.gardenTime.set(GardenTime::trial(n));book.dirty=true;}
    frame.clockFace=book.gardenTime.face();
    sound.next=0;book.earn(Waterworks);
    if(n>=0&&n<noon){
       auto& k=figures[n];V3 front=addZ(k.front,0);
       // Pick a clear shoulder view. Beyond the head, the waterway, the
       // neighbouring statue and its raised stone ledge must all be clear.
       V3 centre=k.at+up*1.047f;bool found=false;
       constexpr float angles[]={36,-36,48,-48,23,-23,58,-58};
       for(float radius=1.36f;!found&&radius<3.82f;radius+=.145f)for(float angle:angles){
          auto offset=front.rot(n%2?angle:-angle)*radius;
          auto eye=centre+offset;
          eye.z=hi(eye.z,v.roads.step(eye.xy())+HGT+.148f);
          if(eye.z>centre.z+.285f||!v.roads.fits(eye.xy(),eye.z-HGT,true))continue;
          bool clear=true;
          for(float d=.19f;d<radius-.59f;d+=.118f){
             V3 p=eye+(centre-eye)*(d/radius);
             if(v.roads.wall(p.xy(),p.z-.028f,p.z+.036f)){clear=false;break;}
          }
          if(!clear)continue;
          v.go({eye,(-offset).yaw(),0,1},42);
          found=true;break;
       }
       if(!found)v.visit(42);
       v.notice.say(now,2.42f,"%s试水　·　%s",zodiac[n],!found?"在池畔观赏":physical.natural?"点兽首切换　翻掌可落地":"点兽首切换　按 B 落地");
    }else{
       int point=v.roads.snap({558.75f,309.25f},false,3.f,0,true);
       if(point>=0){
          V2 location=centerOf(point);
          v.go({addZ(location,v.roads.step(location)+HGT),(V2{577,309}-location).yaw(),0,0},42);
       }else v.visit(42);
       v.notice.say(now,2.4f,"海晏堂　·　%02d:%02d　%s",book.gardenTime.minute()/60,book.gardenTime.minute()%60,book.gardenTime.sign());
    }
    reply.tick(side,.38f,38);break;
 }
 case Water:
    fountain=!fountain;frame.fountain=fountain;sound.next=0;book.earn(Waterworks);
    needSync=true;
    v.notice.say(now,1.83f,fountain?"水法开启":"水法暂歇");
    reply.tick(side,.41f,58);break;
 case Feed:{
    close();auto wet=originalRides[rides[0].first];
    float best=1.e5f;V3 corner{};V3 endpoint=addZ(wet,.02f);
    for(int i=0;i<24;i++){
       auto d=bearing(i*15.f);
       for(float s=2.8f;s<8;s+=.22f){
          auto p=wet+d*s;float z=v.roads.step(p);
          if(!v.roads.usable(cell(p),false)||!v.roads.fits(p,z)||z>2.65f)continue;
          V3 trial=addZ(p,z+HGT);
          bool clear=true;
          for(float m=.32f;m<s-.08f;m+=.21f){
             auto x=trial+(endpoint-trial)*(m/s);
             if(v.roads.wall(x.xy(),x.z-.044f,x.z+.044f)||v.roads.level(x.xy())>x.z){clear=false;break;}
          }
          if(clear&&fabsf(s-4.25f)<best){best=fabsf(s-4.25f);corner=trial;}
          if(clear)break;
       }
    }
    if(best<1.e5f)v.go({corner,(endpoint-corner).yaw(),-20,0},12);
    else v.visit(12);
    v.notice.say(now,4.1f,physical.natural?"指向水面　·　食指捏合唤鱼":"低头看水面　·　按扳机唤鱼");break;
 }
 case DirectSedan:
    if(!v.pointSedan(target.point.xy()))v.notice.say(now,2,"轿子过不去，点一处开阔的路面");
    break;
 case SwitchSedan:close();v.switchSedan();break;
 case PauseSedan:close();v.stopGuide("已停下");break;
 case TakeRide:case CourtRide:
    if(v.mount.type==n&&key.op==TakeRide){v.leaveVehicle();close();}
    else if(v.takeRide(n,key.op==CourtRide)){candidate=-1;close();}
    else if(key.op==CourtRide)v.notice.say(now,2.65f,"这里也放不下，请在地图上选宽阔的庭院");
    else candidate=n;
    break;
 case Endurance:book.unlimited=!book.unlimited;book.dirty=true;break;
 case Canvas:book.sailOn=!book.sailOn;book.dirty=true;if(!book.sailOn)v.sailLift=0;break;
 case Stand:v.leaveVehicle();close();break;
 case Settle:
    if(v.mount.seat==n){v.leaveVehicle();close();}
    else if(v.sit(n))close();
    else v.notice.say(now,2.15f,"先在座位前站稳，再试一次");
    break;
 case Launch:close();v.takeBoat(n);break;
 case Port:close();v.dockside(v.site);break;
 case TakeOver:v.takeOver();close();break;
 case Hold:v.toggleCourse();close();break;
 case TurnBoat:v.reverseRoute();close();break;
 case LandBoat:close();v.dismount();break;
 case FaceFront:close();v.recenter(v.heading);break;
 case ChangeRate:v.cruise=n==0?.62f:n==1?1.f:1.57f;break;
 case StartMaze:close();v.puzzle(n);break;
 case Clue:close();v.hint();break;
 case EndMaze:close();v.visit(where("maze"));break;
 case Role:book.role=n;book.dirty=true;selectCamera(photo?photo:2);break;
 case Preview:selectCamera(n);break;
 case TakePhoto:close();camera.request(n,v);break;
 case Shoot:{
    if(clip.busy())break;
    close();clip.begin(v,device,sound.mixdown.recording,n);break;
 }
 case StopShoot:clip.stop(sound.mixdown.recording);v.notice.say(now,2,"正在收好录像");break;
 case Option:
    if(n<2)book.jumpOnly=n;
    else if(n<5)book.tempo=n-2;
    else if(n<8)book.angle=n-5;
    else if(n<11)book.quality=n-8;
    else if(n==11){
       book.sound=!book.sound;sound.enabled=book.sound;
       if(film.active){film.audible=book.sound;film.command(device,film.playing);}
    }
    else if(n==12)book.buzz=!book.buzz;
    else if(n==13)book.shade=!book.shade;
    else if(n==14)book.labels=!book.labels;
    book.dirty=true;break;
 case MapMode:{
    if(mode!=Chart)show(Chart);
    v.endPlan();v.draft.clear(n==1);chart.mode=n;chart.chosen=false;
    v.transport=v.rideType(n);
    if(n>=3){
       if(v.addRideStop(v.body.xy(),v.mounted()?4.f:12.f)==1){
          chart.chosen=true;chart.pin=v.draft.last();chart.change(7.f/chart.zoom,chart.pin);
       }else chart.change(0,{});
    }else if(n){
       int k=v.resolve(v.body.xy(),n==1);
       if(k<0&&n==1){
          int idx=v.harbor(v.site);if(idx<0)idx=v.harbor();
          if(idx>=0)k=cell(ports[idx].wet);
       }
       if(k>=0&&v.append(centerOf(k),n==1)>0){
          chart.chosen=true;chart.pin=centerOf(k);chart.change(5/ chart.zoom,chart.pin);
       }
    }
    break;
 }
 case MapZoom:chart.change(n<0?.5f:n>0?2:0,chart.chosen?chart.pin:chart.centre);break;
 case MapMove:break;
 case MapSelect:
    if(n>0){chart.chosen=true;chart.nearby=n-1;chart.pin=places[n-1].center;}
    else mapPick(target.pixel);
    break;
 case MapHere:
    if(n>=0){
       chart.mode=0;chart.chosen=true;chart.nearby=n;chart.pin=places[n].center;show(Chart);
       chart.change(4.5f/chart.zoom,chart.pin);
    }else chart.change(6.f/chart.zoom,v.body.xy());
    break;
 case MapGo:
    if(n==0){
       if(chart.nearby>=0){close();v.visit(chart.nearby);}
       else if(v.landAt(chart.pin))close();
    }else if(n==1){
       bool done=chart.nearby>=0&&v.harbor(chart.nearby)>=0?v.dockside(chart.nearby):v.board(chart.pin,v.centralHeading());
       if(done)close();
    }else{
       int id=n==3?chosen:chart.nearby;
       auto p=n==3?places[id].center:chart.pin;p.x=limit(p.x,-1360.f,1288.f);p.y=limit(p.y,-1166.f,588.f);
       close();v.go({addZ(p,57),v.centralHeading(),-48,1},id);
    }
    break;
 case PlanTrip:
    if(chart.mode>=3&&v.draft.n<2&&!v.plan.alive){
       if(v.takeRide(v.transport,false,v.draft.n?&v.draft.stops[0]:nullptr))close();
       else{show(Outing);candidate=v.transport;}
       break;
    }
    if(chart.mode>=3?v.guideRide():v.launch(v.draft,v.draft.n==1,-1,v.centralHeading()))close();
    else v.notice.say(now,2.43f,"起点较窄，请重新选点");
    break;
 case Undo:
    if(v.plan.alive)v.endPlan();else v.draft.undo();
    chart.chosen=v.draft.n>0;chart.pin=v.draft.last();break;
 case Clear:v.endPlan();v.draft.clear(chart.mode==1);chart.chosen=false;break;
 case FindActor:{
    auto q=cast[n].center;bool found=false;
    for(int i=0;i<16&&!found;i++){
       V2 point=q.xy()+bearing(180+i*22.5f)*3.7f;
       float z=v.roads.step(point);
       if(!v.roads.fits(point,z)||fabsf(z-q.z)>1.4f)continue;
       close();v.go({addZ(point,z+HGT),(q.xy()-point).yaw(),0,0},nearest(q.xy()));found=true;
    }
    if(!found){close();v.view(11);}
    break;
 }
 case FollowActor:
    if(person>=0&&people.people[person].on)v.recenter((people.people[person].p-v.body).yaw());
    close();break;
 case Catch:{
    person=n;book.earn(Meeting);
    auto& actor=cast[n];snprintf(characterName,sizeof(characterName),"%s",actor.name);
    for(int i=int(strlen(characterName))-1;i>0;i--){
       char c=characterName[i];if(c!='.'&&(c<'0'||c>'9'))break;
       characterName[i]=0;
    }
    auto& guest=people.people[n];
    if(actor.kind<2&&now-guest.greet>5.8f){
       guest.greet=now;
       bool serves=actor.take==1||actor.take==2;
       v.notice.say(now,3.63f,serves?physical.natural?"中指捏合接茶　·　再点看景记":"奉茶人回礼　·　侧握把接茶，再点看景记":"点头回礼　·　再点一下看景记");
       reply.tick(side,.21f,31);
       break;
    }
    if(actor.kind==6){sound.effect("flap",.27f);auto s=people.people[n].p;if(s.z<1.36f)pond.pluck(addZ(s.xy(),.01f),now,false);}
    show(Meet);break;
 }
 case SetFoot:
    if(v.teleport(target.point.xy()))reply.tick(side,.35f,48);
    else v.notice.say(now,1.4f,"这里站不下，换个落点");
    break;
 case TapWater:{
    bool fish=target.point.z<.13f;
    pond.pluck(target.point,now,fish);sound.effect("drop",.41f,side?.32f:-.32f);
    if(fish)book.earn(Carp);
    reply.tick(side,.36f,38);break;
 }
 case Telescope:telescope(side,reply);return;
 case LiftSilk:silk.pinned[n]=!silk.pinned[n];silk.wait[n]=0;break;
 case Blocked:reply.tick(side,.1f,16);break;
 case Link:ringClick(n);break;
 }
 needSync=true;
}

// A continuous segment test catches the vertical rise at the bow.
// Testing a ray only at three heights missed the face between two steps.
inline bool crossesSkiff(V3 from,V3 to){
 V3 d=to-from;
 for(const auto& strip:skiffRails){
    float low=0,high=1;
    auto clip=[&](float x,float slope,float l,float h){
       if(fabsf(slope)<.000001f)return x>=l&&x<=h;
       float a=(l-x)/slope,b=(h-x)/slope;
       low=hi(low,lo(a,b));high=lo(high,hi(a,b));
       return low<=high;
    };
    if(clip(from.y,d.y,strip.nearY,strip.farY)&&clip(from.x,d.x,strip.left,strip.right)&&
       from.z+lo(d.z*low,d.z*high)<=strip.top)return true;
 }
 return false;
}
inline Hit UI::aim(int i){
 auto& h=v.hands[i];if(!h.tracked)return {};
 if(button[i].board)return button[i];
 auto ray=h.aim;
 if(open()){
    if(tea.active()){
       float d=sphereHit(ray,tea.item.pos,hi(.155f,.218f*tea.scale));
       if(d<5)return {{TapObject},d,ray.along(d),tea.id<2?physical.natural?"食指捏合揭盖或合盖":"按扳机揭盖或合盖":physical.natural?"中指捏合后转腕":"握住转腕"};
    }
    V2 uv;float dist=0;
    if(plane.aim(ray,uv,dist))return {{},dist,ray.along(dist),nullptr,uv,true};
    if(mode!=Welcome||pad.stage!=PadTest::landing||v.ring>=0||v.kind!=Land)return {};
 }
 if(v.ring>=0)return {};
 // This hand is busy with an oar. The other hand and all menu
 // controls remain independent, including while the wood returns.
 if(frame.boat&&grips.arms[i].phase>0)return {};
 Hit target{};target.depth=9999;
 auto find=[&](V3 p,float size,Action key,const char* label,float reach){
    if((p-ray.pos).len()>reach)return;
    float d=sphereHit(ray,p,hi(size,(p-ray.pos).len()*.036f));
    if(d>=target.depth)return;
    if(key.op!=Water||d>22)for(float k=.28f;k<d-.23f;k+=.17f){
       auto probe=ray.along(k);
       if(v.roads.wall(probe.xy(),probe.z-.036f,probe.z+.036f)&&probe.z>v.roads.level(probe.xy())+.29f)return;
    }
    target={key,d,ray.along(d),label};
 };
 find({735,321.887f,2.72f},2.88f,{Water},fountain?"暂歇水法":"开启水法",43);
 find({570.416f,308.764f,2.73f},1.61f,{Water},fountain?"暂歇水法":"开启水法",43);
 if(nearFountain(v.head.pos))for(int j=0;j<count(figures);j++){
    auto& b=figures[j];find(b.at+up*1.047f,.516f,{Observe,j},zodiac[j],29);
 }
 float reach=0;
 int curtain=silk.locate(ray,reach);
 if(curtain>=0&&reach<target.depth)target={{LiftSilk,curtain},reach,ray.along(reach),
    silk.pinned[curtain]?"放下帘子":physical.natural?"中指捏住上提　·　食指捏合掀帘":"侧握上提　·　扳机掀帘"};
 int item=Desk::at(ray,reach);
 if(item>=0&&reach<target.depth){
    bool clear=true;
    for(float k=.23f;k<reach-.37f;k+=.17f){
       auto x=ray.along(k);
       // Half-metre navigation cells merge the pen holder and the table.
       // Here the fine prop bounds above the tabletop are authoritative.
       V3 local=x-Desk::origin;
       if(local.z>-.031f&&local.z<.51f&&local.x>-.45f&&local.x<1.48f&&local.y>-2.78f&&local.y<-1.56f)continue;
       if(v.roads.wall(x.xy(),x.z-.018f,x.z+.018f)&&x.z>v.roads.level(x.xy())+.34f){clear=false;break;}
    }
    if(clear)target={{PickUp,item},reach,ray.along(reach),Desk::labels[item]};
 }
 for(int j=0;j<count(cast);j++){
    auto& person=people.people[j];if(!person.on)continue;
    int type=cast[j].kind;
    bool craft=type==3||type==5,tiny=type==4||type==6;
    V3 pos=person.p+up*(tiny?.06f:.38f);
    if((pos-ray.pos).len()<.31f)continue;
    bool known=v.time-person.greet<=5.8f,serves=cast[j].take==1||cast[j].take==2;
    const char* tip=craft?"看看园船":tiny?"看水边生灵":type==2?"看绞盘提水":
       serves?physical.natural?(known?"食指看景记　·　中指接茶":"食指问好　·　中指接茶"):(known?"扳机看景记　·　握把接茶":"扳机问好　·　握把接茶"):known?"看看他在做什么":"和园中人打招呼";
    find(pos,craft?.94f:tiny?.215f:.435f,{Catch,j},tip,craft?24:tiny?17:14);
 }
 int seat=v.available();
 if(seat>=0){
    // The low stool leaves only a hand's breadth to the front of the desk.
    // Target the cushion rather than the space above it and over the scroll.
    float d=seat?sphereHit(ray,chairs[seat].at+up*.018f,.225f)
                :sphereHit(ray,chairs[seat].at+up*.17f,.618f);
    if(d<target.depth)target={{Settle,seat},d,ray.along(d),seat?"在书案前坐下":"坐上御座"};
 }
 if(target.key.op!=Empty)return target;
 if(v.sitting()||v.mount.horse())return {};
 if(ray.f.z>-.044f||v.flying()||v.kind==OnRoute)return {};
 for(float d=.14f;d<(v.mount.sedan()?36.f:v.challenge()?8.f:14.f);d+=.114f){
    V3 x=ray.along(d);auto p=x.xy();int k=cell(p);if(k<0)return {};
    float floor=v.roads.level(p);bool water=v.roads.wet(p);
    if((!water&&x.z>floor+.295f&&v.roads.wall(p,x.z-.038f,x.z+.038f))||(v.challenge()&&!v.roads.hallClear(p))){
       if(d>.24f)return {{Blocked},d,x,"前方有阻挡"};
    }
    if(x.z>floor+.036f)continue;
    if(v.mount.sedan()){
       if((v.body.xy()-p).len()<.52f)return {};
       if(water||!v.roads.fits(p,v.roads.step(p)))return {{Blocked},d,x,"换个落点"};
       return {{DirectSedan},d,addZ(p,floor+.055f),"让轿夫去这里"};
    }
    if(water){
       V3 tap=addZ(p,floor+.012f);
       if(frame.boat){
          auto boat=Pose::at(addZ(frame.helm,0),frame.course,0);
          auto end=boat.local(tap-boat.pos);
          if(crossesSkiff(boat.local(ray.pos-boat.pos),end))return {};
          for(int side=-1;side<=1;side+=2){
             auto eye=v.head.pos+v.head.r*(.032f*side);
             if(crossesSkiff(boat.local(eye-boat.pos),end))return {};
          }
       }
       return {{TapWater},d,tap,floor>.13f?"轻点水面":"点水唤鱼"};
    }
    if(v.sailing())return {{Blocked},d,x,physical.natural?"翻掌选上岸":"按 B 靠岸"};
    float z=v.body.z-HGT;
    bool good=(v.body.xy()-p).len()>.39f&&!v.feet.jumping()&&v.canStep(v.body.xy(),p,z);
    return {{good?SetFoot:Blocked},d,addZ(p,(good?z:floor)+.052f),good?"松开落脚":"换个落点"};
 }
 return {};
}
inline void UI::worldPins(){
 if(hanging>=0&&v.ring<0){
    auto image=library.find(art[hanging].key);
    page.use(pinned,1200,809);Rect p{0,0,1200,809};
    bool on=zone(p,{Unhang});page.rect(p,ink,17,.976f);
    page.photo({13,13,1174,710},image,10,false);
    page.text(art[hanging].name,42,764,34,bright,0,800);
    page.text("点画收起",1150,764,32,on?water:skyblue,1);
 }
 if(v.ring>=0){
    auto& globe=panoramas[v.ring];
    for(int i=globe.first;i<globe.first+globe.np;i++)
       if(v.head.f.dot(gaze(hotspots[i].yaw,hotspots[i].pitch))>.08f)placePin(i);
 }
}
inline void UI::setupPage(){
 page.begin();button[0]=button[1]={};if(v.glass.on){hit[0]=hit[1]={};return;}
 if(!open()){worldPins();resumeButton();}
 paintDock();
 if(open()){
    if(windowed())paintWindow(-1);
    else{showPages();bar();}
 }
 for(int i=0;i<2;i++)hit[i]=aim(i);
}
inline void UI::interact(const Input& in,Response& reply){
 needSync=false;
 if(v.glass.on){optics(in,reply);return;}
 if(pad.peek>0){
    bool stop=in.back||!in.focused||in.reset||!showLook();
    for(auto& h:in.hand)if(h.down&(Select|First|Second|MenuKey|PalmKey))stop=true;
    pad.peek=stop?0:hi(0.f,pad.peek-in.dt);rescue=0;guardSticks=true;
    if(!pad.peek&&in.focused&&in.reset)centerBoard();
    setupPage();return;
 }
 if(!ready){
    ready=true;frontDoor=true;
    if(v.book.journal.hidden==Journal::edition)enterPark(false);
    else show(Release,false);
    setupPage();return;
 }
 if(in.natural&&!v.book.handsDone&&!fingers.offered&&v.book.journal.hidden!=Journal::edition&&((mode==Welcome&&pad.stage==0&&!pad.reference&&pad.done<0)||!open())&&
    in.focused&&(in.hand[0].tracked||in.hand[1].tracked)&&!clip.active())beginBare(true);
 if(!in.natural&&mode==BareGuide&&fingers.offered&&(in.hand[0].tracked||in.hand[1].tracked)){
    fingers.offered=false;learn();
 }
 if(fingers.entered&&in.natural&&in.focused&&!open()&&!v.glass.on&&v.kind==Land&&!v.sitting()&&!v.mounted()&&v.ring<0&&
    !v.book.jumpOnly&&!clip.active()&&in.hand[0].tracked&&!fingers.pendingWalk){
    if(v.book.journal.hidden!=Journal::edition&&v.time-fingers.since<9.f)
       v.notice.say(v.time,3.7f,"左手食指捏住走，转头拐弯，松开停。右手点地传送。");
    fingers.entered=false;
 }
 if(pad.confirmReset&&v.time>pad.timer)pad.confirmReset=false;
 if(in.reset&&in.focused){
    armed=-1;tea.owner=-1;
    drag={};dialOwner=-1;if(open())centerBoard();

 }
 int state=v.checkPlan();
 if(state==-1){chart.pin=v.draft.last();v.notice.say(v.time,2.9f,"这里没有通路，换个位置试试");}
 if(state==2){chart.chosen=true;chart.pin=v.draft.last();}
 if(waiting>=0){
    auto p=library.find(panoramas[waiting].key);
    if(p.w<0){v.notice.say(v.time,2.5f,"环景未能加载，请重选");waiting=-1;}
    else if(p.tex){v.panorama(waiting);waiting=-1;v.sync(in);}
 }
 if(!in.focused){dialOwner=-1;armed=-1;tea.owner=-1;drag={};pad.grasp=-1;setupPage();return;}
 if(v.hands[0].tracked||v.hands[1].tracked)lastTracked=v.time;
 if(mode==Chart){
    chart.push(curve(v.hands[0].stick),in.dt);
    float y=curve(v.hands[1].stick).y;
    if(fabsf(y)>.01f)chart.change(expf(y*in.dt*1.86f),chart.chosen?chart.pin:chart.centre);
 }
 if(mode==Print){
    auto p=curve(v.hands[0].stick);
    offset=offset+V2{p.x,-p.y}*(in.dt*.73f/zoom);
    zoom=limit(zoom*expf(curve(v.hands[1].stick).y*in.dt*1.76f),1.f,8.f);
 }
 if(mode==Inspect)tea.follow(v,reply,in.dt);
 int ctrl=-1;
 // Trigger and grip select a pointer. The idle ray of the other controller cannot steal focus.
 for(int i=0;i<2;i++)if(v.hands[i].down)ctrl=i;
 for(int i=0;i<2;i++)if(v.hands[i].down&(Grab|Select))ctrl=i;
 if(!v.hands[hand].tracked)hand=1-hand;
 if(armed>=0&&(in.back||(ctrl>=0&&v.hands[ctrl].hit(Second)))){
    armed=-1;v.notice.say(v.time,1.1f,"已取消传送");setupPage();return;
 }
 if(armed>=0&&(!v.hands[armed].tracked||ctrl>=0))armed=-1;
 if(ctrl>=0&&(v.hands[ctrl].down&(Select|Grab|First)))hand=ctrl;
 if(drag.owner>=0)hand=drag.owner;
 if(!frontDoor&&rescue>1.25f&&!pad.inBook&&mode!=TryPad&&mode!=AssignKey&&mode!=Welcome){
    rescue=-100;waiting=-1;rememberBoard=false;pages=0;show(Controls,false);reply.tick(hand,.37f,48);
 }
 setupPage();
 if(frontDoor){
    if(boardInput(in,reply))return;
    int side=ctrl>=0?ctrl:hand;
    auto& h=v.hands[side];
    if(in.back||h.hit(Second)||h.hit(PalmKey)||h.hit(MenuKey))back();
    else if(h.hit(Select)||h.hit(First)){
       auto target=hit[side];
       if(target.board&&target.key.op!=Empty)press(target.key,target,side,reply);
    }else if(h.hit(Click)||h.hit(AlignKey))centerBoard();
    setupPage();return;
 }
 if(mode==Welcome&&pad.reference){
    if(in.back){pad.reference=false;guardSticks=true;setupPage();return;}
    if(ctrl>=0&&v.hands[ctrl].hit(Select)){
       auto target=hit[ctrl];auto op=target.key.op;
       if(op==GuideKeys||op==LookRoom)press(target.key,target,ctrl,reply);
    }
    setupPage();return;
 }
 if(pad.inBook&&finishPage(in,reply))return;
 if((in.natural||mode==BareGuide)&&bareInput(in,reply))return;
 if(dialOwner>=0&&dialInput(in,reply))return;
 if(drag.owner<0&&hit[hand].layer>=0){
    auto& h=v.hands[hand];auto target=hit[hand];int i=target.layer;
    // Squeezing an oar or using the middle finger for locomotion may
    // cross a side window. Select is the deliberate pointing gesture.
    if(h.hit(Grab)&&!h.hit(Select)&&(v.sailing()||h.bare))return;
    if(h.hit(Select)||h.hit(First)||(h.hit(Grab)&&!h.bare&&!v.sailing())){
       if(target.key.op==WindowClose||target.key.op==Close){
          dismissWindow(i);reply.tick(hand);setupPage();return;
       }
       if(target.key.op==WindowRoute||target.key.op==Run||target.key.op==Seek||
          target.key.op==MakeLarge||target.key.op==Flip||target.key.op==Option||
          target.key.op==PageOf){
          press(target.key,target,hand,reply);
          setupPage();return;
       }
       raiseWindow(i);setupPage();
    }
 }
 if(boardInput(in,reply))return;
 if(mode==TryPad||pad.pair>=0){
    int remember=hand;if(ctrl>=0)hand=ctrl;
    tryPad(in,reply);hand=remember;if(needSync)setupPage();return;
 }
 if(mode==Welcome){
    int remember=hand;if(ctrl>=0)hand=ctrl;
    study(in,reply);hand=remember;
    if(needSync||v.changed){v.sync(in);setupPage();}
    return;
 }
 int source=ctrl>=0?ctrl:hand;
 auto& p=v.hands[source];auto& pick=hit[hand];
 if(pick.key!=hovering||hoverHand!=hand){
    hovering=pick.key;hoveredAt=v.time;hoverHand=hand;
    if(pick.board&&pick.key.op!=Empty&&v.time-leftTime>.096f){reply.tick(hand,.074f,12);leftTime=v.time;}
 }
 if(in.back||p.hit(Second)){
    if(waiting>=0){waiting=-1;v.notice.until=0;}
    else if(!open()&&v.feet.run.pace){v.slowDown(true);v.notice.until=0;reply.tick(source,.19f,34);}
    else if(open()||hanging>=0||v.ring>=0||v.sitting()||v.mounted()||v.touring()||v.challenge()||v.flying())back();
    else if(v.feet.low)v.feet.low=false;
    else v.notice.until=0;
    needSync=true;
 }else if(p.hit(MenuKey)){
    waiting=-1;if(small)parkWindow();else if(open())close();else home();
 }else if(p.hit(ContextKey)){
    if(v.ring>=0)v.stepInside();
    else if(v.challenge())v.hint();
    else if(v.touring())v.recenter(v.heading);
    else if(v.trail>=0)v.journey(v.trail,v.stage+1);
    else home();
    needSync=true;
 }else if(p.hit(ScopeKey)){telescope(source,reply);return;}
 else if(p.hit(TripKey))press({Open,Outing},pick,source,reply);
 else if(p.hit(MapKey))press({Open,Chart},pick,source,reply);
 else if(p.hit(JumpKey)&&v.ring>=0){v.stepInside();needSync=true;}
 else if(mode==Chart&&!pages&&(v.book.controls.convert(source,physical.hand[source].down)&MapKey)){close();}
 else if(p.hit(SettingsKey))press({Open,Settings},pick,source,reply);
 else if(p.hit(AirKey))press({Ascend},pick,source,reply);
 else if(p.hit(NextKey)){
    if(v.trail>=0)press({NextStop,1},pick,source,reply);
    else press({Go,wrap(v.site+1,count(places))},pick,source,reply);
 }else if(p.hit(First)){
    waiting=-1;
    if(open()&&pick.key.op!=Empty&&pick.key.op!=DragBar)press(pick.key,pick,source,reply);
    else if(!open())home();
    else if(!pick.board)centerBoard();
 }else if(p.hit(CaptureKey)){
    if(clip.active())press({StopShoot},pick,source,reply);else camera.request(0,v);
 }else if(p.hit(Click)||p.hit(AlignKey)){
    if(open()){
       if(source==0){if(small)parkWindow();else close();}else centerBoard();
    }else v.recenter(v.mounted()||v.sitting()?v.heading:v.centralHeading());
 }else if(p.hit(Select)){
    pressedAt=v.time;
    if(!pick.board&&hand==0&&in.natural&&p.bare&&!open()&&v.kind==Land&&!v.mounted()&&!v.sitting()&&v.ring<0&&!v.book.jumpOnly&&
       (pick.key.op==SetFoot||pick.key.op==Empty||pick.key.op==Blocked)){
       fingers.pendingWalk=true;v.stopMotion();v.notice.say(v.time,.51f,"捏住走　·　松开停");
    }else if(pick.key.op==SetFoot){armed=hand;reply.tick(hand,.16f,27);}
    else if(pick.key.op!=Empty)press(pick.key,pick,hand,reply);
 }else if(!open()&&!v.sailing()&&p.hit(Grab)){
    if(pick.key.op==LiftSilk){silk.grasp(pick.key.arg,hand,p);reply.tick(hand,.22f,26);return;}
    bool serving=pick.key.op==Catch&&(cast[pick.key.arg].take==1||cast[pick.key.arg].take==2);
    if(pick.key.op==PickUp||pick.key.op==Observe||serving){
       if(serving){people.people[pick.key.arg].greet=v.time;v.book.earn(Meeting);}
       press(serving?Action{PickUp,0}:pick.key,pick,hand,reply);
       tea.owner=hand;tea.hold=tea.item;tea.fist=p.handle;
       reply.tick(hand,.32f,38);
    }
 }else if(armed>=0&&v.hands[armed].upEdge(Select)){
    int j=armed;armed=-1;
    if(hit[j].key.op==SetFoot)press(hit[j].key,hit[j],j,reply);
    else v.notice.say(v.time,1.23f,"已取消传送");
 }
 if(v.changed&&v.ring<0)hanging=-1;
 if(needSync||v.changed){v.sync(in);setupPage();}
 if(!v.book.buzz)reply.buzz[0]=reply.buzz[1]=0;
 reply.quit=quitting;
}
// Sky artwork from the published page. Use the tracked basis directly:
// at the zenith, extracting yaw from a vertical direction can flip by 180°.
inline bool UI::skySignature(){
 if(open()||blocked||v.glass.on||waiting>=0||clip.active()||camera.phase||
    v.feet.run.pace||v.rowing[0]||v.rowing[1]||v.head.f.z<=.895f)return false;
 auto pic=library.find("zenith");
 if(!pic.tex)return false;
 float a=ease((v.head.f.z-.895f)/.068f);
 auto basis=v.head;basis.pos=basis.along(3.4f);
 page.use({basis,2.44f,1.83f},1000,750);
 page.rect({0,0,1000,750},0x092e38,0,.728f*a,0,{0,0,1,1},-4);
 page.photo({259,191,482,186.37f},pic,0,false,{0,0,1,1},a);
 auto label=[&](const char* s,float y,float size){
    page.text(s,500,y+2,size,0x0b2531,.5f,510,a*.73f);
    page.text(s,500,y,size,0xfff8df,.5f,510,a);
 };
 label("闯子勇闯 AGI",429,59);
 label("感谢您点进来体验",506,34);
 page.line({294,506},{339,506},2,0xffe3a8,.86f*a);
 page.line({661,506},{706,506},2,0xffe3a8,.86f*a);
 return true;
}
inline void UI::decorate(){
 if(v.glass.on){dial();return;}
 if(skySignature())return;
 auto& chosen=hit[hand];bool held=armed==hand;
 if(v.time>lastTracked+1.65f){banner("把手抬到眼前并张开，或拿起手柄",15,.93f);return;}
 if(physical.natural)bareHint();
 else if((mode==Welcome||pad.inBook||mode==TryPad||mode==Controls)&&!blocked)handLabels();
 if(blocked)return;
 if(waiting>=0){banner("正在展开原环景…",-19,.93f);return;}
 if(v.time<v.notice.until&&mode!=Welcome&&mode!=Watch&&mode!=Inspect&&mode!=Print){
    float pitch=open()?18.5f:v.onCourse()?-14.f:-19.f;
    banner(v.notice.line,pitch,.95f*sat((v.notice.until-v.time)*4.42f));return;
 }
 if(open())return;
 if(v.feet.run.pace){
    char line[512];
    const char* mode=v.feet.run.pace==2?(v.mounted()?(v.mount.horse()?"疾驰":"快行"):"跑"):"走";
    phrase(line,sizeof(line),"%s　·　%s",mode,physical.natural?"翻掌停":"回拨停");
    if(!physical.natural&&!v.book.unlimited&&v.feet.run.pace==2)phrase(line,sizeof(line),"%s　·　%d%%　·　回拨停",mode,int(v.energy*100+.5f));
    banner(line,-24,.74f);
 }
 if(clip.active()){
    char s[96];phrase(s,sizeof(s),"录制中　%02d 秒　·　开册结束录像",int(clip.elapsed));
    auto p=ahead(v.head,1.86f,17.8f,.735f,.074f);
    page.use(p,735,74);
    page.rect({0,0,735,74},ink,37,.79f);page.disk(45,37,11,coral);
    page.text(s,390,37,32,snow,.5f,620);
 }
 if(!v.rowing[0]&&!v.rowing[1]&&!v.hands[hand].held(Grab)&&chosen.hint&&((chosen.key.op==SetFoot||chosen.key.op==Blocked)?held:v.time-hoveredAt>.197f)){
    float d=limit(chosen.depth*.88f,.64f,2.34f);
    auto at=v.hands[hand].aim.along(d);
    if(chosen.key.op==DirectSedan)at=v.head.pos+(chosen.point-v.head.pos).unit()*d;
    V3 p=at+up*((chosen.key.op==DirectSedan?.145f:.086f)*d);
    float width=measure(chosen.hint,32)+72;
    auto plane=sign(p,v.head,width*d*.00069f,d*.053f);
    page.use(plane,width,76);page.rect({0,0,width,76},ink,34,.91f);
    page.text(chosen.hint,width*.5f,37,32,chosen.key.op==Blocked?apricot:gold,.5f);
 }
}
inline void UI::drawHands(){
 if(v.glass.on){palms.reset();brush.lastHand=brush.points.n;return;}
 for(int j=0;j<2;j++){
    auto& h=v.hands[j];
    if(!h.tracked||grips.arms[j].on||!physical.focused){palms.state[j].active=false;continue;}
    palms.track(j,h,j==hand&&(hit[j].board||armed==j||hit[j].key.op==TapWater),physical.dt,v.head,frame,frame.boat?&grips.arms[j]:nullptr);
    if(mode==Welcome&&!pad.reference&&pad.stage==2&&pad.grasp==j){
       const Pose& q=h.handle;V3 bud=q.point(0,.076f,.136f);
       brush.rod(q.pos,bud,.004f,.003f,water,water);
       for(int i=0;i<8;i++){
          float r=i*PI*.25f;
          V3 edge=(q.r*cosf(r)+q.f*sinf(r));
          auto tip=bud+edge*.041f+q.u*(i%2?.028f:.046f);
          brush.rod(bud,tip,.017f,.003f,0xf18e85,0xffdee3);
       }
       brush.bead(bud+q.u*.022f,.017f,gold);
    }
 }
 brush.lastHand=brush.points.n;
 if(open()&&physical.natural&&drag.owner<0){
    auto& second=v.hands[1-hand];auto& p=hit[1-hand];
    if(second.tracked&&p.board&&p.depth>.08f&&!second.held(Grab)){
       brush.bead(p.point,.0067f*p.depth,water,.79f);
    }
 }
 auto& h=v.hands[hand];if(!h.tracked)return;
 auto& target=hit[hand];
 if(!open()&&((hand==0&&fingers.pendingWalk)||(h.held(Grab)&&(h.bare||v.sailing()))))return;
 if(!open()&&frame.boat&&target.key.op==Empty)return;
 bool active=target.key.op!=Empty;
 if(open()||v.ring>=0||active||h.held(Select)){
    U32 col=target.key.op==Blocked?apricot:(target.key.op==SetFoot||target.key.op==DirectSedan)?water:gold;
    if((target.key.op==SetFoot||target.key.op==DirectSedan)&&!h.held(Select)&&!(h.bare&&hand==0&&!v.book.jumpOnly))brush.bead(target.point,.0074f*target.depth,water,.76f);
    else if(target.key.op!=Blocked||h.held(Select)){
       auto ray=h.aim;float reach=target.depth>0?target.depth:1.15f;
       if(palms.state[hand].active){
          bool touch=target.key.op==TapWater;
          if(touch||palms.state[hand].lift>.0001f){
             auto end=ray.along(reach);
             if(touch)ray.pos=palms.state[hand].joint[1][3];
             else ray.pos.z+=palms.state[hand].lift;
             V3 d=end-ray.pos;reach=d.len();
             if(reach>.008f)ray=Pose::at(ray.pos,d.yaw(),d.pitch());
          }
          float clear=0;
          for(auto& joints:palms.state[hand].joint)for(auto& p:joints)clear=hi(clear,ray.f.dot(p-ray.pos));
          float move=lo(clear,hi(0.f,reach-.067f));
          ray.pos=ray.along(move);reach-=move;
       }
       brush.ray(ray,reach,col,h.held(Select));
       // The selected marker changes colour. Let it cover the tip of
       // the ray so a centred pointer never crosses a character.
       if(target.key.op==Link)brush.lastHand=brush.points.n;
    }
    if(target.key.op==DirectSedan||(target.key.op==SetFoot&&h.held(Select)&&armed==hand)){
       brush.hoop(target.point,east,north,.228f,.036f,water);
       brush.hoop(target.point,east,north,.137f+.033f*sinf(v.time*4),.014f,snow,.87f);
    }
 }
}
} // namespace ru
