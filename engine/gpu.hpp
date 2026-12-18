#pragma once
#include "base.hpp"
#if defined(__ANDROID__) || defined(GARDEN_GLES)
#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#endif
namespace ru {
#include "shaders.hpp"
#if defined(__ANDROID__) || defined(GARDEN_GLES)
static constexpr const char* header="#version 300 es\n";
static constexpr const char* precisionLine="precision highp float;\nprecision highp int;\n";
#else
static constexpr const char* header="#version 410 core\n";
static constexpr const char* precisionLine="#define highp\n#define mediump\n#define lowp\n";
#endif
struct Shader{
 GLuint program=0;
 GLint eye=-1,frustum=-1,right=-1,front=-1,top=-1,sun=-1,lx=-1,ly=-1,shadow=-1,model=-1;
 // All names are compile-time constants. Resolve them just once per program.
 struct Location{const char* key;GLint slot;};
 mutable Location known[52]{};mutable int used=0;
 GLint get(const char* name)const{
    for(int i=0;i<used;i++)if(known[i].key==name)return known[i].slot;
    auto result=glGetUniformLocation(program,name);
    if(used<count(known))known[used++]={name,result};
    return result;
 }
 bool make(const char* vs,const char* fs,const char* vprefix="",const char* fprefix="",const char* fext="",const char* vext=""){
    GLuint prog=glCreateProgram();
    for(int j=0;j<2;j++){
       GLuint q=glCreateShader(j?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);
       const char* list[]={header,j?fext:vext,precisionLine,j?fprefix:vprefix,j?fs:vs};
       glShaderSource(q,5,list,nullptr);glCompileShader(q);
       GLint ok=0;glGetShaderiv(q,GL_COMPILE_STATUS,&ok);
       if(!ok){char text[1024];glGetShaderInfoLog(q,sizeof(text),nullptr,text);logMessage("GLSL %d %.36s %s",j,j?fs:vs,text);
          glDeleteShader(q);glDeleteProgram(prog);return false;}
       glAttachShader(prog,q);glDeleteShader(q);
    }
    glLinkProgram(prog);GLint ok=0;glGetProgramiv(prog,GL_LINK_STATUS,&ok);
    if(!ok){char text[1024];glGetProgramInfoLog(prog,sizeof(text),nullptr,text);logMessage("链接 %s",text);glDeleteProgram(prog);return false;}
    program=prog;used=0;
    eye=get("eye");frustum=get("xrFrustum");right=get("rightAx");front=get("forwardAx");top=get("upAx");
    sun=get("solar");lx=get("lightX");ly=get("lightY");shadow=get("shadeCenter");model=get("model[0]");
    glUseProgram(program);
    const V3 light={.8348f,.3562f,.4198f};
    V3 a={light.y,-light.x,0};a=a.unit();
    V3 b={-light.z*a.y,light.z*a.x,-light.xy().len()};
    set4(sun,light,0);set4(lx,a,0);set4(ly,b,0);
    return true;
 }
 void drop(){if(program)glDeleteProgram(program);program=0;}
 void i(const char* key,int val)const{glUniform1i(get(key),val);}
 void f(const char* key,float val)const{glUniform1f(get(key),val);}
 void v3(const char* key,V3 v)const{glUniform3f(get(key),v.x,v.y,v.z);}
 static void set4(GLint p,V3 v,float a){if(p>=0)glUniform4f(p,v.x,v.y,v.z,a);}
 void start(const Eye& c,float t,float nearPlane=.049f)const{
    glUseProgram(program);
    float farPlane=4400;
    set4(eye,c.pos,t);set4(right,c.r,c.xx);set4(front,c.f,nearPlane);set4(top,c.u,c.yy);
    glUniform4f(frustum,c.ox,c.oy,(farPlane+nearPlane)/(farPlane-nearPlane),-2*farPlane*nearPlane/(farPlane-nearPlane));
 }
};
static inline bool validGL(const char* label){
 GLenum err=glGetError();if(!err)return true;
 logMessage("%s GL 错误 %u",label,err);return false;
}
static inline void texture(int unit,GLuint name){
 glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,name);
}
static inline GLuint tex2D(int unit,int w,int h,GLenum fmt,GLenum pix,GLenum data,const void* ptr,bool smoothTex=true,bool repeat=false,bool mip=false){
 GLuint tex;glGenTextures(1,&tex);texture(unit,tex);
 GLenum min=smoothTex?(mip?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR):GL_NEAREST;
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,min);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,smoothTex?GL_LINEAR:GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,repeat?GL_REPEAT:GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,repeat?GL_REPEAT:GL_CLAMP_TO_EDGE);
 glTexImage2D(GL_TEXTURE_2D,0,fmt,w,h,0,pix,data,ptr);
 if(mip)glGenerateMipmap(GL_TEXTURE_2D);
 return tex;
}
struct Target{
 GLuint fbo=0,tex=0,z=0;int w=0,h=0;
 void drop(){
    if(fbo)glDeleteFramebuffers(1,&fbo);
    if(tex)glDeleteTextures(1,&tex);
    if(z)glDeleteRenderbuffers(1,&z);
    w=h=0;fbo=tex=z=0;
 }
 bool init(int width,int height,bool depthOnly=false){
    if(fbo&&w==width&&h==height)return true;
    drop();w=width;h=height;glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    if(depthOnly){
       tex=tex2D(1,w,h,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
       glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
       glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
       glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,tex,0);
       const GLenum drawNone=GL_NONE;glDrawBuffers(1,&drawNone);glReadBuffer(GL_NONE);
    }else{
       tex=tex2D(9,w,h,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
       glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
       glGenRenderbuffers(1,&z);glBindRenderbuffer(GL_RENDERBUFFER,z);
       glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
       glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,z);
    }
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){drop();return false;}
    return true;
 }
 void bind()const{
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,w,h);
    glDisable(GL_SCISSOR_TEST);glDepthMask(GL_TRUE);glClear(GL_DEPTH_BUFFER_BIT|(z?GL_COLOR_BUFFER_BIT:0));
 }
};
struct Random{
 U32 state=1786;
 float next(){state=state*1664525u+1013904223u;return (state>>8)*(1.f/16777216);}
};
inline GLuint noiseMap(){
 Random rng;U8* data=(U8*)malloc(256*256*4);if(!data)return 0;
 float* q=(float*)calloc(256*256*2,sizeof(float));if(!q){free(data);return 0;}
 for(int i=0;i<5;i++){
    int nt=8<<i,cell=256/nt;
    constexpr float a[5]={.54f,.22f,.13f,.071f,.039f},b[5]={0,0,.32f,.33f,.35f};
    float* values=(float*)malloc(nt*nt*sizeof(float));if(!values){free(data);free(q);return 0;}
    for(int k=0;k<nt*nt;k++)values[k]=rng.next();
    auto at=[&](int x,int y){return values[(x%nt)+(y%nt)*nt];};
    for(int y=0;y<256;y++)for(int x=0;x<256;x++){
       int r=x/cell,c=y/cell,k=2*(y*256+x);
       float u=ease(float(x%cell)/cell),v=ease(float(y%cell)/cell);
       float m=mix(mix(at(r,c),at(r+1,c),u),mix(at(r,c+1),at(r+1,c+1),u),v);
       q[k]+=a[i]*m;q[k+1]+=b[i]*m;
    }
    free(values);
 }
 for(int i=0;i<256*256;i++){data[i*4]=U8(rng.next()*255);data[i*4+1]=U8(sat(q[i*2])*255);data[i*4+2]=U8(sat(q[i*2+1])*255);data[i*4+3]=255;}
 auto tex=tex2D(8,256,256,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,data,true,true,true);free(q);free(data);return tex;
}
inline GLuint branchMap(){
 Random rng;int w=1024,h=512;
 U8* data=(U8*)calloc(w*h,4);if(!data)return 0;
 for(int tile=0;tile<8;tile++){
    float phase=rng.next()*PI*2;
    const int x0=tile%4*256,y0=tile/4*256;
    for(int j=0;j<51;j++){
       float phi=j*2.4f+phase,r=powf(rng.next(),.7f)*68.f,theta=phi+rng.next()-.5f;
       V2 a={128+r*cosf(phi),128+r*sinf(phi)},d={cosf(theta),sinf(theta)};
       float l=24+rng.next()*23,shade=.31f+.39f*j/51+rng.next()*.11f;
       for(int k=0;k<16;k++){
          float t=(k/2+.12f)/8.f;
          V2 base=a+d*(l*t),e=d.rot(((k&1)?1:-1)*(21+rng.next()*37));
          float length=hi(4.f,l*(.61f-.27f*t)*(.71f+rng.next()*.59f)),leaf=shade*(.81f+.36f*rng.next());
          float width=hi(1.48f,length*(.17f+.136f*rng.next()));
          for(float s=0;s<=length;s+=.65f){
             V2 pos=base+e*s;float q=width*hi(0.f,sinf(PI*s/length));
             for(float v=-q;v<=q;v+=.72f){
                int x=int(pos.x-e.y*v),y=int(pos.y+e.x*v);if(x<4||y<4||x>=252||y>=252)continue;
                U8* f=data+4*(x0+x+(y+y0)*w);float intensity=leaf+(fabsf(v)<.51f?.09f:0);
                f[0]=f[1]=U8(255*sat(intensity));f[2]=U8(205*sat(intensity));f[3]=255;
             }
          }
       }
    }
 }
 auto tex=tex2D(12,w,h,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,data,true,false,true);free(data);
 // Each 256px branch tile must retain its transparent margin. Coarser atlas
 // levels bleed into the next branch and create stray lines above the trees.
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,4);
 return tex;
}
} // namespace ru
