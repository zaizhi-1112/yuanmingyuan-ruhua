#pragma once
namespace ru {
inline Bookmark UI::location()const{
 const auto& b=v.book;
 if(!v.centered)return {};
 auto stamp=v.ring>=0?v.memory:v.save();
 V3 p=stamp.at.p;
 bool onBoat=v.sailing()&&v.ring<0;
 int type=v.challenge()||v.mounted()?Bookmark::Near:onBoat?Bookmark::Row:stamp.at.air?Bookmark::SkyView:Bookmark::Ground;
 int site=stamp.site>=0?stamp.site:nearest(p.xy());
 float yaw=onBoat?v.heading:stamp.at.yaw;
 if(!isfinite(p.x)||!isfinite(p.y)||!isfinite(p.z)||!isfinite(yaw))return {};
 return {type,site,int(roundf(p.x*100)),int(roundf(p.y*100)),int(roundf(p.z*100)),
         int(roundf(deg(yaw)*10)),b.gardenTime.minute(),b.gardenTime.rate,b.role,b.gardenTime.carry,fountain};
}
inline bool UI::returnTo(Bookmark spot){
 if(!spot.valid())return false;
 auto p=spot.point();float yaw=.1f*spot.yaw;
 auto& b=v.book;
 v.stopMotion();v.trail=-1;waiting=hanging=-1;
 b.role=spot.role;b.gardenTime.minutes=spot.minute;b.gardenTime.speed(spot.rate);
 b.gardenTime.carry=spot.lamp;fountain=spot.jets;b.dirty=true;
 bool exact=false;
 if(spot.kind==Bookmark::Row){
    // Rebuild a stationary hull, never restart a path or a rowing stroke.
    if(v.roads.hullClear(p.xy(),yaw)){
       Route boat;boat.clear(true);boat.push(p.xy());boat.stop();
       exact=v.launch(boat,true,-1,yaw);
    }
 }else if(spot.kind==Bookmark::Ground||spot.kind==Bookmark::SkyView){
    bool air=spot.kind==Bookmark::SkyView;
    float floor=p.z-HGT;
    if(!air){
       float ground=v.roads.step(p.xy());
       if(fabsf(ground-floor)<.45f){floor=ground;p.z=floor+HGT;}
       else if(!(Roads::study(p.xy())&&fabsf(floor-5.68f)<.08f))floor=-1;
    }
    BodyShape turned{HGT+.123f,yaw+90.f,true};
    if(floor>=0&&(v.roads.fits(p.xy(),floor,air)||
       (!air&&v.roads.fits(p.xy(),floor,false,false,&turned)))){
       v.go({p,yaw,0,air?1:0},spot.site,false);exact=true;
    }
 }
 if(!exact)v.visit(spot.site);
 v.stopMotion();guardSticks=true;v.notice.say(v.time,2.3f,exact?"已继续上次游园":"已回到附近景点");
 return true;
}
inline void UI::checkpoint(bool flush){
 auto& b=v.book;
 if(enteredPark&&!afterPractice.valid()&&v.centered&&mode!=Welcome&&mode!=BareGuide&&!pad.inBook&&!pad.observing){
    auto now=location();
    if(now.valid()){
       auto& last=b.journal.recent;
       if(!last.valid()||last.x!=now.x||last.y!=now.y||last.z!=now.z||last.yaw!=now.yaw||
          last.minute!=now.minute||last.site!=now.site||last.kind!=now.kind||
          last.role!=now.role||last.rate!=now.rate||last.lamp!=now.lamp||last.jets!=now.jets){
          last=now;b.dirty=true;
       }
    }
 }
 nextBookmark=v.time+10;
 if(flush&&b.dirty)library.platform.saveBook(b);
}
inline void UI::enterPark(bool fresh,bool train){
 auto& b=v.book;
 frontDoor=false;pages=0;rememberBoard=false;mode=Outside;drag={};guardSticks=true;
 enteredPark=true;nextBookmark=v.time+10;
 afterPractice={};
 if(train&&b.journal.recent.valid()){
    // Always practise on dry ground, even after leaving a boat or a flight.
    afterPractice=b.journal.recent;v.visit(where("wanfang"));
 }else if(fresh){hanging=waiting=-1;v.visit(where("wanfang"));v.book.gardenTime=GardenTime{};fountain=true;}
 else if(b.journal.recent.valid())returnTo(b.journal.recent);
 if(train&&physical.natural){
    beginBare(true);fingers.step=b.journal.handStep;fingers.needOpen=true;
 }else if(train){
    learn();
    int resume=b.journal.padStep;
    if(resume){
       pad.stage=resume-1;Response quiet{};
       preference({SkipStep},0,quiet);
    }
 }else{
    fingers.offered=true;b.briefed=b.dirty=true;
 }
 needSync=true;
}
inline void UI::languageButton(Rect r){
 bool hot=zone(r,{Open,Languages});
 page.rect(r,hot?water:cool,19);
 U32 tone=hot?ink:water;
 float x=r.x+35,y=r.y+r.h*.5f;
 page.disk(x,y,21,tone);page.disk(x,y,18,hot?water:cool);
 for(float s=-1.f;s<=1.f;s+=2.f){
    V2 a={x,y-19};
    for(int j=1;j<=8;j++){
       float t=j*PI/8;V2 b={x+s*sinf(t)*9,y-cosf(t)*19};
       page.line(a,b,2.4f,tone);a=b;
    }
    page.line({x-16,y+s*6},{x+16,y+s*6},2.3f,tone);
 }
 page.text(localeIndex?localeNames[localeIndex]:"语言 · Language",r.x+(r.w+56)*.5f,y,31,hot?ink:snow,.5f,r.w-88);
}
inline void UI::arrivalPage(){
 auto& b=v.book;auto& journal=b.journal;
 if(mode==Languages){
    page.rect({0,0,1440,918},base,39,.99f);
    page.text("语言 · Language",58,77,48,bright,0,935);
    buttonAt({1116,33,271,83},"返回",{Back},Plain);
    page.rect({51,138,1338,2},border);
    for(int i=0;i<count(localeNames);i++){
       Rect r{53+674.f*(i%2),170+131.f*(i/2),658,113};
       bool chosen=localeIndex==i,hot=zone(r,{PickLanguage,i});
       page.rect(r,hot?water:chosen?cool:satin,21);
       page.text(localeNames[i],r.x+40,r.y+55,40,hot?ink:chosen?water:snow,0,502);
       float x=r.x+r.w-55,y=r.y+56;
       auto tone=hot?ink:chosen?water:skyblue;
       page.disk(x,y,19,tone);page.disk(x,y,15,hot?water:chosen?cool:satin);
       if(chosen)page.disk(x,y,10,tone);
    }
    page.text("切换后立即生效，离线可用",720,866,30,skyblue,.5f,1292);
    return;
 }
 if(mode==Saves){
    headerText("游园存档","仅保存在这台头显");
    for(int i=0;i<2;i++){
       auto& slot=i?journal.manual:journal.recent;
       float x=44+i*683.f;
       page.rect({x,165,664,578},dusk,26);
       if(slot.valid())page.photo({x+15,181,634,258},siteArt(slot.site),19);
       else page.rect({x+15,181,634,258},satin,19);
       page.text(i?"手动存档":"自动存档",x+25,488,31,water,0,605);
       if(slot.valid()){
          char value[190];phrase(value,sizeof(value),"%s  ·  %02d:%02d",places[slot.site].name,slot.minute/60,slot.minute%60);
          page.text(value,x+25,555,39,snow,0,604);
       }else page.text("暂无存档",x+25,555,36,skyblue,0,604);
       buttonAt({x+18,614,628,99},i?"读取手动存档":"继续上次游园",{ReadSlot,i},Chosen,34,slot.valid());
    }
    buttonAt({44,782,403,100},"新手教程",{Open,Release},Plain,34);
    buttonAt({462,782,386,100},"从头入园",{EnterGarden,1},Plain,33);
    buttonAt({863,782,531,100},confirmSlot>v.time?"再次点选以覆盖":"保存当前位置",{WriteSlot},Accent,34);
    return;
 }
 page.rect({0,0,1440,918},base,39,.99f);
 page.rect({48,42,10,58},apricot,5);
 page.text("圆明园入画",82,67,52,bright,0,505);
 page.text("新手教程  ·  1.1.5",606,70,32,skyblue,0,434);
 languageButton({1062,28,333,84});
 page.text(physical.natural?"左手食指捏住走，转头拐弯，松开停。右手点地传送。":"左摇杆轻推走、推到底跑。右摇杆左右推，持续转身，松开就停。",53,157,34,water,0,1332);
 const char* title[]={"手势走路","自动走","舟马出行","随行小窗"};
 const char* detail[]={
   "左手拇指和食指捏住半秒，转头拐弯，松开停。想传送就用右手食指和拇指点地。",
   "掌心朝自己停一下，点「自动走」。转头拐弯，再翻掌停下。",
   physical.natural?"选好就从附近出发。骑马时左手中指捏住前推疾驰，翻掌选跳跃。坐轿时食指捏合指路，翻掌选回原路线。":"无需选点。骑马时左摇杆推到底疾驰，按 A 跳跃。坐轿时用扳机点地指路，有路线时按 A 切回自动。",
   "自动划船、骑马或坐轿时，点「＋ 游园册」另开一窗。拖底栏摆放，点「继续行程」恢复路线。"};
 for(int i=0;i<4;i++){
    float y=201+131.f*i;
    if(i==2)page.photo({49,y,242,116},library.find("mount0"),18);
    else if(i==3){
       page.rect({49,y,242,116},dusk,18);
       page.rect({94,y+14,110,69},skyblue,10);
       page.rect({132,y+39,118,72},ink,10);
       page.rect({139,y+45,105,59},cool,8);
       page.line({175,y+74},{208,y+74},5,water);page.line({191,y+58},{191,y+90},5,water);
    }else{
       page.rect({49,y,242,116},dusk,18);
       y-=20;
       // Draw the pinch and the open palm at the same scale as the menu.
       page.rect({134,y+54,78,72},water,30);
       for(int k=0;k<4;k++){
          float top=y+(k==0&&!i?43:k==1?14:k==3?37:23);
          page.rect({134+20.f*k,top,17,y+77-top},k||i?water:gold,8);
       }
       page.line({145,y+103},{105,y+63},17,i?water:gold);
       if(!i){page.line({105,y+63},{139,y+43},17,gold);page.disk(141,y+43,12,snow);}
    }
    if(i<2)y+=20;
    page.text(title[i],322,y+19,34,gold,0,1050);
    page.paragraph(detail[i],323,y+59,1057,28,3,snow,1.08f);
 }
 bool muted=journal.hidden==Journal::edition;
 bool hot=zone({43,729,683,63},{MuteNotes});
 page.rect({57,743,35,35},muted||hot?water:skyblue,8);
 if(!muted)page.rect({60,746,29,29},base,6);
 else {page.line({65,760},{72,768},4,ink);page.line({72,768},{84,753},4,ink);}
 page.text("下次打开不再提示",110,760,31,hot?water:snow,0,597);
 page.text(physical.natural?"已识别手势":"放下手柄，在眼前张开双手",1380,760,30,physical.natural?water:skyblue,1,645);
 if(frontDoor){
    bool previous=journal.recent.valid();
    if(previous)buttonAt({44,801,262,85},"从头入园",{EnterGarden,1},Plain,32);
    buttonAt({previous?319.f:44.f,801,previous?608.f:883.f,85},
       physical.natural?(journal.handStep?"继续手势练习":"开始手势练习"):(journal.padStep?"继续手柄练习":"开始手柄练习"),{EnterGarden,0},Accent,36);
    buttonAt({941,801,453,85},previous?"继续上次游园":"直接入园",{EnterGarden,2},Chosen,33);
 }else buttonAt({44,801,1350,85},"返回",{Back},Accent,36);
}
}
