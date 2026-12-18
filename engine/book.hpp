#pragma once
#include "capture.hpp"
#include "drapes.hpp"
#include "palms.hpp"
namespace ru {
using namespace paint;
enum Page{Outside,Welcome,Home,Help,Scenery,Catalog,Details,Spheres,Fun,Trips,Labyrinth,Chart,Gallery,Print,Watch,Inspect,Portrait,Settings,Stamps,Meet,Finish,Trails,Controls,AssignKey,TryPad,Axes,Outing,PalmMenu,BareGuide,Sundial,Languages,Release,Saves};
enum Op{
 Empty,Open,Back,Close,Exit,Begin,ShowPage,Go,About,Recall,Recenter,Ascend,ChooseTrail,NextStop,
 Immersive,Leave,EnterWorld,Play,Seek,Run,ShowHere,Look,PageOf,Flip,ToCamera,MakeLarge,Hang,Unhang,
 PickUp,Observe,Piece,OpenLid,RestoreObject,ViewBody,PlayClock,Water,Feed,Launch,Port,TakeOver,Hold,TurnBoat,LandBoat,FaceFront,ChangeRate,
 StartMaze,Clue,EndMaze,Role,TakePhoto,Preview,Option,MapMode,MapZoom,MapMove,MapSelect,MapHere,MapGo,PlanTrip,Undo,Clear,
 FindActor,FollowActor,Catch,SetFoot,TapWater,Blocked,Link,TapObject,Shoot,StopShoot,DragBar,GuideStart,GoOn,PrevStep,SkipStep,SelectKey,Rebind,SwitchOption,ResetKeys,PairWith,LiftSilk,Telescope,TakeRide,CourtRide,Stand,Settle,Endurance,Canvas,HandChoice,TimeSet,DialTime,TimeRate,CarryLamp,GuideKeys,LookRoom,PickLanguage,MuteNotes,EnterGarden,ReadSlot,WriteSlot,DirectSedan,SwitchSedan,PauseSedan,WindowRoute,WindowClose,WindowPin,WindowSize,WindowMore
};
struct Action{
 Op op=Empty;int arg=0;
 bool operator==(const Action& b)const{return op==b.op&&arg==b.arg;}
 bool operator!=(const Action& b)const{return !(*this==b);}
};
struct Hit{
 Action key{};
 float depth=0;
 V3 point{};
 const char* hint=nullptr;
 V2 pixel{};
 bool board=false;int layer=-1;
};
struct MapState{
 V2 centre{-61,-295},pin{};
 GLuint layer=0;
 bool prepare(const Roads&);
 void mark(Paper&,Rect);
 void drop(){glDeleteTextures(1,&layer);}
 bool chosen=false;
 float zoom=1;
 int mode=0,nearby=-1;
 static constexpr Rect area{43,165,988,646};
 float scale()const{return area.h/1718.f*zoom;}
 V2 pic(V2 p)const{return {area.x+area.w*.5f+(p.x-centre.x)*scale(),area.y+area.h*.5f+(centre.y-p.y)*scale()};}
 V2 coord(V2 px)const{return {centre.x+(px.x-area.x-area.w*.5f)/scale(),centre.y-(px.y-area.y-area.h*.5f)/scale()};}
 void change(float size,V2 target){
    zoom=limit(zoom*size,1.f,54.f);
    float dx=area.w/(2*scale()),dy=area.h/(2*scale());
    centre.x=limit(target.x,-1374+dx,1252-dx);
    centre.y=limit(target.y,-1154+dy,564-dy);
    if(zoom<1.01f)centre={-61,-295};
 }
 void push(V2 stick,float dt){
    if(zoom>1&&stick.mag2()>.006f)change(1,centre+stick*(dt*577.f/scale()));
 }
 bool contains(V2 q,float r=0)const{
    return q.x>=area.x+r&&q.x<=area.x+area.w-r&&q.y>=area.y+r&&q.y<=area.y+area.h-r;
 }
 Rect clip()const{
    auto a=coord({area.x,area.y});
    return {(a.x+1374)/2626,(564-a.y)/1718,area.w/scale()/2626,area.h/scale()/1718};
 }
};
struct BoardMove{
 int owner=-1;Button key=Select;V2 offset{};V3 before{};float distance=0,travel=0;
};
struct PadTest {
 static constexpr int lens=13,landing=14;
 bool observing=false;
 ForwardStroke dash;
 int chosen=0,last=-1,pair=-1,flash=-1,stage=0,grasp=-1,skipSide=-1;
 float lit[10]{},recent=-5,done=-5,timer=0,axis=0;
 bool released=false,confirmReset=false,inBook=false,reference=false;
 float peek=0,roomError=-1;
 char prompt[512]{};
 void light(int i,float time){lit[i]=time+.27f;last=i;recent=time;prompt[0]=0;}
};
struct UI{
 Travel v;Sound sound;Drapes silk;
 Input physical{};PadTest pad;BoardMove drag;
 struct HandsUI{
    bool pendingWalk=false,walking=false,usingHands=false,entered=false,offered=false,needOpen=false,held=false;
    int step=0,side=-1;float amount=0,beat=0,since=-10;
    V3 initial{};
 } fingers;
 void barePage();
 void barePractice(int action,int side,Response&);
 bool bareInput(const Input&,Response&);
 void bareHint();
 void beginBare(bool first);
 void bareTick(const Input&);
 bool rememberBoard=false,guardSticks=false;
 float rescue=0;
 Plane lastBoard{};Library library;Theatre film;Frame frame;Motion people;
 Camera camera;Capture clip;Object tea;Ripples pond;
 Brush brush;Paper page;OarHands grips;FingerRig palms;
 MapState chart;
 Page mode=Outside,stack[12]{};
 Plane plane{},pinned{};
 Action hovering{};
 Hit hit[2]{},button[2]{};
 int rate=0,eyeWidth=0,eyeHeight=0;
 int candidate=-1,dialOwner=-1;
 void dialPage();
 void turnDial(V2 point,int side,Response& reply,bool start);
 bool dialInput(const Input& in,Response& reply);
 int pages=0,chosen=0,person=-1,index=0,artSet=0,shelf=0,leaf=0,photo=2,rememberPhoto=2,left=0;
 int hand=1,hoverHand=1,armed=-1,hanging=-1,waiting=-1,lastOption=-1;
 float lastTracked=0;
 bool fountain=true,quitting=false,hitAny=false,blocked=false,ready=false,needSync=false;
 float panelW=1440,panelH=918,zoom=1,lastFly=0,hoveredAt=0,pressedAt=0,nextSave=0;
 float leftTime=-2;
 V2 offset{};
 V3 mark{};
 char characterName[72]{};
 bool frontDoor=false,enteredPark=false;Bookmark afterPractice{};
 float nextBookmark=0,confirmSlot=-1;
 void arrivalPage();
 void checkpoint(bool flush);
 void languageButton(Rect r);
 Bookmark location()const;
 bool returnTo(Bookmark spot);
 void enterPark(bool fresh,bool train=false);
 bool open()const{return mode!=Outside;}
 bool standard(Page k)const{return k!=Outside&&k!=Welcome&&k!=BareGuide&&k!=PalmMenu&&k!=Inspect&&k!=Print&&k!=Watch;}
 #include "windows.hpp"
 void centerBoard(){
    if(windowed()){
       rememberBoard=false;largeWindow();return;
    }
    lastBoard={};rememberBoard=false;
    show(mode,false);
    if(mode==Inspect)tea.step(0,v.head);

 }
 void seenLesson(){
    if(!v.book.guided||!v.book.briefed)v.book.dirty=true;
    v.book.guided=true;v.book.briefed=true;
 }
 void prepareInput(const Input&,Input&);
 void drawControls();
 void telescope(int source,Response&);
 void optics(const Input&,Response&);
 void dial();
 void drawLesson();
 bool study(const Input&,Response&);
 void graduate(int,Response&);
 bool boardInput(const Input&,Response&);
 void bar();
 void preference(Action,int,Response&);
 void tryPad(const Input&,Response&);
 void padArt(int,float,float,float,int);
 void padPair(float,float,float,int,int);
 bool finishPage(const Input&,Response&);
 void handLabels();
 void referencePage();
 bool showLook()const{return physical.canSeeRoom&&!clip.active()&&!camera.phase&&!film.active&&!physical.natural;}
 void learn();
 bool testing()const{return mode==Controls||mode==TryPad||mode==AssignKey||mode==Axes;}
 void bindNow(int a,int b,Response& reply,int side);
 void show(Page next,bool add=true){
    if(next==Outside){close();return;}
    if(panels()&&docked(next)&&family(next)!=family(mode)){
       raiseWindow(family(next));
       if(next==mode||next==Gallery)return;
    }
    bool related=windowed()&&family(next)==family(mode);
    Window previous=saveWindow();
    if(windowed()&&mode!=Home&&family(next)>=0&&!related&&add)parkWindow();
    pad.observing=false;if(next!=mode)pad.reference=false;pad.peek=0;
    v.glass.end();
    if(pad.inBook&&next!=Home&&next!=Chart){pad.inBook=false;seenLesson();}
    if(mode==Inspect&&next!=Inspect)tea.shut();
    if(mode==Watch&&next!=Watch)film.close(library.platform);
    if(mode==Chart&&next!=Chart)v.endPlan();
    if(mode==Portrait&&next!=Portrait&&camera.preview&&camera.phase==1)camera.phase=0;
    if(next!=mode&&add&&open()&&mode!=Welcome&&pages<count(stack))stack[pages++]=mode;
    drag={};
    if(next!=mode){confirmSlot=-1;pad.dash={};pad.pair=-1;pad.confirmReset=false;pad.prompt[0]=0;}
    dialOwner=-1;mode=next;hovering={};armed=-1;
    panelW=1440;panelH=918;
    float distance=1.51f,slope=-4.35f,width=1.71f;
    if(next==Welcome){panelW=1240;panelH=636;width=1.38f;distance=1.55f;slope=-5.7f;
       if(pad.stage==PadTest::landing){slope=11.5f;width=1.20f;distance=1.65f;}
    }
    if(next==PalmMenu){panelW=1190;panelH=780;width=1.285f;distance=1.32f;slope=-8.1f;}
    if(next==BareGuide){panelW=1270;panelH=700;width=1.40f;distance=1.49f;slope=-6.15f;}
    if(next==Inspect){panelW=1380;panelH=228;width=1.17f;distance=1.05f;slope=-28;}
    if(next==Watch){panelW=1460;panelH=186;width=2.53f;distance=2.29f;slope=-21.65f;}
    if(next==Print){distance=1.73f;slope=-2;width=2.12f;panelH=1090;}
    plane=ahead(v.head,distance,slope,width,width*panelH/panelW);
    if(standard(next)&&rememberBoard)plane=lastBoard;
    slot=-1;rest={};small=false;
    if(windowed()){
       if(related){
          slot=previous.slot;rest=previous.rest;small=previous.small;
          if(small)plane=previous.face;
          if(small)plane.h=plane.w*panelH/panelW;
          if(rest.w>0)rest.h=rest.w*panelH/panelW;
       }else if((v.onCourse()||v.sailing()||v.mounted()||companions())&&next!=Home)littleWindow();
       else if(next==Watch)largeWindow();
       else if(next==Home&&(v.onCourse()||companions())&&!rememberBoard)plane=ahead(v.head,1.55f,-5,1.12f,.714f);
    }
    if(next==Chart&&chart.mode&&(v.draft.ship!=(chart.mode==1)))v.draft.clear(chart.mode==1);
    if(next==Outing)candidate=-1;
    if(next==Home)chosen=v.site<0?nearest(v.body.xy()):v.site;
    if(add&&(next==Scenery||next==Catalog||next==Spheres))index=0;
    if(next==Gallery&&add){shelf=0;artSet=0;}
    if(next==Welcome||next==Languages||next==Release)v.notice.until=0;
    if(!v.cruising())v.stopMotion();
    needSync=true;
 }
 void close(){
    if(frontDoor){if(mode==Languages)back();else enterPark(false);return;}
    if(mode==Watch)film.close(library.platform);
    small=false;slot=-1;rest={};
    if(mode==Chart)v.endPlan();
    if(mode==Portrait&&camera.preview&&camera.phase==1)camera.phase=0;
    if(!v.book.briefed){v.book.briefed=true;v.book.dirty=true;}
    if(mode==BareGuide){v.book.handsDone=true;v.book.dirty=true;}
    if(mode==Welcome||pad.inBook){seenLesson();if(pad.stage==11)v.feet.low=false;}
    pad.observing=pad.inBook=pad.reference=false;pad.peek=0;
    drag={};rememberBoard=false;guardSticks=true;
    dialOwner=-1;tea.shut();pages=0;mode=Outside;hovering={};armed=-1;needSync=true;
    if(afterPractice.valid()){
       auto backTo=afterPractice;afterPractice={};returnTo(backTo);
    }
 }
 void home(){
    if(!v.book.briefed){v.book.briefed=v.book.dirty=true;}
    pages=0;show(Home,false);
 }
 void back(){
    if(open()){
       if(windowed()&&!small&&rest.w>0)parkWindow();
       else if(pages){Page prev=stack[--pages];show(prev,false);}
       else close();
    }else if(hanging>=0)hanging=-1;
    else if(v.ring>=0)v.leave();
    else if(v.mount.guiding)v.stopGuide(v.byHand()?"已停下　·　再翻掌打开快捷菜单":v.mount.horse()?"已停下　·　再按 B 下马":"已停下　·　再按 B 下轿");
    else if(v.mounted()||v.sitting())v.leaveVehicle();
    else if(v.touring())v.dismount();
    else if(v.challenge())show(Labyrinth);
    else if(v.flying())v.fly();
    else home();
 }
 static Plane sign(V3 location,const Pose& eye,float w,float h){
    auto f=(location-eye.pos).unit();auto r=f.cross(up).unit();
    return {{location,r,f,r.cross(f)},w,h};
 }
 void placePin(int i){
    auto f=gaze(hotspots[i].yaw,hotspots[i].pitch);
    auto p=sign(v.head.pos+f*4.8f,v.head,limit(.181f*measure(hotspots[i].name,1)+.46f,1.f,1.86f),.343f);
    page.use(p,p.w*220,p.h*220);
    Rect r{0,0,page.w,page.h};
    auto selected=zone(r,{Link,i});
    page.rect(r,selected?gold:base,38,.96f);page.center(hotspots[i].name,r,36,selected?ink:snow);
 }
 void banner(const char* label,float pitch,float density,U32 fill=ink){
    if(!label||!*label)return;
    float w=limit(measure(label,33)+92,178.f,1250.f);
    auto p=ahead(v.head,1.57f,pitch,w*.00113f,.089f);
    page.use(p,w,78);page.rect({0,0,w,78},fill,38,density);
    page.text(label,w/2,39,32,snow,.5f,w-38,sat(density*1.38f));
 }
 bool zone(Rect rect,Action action,bool enabled=true){
    if(!enabled||(drag.owner>=0&&action.op!=DragBar))return false;
    bool hot=false;
    for(int i=0;i<2;i++){
       auto& p=v.hands[i];if(!p.tracked)continue;
       V2 at;float d;
       if(!page.surface.aim(p.aim,at,d))continue;
       V2 pos{at.x*page.w,at.y*page.h};
       if(!rect.hit(pos.x,pos.y))continue;
       if(!button[i].board||button[i].layer!=painting||button[i].depth>=d-.01f){
          button[i]={action,d,p.aim.along(d),nullptr,pos,true,painting};
          if(i==hand)hot=true;
       }
    }
    return hot;
 }
 enum Style{Plain,Accent,Chosen,Quiet,Warn};
 void buttonAt(Rect r,const char* label,Action action,Style style=Plain,float size=34,bool enabled=true){
    bool on=zone(r,action,enabled);
    U32 fill=style==Accent?gold:style==Chosen?cool:style==Quiet?dusk:style==Warn?0x663a39:satin;
    U32 col=style==Accent?ink:style==Chosen?water:snow;
    if(!enabled){col=0x8095ac;fill=dusk;}
    if(on){fill=style==Accent?bright:water;col=ink;}
    page.rect(r,fill,19,.995f);
    if(style==Chosen&&!on&&enabled){
       if(r.w<141)page.rect({r.x+r.w*.28f,r.y+r.h-10,r.w*.44f,4},water,2);
       else page.rect({r.x+11,r.y+17,5,r.h-34},water,3);
    }
    page.center(label,r,size,col);
 }
 void tab(float x,float y,float w,const char* text,Action action,bool selected=false){
    buttonAt({x,y,w,76},text,action,selected?Chosen:Plain,31);
 }
 void headerText(const char* title,const char* subtitle=nullptr){
    page.rect({0,0,panelW,panelH},0x0b192b,39,.96f);
    page.rect({4,4,panelW-8,panelH-8},base,37,.98f);
    page.rect({43,48,11,49},apricot,6);
    page.text(title,80,71,49,snow,0,mode==Home?209:mode==Settings?283:510);
    if(subtitle)page.text(subtitle,614,72,31,skyblue,0,438);
    if(pages||pad.inBook)buttonAt({1072,32,155,78},"返回",{Back},Plain,32);
    else if(mode!=Home)buttonAt({1072,32,155,78},"游园册",{Open,Home},Plain,32);
    if(windowed()&&mode!=Home&&painting<0)buttonAt({1241,32,155,78},"留在身旁",{WindowPin},Chosen,30);
    else buttonAt({1241,32,155,78},"收起",{Close},Quiet,32);
    page.rect({43,134,1353,2},border);
 }
 void paging(int current,int total,Action prev,Action next,const char* tip){
    buttonAt({43,802,192,80},"上一页",prev,Plain,33,total>1);
    buttonAt({1204,802,192,80},"下一页",next,Plain,33,total>1);
    char b[512];phrase(b,sizeof(b),"%d / %d　　%s",current+1,total,tip);
    page.text(b,720,842,31,skyblue,.5f,920);
 }
 void picture(Rect r,const char* title,Image image,Action a,bool seen=false){
    auto hot=zone(r,a);
    page.rect(r,hot?water:satin,20);
    Rect tile{r.x+6,r.y+6,r.w-12,r.h-82};
    page.photo(tile,image,15);
    if(!image.tex)page.center(image.w<0?"暂时无法展开":"正在展开",tile,29,skyblue);
    if(seen){
       page.rect({r.x+r.w-87,r.y+13,72,44},ink,19,.88f);
       page.text("游过",r.x+r.w-51,r.y+35,23,gold,.5f);
    }
    page.text(title,r.x+r.w*.5f,r.y+r.h-39,34,hot?ink:snow,.5f,r.w-29);
 }
 Image siteArt(int place){
    char key[24];snprintf(key,sizeof(key),"site%02d",limit(place,0,count(places)-1));
    auto view=library.find(key);
    if(view.w>=0)return view;
    int k=places[place].image;return library.find(art[k<0?0:k].key);
 }
 void showPages();
 void drawMap();
 void worldPins();
 Hit aim(int i);
 void press(Action key,const Hit& target,int side,Response& reply);
 void external(int i);
 void setupPage();
 void interact(const Input& in,Response& reply);
 bool skySignature();
 void decorate();
 void ringClick(int k);
 void drawHands();
 void deck();
 void details();
 void enjoy();
 void mapPick(V2 cursor);
 void openFilm(int at);
 void holdObject(int n);
 void trip();
 void portrait();
 void outing();
 void selectCamera(int k);
};
} // namespace ru
#include "gesture.hpp"
#include "optics.hpp"
#include "lessons.hpp"
#include "sundial.hpp"
#include "arrival.hpp"
#include "leaves.hpp"
#include "map.hpp"
#include "picks.hpp"
