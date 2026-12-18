#pragma once
#include "day.hpp"
namespace ru {
#include "joinery.inc"
struct SkiffTrim{
 Shader wood;GLuint vao=0,vbo=0,ibo=0;
 bool setup(){
    constexpr char vert[]=R"GLSL(
layout(location=0)in vec3 localP;
layout(location=1)in vec3 norm;
layout(location=2)in vec3 detail;
uniform vec3 start,port,course;
out vec3 p,n,d,v;
void main(){
 mat3 basis=mat3(port,course,vec3(0.,0.,1.));
 vec3 w=start+basis*localP;
 p=localP;n=basis*norm;d=detail;v=eye.xyz-w;
 gl_Position=vp(w);
}
)GLSL";
    constexpr char frag[]=R"GLSL(
in vec3 p,n,d,v;
uniform sampler2D fibres;
uniform vec4 hours;
out vec4 color;
void main(){
 vec3 N=normalize(n),V=normalize(v);
 float sun=max(0.,dot(N,solar.xyz));
 float lamp=max(0.,1.-.83*length(p-vec3(0.,1.55,.95)));
 vec3 shade=mix(vec3(.82,.76,.746),vec3(.94,.957,1.),hours.x);
 shade=mix(shade,vec3(.33,.415,.57),hours.z);
 shade+=hours.w*vec3(.88,.474,.153)*lamp;
 vec3 c;
 float shine=0.;
 if(d.z<.5){
    // Board-local grain moves with the skiff. Separate the end grain and
    // darken the seam only within the pixel footprint.
    float board=floor(p.y*12.+.5);
    float variation=fract(board*.413+board*board*.116);
    float bend=texture(fibres,vec2(p.x*.32,variation+d.y*.91)).g;
    vec2 uv=vec2(p.x*.327+variation*2.,d.y*4.8+variation*1.7+.216*bend);
    vec3 wood=texture(fibres,uv).rgb;
    vec3 grain=texture(fibres,uv*vec2(1.56,3.1)).rgb;
    float wave=sin(d.y*730.+variation*8.+bend*32.+wood.g*9.);
    float detail=1.-smoothstep(.0016,.009,fwidth(d.y));
    float figure=.57*wood.r+.28*grain.g+.15*grain.b+.045*wave*detail;
    c=mix(vec3(.309,.151,.075),vec3(.714,.482,.291),clamp(figure,0.,1.));
    c*=.883+.193*variation;
    float seam=smoothstep(.037,.041,abs(d.y));
    c*=1.-.304*seam;
    float edge=max(0.,1.-smoothstep(0.,.428,abs(d.x)));
    c*=.766+.232*edge+.076*(1.-smoothstep(.6,1.,abs(d.x)));
    float peg=length(vec2((abs(d.x)-.859)*.51,d.y));
    float aa=min(.005,.58*fwidth(peg)+.00023);
    float inset=1.-smoothstep(.006-aa,.006+aa,peg);
    c=mix(c,vec3(.273,.154,.081)+.164*(1.-smoothstep(.002,.005,peg)),inset);
    float seat=min(abs(p.y-.436),abs(p.y+.371));
    c*=.69+.31*smoothstep(.04,.18,seat);
    vec2 rope=(p.xy-vec2(-.065,.988))*vec2(1.,.9091);
    c*=.79+.21*smoothstep(.031,.054,abs(length(rope)-.09));
    float fall=length((p.xy-vec2(-.219,-.895))*vec2(1.,1.48));
    c*=.62+.38*smoothstep(.131,.277,fall);
    shine=.029;
 }else if(d.z<1.5){
    float u=d.y*18.84956-d.x*117.;
    float fade=1.-smoothstep(.45,3.,fwidth(u));
    float ridges=cos(u)*.123-cos(2.*u)*.037;
    float coarse=texture(fibres,d.xy*vec2(6.,.291)).r;
    c=vec3(.665,.476,.274)*(.829+.29*coarse+ridges*fade);
    c*=.79+.21*N.z;
    shine=.039;
 }else{
    float burnish=texture(fibres,p.xz*vec2(6.,2.)).g;
    c=mix(vec3(.472,.244,.079),vec3(.897,.701,.392),burnish);
    if(d.z>2.5)c*=.408;
    c+=vec3(.185,.142,.075)*pow(max(0.,1.-abs(dot(N,V))),3.);
    shine=d.z>2.5?.145:.348;
 }
 vec3 H=normalize(V+solar.xyz);
 float glint=pow(max(0.,dot(N,H)),d.z<1.5?25.:53.);
 c*=shade*(.705+.225*max(0.,N.z)+.24*sun);
 c+=vec3(1.,.81,.64)*glint*shine*shade;
 color=vec4(c,1.);
}
)GLSL";
    if(!wood.make(vert,frag,space3,space3))return false;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);
    glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(boatCarving),boatCarving,GL_STATIC_DRAW);
    glGenBuffers(1,&ibo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(boatFaces),boatFaces,GL_STATIC_DRAW);
    for(int k=0;k<3;k++){
       glEnableVertexAttribArray(k);glVertexAttribPointer(k,3,GL_FLOAT,GL_FALSE,36,(void*)(uintptr_t)(k*12));
    }
    return validGL("舟中细木");
 }
 void draw(const Eye& c,V2 helm,float heading,const Daylight& lit){
    V3 centre=addZ(helm,0);if((c.pos-centre).mag2()>144)return;
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
    glBindVertexArray(vao);wood.start(c,0,c.depthStart());wood.i("fibres",8);
    lit.light(wood,lit.source);lit.apply(wood);
    wood.v3("start",centre);wood.v3("port",east.rot(heading));wood.v3("course",north.rot(heading));
    glDrawElements(GL_TRIANGLES,count(boatFaces),GL_UNSIGNED_SHORT,nullptr);
 }
 void drop(){wood.drop();glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ibo);glDeleteVertexArrays(1,&vao);}
};
} // namespace ru
