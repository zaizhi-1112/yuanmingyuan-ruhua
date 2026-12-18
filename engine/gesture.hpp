#pragma once
namespace ru {
inline void UI::bareTick(const Input& raw){
 auto& f=fingers;
 bool fresh=raw.natural!=f.usingHands;
 bool lost=false;
 for(int i=0;i<2;i++)if(physical.hand[i].bare&&!raw.hand[i].tracked)lost=true;
 if(fresh||raw.reset||!raw.focused||lost){
    if(fresh||lost){
       armed=-1;drag={};pad.grasp=-1;tea.owner=-1;silk.owner=-1;
       if(!v.touring()||v.manual)v.stopMotion();
       if(v.mount.guiding&&!raw.hand[0].tracked&&!raw.hand[1].tracked)v.stopGuide("追踪改变，已停下");
    }
    if(fresh){
       // Neither a fading oar nor the old finger curl belongs to the new device.
       grips.reset();palms.reset();guardSticks=true;f.since=v.time;f.entered=raw.natural;
    }
    f.held=f.pendingWalk=f.walking=false;f.side=-1;f.amount=0;
 }
 f.usingHands=raw.natural;
}
inline void UI::beginBare(bool first){
 auto& f=fingers;f.offered=true;f.step=0;f.needOpen=false;f.amount=0;f.held=false;f.side=-1;
 f.since=v.time;v.notice.until=0;
 if(first){pages=0;pad.inBook=false;pad.observing=false;}
 show(BareGuide,!first);
}
inline void UI::barePractice(int a,int side,Response& out){
 auto& f=fingers;
 if(mode==BareGuide){
    if(a==6||a==7){
       if(a==7&&f.step==4)v.book.journal.handStep=0;
       v.book.handsDone=v.book.dirty=true;close();
       if(a==7)show(PalmMenu,false);
       return;
    }
    if(a==5){f.step=hi(0,f.step-1);}
    else if(a==f.step||a==4)f.step=lo(f.step+1,4);
    v.book.journal.handStep=f.step;v.book.dirty=true;
    f.beat=v.time;f.held=false;f.side=-1;f.needOpen=true;f.amount=0;needSync=true;
    out.tick(side,.18f,21);return;
 }
 if(a==10){v.book.journal.handStep=0;v.book.dirty=true;beginBare(false);return;}
 if(a==11){close();back();return;}
 if(a==12){close();if(v.ring>=0)v.stepInside();else if(v.mount.horse())v.rideJump(out,side);else v.jump(out,side);return;}
 if(a==13){close();if(!v.feet.jumping())v.feet.low=!v.feet.low;return;}
 if(a==14||a==15){
    close();v.stopMotion();auto& r=v.feet.run;
    r.course=v.mounted()?v.heading:v.centralHeading();r.pace=a-13;
    v.notice.say(v.time,2.7f,a==15?"开始跑　·　翻掌或收手停下":"开始走　·　翻掌或收手停下");return;
 }
 if(a==16){close();if(clip.active())press({StopShoot},{},side,out);else camera.request(0,v);return;}
 if(a==17){close();v.recenter(v.mounted()||v.sitting()||v.sailing()?v.heading:v.centralHeading());return;}
 if(a==18){close();if(v.flying()||(!v.touring()&&!v.mounted()))v.fly();return;}
}
inline bool UI::bareInput(const Input& in,Response& out){
 auto& f=fingers;
 int flip=-1;for(int i=0;i<2;i++)if(in.hand[i].hit(PalmKey))flip=i;
 if(flip>=0){
    if(armed>=0){armed=-1;v.notice.until=0;}
    else if(mode==BareGuide)barePractice(7,flip,out);
    else if(mode==TryPad||mode==AssignKey){pad.pair=-1;back();}
    else if(windowed()&&small)parkWindow();
    else if(open())back();
    else{
       v.notice.until=0;pages=0;show(PalmMenu,false);f.since=v.time;
    }
    setupPage();return true;
 }
 if(mode!=BareGuide)return false;
 if(in.back||in.hand[0].hit(Second)||in.hand[1].hit(Second)){
    barePractice(6,hand,out);setupPage();return true;
 }
 if(f.needOpen){
    if(!(in.hand[0].buttons|in.hand[1].buttons))f.needOpen=false;
    return true;
 }
 if(f.step==3){
    auto& left=in.hand[0];
    if(!left.tracked){f.held=false;f.amount=0;return false;}
    if(left.hit(Select)&&(!hit[0].board||hit[0].key.op==Empty)){
       f.held=true;f.amount=0;
    }
    if(!f.held)return false;
    if(left.held(Select))f.amount=sat(f.amount+in.dt/.45f);
    else{
       if(f.amount>=1)barePractice(3,0,out);
       f.held=false;f.amount=0;
    }
    return true;
 }
 if(f.step!=2)return false;
 for(int j=0;j<2;j++){
    auto& h=in.hand[j];if(!h.bare)continue;
    if(h.hit(Grab)){f.held=true;f.side=j;}
    if(f.side!=j||!f.held)continue;
    if(h.held(Grab))f.amount=hi(f.amount,h.stick.len());
    if(h.upEdge(Grab)){
       if(f.amount>=.44f)barePractice(2,j,out);
       f.side=-1;f.held=false;
    }
 }
 return false;
}
inline void UI::barePage(){
 auto& f=fingers;
 page.rect({0,0,panelW,panelH},base,39,.974f);
 if(mode==PalmMenu){
    bool onFoot=!v.mounted()&&!v.sitting()&&!v.touring()&&!v.flying()&&v.ring<0;
    bool autoGo=(onFoot&&!v.book.jumpOnly)||v.mounted();
    page.text("掌上游园",48,66,47,snow,0,247);
    page.text("翻掌返回",311,68,30,skyblue,0,413);
    buttonAt({742,27,193,81},"手势练习",{HandChoice,10},Quiet,31);
    buttonAt({954,27,193,81},"收起",{Close},Chosen,34);
    auto cell=[&](int j,const char* title,Action act,Style style=Plain,bool ready=true){
       buttonAt({43+279.f*(j%4),137+151.f*(j/4),266,134},title,act,style,39,ready);
    };
    cell(0,"游园册",{Open,Home},Accent);cell(1,"全园地图",{Open,Chart});
    cell(2,"望远镜",{Telescope},Chosen);cell(3,clip.active()?"结束录像":"拍一张",{HandChoice,16});
    if(v.mount.sedan()){
       auto& m=v.mount;
       if((m.planned()&&(!m.guiding||(m.diverted&&!m.returning)))||(!m.guiding&&m.leg))
          cell(4,m.planned()?"回原路线":"继续",{SwitchSedan},Accent);
       else cell(4,"看前方",{HandChoice,17});
       if(m.guiding)cell(5,"停在这里",{PauseSedan},Chosen);
       else cell(5,"指路",{Close},Chosen);
       cell(6,"规划路线",{MapMode,3+Surface::style(m.type)});
       cell(7,"下轿",{Stand});
    }else if(v.mount.guiding||v.mount.planned()){
       if(v.mount.guiding)cell(4,"停在这里",{PauseSedan},Accent);
       else cell(4,"回原路线",{SwitchSedan},Accent);
       cell(5,"看前方",{HandChoice,17});
       cell(6,"换路线",{MapMode,3+Surface::style(v.mount.type)});
       cell(7,v.mount.horse()?"下马":"下轿",{Stand});
    }else if(v.sailing()||v.kind==OnRoute){
       cell(4,v.manual&&v.hasCourse()?"回原路线":v.paused?"继续":"暂停",{Hold},Chosen,!v.arrival);
       cell(5,"掉头",{TurnBoat},Plain,!v.manual&&!v.joining);
       cell(6,"看前方",{HandChoice,17});
       cell(7,v.sailing()?"上岸":"停步",{HandChoice,11},Accent);
    }else if(v.ring>=0||v.sitting()||v.flying()){
       cell(4,v.ring>=0?"走入园中":v.sitting()?"起身":"返回地面",{HandChoice,v.ring>=0?12:11},Accent);
       if(v.ring>=0)cell(5,"返回地面",{HandChoice,11});else cell(5,"看正前方",{HandChoice,17});cell(6,"十三景",{Open,Scenery});cell(7,"十一环景",{Open,Spheres});
    }else{
       cell(4,v.mounted()?"启程":"自动走",{HandChoice,14},Plain,autoGo);
       cell(5,v.mounted()?"加快":"自动跑",{HandChoice,15},Plain,autoGo);
       if(v.mounted()){
          cell(6,"跳一下",{HandChoice,12});
          cell(7,v.mount.horse()?"下马":"下轿",{HandChoice,11},Accent);
       }else{
          cell(6,"跳一下",{HandChoice,12},Plain,!v.book.jumpOnly&&!v.feet.low);
          cell(7,v.feet.low?"站起来":"蹲下来",{HandChoice,13});
       }
    }
    cell(8,"舟马出行",{Open,Outing});cell(9,"换装留影",{Open,Portrait});
    cell(10,onFoot?"升空":"游览路线",onFoot?Action{HandChoice,18}:Action{Open,Trails});
    cell(11,"设置",{Open,Settings});
    const char* tip=v.mount.sedan()?"食指捏合指路　·　翻掌下轿":v.mount.horse()?"左手中指捏住前推疾驰　·　翻掌选跳跃":v.sailing()?"中指捏住，向后划桨":v.flying()?"左手控制方向，右手上下调高度":
      v.ring>=0?"食指捏合，点选景中的标记":"左手食指捏住走，转头拐弯，松开停。右手点地传送。";
    page.text(tip,595,671,32,skyblue,.5f,1082);
    page.text(v.mount.sedan()?"沿选好的路线行进，途中点地面可改道":onFoot?"自动走跑时，转头拐弯，翻掌停下":"食指捏合点选　·　翻掌或收手停下自动走跑",595,726,29,water,.5f,1100);
    return;
 }
 int n=f.step;
 static constexpr const char* names[]={"捏合点选","移动面板","用手控制方向","手势走路","翻掌呼出菜单"};
 static constexpr const char* hints[]={"用一只手指向右边的花，再让食指和拇指轻碰一下。","指向下方的横条，食指和拇指捏住，拖到舒服的位置再松开。","中指和拇指捏住。左手往前推，或右手往旁边挪，再松开。","左手拇指和食指捏住半秒。看到圆点走到头，再松开。","张开手，把手掌转向自己，停一下。左右手都可以。"};
 static constexpr const char* extra[]={"用右手食指和拇指点地传送。左手捏住走。","捏住时可以把整块面板挪开，松开后留在原处。","走路时松手就停。右手上下挪动还可以蹲下或起身。","转头拐弯，松开停。想一直走，翻掌选「自动走」。","游园时翻掌打开快捷菜单，已经打开面板时翻掌返回。"};
 page.text("手势练习",48,64,40,snow,0,207);
 for(int i=0;i<5;i++){
    page.rect({276+i*83.f,60,69,9},i<=n?water:border,4);
 }
 buttonAt({986,28,240,80},"直接入园",{HandChoice,6},Chosen,34);
 page.rect({45,132,1181,2},border);
 page.text(names[n],57,218,54,gold,0,659);
 page.paragraph(hints[n],58,288,636,37,3);
 page.paragraph(extra[n],58,465,636,31,2);
 float x=963,y=346;
 bool on=zone({755,174,415,344},{HandChoice,0},n==0);
 page.rect({755,174,415,344},on?cool:dusk,42);
 if(n==0){
    for(int i=0;i<8;i++){
       float a=i*PI*.25f+.19f;
       page.disk(x+cosf(a)*58,y-21+sinf(a)*58,36,on?apricot:0xec9585);
    }
    page.disk(x,y-21,38,gold);
    page.text(on?"轻捏一下":"点亮这朵花",x,472,32,on?water:snow,.5f,390);
 }else if(n==1){
    page.rect({840,229,246,149},satin,22);
    page.rect({885,401,156,18},drag.owner>=0?water:gold,9);
    page.text(drag.owner>=0?"移动后松开":"拖动面板下方横条",x,475,32,water,.5f,410);
 }else if(n==2){
    V2 p=f.side>=0?physical.hand[f.side].stick:V2{};
    page.disk(x,y-24,115,satin);page.disk(x,y-24,58,cool);
    page.disk(x+p.x*98,y-24-p.y*98,26,f.amount>=.44f?water:gold);
    page.text(f.amount>=.44f?"现在松手":f.held?"再挪动一点":"捏住后移动光点",x,475,32,water,.5f,410);
 }else if(n==3){
    page.rect({803,311,320,19},cool,9);
    page.rect({803,311,320*f.amount,19},water,9);
    page.disk(803+320*f.amount,320,24,f.amount>=1?water:gold);
    page.text(f.amount>=1?"现在松手":"左手食指捏住",x,465,36,water,.5f,406);
 }else{
    float q=hi(physical.hand[0].fingers.facing,physical.hand[1].fingers.facing);
    page.disk(x,y-23,108,cool);page.disk(x,y-23,26+q*76,water);
    page.text("掌心朝向自己",x,475,32,water,.5f,410);
 }
 buttonAt({47,574,227,83},"上一步",{HandChoice,5},Quiet,33,n>0);
 page.text("松开手指后再试下一次",635,617,31,skyblue,.5f,546);
 buttonAt({990,574,231,83},n<4?"跳过这步":"打开菜单",{HandChoice,n<4?4:7},Plain,34);
}
inline void UI::bareHint(){
 for(int j=0;j<2;j++){
    auto& h=v.hands[j];if(!h.bare||!h.tracked)continue;
    if(!open()&&h.held(Grab)&&!v.touring()&&v.ring<0&&silk.owner<0&&armed<0&&!v.sitting()&&!v.mounted()&&
       (!v.book.jumpOnly||j||v.flying())){
       // Keep the feedback on the palm that is actually steering.
       auto q=sign(h.handle.pos+up*.078f,v.head,.059f,.059f);
       page.use(q,128,128);
       page.disk(64,64,59,ink,.70f);
       page.line({20,64},{108,64},3,skyblue,.7f);
       page.line({64,20},{64,108},3,skyblue,.7f);
       auto s=h.stick;
       page.disk(64+s.x*42,64-s.y*42,13,!j&&v.boost>.56f?gold:water);
    }
    if(h.fingers.facing>.04f&&h.fingers.facing<1){
       auto pos=h.handle.pos+up*.122f;auto q=sign(pos,v.head,.145f,.036f);
       page.use(q,435,108);page.rect({0,0,435,108},ink,48,.96f);
       page.rect({27,78,382*h.fingers.facing,8},water,4);
       page.text(open()?"翻掌返回":"掌上游园",218,41,52,snow,.5f,410);
    }
 }
}
} // namespace ru
