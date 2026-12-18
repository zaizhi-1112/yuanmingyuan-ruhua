#pragma once
namespace ru {
inline void UI::telescope(int source,Response& out){
 if(waiting>=0)return;
 if(pad.observing){mode=Outside;drag={};pad.axis=0;}
 else if(open())close();
 armed=-1;drag={};silk.owner=-1;hovering={};rescue=0;
 v.stopMotion();guardSticks=true;v.notice.until=0;
 v.glass.start(v.head,v.time);v.glass.released=pad.observing;v.glass.focus(v.roads);
 page.begin();out.tick(source,.22f,31);needSync=false;
}
inline void UI::optics(const Input& in,Response& out){
 auto& lens=v.glass;
 page.begin();hit[0]=hit[1]={};armed=-1;rescue=0;
 U32 left=physical.hand[0].down,right=physical.hand[1].down;
 bool interrupted=!in.focused||in.reset||(!physical.hand[0].tracked&&!physical.hand[1].tracked);
 bool next=pad.observing&&((right&First)||((left|right)&Select));
 if(in.back||interrupted||next||((left|right)&(Second|PalmKey))||(!in.natural&&((v.book.controls.convert(0,left)|v.book.controls.convert(1,right))&ScopeKey))){
    lens.end();guardSticks=true;out.tick(left?0:1,.14f,20);
    if(pad.observing){
       show(Welcome,false);
       if(!interrupted)graduate(left?0:1,out);
    }
    setupPage();return;
 }
 if(!pad.observing&&((left&(Click|MenuKey|First))||(right&MenuKey))){
    lens.end();guardSticks=true;
    if(left&First){chart.chosen=false;chart.mode=0;chart.change(0,{});pages=0;show(Chart,false);}
    else home();
    setupPage();return;
 }
 if(in.natural&&!physical.hand[1].tracked&&physical.hand[0].bare){
    Input single=physical;
    single.hand[1].stick={0,limit((physical.hand[0].handle.pos.z-lens.grasp)*8.7f,-1.f,1.f)};
    if(!physical.hand[0].held(Grab)||physical.hand[0].hit(Grab)){
       lens.grasp=physical.hand[0].handle.pos.z;single.hand[1].stick={};
    }
    single.hand[0].stick={};lens.update(v.head,single,out);
 }else{lens.grasp=physical.hand[0].handle.pos.z;lens.update(v.head,physical,out);}
 lens.focus(v.roads);
 if(pad.observing){
    if(lens.released&&fabsf(physical.hand[1].stick.y)>.35f)pad.axis+=in.dt;
    return;
 }
 if((right&First)||((left|right)&Select)){
    if(!camera.phase){
       camera.request(0,v);lens.stamped=v.time;out.tick(left?0:1,.32f,35);
    }else out.tick(1,.07f,14);
 }
}
inline void UI::dial(){
 auto& lens=v.glass;
 Pose p=v.head;p.pos=p.along(3.1f); // stable retinal size, independent of optical power
 page.use({p,3.1f,3.1f},1720,1720);
 auto cross=[&](V2 dir){
    page.line(V2{860,860}+dir*16,V2{860,860}+dir*46,5,ink,.62f);
    page.line(V2{860,860}+dir*16,V2{860,860}+dir*46,2.3f,lens.steady?water:gold,.97f);
 };
 cross({1,0});cross({0,1});cross({-1,0});cross({0,-1});
 if(v.time-lens.stamped<.21f)page.disk(860,860,17,bright,.52f);
 char line[512];
 phrase(line,sizeof(line),"%.1f ×",lens.power);
 page.rect({615,1373,490,82},ink,37,.83f);
 page.text(line,648,1414,40,gold,0,153);
 page.line({817,1414},{1061,1414},6,border);
 page.line({817,1414},{817+244*lens.ticks(),1414},6,water);
 for(int k=0;k<4;k++)page.disk(817+244*k/3.f,1414,5,skyblue);
 page.disk(817+244*lens.ticks(),1414,13,water);
 const char* msg=physical.natural?(v.time-lens.began<6.5f?"中指捏住　·　上下移动变焦":lens.steady?"稳镜":""):pad.observing?"上下推右摇杆变焦　·　按 A 继续":lens.steady?"稳镜　·　左摇杆微调":v.time-lens.began<4.7f?"右摇杆变焦　·　侧握稳镜":"";
 if(*msg){
    page.rect({480,331,760,78},ink,37,.86f);
    page.text(msg,860,370,37,lens.steady?water:snow,.5f,707);
 }
 if(v.time<v.notice.until){
    page.rect({465,1234,790,86},ink,43,.83f);
    page.text(v.notice.line,860,1277,35,snow,.5f,736);
 }
 if(!pad.observing&&v.time-lens.began<5.8f)page.text(physical.natural?"食指捏合拍照　·　翻掌放下":"A 拍照　　B 放下",860,1534,34,bright,.5f);
}
} // namespace ru
