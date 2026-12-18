#pragma once
#include "book.hpp"
#include "eyepiece.hpp"
namespace ru {
// The booklet and hands stay at eye resolution. Under sustained load the
// garden behind them is redrawn independently for each eye on a smaller
// target. No cached monocular image or reused head pose.
struct ReadingView{
 Target back;Shader copy;bool disabled=false;
 int width=0,height=0;
 bool ready(int w,int h,int pressure,GLuint mirror){
    if(disabled)return false;
    if(!back.fbo){
       constexpr char fs[]=R"GLSL(
in vec2 tc;
uniform sampler2D gardenView;
uniform vec4 crop;
out vec4 color;
void main(){
 vec2 uv=clamp(tc*crop.xy,crop.zw,crop.xy-crop.zw);
 color=texture(gardenView,uv);
}
)GLSL";
       if(!copy.make(fullVS,fs)){disabled=true;return false;}
       auto axis=[](int n){return limit((int(n*.714f)+7)&~7,16,1392);};
       bool ok=back.init(axis(w),axis(h));texture(9,mirror);
       if(!ok){disabled=true;return false;}
    }
    float q=pressure>1?.78f:pressure?.876f:1.f;
    width=lo(back.w,(int(back.w*q)+7)&~7);height=lo(back.h,(int(back.h*q)+7)&~7);
    return true;
 }
 void begin(){
    back.bind();glViewport(0,0,width,height);
 }
 void end(){
    GLenum discard=GL_DEPTH_ATTACHMENT;
    glInvalidateFramebuffer(GL_FRAMEBUFFER,1,&discard);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
 }
 void present(GLuint vao){
    glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glBindVertexArray(vao);
    glUseProgram(copy.program);copy.i("gardenView",11);texture(11,back.tex);
    glUniform4f(copy.get("crop"),float(width)/back.w,float(height)/back.h,.5f/back.w,.5f/back.h);
    glDrawArrays(GL_TRIANGLES,0,3);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
 }
 void drop(){back.drop();copy.drop();}
};
struct Game: UI{
 ReadingView reading;
 Painter painter;Porcelain clay;
 Eye both[2]{};Eyepiece bezel;
 bool live=false;
 double started=0;
 bool setup(){
    started=seconds();
    if(!library.setup()||!page.init()||!brush.ready()||!grips.setup()||!palms.load()||!clay.load())return false;
    if(!v.roads.read()||!chart.prepare(v.roads)||!painter.setup()||!bezel.setup()||!people.read(painter.garden.model))return false;
    if(!sound.setup())return false;
    library.platform.readBook(v.book);localeIndex=v.book.journal.language;
    clip.lastLength=library.platform.recordLast();
    sound.enabled=v.book.sound;live=true;
    logMessage("三园已载入 %.3f 秒",seconds()-started);
    return validGL("进入园中");
 }
 bool automatic()const{return v.book.quality!=2;}
 int lessonStep()const{return mode==Welcome||pad.inBook?pad.stage+1:-1;}
 bool controllerLesson()const{return (mode==Welcome&&(pad.stage>0||pad.reference||pad.peek>0))||pad.inBook||mode==TryPad;}
 void focus(bool on){
    if(!live)return;
    sound.focus(on);film.focus(library.platform,on);
    if(!on){
       fingers.walking=fingers.pendingWalk=false;pad.peek=0;clip.rolling=false;sound.mixdown.recording.listen(false);
       armed=-1;if(pad.observing)show(Welcome,false);
       dialOwner=-1;grips.reset();palms.reset();v.glass.end();v.stopMotion();if(v.hasCourse())v.pauseCourse();v.stopGuide("已中断行程，可以自行接手");tea.owner=-1;silk.owner=-1;drag={};pad.pair=-1;pad.grasp=-1;rescue=0;
       checkpoint(true);
    }
 }
 void compose(const Input& in){
    auto& model=painter.garden.model;
    for(int j=0;j<2;j++)model.curtain(j,silk.gather[j],silk.lift[j]);
    frame.newFrame(v.time);frame.fountain=fountain;
    frame.light.set(v.book.gardenTime);frame.changeTime(v.book.gardenTime);
    frame.walker=v.head.pos-up*.52f;
    frame.ring=v.ring>=0?library.find(panoramas[v.ring].key).tex:0;
    Equipment::compose(v,frame,model);
    if(frame.boat)grips.ripples(frame);
    frame.magnify=v.glass.on?v.glass.power:1;
    v.nPeople=0;
    if(v.ring<0){
       auto view=v.rig.joint(in);
       float z=v.sitting()?chairs[v.mount.seat].floor:v.body.z-(v.mounted()?v.mount.eyes():HGT);
       float clearance=v.mounted()?(v.mount.horse()?1.59f:3.01f):.795f;
       people.animate(frame,model,view,painter.garden.quality,v.flying()?nullptr:&v.roads,addZ(v.body.xy(),z),clearance);
       for(int j=0;j<count(cast);j++)if(cast[j].kind<3&&people.people[j].on){
          V3 p=people.people[j].p;
          if((p-v.body).mag2()<18*18)v.company[v.nPeople++]={p,cast[j].kind==1?.625f:.514f};
       }
    }
 }
 bool prepare(const Input& raw,Response& out,int level){
    Input in=raw;prepareInput(raw,in);
    rate=in.rate;eyeWidth=in.eyeWidth;eyeHeight=in.eyeHeight;
    library.advance();camera.next(v,library.platform);v.begin(in);
    if(enteredPark&&in.focused&&!in.reset&&v.ring<0&&mode!=Welcome&&mode!=BareGuide){
       auto& h=v.book.gardenTime;
       int prev=h.face();int before=h.minute()/60;
       h.advance(in.dt);
       if(before!=h.minute()/60)v.book.dirty=true;
       if(prev!=h.face()&&fountain&&nearFountain(v.body,1)&&!open()){
          auto source=sound.locate(v.head,{570.416f,308.764f,2.8f},v.roads,42,17);
          if(sound.enabled&&source.scale>.01f)sound.mixdown.queue(count(cues)+3,.19f*source.scale,source.pan,source.cut,h.face()==noon?1.f:.75f);
          v.notice.say(v.time,2.45f,"%02d:%02d　·　%s",h.minute()/60,h.minute()%60,h.sign());
       }
    }
    if(pad.observing&&!v.glass.on)show(Welcome,false);
    painter.garden.preferSpeed=v.book.quality==1;
    if(painter.garden.preferSpeed)level=hi(2,level);
    painter.garden.quality=v.book.quality==2?1.f:1.13f+.244f*level;
    bool lesson=mode==Welcome&&!pad.reference&&!pad.peek&&pad.done<0&&pad.released&&v.ring<0&&v.kind==Land&&
                ((pad.stage==3&&!v.book.jumpOnly&&pad.axis<.28f&&in.hand[0].stick.len()>.35f)||
                 (pad.stage==4&&pad.axis<.28f&&fabsf(in.hand[1].stick.x)>.30f&&fabsf(in.hand[1].stick.x)>fabsf(in.hand[1].stick.y)));
    lesson=lesson&&!v.mounted()&&!v.sitting();
    if(lesson){
       if(pad.stage==3){in.hand[1].stick={};in.hand[0].stick=in.hand[0].stick*.67f;}
       else{in.hand[0].stick={};in.hand[1].stick.y=0;}
       v.sync(in);
    }
    bool readingRoute=open()&&v.cruising()&&panels()&&mode!=Welcome&&mode!=BareGuide&&!testing()&&mode!=Finish;
    v.tick(in,out,sound,!enteredPark||v.glass.on||(open()&&!lesson&&!readingRoute)||armed>=0||waiting>=0||camera.phase==1,readingRoute);
    carryWindows();
    grips.pose(v,!open()&&in.focused&&!in.reset,in.dt);
    silk.move(v,in.dt,!open()&&in.focused&&v.ring<0&&!in.reset,out);
    compose(in);
    interact(in,out);
    if(v.changed||frame.light.minute!=float(v.book.gardenTime.minutes)||frame.light.carry!=v.book.gardenTime.carry){
       if(v.changed){carryWindows();setupPage();painter.reset();sound.next=0;}
       compose(in);
    }
    if(enteredPark&&(!open()||readingRoute)&&in.focused&&v.time>=nextBookmark)checkpoint(false);
    if(v.book.dirty&&v.time>=nextSave){library.platform.saveBook(v.book);nextSave=v.time+1.84f;}
    if(!v.book.buzz)out.buzz[0]=out.buzz[1]=0;
    for(int i=0;i<2;i++)both[i]=v.rig.map(in.eyes[i]);
    bool lean=(v.head.pos.xy()-v.body.xy()).mag2()>.087f;
    blocked=v.ring<0&&!open()&&lean&&v.roads.wall(v.head.pos.xy(),v.head.pos.z-.104f,v.head.pos.z+.115f,true);
    film.advance(library.platform,in.dt);sound.update(v.roads,painter.garden.model,people,v.head,frame,v.mounted()&&v.mount.horse()?0:v.pace,v.flying(),open(),film.active);
    frame.wet=sound.reflecting;
    brush.clear();
    if(v.ring<0){
       pond.paint(brush,frame,v.roads);
       if(frame.boat)grips.cradles(brush,frame);
       if(!open()&&!v.glass.on)brush.guide(v);
    }
    brush.lastGround=brush.points.n;
    if(open()||!v.sailing())grips.reset();
    drawHands();brush.seal();
    decorate();page.seal();
    frame.magnify=v.glass.on?v.glass.power:1;
    camera.expose(v,painter,frame,brush,grips);
    clip.process(v,painter,frame,brush,grips,library.platform,sound.mixdown.recording,in.dt,
       !in.focused||open()||waiting>=0||v.fade>.28f||camera.phase>0);
    auto c=v.rig.joint(in);
    painter.prepare(v.glass.on?v.glass.pair(c):c,frame);
    return true;
 }
 void roomUnavailable(){
    pad.peek=0;pad.roomError=v.time+4.5f;guardSticks=true;
 }
 void roomCaption(){
    // Only this transparent strip goes to the projection layer. The system
    // composites the room separately. No real image ever enters our renderer.
    char caption[150];
    snprintf(caption,sizeof(caption),"透视　%d 秒　·　轻扣扳机或按 B 返回练习",limit(int(ceilf(pad.peek)),1,8));
    page.begin();auto p=v.head;p.pos=v.head.point(0,1.28f,.275f);
    page.use({p,.869f,.099f},900,103);
    page.rect({0,0,900,103},ink,49,.90f);
    page.text(caption,450,52,36,snow,.5f,826);
    page.seal();
 }
 void drawRoom(int i){
    glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
    page.draw(both[i]);
 }
 bool layers(int w,int h,int level,int pressure){
    if(small||companions()||v.cruising()||level<2||!automatic()||v.ring>=0||!open()||v.glass.on||clip.active()||
       camera.phase||pad.peek>0||mode==Inspect||mode==Watch||mode==Sundial||
       (mode==Welcome&&pad.stage==PadTest::landing))return false;
    return reading.ready(w,h,pressure,painter.mirror.tex);
 }
 void background(int i){
    reading.begin();auto& c=both[i];
    painter.draw(c,frame,reading.width);brush.pass(c,0,brush.lastGround,true);
    reading.end();
 }
 void draw(int i,int pixels,bool layered=false){
    auto& c=both[i];
    if(v.glass.on){
       auto zoomed=v.glass.view(c,v.head);
       painter.draw(zoomed,frame,pixels);
       brush.pass(zoomed,0,brush.lastGround,true);
       bezel.draw(c,painter.vao);page.draw(c);
       page.fade(c,v.fade);return;
    }
    if(layered)reading.present(painter.vao);
    else{
       painter.draw(c,frame,pixels);grips.paint(c,silks[v.book.role],frame);
       if(!open())palms.paint(c,silks[v.book.role],frame.light.night);
       brush.pass(c,0,brush.lastGround,true);
    }
    if(open()&&!small&&mode!=Welcome&&mode!=Sundial)page.fade(c,mode==Watch?.87f:tea.headOnly?.724f:tea.active()?.51f:.285f);
    if(blocked)page.fade(c,.83f);
    if(mode==Watch||(visibleSides()&&docked(Watch)))film.draw(c);
    if(tea.bronze>=0)painter.court.inspect(c,tea.bronze,tea.item,tea.scale,v.time,tea.headOnly);
    else clay.draw(c,tea,v.time);
    brush.pass(c,brush.lastGround,brush.lastHand,false,true);
    if(open())palms.paint(c,silks[v.book.role],frame.light.night);
    page.draw(c);
    brush.pass(c,brush.lastHand,brush.points.n);
    page.fade(c,v.fade,v.book.shade&&!open()?.665f*v.amount:0);
 }
 void drop(){
    v.endPlan();v.porter.stop();live=false;
    checkpoint(true);
    clip.drop(library.platform,sound.mixdown.recording);
    sound.mixdown.drop();people.drop();film.drop(library.platform);
    reading.drop();chart.drop();camera.drop();library.drop();page.drop();brush.drop();grips.drop();palms.drop();clay.drop();bezel.drop();painter.drop();
 }
};
} // namespace ru
