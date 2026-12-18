#pragma once
#include "camera.hpp"
namespace ru {
// 1280x720 Rec.709 limited range, top first. Pack four adjacent samples per
// pixel into Y + Cb + Cr bands. Chroma is averaged at true 2x2 pixel centres.
static constexpr char i420FS[]=R"GLSL(
uniform highp sampler2D shot;
out vec4 color;
void main(){
 int x=int(gl_FragCoord.x)*4;
 int y=int(gl_FragCoord.y);
 if(y<720){
    ivec2 p=ivec2(x,719-y);
    const vec3 lum=vec3(46.5594,156.6288,15.8118);
    vec4 v=vec4(dot(lum,texelFetch(shot,p,0).rgb),
                dot(lum,texelFetch(shot,p+ivec2(1,0),0).rgb),
                dot(lum,texelFetch(shot,p+ivec2(2,0),0).rgb),
                dot(lum,texelFetch(shot,p+ivec2(3,0),0).rgb));
    color=(v+16.)/255.;
 }else{
    int j=(y-720)%180*2+x/640;
    vec2 a=vec2(float(x%640)+.5,359.5-float(j));
    vec2 inv=vec2(1./640.,1./360.);
    vec3 chroma=y<900?vec3(-25.664,-86.336,112.):vec3(112.,-101.73,-10.27);
    vec4 v=vec4(dot(chroma,textureLod(shot,a*inv,0.).rgb),
       dot(chroma,textureLod(shot,(a+vec2(1,0))*inv,0.).rgb),
       dot(chroma,textureLod(shot,(a+vec2(2,0))*inv,0.).rgb),
       dot(chroma,textureLod(shot,(a+vec2(3,0))*inv,0.).rgb));
    color=(v+128.)/255.;
 }
}
)GLSL";
struct Capture{
 static constexpr int W=1280,H=720,YUV=W*H*3/2,Fps=24,Limit=Fps*60;
 enum Stage{Idle,Opening,Live,Drain,Writing};
 Stage stage=Idle;
 Camera lens;
 struct Slot{GLuint buffer=0;GLsync fence=nullptr;int frame=0;} queue[2]{};
 Target plane;Shader shader;GLuint vao=0;
 Array<I16> pcm;
 double elapsed=0;
 int submitted=-1,delivered=-1,head=0,n=0,lastLength=0;
 bool audible=false,rolling=false;
 bool active()const{return stage==Opening||stage==Live;}
 bool busy()const{return stage!=Idle;}
 bool resources(){
    if(!shader.program&&!shader.make(fullVS,i420FS))return false;
    if(!vao)glGenVertexArrays(1,&vao);
    if(!lens.print.init(W,H)||!plane.init(W/4,H+H/2)||!pcm.set(24000))return false;
    for(auto& q:queue)if(!q.buffer){
       glGenBuffers(1,&q.buffer);glBindBuffer(GL_PIXEL_PACK_BUFFER,q.buffer);
       glBufferData(GL_PIXEL_PACK_BUFFER,YUV,nullptr,GL_STREAM_READ);
    }
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    return validGL("录像缓冲");
 }
 void discard(){
    for(auto& q:queue){if(q.fence)glDeleteSync(q.fence);q.fence=nullptr;}
    n=head=0;
 }
 void release(){
    discard();
    for(auto& q:queue){if(q.buffer)glDeleteBuffers(1,&q.buffer);q.buffer=0;}
    plane.drop();lens.drop();shader.drop();if(vao)glDeleteVertexArrays(1,&vao);vao=0;
 }
 void drop(Device& host,Tape& audio){
    audio.listen(false);if(stage!=Idle)host.recordStop();
    stage=Idle;rolling=false;release();
 }
 void begin(Travel& v,Device& host,Tape& audio,int requested){
    if(busy())return;
    audible=v.book.sound&&audio.pcm.p;
    if(!resources()||!host.recordStart(audible)){
       release();v.notice.say(v.time,3.4f,"暂时无法录像，请检查空间或改用拍照");return;
    }
    audio.listen(false);elapsed=0;rolling=false;
    submitted=delivered=-1;discard();lens.mode=v.ring>=0?0:wrap(requested,6);
    lens.anchored=false;stage=Opening;
    v.notice.say(v.time,1.8f,"正在准备游园录像");
 }
 void stop(Tape& mix){
    mix.listen(false);rolling=false;if(active())stage=Drain;
 }
 bool read(Device& host,Tape& audio){
    while(n){
       Slot& q=queue[head];
       auto status=glClientWaitSync(q.fence,0,0);
       if(status==GL_TIMEOUT_EXPIRED)return true;
       glDeleteSync(q.fence);q.fence=nullptr;if(status==GL_WAIT_FAILED)return false;
       glBindBuffer(GL_PIXEL_PACK_BUFFER,q.buffer);
       auto p=(U8*)glMapBufferRange(GL_PIXEL_PACK_BUFFER,0,YUV,GL_MAP_READ_BIT);
       int samples=lo(12000,(q.frame-delivered)*2000);
       audio.take(pcm.p,samples,audible);
       int result=p?host.recordFrame(p,YUV,pcm.p,samples,q.frame):-1;
       if(p)glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
       glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
       if(result<0)return false;
       if(result>0)delivered=q.frame;
       head=(head+1)%count(queue);n--;
    }
    return true;
 }
 void process(Travel& v,Painter& painter,Frame& f,Brush& brush,OarHands& grips,Device& host,Tape& audio,float dt,bool pause){
    if(!busy())return;
    int status=host.recordState();
    if(status<0){
       drop(host,audio);v.notice.say(v.time,3.4f,"录像没有完成，请检查头显空间后重试");return;
    }
    if(stage==Opening&&status==2){
       stage=Live;v.notice.say(v.time,2.65f,"正在录制　·　开册可结束录像");
    }
    if(stage==Live||stage==Drain){
       if(!read(host,audio)){stop(audio);discard();}
       if(stage==Drain&&!n){
          host.recordStop();stage=Writing;
          v.notice.say(v.time,2.4f,"正在保存游园录像");
       }
    }
    if(stage==Writing&&status==4){
       stage=Idle;lastLength=host.recordLast();release();
       v.notice.say(v.time,3.6f,"录像已保存　·　可从换装留影回看");return;
    }
    if(stage!=Live)return;
    bool was=rolling;rolling=!pause;
    if(rolling!=was)audio.listen(rolling&&audible);
    if(!rolling)return;
    int index=int(floor(elapsed*Fps+1e-5));
    elapsed+=dt;
    if(index>=Limit){stop(audio);return;}
    if(index<=submitted||n>=count(queue))return;
    Slot& q=queue[(head+n)%count(queue)];
    float bias=painter.garden.bias,quality=painter.garden.quality;
    painter.garden.quality=hi(quality,1.55f);
    lens.scene(v,painter,f,brush,grips);
    painter.garden.quality=quality;painter.garden.bias=bias;
    plane.bind();glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);
    glBindVertexArray(vao);glUseProgram(shader.program);
    shader.i("shot",11);texture(11,lens.print.tex);
    glDrawArrays(GL_TRIANGLES,0,3);glEnable(GL_DEPTH_TEST);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,q.buffer);
    glReadPixels(0,0,W/4,H+H/2,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    q.fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);glFlush();
    if(!q.fence||!validGL("录制园景")){stop(audio);discard();return;}
    q.frame=submitted=index;n++;
 }
};
} // namespace ru
