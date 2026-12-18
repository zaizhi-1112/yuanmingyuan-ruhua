#pragma once
#include "media.hpp"
namespace ru {
#include "glyphs.hpp"
namespace paint{
constexpr U32 ink=0x101e32,base=0x14273c,satin=0x243d57,border=0x44627a,dusk=0x172e46,skyblue=0xbbd4ec,snow=0xf6f8fc,
 gold=0xffda91,apricot=0xea845e,coral=0xd96e50,water=0x82e2db,cool=0x214e61,bright=0xffecc9,inked=0x241d1d;
}
static inline int pointCode(const char*& s){
 U8 lead=*s++;if(lead<128)return lead;
 int n=lead<224?1:lead<240?2:3;int code=lead&(127>>(n+1));
 for(int i=0;i<n;i++){
    if((*s&192)!=128)return '?';
    code=(code<<6)|(*s++&63);
 }
 return code;
}
static inline int glyph(int code){
 int lo=0,hi=count(glyphCodes);
 while(lo<hi){int k=(lo+hi)>>1;if(glyphCodes[k]<(U32)code)lo=k+1;else hi=k;}
 return lo<count(glyphCodes)&&glyphCodes[lo]==(U32)code?lo:31;
}
static inline float measure(const char* label,float height,int n=99999){
 label=tr(label);float w=0;
 for(int i=0;*label&&i<n;i++)w+=advances[glyph(pointCode(label))];
 return w*height*.001f;
}
static inline U32 colorBytes(U32 c,float alpha=1){
 return (c>>16)|((c>>8&255)<<8)|((c&255)<<16)|(U32(sat(alpha)*255+.5f)<<24);
}
constexpr char panelVS[]=R"GLSL(
layout(location=0)in vec3 xyz;
layout(location=1)in vec2 uv;
layout(location=2)in vec4 tone;
layout(location=3)in vec4 shape;
layout(location=4)in vec2 opts;
out vec2 st;out vec2 localXY;flat out vec4 paint;flat out vec2 span;flat out vec2 setting;
void main(){gl_Position=vp(xyz);paint=tone;localXY=shape.xy;span=shape.zw;setting=opts;st=uv;}
)GLSL";
constexpr char panelFS[]=R"GLSL(
in vec2 st;in vec2 localXY;flat in vec4 paint;flat in vec2 span;flat in vec2 setting;
uniform highp sampler2D page;
out vec4 color;
void main(){
 vec4 ink=paint;
 if(setting.y< -3.5){
    float t=length(2.*st-1.);
    ink.a*=1.-smoothstep(.025,1.,t);
 }else if(setting.y< -1.5){
    vec2 p=st*2.-1.;
    vec3 top=mix(vec3(.45,.235,.16),vec3(.129,.355,.464),smoothstep(.04,.62,-p.y));
    top=mix(top,vec3(.055,.087,.202),smoothstep(-.04,.43,p.y));
    float phase=(-2.-setting.y)*6.283185;
    vec2 needle=vec2(-sin(phase),cos(phase));
    ink.rgb=top+vec3(.191,.114,.044)*smoothstep(.89,.999,dot(p,needle)/max(.01,length(p)));
    float d=length(p)-1.;
    ink.a*=1.-smoothstep(-fwidth(d),fwidth(d),d);
 }else if(setting.y<-.5){
    float a=texture(page,st).r;ink.a*=smoothstep(.115,.82,a);
 }else{
    if(setting.y>1.5){
       ivec2 cell=clamp(ivec2(st*vec2(5376.,3600.)),ivec2(0),ivec2(5375,3599));
       vec4 blockData=texelFetch(page,cell/2,0);
       int value=int(blockData[(cell.y&1)*2+(cell.x&1)]*255.+.5),t=value&7;
       vec3 c=t==1?vec3(34,98,139):t==2?vec3(96,156,183):t==3?vec3(53,69,87):
              t==4?vec3(171,180,161):vec3(133,169,151);
       if(setting.y==3.&&(value&8)>0)c=vec3(87,225,242);
       if(setting.y==4.&&(value&16)>0)c=vec3(255,223,163);
       if(setting.y>=5.)c=(value&(1<<int(setting.y)))!=0?vec3(255,205,117):c*.68;
       ink.rgb*=c/255.;
    }else if(setting.y>.5)ink*=texture(page,st);
    if(setting.x>.5){
       float r=setting.x;
       vec2 q=abs(localXY)-span+r;
       float d=length(max(q,0.))+min(max(q.x,q.y),0.)-r;
       float aa=max(fwidth(d)*.6,.28);ink.a*=1.-smoothstep(-aa,aa,d);
    }
 }
 color=ink;
}
)GLSL";
constexpr char veilFS[]=R"GLSL(
in vec2 tc;uniform vec3 tone;uniform vec2 edge;uniform vec4 lens;
out vec4 color;
void main(){
 float r=length((tc*2.-1.+lens.xy)*lens.zw);
 float shade=smoothstep(.49,1.27,r)*edge.y;
 color=vec4(tone,edge.x+(1.-edge.x)*shade);
}
)GLSL";
struct Paper{
 struct Vertex{V3 p;V2 uv;U32 rgba;V2 xy,half;V2 input;};
 struct Batch{GLuint id;int begin,n;};
 Array<Vertex> vertices;Array<Batch> blocks;
 GLuint vao=0,buffer=0,font=0;Shader shader,veil;
 Plane surface{};float w=0,h=0;
 bool init(){
    if(!shader.make(panelVS,panelFS,space3)||!veil.make(fullVS,veilFS))return false;
    auto data=asset("characters.bin");
    if(data.length!=glyphWidth*glyphHeight){data.close();return false;}
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    font=tex2D(3,glyphWidth,glyphHeight,GL_R8,GL_RED,GL_UNSIGNED_BYTE,data.data,true,false,true);
    glPixelStorei(GL_UNPACK_ALIGNMENT,4);data.close();
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);
    glGenBuffers(1,&buffer);glBindBuffer(GL_ARRAY_BUFFER,buffer);
    for(int j=0;j<5;j++)glEnableVertexAttribArray(j);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,uv));
    glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(Vertex),(void*)offsetof(Vertex,rgba));
    glVertexAttribPointer(3,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,xy));
    glVertexAttribPointer(4,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,input));
    return vertices.reserve(12500)&&blocks.reserve(125)&&validGL("游园册");
 }
 void begin(){vertices.clear();blocks.clear();}
 void use(const Plane& backing,float width,float height){surface=backing;w=width;h=height;}
 V3 world(float x,float y)const{return surface.uv(x/w,y/h);}
 void rect(Rect b,U32 col,float rad=0,float opacity=1,GLuint tex=0,Rect uv={0,0,1,1},float mode=0,V2 axis={1,0}){
    if(b.w<.001f||b.h<.001f||opacity<.003f)return;
    GLuint page=tex?tex:font;
    int pos=vertices.n;auto q=vertices.allocate(6);if(!q)return;
    if(!blocks.n||blocks[blocks.n-1].id!=page)blocks.add({page,pos,0});
    blocks[blocks.n-1].n+=6;
    V2 mid{b.x+b.w*.5f,b.y+b.h*.5f},half{b.w*.5f,b.h*.5f};
    auto rgba=colorBytes(col,opacity);
    for(int i=0;i<4;i++){
       float tx=i==1||i==2,ty=i>=2;
       V2 xy{(tx*2-1)*half.x,(ty*2-1)*half.y};
       V2 p=mid+axis*xy.x+V2{-axis.y,axis.x}*xy.y;
       q[i==3?5:i]={world(p.x,p.y),{uv.x+tx*uv.w,uv.y+ty*uv.h},rgba,xy,half,{lo(rad,lo(half.x,half.y)),mode}};
    }
    q[3]=q[0];q[4]=q[2];
 }
 void disk(float x,float y,float radius,U32 col,float alpha=1){rect({x-radius,y-radius,2*radius,2*radius},col,radius,alpha);}
 void line(V2 a,V2 b,float wide,U32 col,float alpha=1){
    float n=(b-a).len();if(n<.01f)return;
    rect({(a.x+b.x-n-wide)*.5f,(a.y+b.y-wide)*.5f,n+wide,wide},col,wide*.5f,alpha,0,{},0,(b-a)*(1.f/n));
 }
 void photo(Rect b,Image pic,float rad=0,bool crop=true,Rect sample={0,0,1,1},float alpha=1,bool flip=false){
    if(!pic.tex){rect(b,paint::satin,rad,.94f);return;}
    float source=pic.aspect()*sample.w/sample.h,fit=b.w/b.h;
    if(crop){
       if(source>fit){float a=sample.w*fit/source;sample.x+=(sample.w-a)*.5f;sample.w=a;}
       else{float a=sample.h*source/fit;sample.y+=(sample.h-a)*.5f;sample.h=a;}
    }else if(source>fit){float s=b.w/source;b.y+=(b.h-s)*.5f;b.h=s;}
    else{float s=b.h*source;b.x+=(b.w-s)*.5f;b.w=s;}
    if(flip){sample.y=1-sample.y;sample.h*=-1;}
    rect(b,0xffffff,rad,alpha,pic.tex,sample,1);
 }
 void text(const char* str,float x,float y,float size,U32 color=paint::snow,float align=0,float bound=0,float alpha=1){
    if(!str||!*str)return;
    str=tr(str);float width=measure(str,size);
    if(bound>0&&width>bound){size*=bound/width;width=bound;}
    float offset=x-align*width;
    float cell=60.f/49*size;
    while(*str){
       int code=pointCode(str),index=glyph(code);
       float step=advances[index]*size*.001f;
       if(code!=32&&code!=0x3000){
          Rect tex{float(index%glyphCols*60)/glyphWidth,float(index/glyphCols*60)/glyphHeight,60.f/glyphWidth,60.f/glyphHeight};
          rect({offset+(step-cell)*.5f,y-cell*.5f,cell,cell},color,0,alpha,font,tex,-1);
       }
       offset+=step;
    }
 }
 void center(const char* label,Rect b,float size=33,U32 c=paint::snow){
    text(label,b.x+b.w*.5f,b.y+b.h*.5f,size,c,.5f,b.w-24);
 }
 int paragraph(const char* s,float x,float y,float maxWidth,float size,int rows,U32 col=paint::skyblue,float leading=1.47f){
    if(!s)return 0;
    s=tr(s);
    const bool western=localeIndex>1&&localeIndex!=8;
    // Measure at word boundaries. Preserve the original height budget for long
    // translations and avoid reducing every paragraph to the smallest size.
    auto layout=[&](float fontSize,int capacity,bool draw){
       const char* p=s;int row=0;
       while(*p&&row<capacity){
          const char *start=p,*space=nullptr;float width=0;
          while(*p){
             auto prev=p;int c=pointCode(p);
             if(c==10)break;
             if(c==32||c==0x3000)space=p;
             float a=advances[glyph(c)]*fontSize*.001f;
             const bool tail=c==0x3002||c==0xff0c||c==0xff1f||c==0x3001||c==0x300d||c==0xff01;
             if(prev>start&&((width+a>maxWidth&&!tail)||p-start>997)){
                p=western&&space&&space>start?space:prev;break;
             }
             width+=a;
          }
          if(draw){
             char line[1024];int n=int(p-start);
             while(n>0&&(start[n-1]==' '||start[n-1]=='\n'))--n;
             memcpy(line,start,n);
             if(*p&&row==capacity-1){memcpy(line+n,"…",3);n+=3;}
             line[n]=0;text(line,x,y+row*leading*fontSize,fontSize,col,0,maxWidth);
          }
          ++row;while(*p==' ')++p;
       }
       return *p?capacity+1:row;
    };
    int cap=rows;float px=size;
    if(localeIndex){
       while(layout(px,cap,false)>cap&&px>size*.70f){
          px-=1;cap=int((rows-.1f)*size/px+.10f);
       }
    }
    return lo(cap,layout(px,cap,true));
 }
 void seal(){
    if(!vertices.n)return;
    glBindBuffer(GL_ARRAY_BUFFER,buffer);glBufferData(GL_ARRAY_BUFFER,vertices.n*sizeof(Vertex),vertices.p,GL_STREAM_DRAW);
 }
 void draw(const Eye& c){
    if(!vertices.n)return;
    glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    shader.start(c,0,.026f);shader.i("page",3);
    glBindVertexArray(vao);
    for(auto b:blocks){texture(3,b.id);glDrawArrays(GL_TRIANGLES,b.begin,b.n);}
    glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
 }
 void fade(const Eye& eye,float density,float vignette=0,U32 tint=0x0c1320){
    if(density<.004f&&vignette<.005f)return;
    glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glBindVertexArray(vao);glUseProgram(veil.program);veil.v3("tone",rgb(tint));
    glUniform2f(veil.get("edge"),sat(density),sat(vignette));
    glUniform4f(veil.get("lens"),eye.ox,eye.oy,eye.xx,eye.yy);
    glDrawArrays(GL_TRIANGLES,0,3);
    glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
 }
 void drop(){
    shader.drop();veil.drop();glDeleteTextures(1,&font);
    glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&buffer);
 }
};
} // namespace ru
