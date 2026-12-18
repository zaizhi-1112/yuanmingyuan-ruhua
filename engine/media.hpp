#pragma once
#include "gpu.hpp"
#include "journey.hpp"
namespace ru {
// Platform callbacks are only invoked on the owning GL thread.
struct Device {
 bool connect();
 bool request(const char* key,int maxEdge);
 int transfer();
 bool beginFilm(GLuint texture,int ms);
 int movieTime(float* transform,bool timing);
 void playback(bool run,int ms,float volume);
 void endFilm();
 void saveBook(Passport& b);
 void readBook(Passport& b);
 bool photo(U8* p,int w,int h);
 int photoState();
 bool recordStart(bool sound);
 int recordFrame(U8* frame,int bytes,I16* pcm,int samples,int frameIndex);
 void recordStop();
 int recordState();
 int recordLast();
 void disconnect();
};
struct Image{
 GLuint tex;
 int w,h;
 float aspect()const{return float(w)/hi(h,1);}
};
struct Library{
 struct Picture{
    Image file;char name[70];
    U32 age;bool failed;
 };
 Picture pages[27]{};
 int work=-1,edge=0;
 U32 frame=0;int pixels=0;
 Device platform;
 bool setup(){glGetIntegerv(GL_MAX_TEXTURE_SIZE,&edge);return edge>=4096&&platform.connect();}
 int oldest(){
    int index=-1;
    for(int j=0;j<count(pages);j++){
       if(j==work||pages[j].age==frame)continue;
       if(!pages[j].file.tex&&!pages[j].failed)return j;
       if(index<0||pages[j].age<pages[index].age)index=j;
    }
    return index;
 }
 void forget(Picture& p){
    if(p.file.tex){pixels-=p.file.w*p.file.h;glDeleteTextures(1,&p.file.tex);}
    p={};
 }
 void advance(){
    frame++;
    if(work<0)return;
    auto& p=pages[work];Image& image=p.file;
    if(!image.tex)glGenTextures(1,&image.tex);
    texture(2,image.tex);
    int size=platform.transfer();
    if(!size)return;
    work=-1;
    if(size<0||glGetError()!=GL_NO_ERROR){
       logMessage("图册无法展开 %s",p.name);p.failed=true;glDeleteTextures(1,&image.tex);image={};return;
    }
    bool ring=!strncmp(p.name,"r-",2);
    image.w=size>>16;image.h=size&65535;
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,ring?GL_LINEAR:GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,ring?GL_REPEAT:GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    if(!ring)glGenerateMipmap(GL_TEXTURE_2D);
    pixels+=image.w*image.h;p.age=frame;
    for(int k=0;k<26&&pixels>22800000;k++){
       int victim=-1;
       for(int j=0;j<count(pages);j++)if(pages[j].file.tex&&frame-pages[j].age>1&&
          (victim<0||pages[j].age<pages[victim].age))victim=j;
       if(victim<0)break;
       forget(pages[victim]);
    }
 }
 Image find(const char* key,bool small=false){
    if(!key||!*key)return {};
    char name[70];snprintf(name,sizeof(name),"%s%s",small?"tn-":"",key);
    for(int j=0;j<count(pages);j++)if(same(pages[j].name,name)){
       auto& p=pages[j];p.age=frame;
       return j==work?Image{}:p.failed?Image{0,-1,-1}:p.file;
    }
    if(work<0){
       int next=oldest();
       if(next>=0&&platform.request(name,lo(edge,5000))){
          auto& p=pages[next];forget(p);strcpy(p.name,name);p.age=frame;work=next;
       }
    }
    return {};
 }
 void drop(){
    for(auto& p:pages)forget(p);
    platform.disconnect();
 }
};
constexpr char cinemaVS[]=R"GLSL(
uniform vec3 origin,axisX,axisY;uniform mat4 sampleMatrix;
out vec2 look;
void main(){
 int k=gl_VertexID;
 vec2 pt=vec2(k==1||k==2||k==4?1.:0.,k==2||k==4||k==5?1.:0.);
 gl_Position=vp(origin+axisX*(pt.x-.5)+axisY*(pt.y-.5));
 look=(sampleMatrix*vec4(pt,0.,1.)).xy;
}
)GLSL";
constexpr char cinemaFS[]=R"GLSL(
in vec2 look;
#ifdef EXTERNAL
uniform highp samplerExternalOES film;
#else
uniform highp sampler2D film;
#endif
out vec4 color;
void main(){color=vec4(texture(film,look).rgb,1.);}
)GLSL";
struct Theatre{
 Shader shader;Plane screen{};
 GLuint tex=0,vao=0;
 bool active=false,playing=false,first=false,failed=false,focused=false,ended=false,audible=true;
 int chapter=0,ms=0,length=60000;
 bool local=false;
 float matrix[16]{},tick=0;
#ifdef __ANDROID__
 static constexpr GLenum type=GL_TEXTURE_EXTERNAL_OES;
#else
 static constexpr GLenum type=GL_TEXTURE_2D;
#endif
 void close(Device& host){
    if(active)host.endFilm();
    active=playing=first=false;
    if(tex)glDeleteTextures(1,&tex);
    tex=0;
 }
 bool show(Device& host,const Pose& head,int second,bool sound){
    close(host);
    if(!shader.program){
#ifdef __ANDROID__
       if(!shader.make(cinemaVS,cinemaFS,space3,"","#extension GL_OES_EGL_image_external_essl3 : require\n#define EXTERNAL\n"))return false;
#else
       if(!shader.make(cinemaVS,cinemaFS,space3))return false;
#endif
       glGenVertexArrays(1,&vao);
    }
    glGenTextures(1,&tex);glActiveTexture(GL_TEXTURE7);glBindTexture(type,tex);
    glTexParameteri(type,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(type,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(type,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(type,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    screen=ahead(head,2.08f,3.35f,2.72f,1.53f);
    local=second<0;length=local?limit(host.recordLast(),1,60000):60000;
    chapter=0;ms=limit(second*1000,0,59000);tick=0;audible=sound;
    if(!host.beginFilm(tex,local?-1:ms)){close(host);return false;}
    playing=active=focused=true;failed=ended=first=false;
    host.playback(true,-1,sound?1.f:0.f);return true;
 }
 void command(Device& host,bool run,int target=-1){
    if(!active)return;
    if(target>=0){ms=limit(target,0,hi(0,length-100));ended=false;target=ms;}
    playing=run;host.playback(focused&&run,target,audible?1.f:0.f);
 }
 void focus(Device& host,bool on){focused=on;if(active)command(host,playing);}
 void advance(Device& host,float dt){
    if(!active||failed)return;
    glActiveTexture(GL_TEXTURE7);glBindTexture(type,tex);
    tick+=dt;bool check=tick>.184f;
    int result=host.movieTime(matrix,check);
    if(result<0){failed=true;playing=false;return;}
    first|=(result&(1<<20))!=0;
    if(check){
       if(result&(3<<17))ms=result&131071;
       tick=0;
    }
    if((result&(3<<17))==(2<<17)){playing=false;ended=true;ms=length;}
    for(int i=0;i<count(films);i++)if(ms>=films[i].time*1000)chapter=i;
 }
 void draw(const Eye& c){
    if(!active||!first||failed)return;
    glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glBindVertexArray(vao);
    glActiveTexture(GL_TEXTURE7);glBindTexture(type,tex);
    shader.start(c,0);shader.i("film",7);
    shader.v3("origin",screen.pos);shader.v3("axisX",screen.r*screen.w);shader.v3("axisY",screen.u*screen.h);
    glUniformMatrix4fv(shader.get("sampleMatrix"),1,GL_FALSE,matrix);
    glDrawArrays(GL_TRIANGLES,0,6);
 }
 void drop(Device& host){
    close(host);shader.drop();glDeleteVertexArrays(1,&vao);vao=0;
 }
};
} // namespace ru
