#pragma once
#include "equipment.hpp"
#include "grip.hpp"
namespace ru {
static constexpr const char* cameras[]={"眼前所见","跟拍","迎面","侧跟","环绕","定机位"};
struct Camera{
 int mode=-1,latest=-1,phase=0;
 float when=0,requestedZoom=1;Eye optical{};
 bool preview=false,anchored=false;V3 anchor{};
 Target print;GLuint buffer=0;GLsync sync=nullptr;
 Image saved()const{return {print.tex,print.w,print.h};}
 void request(int k,Travel& v,bool take=true){
    if(phase&&!(phase==1&&preview)){v.notice.say(v.time,1.75f,"正在保存上一张");return;}
    if(k&&v.ring>=0){v.notice.say(v.time,2.3f,"请先离开原环景再换机位");return;}
    requestedZoom=!k&&v.glass.on?v.glass.power:1;
    if(requestedZoom>1)optical=v.glass.photo();
    mode=wrap(k,6);when=v.time+(requestedZoom>1?0:.15f);phase=1;preview=!take;
    v.notice.until=0;
 }
 static bool path(const Travel& v,V3 a,V3 b){
    auto delta=b-a;int n=hi(2,int(ceilf(delta.len()/.113f)));
    for(int i=1;i<=n;i++){
       V3 p=a+delta*(float(i)/n);
       if(p.z<v.roads.level(p.xy())+.22f||v.roads.wall(p.xy(),p.z-.09f,p.z+.09f,true))return false;
    }
    return true;
 }
 Eye lens(const Travel& v,float angle,bool& person){
    float yaw=v.sailing()||v.mounted()||v.sitting()?v.heading:v.head.f.yaw();
    float look=yaw+(mode==1?180:mode==2?0:mode==3?(v.sailing()?-74:89):mode==4?fmodf(v.time*19,360):37);
    V3 target=v.body+up*(v.sailing()?(v.book.sailOn?.43f:-.29f):v.mounted()?-.74f:v.sitting()?-.23f:-.503f+v.feet.lift());
    V3 pt{};
    const float choices[]={0,18,-18,42,-42,69,-69,94,-94,136,-136,180};
    if(mode==5&&anchored&&(anchor-target).len()<13&&(anchor-target).len()>1.85f&&path(v,target,anchor))pt=anchor;
    else if(person){
       float score=-100;
       for(float offset:choices){
          float dist=v.mounted()?(v.mount.horse()?5.9f:7.2f):v.sailing()?(v.book.sailOn?6.53f:5.1f):mode==5?4.98f:3.27f;
          for(;dist>1.85f;dist-=.315f){
             V3 trial=target+addZ(bearing(look+offset)*dist,dist*(mode==1?.27f:mode==5?.36f:.166f));
             if(!path(v,target,trial))continue;
             float rank=dist-fabsf(offset)*.023f;
             if(rank>score){pt=trial;score=rank;}
             break;
          }
       }
       if(score<=-99)person=false;
       if(person&&mode==5){anchor=pt;anchored=true;}
    }
    float half=person?.715f:.935f;
    if(!person)return {v.head,half,half*9/16,0,0};
    V3 direction=target-pt;
    return Eye::look(pt,direction.yaw(),direction.pitch()+angle,half,half*9/16);
 }
 void error(Travel& v){
    phase=0;v.notice.say(v.time,3.2f,"照片没能保存，请检查头显空间后再试");
 }
 void scene(Travel& v,Painter& p,Frame& f,Brush& brush,OarHands& grips){
    bool person=mode!=0&&v.ring<0;
    Eye shot=lens(v,0,person);float zoom=f.magnify;
    if(phase==1&&requestedZoom>1){shot=optical;person=false;f.magnify=requestedZoom;}
    else if(!mode&&v.glass.on)shot=v.glass.photo();
    int before=f.live.n,feet=f.nf;
    if(person)Equipment::visitor(v,f);
    p.prepare(shot,f);print.bind();
    p.draw(shot,f,print.w);
    if(!person&&f.boat&&requestedZoom<=1&&!v.glass.on)grips.paint(shot,silks[v.book.role],f);
    brush.pass(shot,0,brush.lastGround,true);
    f.live.n=before;f.nf=feet;f.magnify=zoom;
    latest=person?mode:0;
 }
 void expose(Travel& v,Painter& p,Frame& f,Brush& brush,OarHands& grips){
    if(phase!=1||v.time<when)return;
    if(!print.init(1920,1080)){error(v);return;}
    scene(v,p,f,brush,grips);
    if(preview){phase=0;return;}
    if(!buffer)glGenBuffers(1,&buffer);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,buffer);
    glBufferData(GL_PIXEL_PACK_BUFFER,print.w*print.h*4,nullptr,GL_STREAM_READ);
    glReadPixels(0,0,print.w,print.h,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    sync=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);glFlush();
    if(!sync||!validGL("取景")){error(v);return;}
    phase=2;
 }
 void next(Travel& v,Device& host){
    if(phase==2){
       auto seen=glClientWaitSync(sync,0,0);
       if(seen==GL_TIMEOUT_EXPIRED)return;
       glDeleteSync(sync);sync=nullptr;
       if(seen==GL_WAIT_FAILED){error(v);return;}
       glBindBuffer(GL_PIXEL_PACK_BUFFER,buffer);
       U8* bytes=(U8*)glMapBufferRange(GL_PIXEL_PACK_BUFFER,0,print.w*print.h*4,GL_MAP_READ_BIT);
       bool copied=bytes&&host.photo(bytes,print.w,print.h);
       if(bytes)glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
       glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
       if(!copied){error(v);return;}
       phase=3;
    }
    if(phase==3){
       auto result=host.photoState();
       if(result==2){
          v.book.earn(FramePhoto);
          if(requestedZoom>1)v.notice.say(v.time,2.05f,"已保存　·　望远镜 %.1f 倍",requestedZoom);
          else v.notice.say(v.time,2.57f,latest!=mode?"身后空间不足，已保存眼前所见":"已保存到头显　·　%s",cameras[latest]);
          phase=0;
       }else if(result<0)error(v);
    }
 }
 void drop(){
    print.drop();if(buffer)glDeleteBuffers(1,&buffer);if(sync)glDeleteSync(sync);
    buffer=0;sync=nullptr;
 }
};
} // namespace ru
