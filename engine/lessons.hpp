#pragma once
namespace ru {
inline void UI::prepareInput(const Input& src,Input& in){
 bareTick(src);
 physical=src;
 // A small tool keeps accepting its own controls, but pointing away and
 // starting to move leaves it beside the visitor without an extra click.
 if(small&&drag.owner<0&&src.focused&&!src.reset&&!guardSticks){
    bool walking=false,pointing=false;
    for(int i=0;i<2;i++){
       auto& p=src.hand[i];
       if(!p.tracked)continue;
       if(p.stick.mag2()>.096f||p.hit(Select)||p.hit(Grab))walking=true;
       V2 uv;float d;
       auto ray=v.rig.pose(p.aim);
       bool near=plane.aim(ray,uv,d,true)&&uv.x>=-.015f&&uv.x<=1.015f&&uv.y>=0&&uv.y<=1+126.f/panelH;
       if(near||(mode==Watch&&film.screen.aim(ray,uv,d))||hit[i].layer>=0)pointing=true;
    }
    if(walking&&!pointing){parkWindow();guardSticks=false;}
 }
 auto& f=fingers;
 if(f.pendingWalk){
    auto& left=src.hand[0];
    if(!src.natural||!src.focused||src.reset||!left.tracked||!left.held(Select)||
       src.back||src.hand[1].hit(PalmKey)||src.hand[1].hit(Select)||open()||v.glass.on||
       v.kind!=Land||v.mounted()||v.sitting()||v.ring>=0||v.book.jumpOnly||armed>=0){
       if(f.walking)v.stopMotion();
       f.pendingWalk=f.walking=false;
    }else if(v.time-pressedAt>=.45f){
       if(!f.walking)v.notice.say(v.time,2,"转头拐弯　·　松开停");
       f.walking=true;
    }
 }
 if(!src.focused||src.reset){rescue=0;guardSticks=false;}
 if(!open()&&!v.glass.on)v.book.controls.apply(src,in);
 if(guardSticks){
    if(src.hand[0].stick.mag2()<.04f&&src.hand[1].stick.mag2()<.04f)guardSticks=false;
    else in.hand[0].stick=in.hand[1].stick={};
 }
 if(drag.owner>=0||pad.pair>=0||(src.natural&&(silk.owner>=0||(v.sailing()&&!open())||mode==Inspect))){
    in.hand[0].stick={};in.hand[1].stick={};
 }
 if(f.walking)in.hand[0].stick={0,.71f};
 if(src.focused&&!src.natural&&src.hand[1].held(Second))rescue+=src.dt;
 else rescue=0;
 for(int side=0;side<2;side++){
    auto& p=src.hand[side];
    for(int j=0;j<5;j++)if(p.down&(1u<<j))pad.light(side*5+j,v.time);
 }
}
inline void UI::bar(){
 if(windowed()){windowBar();return;}
 if(mode==Watch||mode==Inspect)return;
 auto obj=plane;
 float k=plane.w/panelW;
 obj.pos=plane.pos-plane.u*(plane.h*.5f+53*k);
 obj.w=592*k;obj.h=94*k;
 page.use(obj,592,94);
 bool hot=zone({0,0,592,94},{DragBar});
 bool hold=drag.owner>=0;
 bool guide=(mode==Welcome&&pad.stage==1)||(mode==BareGuide&&fingers.step==1);
 if(hold||guide||hot){
    page.rect({14,4,564,86},hold?water:ink,42,.97f);
    page.rect({45,40,82,12},hold?ink:water,6);
    page.text(physical.natural?(hold?"松开手指放好":"捏住这里拖动"):hold?"松开放好　·　推摇杆调远近":"按住扳机拖动",338,47,30,hold?ink:snow,.5f,402);
 }else{
    page.rect({135,23,322,46},ink,23,.84f);
    page.rect({170,39,252,14},skyblue,7);
 }
}
inline bool UI::boardInput(const Input& in,Response& out){
 if(!open()||mode==Inspect||pad.pair>=0)return false;
 bool train=mode==Welcome;
 if(drag.owner>=0){
    int id=drag.owner;hand=id;auto& p=v.hands[id];
    if(in.back||in.reset||!p.tracked||p.hit(Second)||!p.held(drag.key)){
       bool dropped=p.tracked&&p.upEdge(drag.key)&&!in.back&&!in.reset&&!p.hit(Second);
       float span=drag.travel;
       drag={};
       if(dropped){
          out.tick(id,.18f,26);
          if(train&&pad.stage==1&&span>.054f)graduate(id,out);
          if(mode==BareGuide&&fingers.step==1&&span>.051f)barePractice(1,id,out);
       }
       setupPage();return true;
    }
    float dy=curve(physical.hand[id].stick,.28f).y;
    drag.distance=limit(drag.distance+dy*in.dt*1.13f,.36f,3.35f);
    auto point=p.aim.along(drag.distance);
    // Keep the grabbed point underneath the laser while the board turns to face the user.
    Plane next=plane;
    for(int j=0;j<4;j++){
       V3 center=point-next.r*drag.offset.x-next.u*drag.offset.y;
       V3 delta=center-v.head.pos;
       if(delta.mag2()<.05f)break;
       float pitch=limit(delta.pitch(),-52.f,46.f);
       V3 dir=gaze(delta.yaw(),pitch);
       V3 pos=v.head.pos+dir*limit(delta.len(),hi(.83f,plane.w*.572f),3.24f);
       next={Pose::at(pos,delta.yaw(),pitch),plane.w,plane.h};
    }
    const float blend=1.f-expf(-80*in.dt);
    V3 center=plane.pos+(next.pos-plane.pos)*blend;
    auto aim=center-v.head.pos;
    if(aim.mag2()>.24f&&aim.unit().dot(v.head.f)>-.05f){
       plane={Pose::at(center,aim.yaw(),limit(aim.pitch(),-52.f,46.f)),plane.w,plane.h};
       drag.travel=hi(drag.travel,(plane.pos-drag.before).len());
       if(standard(mode)&&!small){lastBoard=plane;rememberBoard=true;}
    }
    setupPage();return true;
 }
 auto& p=v.hands[hand];auto h=hit[hand];
 if(!h.board||!(p.hit(Select)||p.hit(Grab)))return false;
 if(train&&pad.stage!=1)return false;
 if(p.bare&&p.hit(Grab))return false;
 if(mode==TryPad&&h.key.op!=DragBar)return false;
 if(!(p.hit(Grab)||h.key.op==DragBar||(h.key.op==Empty&&(mode!=Print||h.pixel.y<.13f))))return false;
 V3 local=plane.local(h.point-plane.pos);
 drag={hand,p.hit(Select)?Select:Grab,{local.x,local.z},plane.pos,h.depth,0};
 out.tick(hand,.24f,28);armed=-1;setupPage();return true;
}
// Top face as held, viewed from above. Both sticks are OUTBOARD of the
// letter keys. Keep the fixed drawing and the tracked guides on one layout.
struct AimKey{
 int side,key;
 bool wants(int i)const{return side<0||side==i;}
 int on(int i)const{return wants(i)?key:-1;}
};
static constexpr AimKey exercise[]={
 {-1,0},{-1,0},{-1,1},{0,5},{1,5},{1,4},{0,4},{-1,3},
 {-1,2},{1,2},{0,2},{1,5},{0,5},{0,3},{-1,0}
};
static_assert(count(exercise)==PadTest::landing+1);
inline void UI::padArt(int side,float x,float y,float size,int focus){
 auto& h=physical.hand[side];
 float sign=side?1.f:-1.f;
 auto down=[&](int j){return (h.buttons&(1u<<j))||v.time<pad.lit[side*5+j];};
 auto color=[&](int j)->U32{
    if(down(j)||(j==4&&h.stick.mag2()>.066f))return water;
    return focus==j||(focus==5&&j==4)?gold:0x29435c;
 };
 auto dot=[&](float a,float b,float r,U32 c){page.disk(x+sign*a*size,y+b*size,r*size,c);};
 auto pill=[&](float a,float b,float w,float h,float r,U32 c){
    page.rect({x+(sign*a-w/2)*size,y+b*size,w*size,h*size},c,r*size);
 };
 // Handle, index trigger, inner squeeze, then the thumb face.
 pill(11,95,115,205,54,0x728aa5);pill(11,90,110,202,53,0xbbcbdb);
 pill(11,221,87,60,30,0xdcE6ed);
 pill(-46,167,39,85,18,0x728aa5);pill(-49,172,32,75,15,color(1));
 pill(5,2,95,60,27,0x7189a1);pill(5,6+lo(h.pull,1.f)*8,85,50,22,color(0));
 dot(0,132,102,0x8299ae);dot(0,126,101,0xd9e6ee);dot(0,122,96,0xf1f6fa);
 dot(42,98,41,0x859bb0);dot(42,98,36,color(4));
 float u=42+sign*12*h.stick.x,z=98-12*h.stick.y;
 dot(u,z,24,ink);dot(u,z,19,focus==5?gold:0x5d7287);
 if(focus==4||down(4))dot(u,z,11,color(4));
 if(focus==5){
    float rise=(pad.stage==4?0:14),run=(pad.stage==4?14:0);
    page.line({x+sign*u*size-run*size,y+(z-rise)*size},{x+sign*u*size+run*size,y+(z+rise)*size},6*size,ink);
 }
 for(int j=0;j<2;j++){
    float a=j?-41:-24,b=j?83:154;
    dot(a,b+2,33,0x849bb2);dot(a,b,31,color(2+j));
    auto c=color(2+j);
    page.text(keyNames[side*5+2+j],x+a*sign*size,y+b*size,42*size,c==water||c==gold?ink:snow,.5f);
 }
 // Small system buttons deliberately muted. They are not exercise targets.
 dot(58,158,11,0xa0b3c6);dot(58,158,6,0xd9e6ee);
 dot(27,182,12,0xa0b3c6);dot(27,182,6,0xd9e6ee);
 pill(12,251,45,7,3,h.tracked?0x41657a:0x8196ab);
}
inline void UI::padPair(float x,float y,float scale,int who,int key){
 for(int i=0;i<2;i++){
    float cx=x+(i?1.f:-1.f)*129*scale;
    int f=who==i||who<0?key:-1;
    U32 col=f>=0?gold:skyblue;
    padArt(i,cx,y+54*scale,scale,f);
    page.text(i?"右手":"左手",cx,y+15*scale,37*scale,col,.5f);
 }
}
inline void UI::handLabels(){
 if(!physical.focused||physical.natural||v.glass.on||drag.owner>=0)return;
 // Readable from the user's side. A hand crossing the instruction board
 // cannot cover text or intercept the pointer. Never draw these in the park.
 auto action=(mode==Welcome||pad.inBook)?exercise[pad.stage]:AimKey{-1,-1};
 V3 origin[2]{};bool visible[2]{};
 for(int j=0;j<2;j++){
    auto& h=v.hands[j];if(!h.tracked||h.bare)continue;
    V3 local=v.head.local(h.handle.pos-v.head.pos);
    if(local.y<.115f||local.len()<.18f||local.len()>1.35f)continue;
    // Keep both diagrams in sight when the hands rest either side of
    // the lap, without moving a right-hand label to the left controller.
    float across=local.x/local.y;
    float shift=ease((fabsf(across)-.19f)/.19f);
    float offset=mix(j?1.f:-1.f,local.x<0?1.f:-1.f,shift);
    float gap=limit(.224f*local.y,.078f,.142f);
    auto pos=h.handle.pos+v.head.r*(offset*gap)+v.head.u*(.022f+.136f*(1-offset*offset));
    auto d=pos-v.head.pos;float depth=d.len();
    if(depth<.18f||d.dot(v.head.f)<depth*.46f)continue;
    auto dir=d.unit();
    auto towards=v.head;towards.f=dir;V2 at;float distance;
    if(plane.aim(towards,at,distance,true)){
       auto margin=.152f*distance;
       if(fabsf(at.x-.5f)*plane.w<plane.w*.5f+margin&&fabsf(at.y-.5f)*plane.h<plane.h*.5f+margin+.075f)continue;
    }
    if(j&&visible[0]&&dir.dot(origin[0])>.971f)continue;
    visible[j]=true;origin[j]=dir;
    auto p=v.head;p.f=dir;p.r=p.f.cross(v.head.u).unit();p.u=p.r.cross(p.f);
    float z=limit(depth,.54f,.92f);p.pos=v.head.pos+dir*z;
    page.use({p,.209f*z,.321f*z},266,408);
    int f=action.on(j);
    page.rect({2,2,262,404},ink,44,.93f);
    page.text(j?"右手":"左手",133,45,43,f>=0?gold:skyblue,.5f,244);
    padArt(j,133,82,.99f,f);
 }
}
inline void UI::learn(){
 pad.peek=0;pad.reference=false;pad.skipSide=-1;pad.stage=0;pad.done=-1;pad.grasp=-1;pad.released=false;pad.timer=0;pad.axis=0;
 pad.dash={};pad.pair=-1;pages=0;pad.inBook=false;rememberBoard=false;show(Welcome,false);
}
inline void UI::graduate(int side,Response& out){
 if(pad.done>=0)return;
 out.tick(side,.46f,57);sound.effect("cup",.096f);
 pad.done=v.time;pad.grasp=-1;
 v.stopMotion();
}
// Book and map are live previews within a lesson. Resolve dismissal on either
// hand before pointer arbitration, window dragging or normal page navigation.
inline bool UI::finishPage(const Input& in,Response& out){
 if(!pad.inBook||(mode!=Home&&mode!=Chart))return false;
 int source=in.back?hand:-1;
 for(int j=0;j<2;j++){
    auto& h=v.hands[j];auto action=hit[j].key.op;
    if(h.hit(Second)||h.hit(PalmKey)||h.hit(MenuKey)||(j==0&&(h.hit(Click)||(mode==Chart&&h.hit(First)))))source=j;
    if((h.hit(Select)||h.hit(First))&&(action==Back||action==Close||action==GoOn))source=j;
 }
 if(source<0)return false;
 pad.inBook=false;pages=0;rescue=0;pad.done=-1;guardSticks=true;
 show(Welcome,false);graduate(source,out);setupPage();return true;
}
inline void UI::referencePage(){
 page.rect({0,0,panelW,panelH},base,39,.993f);
 page.text("认一认手柄",50,61,43,bright,0,272);
 page.text("按一下，看看哪里亮起",340,62,31,skyblue,0,398);
 if(showLook())buttonAt({754,23,201,78},"透视 8 秒",{LookRoom},Chosen,32);
 buttonAt({972,23,223,78},"返回练习",{GuideKeys},Accent,32);
 for(int j=0;j<2;j++){
    float x=44+j*585.f;
    auto& h=physical.hand[j];
    page.rect({x,127,562,361},dusk,25);
    padArt(j,x+132,151,1.035f,-1);
    page.text(j?"右手":"左手",x+269,181,41,gold,0,139);
    page.text(h.tracked?"已连接":"待唤醒",x+525,181,26,h.tracked?water:skyblue,1,102);
    const char* labels[3]={j?"B　上方 · 返回":"Y　上方 · 望远镜",j?"A　下方 · 跳跃":"X　下方 · 地图",j?"右摇杆　转向":"左摇杆　移动"};
    for(int k=0;k<3;k++){
       int key=k==2?4:3-k;
       bool live=h.held(Button(1u<<key))||pad.lit[j*5+key]>v.time||(key==4&&h.stick.mag2()>.06f);
       page.text(labels[k],x+269,259+k*59.f,33,live?water:snow,0,274);
    }
    page.text(j?"按下摇杆找回窗口":"按下摇杆打开游园册",x+269,437,28,skyblue,0,273);
 }
 bool trigger=false,grip=false;
 for(int i=0;i<2;i++){
    auto& h=physical.hand[i];
    trigger|=h.held(Select)||pad.lit[i*5]>v.time;
    grip|=h.held(Grab)||pad.lit[i*5+1]>v.time;
 }
 page.text("食指扣前面的扳机　点选",316,537,32,trigger?water:snow,.5f,554);
 page.text("中指握住内侧的按键　抓取",902,537,32,grip?water:snow,.5f,558);
 page.text(v.time<pad.roomError?"透视暂不可用，按亮图上的键也能练习。":"这里显示练习用的标准键位，试按不会移动或退出。",620,595,27,skyblue,.5f,1124);
}
inline void UI::drawLesson(){
 if(pad.reference){referencePage();return;}
 constexpr const char* titles[]={"点亮这朵莲花","把窗口挪到顺手的位置","握住手心的莲花","向前走一小步","看向另一边","把窗口找回来","打开游园册","收起游园册","用拇指确认","右手 A 轻按起跳","左手 X 打开地图","蹲下再起身","推到底跑起来","左手 Y 举起望远镜","选一个落脚点"};
 constexpr const char* tips[]={
    "用任意一只手柄指向莲花，食指轻扣前面的扳机。",
    "指向下方横条，扣住扳机移动手柄，再松开。",
    "中指按住侧面的握键，抬起手看看莲花，然后松开。",
    "轻推左摇杆，看到下面的进度条亮起后松开。身体留在原地。",
    "向左或向右推住右摇杆，慢慢转身。松开就停。",
    "用拇指垂直按下右摇杆，让窗口回到面前。",
    "左手拇指按下摇杆，听到轻响就松开。下一步在游园册里。",
    "用拇指按靠上的字母键。右手是 B，左手是 Y。",
    "这次按靠下的字母键。右手 A 或左手 X 都能确认。",
    "按一下右手 A 键。脚留在地上，让画面里的自己跳起来。",
    "按左手 X 键，看全园地图，再按一次 X 或按 B 返回。",
    "向下拨右摇杆，或者原地蹲低。狭窄处也可以侧身走。",
    "左摇杆向前推到底，等进度条亮起后松开。练习时留在原地。",
    "左手 Y 举镜，右摇杆上下变焦。按 A 继续，按 B 或 Y 放下也能继续。",
    "指向地面扣住扳机，看到青色圆环再松开。"};
 int k=pad.stage;
 page.rect({0,0,panelW,panelH},0x0b192b,40,.978f);
 page.rect({4,4,panelW-8,panelH-8},base,38,.99f);
 char progress[512];phrase(progress,sizeof(progress),"手柄练习　 %d / 15",k+1);
 page.text(progress,55,59,32,gold,0,v.time<pad.roomError?244:470);
 if(pad.done<0){
    if(v.time<pad.roomError)page.text("透视暂不可用",311,61,29,apricot,0,221);
    buttonAt({551,23,188,78},"看键位",{GuideKeys},Plain,32);
    if(showLook())buttonAt({754,23,201,78},"透视 8 秒",{LookRoom},Chosen,32);
 }
 buttonAt({972,23,223,78},"跳过练习",{Begin},Quiet,30);
 static_assert(count(titles)==PadTest::landing+1&&count(tips)==count(titles));
 for(int i=0;i<count(titles);i++)page.rect({56+i*76.f,119,67,7},i<k||(pad.done>=0&&i==k)?water:i==k?gold:border,3);
 auto action=exercise[k];bool both=k==0||k==8;
 float tx=both?344:57;
 if(both)padPair(987,163,.884f,action.side,action.key);
 else padPair(939,158,.916f,action.side,action.key);
 if(k==0||k==8){
    bool hot=zone({43,148,307,324},{GoOn});
    page.rect({44,160,281,295},hot?cool:dusk,58);
    if(hot)page.rect({82,424,218,7},water,3);
    for(int j=-2;j<3;j++){
       float x=190.f+j*38,dy=fabsf(float(j));
       page.line({190,351},{x,250+dy*28},55,hot?water:j==0?gold:apricot);
       page.disk(x,250+dy*28,27.5f,hot?water:j==0?gold:apricot);
    }
    page.line({110,365},{270,365},6,skyblue);page.line({135,383},{245,383},4,border);
 }
 const char* line=tips[k];
 if(physical.natural&&k>0)line="拿起手柄继续这一步，也可以捏合点选下方按钮。";
 if(k==1&&drag.owner>=0)line=drag.travel>.054f?"现在松开扳机，窗口就留在这里。":"手柄向旁边再移一点。";
 if(k==2&&pad.grasp>=0)line="握住了。松开中指就能放下。";
 if(k==3&&(v.kind!=Land||v.ring>=0||v.book.jumpOnly))line="推一下左摇杆试试，练习时先留在原地。";
 if(k==3){
    page.rect({58,455,556,11},satin,5);
    if(pad.axis>.001f)page.rect({58,455,556*sat(pad.axis/.09f),11},water,5);
 }
 if(k==3&&pad.axis>.085f)line="现在松开摇杆，就能停下脚步。";
 if(k==4&&pad.axis>.01f)line="松开摇杆，它回到中间就可以了。";
 if(k==6&&v.book.controls.action[4]!=MenuTool)line="按下左摇杆。本次按标准键位练习。";
 if(k==9&&(v.book.jumpOnly||v.kind!=Land||v.ring>=0))line="按一下右手 A 键。现在只试按，回到步行模式可以跳。";
 if(k==11&&pad.axis>0)line="向上拨右摇杆，或者站直，回到原来的高度。";
 if(k==12){
    if(pad.dash.pace)line="跑起来了。向后拨一次摇杆，试试刹车。";
    else if(pad.axis>=.18f)line="现在松开摇杆，就能停下脚步。";
    page.rect({58,455,556,11},satin,5);
    if(pad.dash.pace)page.rect({58,455,556,11},water,5);
    else page.rect({58,455,556*sat(pad.axis/.18f),11},pad.axis>=.18f?water:gold,5);
 }
 if(k==PadTest::lens&&pad.prompt[0])line=pad.prompt;
 if(k==PadTest::landing){
    if(v.ring>=0||v.kind!=Land)line="落地后，指向平地扣住扳机，见到青色圆环再松开。";
    else if(armed>=0)line=hit[armed].key.op==SetFoot?"松开就能到这里，按 B 或 Y 取消。":"向下瞄准前面的平地。";
    else if(pad.prompt[0]&&v.time<pad.timer)line=pad.prompt;
 }
 page.text(pad.done>=0?"学会了":titles[k],tx,207,48,pad.done>=0?water:bright,0,both?416:610);
 page.paragraph(pad.done>=0?"下一步会自动出现。":line,tx+2,both?274:282,both?413:597,both?34:36,k==0?3:4,snow,both?1.24f:1.30f);
 if(!k&&pad.done<0){
    bool skip=pad.skipSide>=0&&v.time<pad.timer;
    auto note=skip?(pad.skipSide?"再按 B 跳过练习":"再按 Y 跳过练习"):"低头也能看见按键";
    page.text(note,tx,444,31,skip?gold:skyblue,0,417);
 }
 
 if(k<PadTest::landing){
    buttonAt({47,500,247,91},k?"上一步":"操作说明",k?Action{PrevStep}:Action{Open,Help},Plain,32);
    buttonAt({315,500,287,91},"先跳过这步",{SkipStep},Quiet,32);
    if(!k)buttonAt({626,500,563,91},"点这里开始练习",{GoOn},Accent,36);
    else if(k==7)buttonAt({626,500,563,91},"继续练习",{GoOn},Accent,36);
    else if(k==8)buttonAt({626,500,563,91},"确认　·　试试起跳",{GoOn},Accent,36);
    else {
       const char* cue=k==1?"食指扳机　·　拖动下方横条":k==2?"中指　·　握把内侧":k==5||k==6?"把摇杆按下去，再松开":k==9?"右手下方　A":k==10?"左手下方　X":k==PadTest::lens?"左手上方　Y":"金色是要试的键，按下变青色";
       page.text(cue,921,547,32,skyblue,.5f,524);
    }
 }else{
    buttonAt({46,500,304,91},"再练一遍",{GuideStart},Quiet,33);
    buttonAt({367,500,329,91},"试按和改键",{Open,Controls},Plain,33);
    buttonAt({714,500,478,91},"直接游园",{Begin},Accent,37);
 }
}
inline bool UI::study(const Input& in,Response& out){
 if(mode!=Welcome)return false;
 auto& h=v.hands[hand];auto target=hit[hand];int k=pad.stage;
 if(pad.done>=0){
    if(v.time-pad.done>.47f)press({SkipStep},target,hand,out);
    return true;
 }
 if(k==7&&(in.back||v.hands[0].hit(Second)||v.hands[1].hit(Second)||v.hands[0].hit(Click))){
    graduate(v.hands[0].hit(Second)||v.hands[0].hit(Click)?0:1,out);return true;
 }
 if(in.back||h.hit(MenuKey)){seenLesson();close();return true;}
 if(k==PadTest::landing&&armed>=0){
    if(h.hit(Second)){armed=-1;return true;}
    int j=armed;
    if(v.hands[j].upEdge(Select)){
       armed=-1;
       if(hit[j].key.op==SetFoot&&v.teleport(hit[j].point.xy())){
          out.tick(j,.45f,52);sound.effect("cup",.088f);v.book.journal.padStep=0;v.book.dirty=true;close();
          v.notice.say(v.time,2.7f,"练习完成　·　按下左摇杆开册");
       }else{
          phrase(pad.prompt,sizeof(pad.prompt),"换一块近些的平地，瞄准后再试。");
          pad.timer=v.time+2.3f;
       }
    }
    return true;
 }
 if(k==PadTest::landing&&h.hit(Select)&&!target.board){
    if(target.key.op==SetFoot){armed=hand;out.tick(hand,.16f,21);}
    else{phrase(pad.prompt,sizeof(pad.prompt),"瞄准一步之外的平地，避开台阶和水面。");pad.timer=v.time+2.35f;}
    return true;
 }
 if(h.hit(Select)&&target.board&&target.key.op!=Empty&&target.key.op!=GoOn&&target.key.op!=DragBar){
    if(target.key.op==Begin)seenLesson();
    press(target.key,target,hand,out);return true;
 }
 if(k==PadTest::lens&&pad.done<0&&v.hands[0].hit(Second)){
    pad.observing=true;telescope(0,out);return true;
 }
 if(h.hit(Second)&&k!=7){
    if(k==0){
       // Feeling for a letter key should not silently dismiss the entire lesson.
       if(pad.skipSide==hand&&v.time<pad.timer){seenLesson();close();}
       else{pad.skipSide=hand;pad.timer=v.time+2.f;out.tick(hand,.16f,24);needSync=true;}
    }else press({PrevStep},target,hand,out);
    return true;
 }
 if(k==0&&h.hit(First)){
    if(target.key.op==Begin){seenLesson();close();}
    else if(target.key.op==GoOn)graduate(hand,out);
    else out.tick(hand,.12f,24);
    return true;
 }
 if(k==0&&h.hit(Select)&&target.key.op==GoOn)graduate(hand,out);
 if(k==2){
    if(h.hit(Grab)){pad.grasp=hand;out.tick(hand,.19f,36);needSync=true;}
    if(pad.grasp>=0){
       auto& p=v.hands[pad.grasp];
       if(!p.tracked)pad.grasp=-1;
       else if(p.upEdge(Grab))graduate(pad.grasp,out);
    }
 }
 if(k==3||k==4){
    int side=k-3;auto stick=physical.hand[side].stick;
    float movement=k==3?stick.len():fabsf(stick.x);
    if(stick.len()<.2f)pad.released=true;
    if(pad.released&&movement>(k==3?.35f:.30f)&&pad.axis<.28f&&(k!=4||fabsf(stick.x)>fabsf(stick.y))){
       pad.axis+=in.dt;
       if(k==4){plane=ahead(v.head,1.55f,-5.7f,1.38f,1.38f*panelH/panelW);pad.timer=1;}
    }
    if(stick.len()<.2f&&pad.axis>(k==3?.085f:0.f))graduate(side,out);
 }
 if(k==5&&v.hands[1].hit(Click)){centerBoard();graduate(1,out);}
 if(k==6&&v.hands[0].hit(Click)){
    pad.inBook=true;pad.stage=7;pad.done=-1;pad.axis=0;pages=0;rememberBoard=false;
    out.tick(0,.31f,37);show(Home,false);return true;
 }
 if(k==7&&h.hit(Select)&&target.key.op==GoOn)graduate(hand,out);
 if(k==8&&(h.hit(First)||(h.hit(Select)&&target.key.op==GoOn)))graduate(hand,out);
 if(k==9&&v.hands[1].hit(First)){
    if(v.kind==Land&&v.ring<0)v.jump(out,1);
    graduate(1,out);
 }
 if(k==10&&v.hands[0].hit(First)){
    pad.inBook=true;pages=0;chart.mode=0;chart.chosen=false;chart.change(0,{});
    out.tick(0,.3f,37);show(Chart,false);return true;
 }
 if(k==11){
    float y=physical.hand[1].stick.y;
    if(y>-.21f)pad.released=true;
    if(pad.released&&!pad.axis&&(y<-.73f||v.bent()>.29f)){
       pad.axis=y<-.73f?1:2;
       if(pad.axis==1&&v.kind==Land&&v.ring<0)v.feet.low=true;
       out.tick(1,.25f,30);
    }
    if(pad.axis&&(y>.73f||(pad.axis==2&&v.bent()<.1f))){
       v.feet.low=false;graduate(1,out);
    }
 }
 if(k==12){
    V2 stick=physical.hand[0].stick;
    if(stick.len()<.2f)pad.released=true;
    if(pad.released){
       int event=pad.dash.advance(stick,v.time,0,1);
       if(event>0)out.tick(0,.34f,36);
       if(!pad.dash.pace&&stick.y>.84f){
          if(pad.axis<.18f&&pad.axis+in.dt>=.18f)out.tick(0,.28f,30);
          pad.axis+=in.dt;
       }
       if(event<0||(!pad.dash.pace&&pad.axis>=.18f&&stick.len()<.2f))graduate(0,out);
       else if(stick.len()<.2f)pad.axis=0;
    }
 }
 if(k==PadTest::landing&&h.hit(First)){
    if(target.board&&target.key.op!=Empty)press(target.key,target,hand,out);
    else close();
 }
 if(k!=5&&k!=6&&v.hands[1].hit(Click))centerBoard();
 return true;
}
inline void UI::drawControls(){
 auto& b=v.book.controls;
 if(mode==Controls||mode==TryPad){
    bool trying=mode==TryPad;
    headerText(trying?"试按手柄":"手柄与键位",trying?"只演示，不执行园中动作":"指向一个键可改功能");
    for(int i=0;i<2;i++){
       auto& p=physical.hand[i];float x=43.f+i*687;
       page.rect({x,158,665,477},dusk,24);
       page.text(i?"右手":"左手",x+35,205,37,snow,0,96);
       page.text(p.tracked?"已连接":"待唤醒",x+204,204,26,p.tracked?water:skyblue,1,70);
       padArt(i,x+120,250,.94f,-1);
       page.text(((i==0)!=b.swap)?"移动":"转向",x+118,568,32,gold,.5f,193);
       for(int j=0;j<5;j++){
          int idx=i*5+j;
          bool on=p.buttons&(1u<<j)||v.time<pad.lit[idx];
          Rect r{x+245,176+j*89.f,400,78};
          bool hover=!trying&&zone(r,{SelectKey,idx});
          U32 fill=on?water:hover?gold:satin;
          page.rect(r,fill,15);
          page.text(keyNames[idx],r.x+19,r.y+39,31,on||hover?ink:skyblue,0,150);
          page.text(functions[b.action[idx]],r.x+r.w-16,r.y+39,31,on||hover?ink:snow,1,202);
          if(j<2){
             float strength=j==0?p.pull:p.squeeze;
             if(strength>.005f)page.rect({r.x+10,r.y+r.h-7,(r.w-20)*strength,6},on?cool:water,3);
          }
       }
    }
    char line[512];
    if(trying&&pad.dash.pace)phrase(line,sizeof(line),"%s　·　向后拨一下停下",pad.dash.pace==2?"持续跑":"持续走");
    else if(pad.confirmReset)phrase(line,sizeof(line),"再点一次恢复默认，游印和其他设置不受影响。");
    else if(pad.prompt[0]&&v.time<pad.recent+2.95f)phrase(line,sizeof(line),"%s",pad.prompt);
    else if(pad.last>=0&&v.time-pad.recent<2.1f)
       phrase(line,sizeof(line),"%s　·　%s",keysOnPad[pad.last],functions[b.action[pad.last]]);
    else if(physical.hand[0].stick.mag2()>.055f||physical.hand[1].stick.mag2()>.055f){
       bool other=physical.hand[1].stick.mag2()>physical.hand[0].stick.mag2();
       bool turn=other!=b.swap;
       auto p=b.axis(physical.hand[other].stick,turn);
       auto label=fabsf(p.y)>fabsf(p.x)?(turn?(p.y>0?"起身 / 上升":"蹲下 / 下降"):(p.y>0?"向前":"向后")):
                            (turn?(p.x>0?"向右转":"向左转"):(p.x>0?"向右平移":"向左平移"));
       phrase(line,sizeof(line),"%s摇杆　·　%s　 %d%%",other?"右":"左",label,int(sat(p.len())*100+.5f));
    }else phrase(line,sizeof(line),"%s",trying?"按键会亮起。试试轻扣扳机，再推一圈摇杆。":"改键用于园中。菜单始终能用扳机确认，B 或 Y 返回。");
    page.text(line,719,692,33,water,.5f,1312);
    if(trying){
       page.text("长按 B 或 Y 退出　·　系统键由 PICO 处理",53,828,32,skyblue,0,837);
       buttonAt({833,771,562,102},"结束试按",{Back},Accent,36);
    }else{
       buttonAt({43,773,304,105},"试按手柄",{Open,TryPad},Accent,34);
       buttonAt({367,773,305,105},"摇杆调节",{Open,Axes},Plain,34);
       buttonAt({692,773,309,105},"重练教程",{GuideStart},Plain,34);
       buttonAt({1020,773,375,105},pad.confirmReset?"确认恢复":"恢复默认",{ResetKeys},pad.confirmReset?Warn:Quiet,33);
    }
    return;
 }
 if(mode==Axes){
    headerText("摇杆调节","推一下摇杆，光点跟着动");
    for(int i=0;i<2;i++){
       float x=365.f+700*i;
       V2 p=b.axis(physical.hand[i].stick,bool(i)!=b.swap);
       page.disk(x,303,133,dusk);page.disk(x,303,110,border);
       page.disk(x,303,107,ink);page.line({x-108,303},{x+108,303},3,border);
       page.line({x,195},{x,411},3,border);
       page.disk(x,303,107*(b.dead==0?.10f:b.dead==1?.18f:.28f),satin);
       page.disk(x+p.x*99,303-p.y*99,13,water);
       page.text(i?(b.swap?"右手移动":"右手转向"):(b.swap?"左手转向":"左手移动"),x+147,302,32,skyblue);
    }
    buttonAt({45,457,666,89},b.swap?"右手走　左手转":"左手走　右手转",{SwitchOption,0},b.swap?Chosen:Plain);
    buttonAt({728,457,666,89},b.invert?"升降已反向":"正常升降",{SwitchOption,1},b.invert?Chosen:Plain);
    const char* labels[]={"柔和","标准","灵敏","小","标准","大"};
    for(int i=0;i<2;i++){
       float y=571.f+112*i;
       page.text(i?"中心死区":"灵敏度",58,y+45,36,skyblue,0,238);
       for(int j=0;j<3;j++)buttonAt({297+j*369.f,y,358,90},labels[i*3+j],{SwitchOption,i*3+2+j},(i?b.dead:b.sensitivity)==j?Chosen:Plain);
    }
    page.text("快速前推",58,840,36,skyblue,0,238);
    const char* moves[]={"松手即停","两下跑","一下走 · 两下跑"};
    for(int j=0;j<3;j++)buttonAt({297+j*369.f,795,358,90},moves[j],{SwitchOption,8+j},b.forward==j?Chosen:Plain,33);
    return;
 }
 char t[512];phrase(t,sizeof(t),"%s　·　%s",keysOnPad[pad.chosen],functions[b.action[pad.chosen]]);
 headerText("改键",t);
 if(pad.pair>=0){
    page.text("现在按一下新的键",720,283,51,bright,.5f);
    page.text("新旧两个键的功能会互换。换到扳机时请先指向空白处。",720,395,34,snow,.5f,1300);
    page.text("配对期间 B 和 Y 也能选，按系统返回或点下方取消。",720,482,32,skyblue,.5f,1300);
    buttonAt({436,648,568,111},"取消配对",{PairWith,-1},Accent);return;
 }
 for(int k=0;k<NTools;k++){
    int cols=4;
    buttonAt({43+342.f*(k%cols),155+98.f*(k/cols),327,83},functions[k],{Rebind,k},b.action[pad.chosen]==k?Chosen:Plain,33);
 }
 buttonAt({726,547,667,83},"按键配对　·　直接按新键",{PairWith,1},Accent,31);
 page.text("菜单仍用扳机点选，B 或 Y 返回。",54,684,32,water,0,840);

 page.text("点选功能立即保存。同一只手有重复功能时，两个键互换。",52,758,30,skyblue,0,1322);
 buttonAt({45,790,653,87},"恢复这个键",{Rebind,-1},Quiet);
 buttonAt({718,790,676,87},"完成",{Back},Accent);
}
inline void UI::bindNow(int a,int b,Response& reply,int side){
 auto& c=v.book.controls;
 int old=c.action[a];
 if(a!=b&&old!=c.action[b]){
    // Only the requested pair is exchanged. Keep the other eight keys intact.
    c.action[a]=c.action[b];c.action[b]=old;
    v.book.dirty=true;
 }
 pad.pair=-1;back();
 phrase(pad.prompt,sizeof(pad.prompt),"%s　·　%s",keysOnPad[b],functions[c.action[b]]);
 pad.recent=v.time;reply.tick(side,.4f,41);needSync=true;
}
inline void UI::preference(Action a,int side,Response& reply){
 auto& profile=v.book.controls;int k=a.arg;
 switch(a.op){
 case GuideStart:v.book.journal.padStep=0;v.book.dirty=true;learn();break;
 case SelectKey:pad.chosen=k;show(AssignKey);break;
 case Rebind:{
    int old=profile.action[pad.chosen];profile.bind(pad.chosen,k<0?Bindings{}.action[pad.chosen]:k);
    if(profile.action[pad.chosen]!=old)v.book.dirty=true;
    back();phrase(pad.prompt,sizeof(pad.prompt),"已保存　·　%s　%s",keysOnPad[pad.chosen],functions[profile.action[pad.chosen]]);
    pad.recent=v.time;break;
 }
 case PairWith:pad.pair=k<0?-1:pad.chosen;break;
 case SwitchOption:
    if(k==0)profile.swap=!profile.swap;
    else if(k==1)profile.invert=!profile.invert;
    else if(k<5)profile.sensitivity=k-2;
    else if(k<8)profile.dead=k-5;
    else profile.forward=limit(k-8,0,2);
    v.book.dirty=true;break;
 case ResetKeys:
    if(pad.confirmReset){
       profile={};v.book.dirty=true;pad.confirmReset=false;
       phrase(pad.prompt,sizeof(pad.prompt),"已恢复 PICO 常用键位");pad.recent=v.time;
    }else{pad.confirmReset=true;pad.timer=v.time+4.f;}
    break;
 case PrevStep:case SkipStep:
    if(pad.stage==11)v.feet.low=false;
    pad.dash={};pad.stage=limit(pad.stage+(a.op==PrevStep?-1:1),0,PadTest::landing);
    pad.done=-1;pad.grasp=-1;pad.axis=0;pad.timer=0;pad.released=false;
    v.book.journal.padStep=pad.stage;v.book.dirty=true;
    pad.prompt[0]=0;pad.skipSide=-1;
    if(pad.stage==7){
       // Replaying step eight from step nine (or skipping seven) needs an
       // actual open book, just like pressing the left stick in step seven.
       pad.inBook=true;pages=0;rememberBoard=false;show(Home,false);break;
    }
    if(pad.stage>=3)centerBoard();
    if(pad.stage==5){
       float turn=14.f;
       auto offset=plane.pos-v.head.pos;
       plane.pos=v.head.pos+offset.rot(turn);
       plane.f=plane.f.rot(turn);plane.u=plane.u.rot(turn);plane.r=plane.r.rot(turn);
    }
    break;
 default:break;
 }
 (void)reply;(void)side;
}
inline void UI::tryPad(const Input& in,Response& out){
 if(in.back||(mode==TryPad&&rescue>1.2f)){rescue=0;if(pad.pair>=0)pad.pair=-1;else back();needSync=true;return;}
 auto& h=v.hands[hand];auto& target=hit[hand];
 if(mode==TryPad){
    auto& b=v.book.controls;
    int action=pad.dash.advance(b.axis(physical.hand[b.swap?1:0].stick,false),v.time,0,b.forward,
       (b.convert(hand,h.down)&SprintKey)!=0);
    if(action)out.tick(b.swap?1:0,.23f,21);
 }
 if(!h.down)return;
 if(h.hit(Select)&&(target.key.op==Back||target.key.op==Close||target.key.op==PairWith)){
    press(target.key,target,hand,out);return;
 }
 if(pad.pair>=0){
    for(int j=0;j<5;j++)if((h.down>>j)&1){bindNow(pad.pair,hand*5+j,out,hand);return;}
 }
 if(mode==TryPad)out.tick(hand,.23f,27);
}
} // namespace ru
