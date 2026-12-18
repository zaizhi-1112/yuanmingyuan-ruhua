// The ordinary book remains the foreground page. Each tool has a single
// live surface and its own navigation history. Only one movie decoder exists.
 struct Window {
    Page type=Outside;Plane face{},rest{};float w=0,h=0;
    int slot=-1,depth=0;Page history[12]{};
    bool small=false;
 };
 Window dock[6]{};
 int slot=-1,painting=-1;float layoutYaw=0;
 bool small=false;
 Plane rest{};
 Rig lastRig{};bool placed=false;
 int family(Page k)const{
    switch(k){
       case Home:return 0;
       case Chart:return 1;
       case Gallery:case Print:return 2;
       case Watch:return 3;
       case Settings:return 4;
       case Trips:case Outing:return 5;
       default:return -1;
    }
 }
 bool panels()const{return enteredPark&&!frontDoor&&!pad.inBook&&!pad.observing&&v.ring<0;}
 bool windowed()const{return panels()&&family(mode)>=0;}
 bool docked(Page k)const{return family(k)>=0&&dock[family(k)].type!=Outside;}
 bool companions()const{for(auto& s:dock)if(s.type!=Outside)return true;return false;}
 bool visibleSides()const{
    return panels()&&!v.glass.on&&(!open()||mode==PalmMenu||windowed())&&!(mode==Watch&&!small);
 }
 Window saveWindow()const{
    Window s{mode,plane,rest,panelW,panelH,slot,pages,{},small};
    for(int j=0;j<pages;j++)s.history[j]=stack[j];
    return s;
 }
 void loadWindow(const Window& s){
    mode=s.type;plane=s.face;rest=s.rest;panelW=s.w;panelH=s.h;
    slot=s.slot;small=s.small;pages=s.depth;
    for(int j=0;j<pages;j++)stack[j]=s.history[j];
 }
 // Move with simulated locomotion and smooth turns, never with a glance.
 void carryWindows(){
    auto& r=v.rig;
    if(placed){
       float delta=turn(r.spin,lastRig.spin);
       V3 origin=r.world+(lastRig.hub-r.hub).rot(r.spin);
       auto carry=[&](Plane& p){
          if(p.w<=0)return;
          V3 next=origin+(p.pos-lastRig.world).rot(delta);
          if(delta!=0)static_cast<Pose&>(p)=p.rotate(delta);
          p.pos=next;
       };
       if(open()){carry(plane);carry(rest);}
       if(rememberBoard)carry(lastBoard);
       if(hanging>=0)carry(pinned);
       for(auto& s:dock)if(s.type!=Outside){carry(s.face);carry(s.rest);}
    }
    lastRig=r;placed=true;
 }
 void largeWindow(){
    if(small){rest=plane;small=false;}
    float d=mode==Watch?2.05f:mode==Print?1.73f:1.51f;
    float w=mode==Watch?2.47f:mode==Print?2.12f:1.71f;
    plane=ahead(v.head,d,mode==Watch?2.f:mode==Print?-2.f:-4.35f,w,w*panelH/panelW);
    if(mode==Watch)plane.pos=plane.pos-plane.u*(w*.318f);
 }
 void littleWindow(){
    if(small)return;
    small=true;
    if(rest.w>0){plane=rest;return;}
    if(!companions())layoutYaw=turn(v.head.f.yaw(),v.rig.spin);
    if(slot<0){
       bool used[6]{};
       for(auto& s:dock)if(s.type!=Outside&&s.slot>=0)used[s.slot]=true;
       for(int i=0;i<count(used);i++)if(!used[i]){slot=i;break;}
    }
    // Place new windows in pairs around a clear central view.
    float yaw=(slot%2?-1:1)*(slot>=4?65.f:29.f);
    float pitch=slot==2||slot==3?-23.f:6.f;
    auto eye=Pose::at(v.head.pos,v.rig.spin+layoutYaw+yaw,0);
    float w=.89f;
    plane=ahead(eye,1.54f,pitch,w,w*panelH/panelW);
    if(mode==Watch)plane.pos=plane.pos-plane.u*(.283f*w);
 }
 void parkWindow(){
    if(!windowed())return;
    littleWindow();dock[family(mode)]=saveWindow();
    mode=Outside;pages=0;small=false;slot=-1;rest={};drag={};
    rememberBoard=false;armed=-1;hovering={};guardSticks=needSync=true;
 }
 void raiseWindow(int i){
    Window s=dock[i];
    if(windowed()&&mode!=Home)parkWindow();
    if(mode==Inspect)tea.shut();
    dock[i]={};loadWindow(s);
    hovering={};armed=-1;rememberBoard=false;needSync=true;
 }
 void dismissWindow(int i){
    if(dock[i].type==Watch)film.close(library.platform);
    if(dock[i].type==Chart)v.endPlan();
    dock[i]={};needSync=true;
 }
 void moreWindows(){
    if(mode!=Home)parkWindow();
    home();
 }
 void resumeButton(){
    if(open()||!panels()||!v.onCourse()||v.mount.guiding||v.mount.airborne()||v.glass.on)return;
    if(v.touring()&&!v.paused&&(!v.manual||v.temporary))return;
    if(v.mounted()&&fabsf(v.mount.rate)>.02f)return;
    Plane resume=ahead(v.head,1.48f,-21,.38f,.104f);
    page.use(resume,380,104);
    buttonAt({0,0,380,104},v.manual||v.mount.diverted?"回原路线":"继续行程",{WindowRoute},Chosen,37);
 }
 void courseAction(){
    auto& m=v.mount;
    if(v.touring())v.toggleCourse();
    else if(m.guiding)v.stopGuide("已停下");
    else if(m.planned()||m.leg)v.switchSedan();
    needSync=true;
 }
 // Toolbar and film occupy the same plane as the controls, including
 // when held in the hand. Avoid darkening the garden for a side window.
 void filmPlane(){
    film.screen=plane;
    film.screen.h=plane.w*.5625f;
    film.screen.pos+=plane.u*((film.screen.h+plane.h)*.5f+.006f);
 }
 void windowBar(){
    Plane strip=plane;float k=plane.w/1440;
    strip.pos=plane.pos-plane.u*(plane.h*.5f+66*k);strip.h=114*k;
    page.use(strip,1440,114);
    page.rect({0,0,1440,114},ink,42,.97f);
    buttonAt({12,9,260,96},small?"全屏":"小窗",{WindowSize},Chosen,40);
    if(mode!=Home)buttonAt({282,9,259,96},"＋ 游园册",{WindowMore},Plain,37);
    else if(painting>=0)buttonAt({282,9,259,96},"全园地图",{Open,Chart},Plain,37);
    else buttonAt({282,9,259,96},"留在身旁",{WindowPin},Plain,37);
    bool active=zone({547,0,414,114},{DragBar});
    bool holding=drag.owner>=0&&painting<0;
    page.rect({608,28,292,11},holding||active?gold:water,5);
    page.text(physical.natural?"捏住这里拖动":"按住扳机拖动",754,74,34,holding||active?gold:snow,.5f,389);
    if(v.onCourse()){
       bool running=v.touring()?!v.manual&&!v.paused:v.mount.guiding;
       buttonAt({969,9,321,96},running?"暂停行程":v.manual||v.mount.diverted?"回原路线":"继续行程",{WindowRoute},running?Plain:Accent,37);
    }else if(painting>=0||mode==Home){
       bool prefs=mode!=Settings;
       buttonAt({969,9,321,96},prefs?"游园设置":"全园地图",{Open,prefs?Settings:Chart},Plain,36);
    }else buttonAt({969,9,321,96},"留在身旁",{WindowPin},Plain,36);
    bool over=zone({1297,0,143,114},{WindowClose});
    page.rect({1302,9,126,96},over?coral:satin,32);
    page.line({1344,36},{1386,78},8,snow);page.line({1344,78},{1386,36},8,snow);
 }
 void paintWindow(int layer){
    painting=layer;
    if(mode==Watch)filmPlane();
    // The actual draw order also owns the ray. A background control can
    // never be selected through an empty part of the foreground page.
    for(int i=0;i<2;i++){
       auto& h=v.hands[i];V2 uv;float d;
       if(!h.tracked)continue;
       bool movie=mode==Watch&&film.screen.aim(h.aim,uv,d);
       if(movie||plane.aim(h.aim,uv,d))
          button[i]={{movie?Run:Empty},d,h.aim.along(d),nullptr,uv,true,layer};
    }
    showPages();bar();
 }
 void paintDock(){
    if(!visibleSides()||!companions())return;
    auto active=saveWindow();
    for(int j=0;j<count(dock);j++){
       int i=(j+family(Watch))%count(dock);
       if(dock[i].type==Outside)continue;
       loadWindow(dock[i]);paintWindow(i);
    }
    painting=-1;loadWindow(active);
 }
