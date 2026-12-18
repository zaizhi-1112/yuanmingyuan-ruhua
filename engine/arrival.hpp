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
    if(floor>=0&&v.roads.fits(p.xy(),floor,air)){
       v.go({p,yaw,0,air?1:0},spot.site,false);exact=true;
    }
 }
 if(!exact)v.visit(spot.site);
 v.stopMotion();guardSticks=true;v.notice.say(v.time,2.3f,exact?"已继续上次游园":"已回到附近景点");
 return true;
}
inline void UI::checkpoint(bool flush){
 auto& b=v.book;
 if(enteredPark&&v.centered&&mode!=Welcome&&mode!=BareGuide&&!pad.inBook&&!pad.observing){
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
inline void UI::enterPark(bool fresh){
 auto& b=v.book;
 frontDoor=false;pages=0;rememberBoard=false;mode=Outside;drag={};guardSticks=true;
 enteredPark=true;nextBookmark=v.time+10;
 if(fresh){hanging=waiting=-1;v.visit(where("wanfang"));v.book.gardenTime=GardenTime{};fountain=true;}
 else if(b.guided||b.handsDone)returnTo(b.journal.recent);
 if(physical.natural&&!b.handsDone)beginBare(true);
 else if(!physical.natural&&!b.guided)learn();
 else {v.book.briefed=true;v.book.dirty=true;}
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
    buttonAt({44,782,403,100},"版本说明",{Open,Release},Plain,34);
    buttonAt({462,782,386,100},"从头入园",{EnterGarden,1},Plain,33);
    buttonAt({863,782,531,100},confirmSlot>v.time?"再次点选以覆盖":"保存当前位置",{WriteSlot},Accent,34);
    return;
 }
 page.rect({0,0,1440,918},base,39,.99f);
 page.rect({48,42,10,58},apricot,5);
 page.text("圆明园入画",82,67,52,bright,0,505);
 page.text("版本说明  ·  1.1.2",606,70,32,skyblue,0,434);
 languageButton({1062,28,333,84});
 page.text("欢迎来到 1786 年的初夏！跟着教程熟悉操作，就可以出发了。",53,157,32,snow,0,1332);
 const int scene[]={12,31,42};
 const char* title[]={"万方安和 · 对照古画","泛舟漫步 · 亲手划桨","海晏堂 · 从正午到夜里"};
 const char* detail[]={
   "按下左摇杆打开游园册，进入「诸景图册 → 古画」，选《万方安和》，点「挂在身旁」。放大《圆明园四十景图》选出的 7 幅画和全套 20 幅西洋楼铜版画，和眼前的园景对着看。",
   "选「泛舟漫步」。上船后，两手各握一支桨，一起向后划。船过桥时，记得回头看一眼。",
   "在「园中时辰」选「正午」，点「去海晏堂看喷水」。翻到《海晏堂西面》，看十二兽首一齐喷水。时间停在 12 点，水还在流。再拨到夜里，看看池边的提灯人和船头的小灯。"};
 float y=201;
 for(int i=0;i<3;i++){
    float h=i==1?142:189;
    page.photo({49,y,242,h-12},i==1?library.find("v-wanfang-5"):siteArt(scene[i]),18);
    page.text(title[i],322,y+22,33,gold,0,1050);
    page.paragraph(i==0&&physical.natural?"翻掌打开游园册，进入「诸景图册 → 古画」，选《万方安和》，点「挂在身旁」。这里有 7 幅清宫绘画和 20 幅西洋楼铜版画，可以放大对照。":detail[i],323,y+66,1057,29,i==1?2:4,snow,1.21f);
    y+=h;
 }
 bool muted=journal.hidden==Journal::edition;
 bool hot=zone({43,729,683,63},{MuteNotes});
 page.rect({57,743,35,35},muted||hot?water:skyblue,8);
 if(!muted)page.rect({60,746,29,29},base,6);
 else {page.line({65,760},{72,768},4,ink);page.line({72,768},{84,753},4,ink);}
 page.text("下次不再显示",110,760,31,hot?water:snow,0,597);
 page.text("三园 72 景 · 手柄与手势 · 离线游园",1380,760,28,skyblue,1,645);
 if(frontDoor){
    bool previous=journal.recent.valid()&&(b.guided||b.handsDone);
    if(previous)buttonAt({44,801,453,85},"从头入园",{EnterGarden,1},Plain,33);
    buttonAt({previous?513.f:44.f,801,previous?881.f:1350.f,85},
       previous?"继续上次游园":physical.natural?!b.handsDone?"开始手势练习":"进入园中":!b.guided?"开始手柄练习":"进入园中",{EnterGarden,0},Accent,36);
 }else buttonAt({44,801,1350,85},"返回",{Back},Accent,36);
}
}
