#pragma once
#include "gpu.hpp"
namespace ru {
static const char* const brassFS=R"GLSL(
in vec2 tc;out vec4 color;
uniform vec4 lens;
void main(){
 vec2 p=(tc*2.-1.+lens.xy)*lens.zw;
 float d=length(p),r=d/.466;
 if(r<.70)discard;
 float edge=max(.001,fwidth(r));
 vec3 night=vec3(.016,.033,.050);
 if(r>1.18){color=vec4(night,1.);return;}
 // Metal bands lit from above, with a fine knurled grip.
 float phi=atan(p.x,p.y);
 float shine=.5+.5*cos(phi+.73);
 vec3 light=mix(vec3(.234,.115,.041),vec3(.95,.733,.414),shine);
 vec3 surface=night;
 if(r>=.992&&r<1.145){
    float ribs=sin(phi*132.);
    float spec=exp(-pow(abs(r-1.031)*127.,2.));
    float grooved=step(1.072,r)*step(r,1.122);
    surface=light*(.29+.34*shine+.31*cos((r-.992)*95.)+.21*grooved*ribs)+spec*.33;
    if(r>1.052&&r<1.071)surface=mix(night,light,.18);
    if(abs(r-1.13)<.004||abs(r-1.015)<.004)surface=mix(light,vec3(1.),.19);
    if(r<1.009)surface=mix(night,light,.21);
 }
 float alpha=.68*smoothstep(.765,1.,r)+.32*smoothstep(.987,.995,r);
 if(r<.992){
    surface=night;
    float tick=abs(fract(phi*30./3.14159265+.5)-.5);
    float cut=cos(phi*12.)>.98?.875:.938;
    float mark=(1.-smoothstep(.016,.059,tick))*step(cut,r)*step(r,.976);
    float ring=(1.-smoothstep(.0015,.0015+edge,abs(r-.982)))*.69;
    float k=max(mark*.81,ring);
    alpha=max(alpha,k);surface=mix(surface,vec3(.99,.85,.58),k);
 }
 color=vec4(surface,clamp(alpha,0.,1.));
}
)GLSL";
struct Eyepiece{
 Shader shader;
 bool setup(){return shader.make(fullVS,brassFS);}
 void draw(const Eye& c,GLuint vao){
    glBindVertexArray(vao);glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(shader.program);glUniform4f(shader.get("lens"),c.ox,c.oy,c.xx,c.yy);
    glDrawArrays(GL_TRIANGLES,0,3);
    glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
 }
 void drop(){shader.drop();}
};
} // namespace ru
