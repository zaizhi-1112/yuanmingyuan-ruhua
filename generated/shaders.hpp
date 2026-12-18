static const char* const space3=R"GLSL(
uniform vec4 eye;
uniform vec4 xrFrustum;
uniform vec4 rightAx;
uniform vec4 upAx;
uniform vec4 forwardAx;
uniform vec4 solar;
uniform vec4 shadeCenter;
uniform vec4 lightX;
uniform vec4 lightY;
vec3 sunCoord(vec3 p) {
  vec3 a=(p-shadeCenter.xyz)/shadeCenter.w;
  return vec3(dot(lightX.xyz,a),dot(lightY.xyz,a),-dot(solar.xyz,a)*.57);
}
vec4 vp(vec3 p){
  vec3 g=p-eye.xyz;
  float w=dot(g,forwardAx.xyz);
  return vec4(dot(g,rightAx.xyz)/rightAx.w-w*xrFrustum.x,dot(g,upAx.xyz)/upAx.w-w*xrFrustum.y,w*xrFrustum.z+xrFrustum.w,w);
}
)GLSL";
static const char* const fullVS=R"GLSL(
out vec2 tc;
void main(){
 vec2 p=vec2(0.);
 if(gl_VertexID==1)p.x=2.;
 if(gl_VertexID==2)p.y=2.;
 tc=p;gl_Position=vec4(p*2.-1.,.9999999,1.);
})GLSL";
static const char* const fallsVS=R"GLSL(uniform vec4 valves;

uniform vec4 eye;
uniform vec4 xrFrustum;
uniform vec4 rightAx;
uniform vec4 upAx;
uniform vec4 forwardAx;
uniform vec4 solar;
uniform vec4 shadeCenter;
uniform vec4 lightX;
uniform vec4 lightY;
vec3 sunCoord(vec3 p) {
  vec3 a=(p-shadeCenter.xyz)/shadeCenter.w;
  return vec3(dot(lightX.xyz,a),dot(lightY.xyz,a),-dot(solar.xyz,a)*.57);
}
vec4 vp(vec3 p){
  vec3 g=p-eye.xyz;
  float w=dot(g,forwardAx.xyz);
  return vec4(dot(g,rightAx.xyz)/rightAx.w-w*xrFrustum.x,dot(g,upAx.xyz)/upAx.w-w*xrFrustum.y,w*xrFrustum.z+xrFrustum.w,w);
}

float grain(vec2 v) {
 vec3 p=fract(vec3(v.xyx)*vec3(.1031,.1030,.0973));
 p+=dot(p,p.yzx+33.33);
 return fract((p.x+p.y)*p.z);
}
float tone(vec2 a){
 vec2 g=floor(a),f=fract(a);f=f*f*(3.-2.*f);
 return mix(mix(grain(g),grain(g+vec2(1,0)),f.x),mix(grain(g+vec2(0,1)),grain(g+1.),f.x),f.y);
}
vec3 haze(vec3 d) {
 float sun=pow(clamp(dot(solar.xyz,d)*.5+.5,0.,1.),6.);
 return mix(vec3(.754,.828,.843),vec3(1.,.907,.767),sun);
}
vec3 skyAt(vec3 d){
 float cosine=clamp(dot(solar.xyz,d),0.,1.);
 float t=clamp(d.z*.96+.03,.0,1.);
 vec3 col=mix(haze(d),vec3(.237,.486,.641),pow(t,.52));
 vec2 cloud=d.xy/max(.045,d.z)*vec2(1.6,3.5)+eye.w*vec2(.007,.002);
 float mist=0.64*tone(cloud)+.24*tone(cloud*2.2)+.12*tone(cloud*5.);
 col=mix(col,vec3(.982,.946,.844),.29*smoothstep(.48,.86,mist)*smoothstep(.0,.18,d.z));
 col+=vec3(.33,.239,.133)*(pow(cosine,13.)*.47+pow(cosine,130.)*.76+pow(cosine,1800.)*2.);
 return col;
}

layout(location=0)in vec4 A;
layout(location=1)in vec4 B;
layout(location=2)in vec2 jet;
uniform float px;
uniform int mode;
uniform float segments;uniform int animal;
out vec4 st;
out vec4 detail;
out float hazeFactor;
vec3 stream(float u){
 float t=eye.w, d=A.w, seed=jet.y*6.28318;
 vec3 p=mix(A.xyz,B.xyz,u);
 if(animal==1&&u<=.006){
    p.z+=u*(1.-u)*4.905*d*d;
    return p;
 }
 vec3 nozzle=p;
 float tau=t-u*d;
 float gust=sin(4.19*tau+seed)+.47*sin(tau*8.7+seed*6.);
 float v=u*(1.-u);
 p.z+=v*(4.905*d*d+min(.264,.174*d*d)*gust+.24*d*d*sin(1.79*tau+.7*seed));
 p.xy+=vec2(.088,.044)*d*d*u*u*(.97+.84*sin(1.42*t+seed));
 p.xy+=vec2(cos(11.1*tau+seed),sin(16.8*tau+seed))*.009*u;
 if(animal==1){
    nozzle.z+=v*4.905*d*d;
    p=mix(nozzle,p,smoothstep(.006,.082,u));
 }
 return p;
}
void main(){
 bool curtain=jet.x==3.;
 bool returnFlow=jet.x==2.;
 bool hits=animal==1||jet.x==1.||returnFlow||(curtain&&B.z<1.1);
 float seed=jet.y*71.8;
 float i=float(gl_VertexID);
 float t=eye.w;
 float p0=grain(vec2(i+.1,seed));
 float p1=grain(vec2(seed+37.,i));
 float p2=grain(vec2(i+.17,seed+33.));
 vec3 p;
 float gs=1.,opacity=1.,lum=.0;
 float head=1.,tail=-.2;
 if(valves.w>.5){
    bool was=valves.x==12.||int(valves.x)==gl_InstanceID;
    bool now=valves.y==12.||int(valves.y)==gl_InstanceID;
    if(!was&&!now){gl_Position=vec4(2.,2.,2.,1.);gl_PointSize=1.;return;}
    float front=valves.z/A.w;
    if(!was)head=min(front,1.);
    if(!now)tail=front;
 }
 if(mode==0){
    float u=floor(i*.5)/segments,q=mod(i,2.)*2.-1.;
    if(animal==1){
       float span=floor(i*.5)-5.;
       u=span/(segments-5.);
       u=span<0.?((jet.x-1.)*.2*span/length(B.xy-A.xy)):u*(.095+.905*u);
    }
    u=clamp(u,min(tail,head),head);
    p=stream(u);
    vec3 tangent=stream(u+.004)-stream(u-.004);
    vec3 side=cross(tangent,eye.xyz-p);
    float r=(animal==1?mix(B.w,.027,smoothstep(.0,.054,u)):B.w)*(curtain?1.09+.47*u:.89+.94*u*u);
    float m=sin((u*A.w-t)*37.+seed)+.46*cos((u*A.w-t)*81.+seed*2.);
    r*=1.+(.046+.12*u)*m;
    p+=side/max(.00001,length(side))*r*q;
    st=vec4(q,u,(u*A.w-t)*13.+seed,m);
    opacity=returnFlow?.19:(curtain?.61:.77);
    lum=dot(side/max(.00001,length(side)),solar.xyz)*q;
 }else if(mode==1){
    float u=fract(p0+t/(A.w*(.91+.16*p1)));
    p=stream(u);
    float s=u*u*(returnFlow?.53:curtain?.031:.212)+u*.029;
    float an=6.283*p2;
    vec3 dust=vec3(cos(an),sin(an),sin(an*3.+.74));
    p+=dust*(s*(.21+p1*p1)+u*.63*B.w);
    gs=(.0028+.014*p1*p1+.004*u)*(curtain?.68:1.);
    opacity=curtain?.22:.38+.44*p1;
    lum=.16*p2;
    if(curtain&&i>9.)opacity=0.;
    st=vec4(u,p0,p2,.0);
 }else if(mode==2){
    float life=.102+.29*p1;
    float u=fract(t/life+p0);
    float theta=6.28318*p2;
    p=stream(1.);
    p.xy+=vec2(cos(theta),sin(theta))*(curtain?.44:.88)*(.037+u*(.061+.51*p1))+.09*u*u*vec2(1.,.42);
    p.z+=4.905*life*life*u*(1.-u)+.006;
    gs=(.004+.022*(1.-u)*p2)*(curtain?.61:1.);
    opacity=(.72-.42*u)*(curtain?.68:1.);
    if(!hits||(curtain&&i>12.))opacity=0.;
    lum=.18*p1;
    st=vec4(u,p0,p2,.0);
 }else{
    float theta=floor(i*.5)/segments*6.283185;
    float edge=mod(i,2.);
    float age=fract(t*1.06+jet.y*4.);
    p=stream(1.);
    p.xy+=vec2(cos(theta),sin(theta))*(.082+age*.75+edge*.041)*(1.+.044*sin(5.*theta+t*2.4));
    p.z+=.008;
    st=vec4(edge,age,theta+seed,0.);
    opacity=(1.-age)*.47;
    if(!hits||(curtain&&gl_InstanceID%6!=0))opacity=0.;
 }
 if(valves.w>.5){
    if(mode==0&&tail>=1.)opacity=0.;
    if(mode==1&&(st.x<tail||st.x>head))opacity=0.;
    if(mode>=2)opacity*=smoothstep(.95,1.,head)*(1.-smoothstep(1.,1.25,tail));
 }
 gl_Position=vp(p);
 float range=length(p-eye.xyz);
 hazeFactor=1.-smoothstep(40.,153.,range);
 float extent=gs*px/max(gl_Position.w,.12);
 if(mode==1||mode==2){
   opacity*=min(1.,.82*extent);
   gl_PointSize=clamp(extent,1.1,10.);
 }else gl_PointSize=1.;
 if(opacity<=.0)gl_Position=vec4(2.,2.,2.,1.);
 detail=vec4(opacity,lum,jet.x,jet.y);
}
)GLSL";
static const char* const fallsFS=R"GLSL(uniform vec4 hours;

uniform vec4 eye;
uniform vec4 xrFrustum;
uniform vec4 rightAx;
uniform vec4 upAx;
uniform vec4 forwardAx;
uniform vec4 solar;
uniform vec4 shadeCenter;
uniform vec4 lightX;
uniform vec4 lightY;
vec3 sunCoord(vec3 p) {
  vec3 a=(p-shadeCenter.xyz)/shadeCenter.w;
  return vec3(dot(lightX.xyz,a),dot(lightY.xyz,a),-dot(solar.xyz,a)*.57);
}
vec4 vp(vec3 p){
  vec3 g=p-eye.xyz;
  float w=dot(g,forwardAx.xyz);
  return vec4(dot(g,rightAx.xyz)/rightAx.w-w*xrFrustum.x,dot(g,upAx.xyz)/upAx.w-w*xrFrustum.y,w*xrFrustum.z+xrFrustum.w,w);
}

float grain(vec2 v) {
 vec3 p=fract(vec3(v.xyx)*vec3(.1031,.1030,.0973));
 p+=dot(p,p.yzx+33.33);
 return fract((p.x+p.y)*p.z);
}
float tone(vec2 a){
 vec2 g=floor(a),f=fract(a);f=f*f*(3.-2.*f);
 return mix(mix(grain(g),grain(g+vec2(1,0)),f.x),mix(grain(g+vec2(0,1)),grain(g+1.),f.x),f.y);
}
vec3 haze(vec3 d) {
 float sun=pow(clamp(dot(solar.xyz,d)*.5+.5,0.,1.),6.);
 return mix(vec3(.754,.828,.843),vec3(1.,.907,.767),sun);
}
vec3 skyAt(vec3 d){
 float cosine=clamp(dot(solar.xyz,d),0.,1.);
 float t=clamp(d.z*.96+.03,.0,1.);
 vec3 col=mix(haze(d),vec3(.237,.486,.641),pow(t,.52));
 vec2 cloud=d.xy/max(.045,d.z)*vec2(1.6,3.5)+eye.w*vec2(.007,.002);
 float mist=0.64*tone(cloud)+.24*tone(cloud*2.2)+.12*tone(cloud*5.);
 col=mix(col,vec3(.982,.946,.844),.29*smoothstep(.48,.86,mist)*smoothstep(.0,.18,d.z));
 col+=vec3(.33,.239,.133)*(pow(cosine,13.)*.47+pow(cosine,130.)*.76+pow(cosine,1800.)*2.);
 return col;
}

uniform int mode;
in vec4 st;
in vec4 detail;
in float hazeFactor;
out vec4 color;
void main(){
 float alpha=detail.x*hazeFactor;
 vec3 c=vec3(.78,.904,.928);
 float light=detail.y;
 if(mode==0){
    float q=abs(st.x),u=st.y;
    vec2 uv=vec2(st.x*2.27,st.z);
    float swirl=tone(uv)+.5*tone(uv*3.67)+.29*tone(uv*8.47);
    float shine=smoothstep(.71,1.36,swirl+.34*st.w)*.46;
    c=mix(vec3(.47,.672,.743),vec3(.94,.985,.996),clamp(.27*swirl+.33*q+.21*u+shine,.0,1.));
    c+=vec3(.31,.245,.126)*pow(max(.0,1.-abs(st.x-.27)*2.7),3.)*(.28+.66*shine);
    alpha*=(1.-smoothstep(.63,1.,q))*(.34+.52*swirl+.17*q);
    alpha*=1.-smoothstep(.42,1.,u)*(.12+.79*(1.-smoothstep(.38,1.04,swirl)));
    light*=.108;
 }else if(mode<3){
    vec2 d=gl_PointCoord*2.-1.;
    alpha*=1.-smoothstep(.18,1.,dot(d,d));
    c=vec3(.882,.966,1.);
 }else{
    alpha*=(.51+.53*sin(15.*st.z+st.y*4.))*(1.-smoothstep(.43,1.,abs(2.*st.x-1.)));
 }
 color=vec4((c+light)*mix(vec3(1.),vec3(.48,.653,.849),hours.z),clamp(alpha,.0,.96));
}
)GLSL";
static const char* const threadVS=R"GLSL(
uniform vec4 eye;
uniform vec4 xrFrustum;
uniform vec4 rightAx;
uniform vec4 upAx;
uniform vec4 forwardAx;
uniform vec4 solar;
uniform vec4 shadeCenter;
uniform vec4 lightX;
uniform vec4 lightY;
vec3 sunCoord(vec3 p) {
  vec3 a=(p-shadeCenter.xyz)/shadeCenter.w;
  return vec3(dot(lightX.xyz,a),dot(lightY.xyz,a),-dot(solar.xyz,a)*.57);
}
vec4 vp(vec3 p){
  vec3 g=p-eye.xyz;
  float w=dot(g,forwardAx.xyz);
  return vec4(dot(g,rightAx.xyz)/rightAx.w-w*xrFrustum.x,dot(g,upAx.xyz)/upAx.w-w*xrFrustum.y,w*xrFrustum.z+xrFrustum.w,w);
}

uniform vec3 jar;
uniform int subject;
out vec3 detail;
void main(){
 float j=float(gl_VertexID),seed=float(gl_InstanceID);
 float u=floor(j*.5),side=mod(j,2.)*2.-1.;
 vec3 p;
 if(subject==0){
    u/=35.;
    float t=eye.w;
    float phase=6.283185*(seed/3.);
    float flow=u*6.34-2.26*t+phase;
    vec3 base=vec3(-733.865,-181.399,6.558);
    p=base+vec3(.006*cos(phase),.004*sin(phase),u*.271);
    p.xy+=u*vec2(.042+.016*cos(u*9.-t*2.47)+.013*cos(flow),.019*sin(7.*u-1.52*t)+.017*sin(flow*.78));
    p+=rightAx.xyz*side*(.007+.034*u);
    detail=vec3(u,side,flow);
 }else{
    // 12 turns, 106 mm radius, 22.5 mm pitch. The bucket hangs at the tangent.
    float n=clamp(12.-(9.117-jar.z)/.666398,.0,12.);
    float done=min(1.,u/384.),t=-2.+(n+2.)*done;
    float angle=6.283185*(n-t);
    vec3 radial=vec3(0.,cos(angle),sin(angle));
    vec3 offset=vec3(1.,0.,0.)*.0094*side;
    p=vec3(jar.x+(t-n)*.0225,jar.y-.106,9.854)+.106*radial+offset;
    if(u>384.){
       p=vec3(jar.x,jar.y,mix(9.854,jar.z+.51,(u-384.)/16.));
       vec3 axis=normalize(cross(vec3(0.,0.,1.),eye.xyz-p));
       p+=.0094*side*axis;
    }
    detail=vec3(u,side,.7+.31*dot(radial,solar.xyz));
 }
 gl_Position=vp(p);
}
)GLSL";
static const char* const threadFS=R"GLSL(uniform vec4 hours;

uniform vec4 eye;
uniform vec4 xrFrustum;
uniform vec4 rightAx;
uniform vec4 upAx;
uniform vec4 forwardAx;
uniform vec4 solar;
uniform vec4 shadeCenter;
uniform vec4 lightX;
uniform vec4 lightY;
vec3 sunCoord(vec3 p) {
  vec3 a=(p-shadeCenter.xyz)/shadeCenter.w;
  return vec3(dot(lightX.xyz,a),dot(lightY.xyz,a),-dot(solar.xyz,a)*.57);
}
vec4 vp(vec3 p){
  vec3 g=p-eye.xyz;
  float w=dot(g,forwardAx.xyz);
  return vec4(dot(g,rightAx.xyz)/rightAx.w-w*xrFrustum.x,dot(g,upAx.xyz)/upAx.w-w*xrFrustum.y,w*xrFrustum.z+xrFrustum.w,w);
}

float grain(vec2 v) {
 vec3 p=fract(vec3(v.xyx)*vec3(.1031,.1030,.0973));
 p+=dot(p,p.yzx+33.33);
 return fract((p.x+p.y)*p.z);
}
float tone(vec2 a){
 vec2 g=floor(a),f=fract(a);f=f*f*(3.-2.*f);
 return mix(mix(grain(g),grain(g+vec2(1,0)),f.x),mix(grain(g+vec2(0,1)),grain(g+1.),f.x),f.y);
}
vec3 haze(vec3 d) {
 float sun=pow(clamp(dot(solar.xyz,d)*.5+.5,0.,1.),6.);
 return mix(vec3(.754,.828,.843),vec3(1.,.907,.767),sun);
}
vec3 skyAt(vec3 d){
 float cosine=clamp(dot(solar.xyz,d),0.,1.);
 float t=clamp(d.z*.96+.03,.0,1.);
 vec3 col=mix(haze(d),vec3(.237,.486,.641),pow(t,.52));
 vec2 cloud=d.xy/max(.045,d.z)*vec2(1.6,3.5)+eye.w*vec2(.007,.002);
 float mist=0.64*tone(cloud)+.24*tone(cloud*2.2)+.12*tone(cloud*5.);
 col=mix(col,vec3(.982,.946,.844),.29*smoothstep(.48,.86,mist)*smoothstep(.0,.18,d.z));
 col+=vec3(.33,.239,.133)*(pow(cosine,13.)*.47+pow(cosine,130.)*.76+pow(cosine,1800.)*2.);
 return col;
}

uniform int subject;
in vec3 detail;
out vec4 color;
void main(){
 float u=detail.x,s=detail.y;
 if(subject==0){
    float f=tone(vec2(s*1.24,detail.z*1.42));
    float d=1.-smoothstep(.05,1.,abs(s));
    float g=smoothstep(.0,.12,u)*(1.-smoothstep(.22,1.,u));
    float alpha=.126*d*g*(.43+.79*f+.37*sin(detail.z));
    color=vec4(mix(vec3(.957,.951,.924),vec3(.344,.502,.668),hours.z),alpha);
 }else{
    float k=.9+.11*cos(2.8*u+detail.y*2.);
    color=vec4(vec3(.53,.378,.228)*detail.z*k*(1.-.39*s*s),1.);
 }
}
)GLSL";
static const char* const waterVS=R"GLSL(
uniform vec4 eye;
uniform vec4 xrFrustum;
uniform vec4 rightAx;
uniform vec4 upAx;
uniform vec4 forwardAx;
uniform vec4 solar;
uniform vec4 shadeCenter;
uniform vec4 lightX;
uniform vec4 lightY;
vec3 sunCoord(vec3 p) {
  vec3 a=(p-shadeCenter.xyz)/shadeCenter.w;
  return vec3(dot(lightX.xyz,a),dot(lightY.xyz,a),-dot(solar.xyz,a)*.57);
}
vec4 vp(vec3 p){
  vec3 g=p-eye.xyz;
  float w=dot(g,forwardAx.xyz);
  return vec4(dot(g,rightAx.xyz)/rightAx.w-w*xrFrustum.x,dot(g,upAx.xyz)/upAx.w-w*xrFrustum.y,w*xrFrustum.z+xrFrustum.w,w);
}

out vec3 world;
void main(){
 vec2 v=vec2(0.);
 if(gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)v.x=1.;
 if(gl_VertexID==2||gl_VertexID==4||gl_VertexID==5)v.y=1.;
 world=vec3(vec2(-1380.,-1190.)+v*vec2(2688.,1800.),0.);
 gl_Position=vp(world);
})GLSL";
static const char* const leafCut=R"GLSL(
in vec2 sprig;
in vec2 sprigBase;
uniform sampler2D twig;
vec4 foliage(){
 // Under multisampling, a fragment covering only a corner can have
 // its pixel centre outside the leaf. Never fetch a neighbouring tile.
 vec2 st=(sprigBase+sprig)*vec2(.25,.5);
 vec4 leaf=texture(twig,st);
 if(any(greaterThan(abs(sprig-.5),vec2(.5))))leaf.a=0.;
 return leaf;
}
)GLSL";
static const char* const weatherGL=R"GLSL(
uniform vec4 eye;
uniform vec4 xrFrustum;
uniform vec4 rightAx;
uniform vec4 upAx;
uniform vec4 forwardAx;
uniform vec4 solar;
uniform vec4 shadeCenter;
uniform vec4 lightX;
uniform vec4 lightY;
vec3 sunCoord(vec3 p) {
  vec3 a=(p-shadeCenter.xyz)/shadeCenter.w;
  return vec3(dot(lightX.xyz,a),dot(lightY.xyz,a),-dot(solar.xyz,a)*.57);
}
vec4 vp(vec3 p){
  vec3 g=p-eye.xyz;
  float w=dot(g,forwardAx.xyz);
  return vec4(dot(g,rightAx.xyz)/rightAx.w-w*xrFrustum.x,dot(g,upAx.xyz)/upAx.w-w*xrFrustum.y,w*xrFrustum.z+xrFrustum.w,w);
}

uniform highp sampler2D noiseTex;
uniform float hazy; uniform float opticalPower;
uniform vec3 airTone;
uniform vec4 hours;
uniform vec3 sunPath,moonPath;
vec3 mist(vec3 dir){
 float towards=clamp(.5+.5*dot(sunPath,dir),0.,1.);
 float hot=towards*towards;hot=hot*hot*hot;
 vec3 blue=mix(vec3(.736,.821,.88),vec3(1.,.927,.804),hot);
 vec3 orange=mix(vec3(.618,.572,.664),vec3(1.,.632,.386),towards*towards);
 orange+=vec3(.18,.192,.092)*hot;
 vec3 haze=mix(vec3(.115,.189,.312),blue,.55+.45*hours.x);
 vec3 sunset=mix(haze,orange,hours.y*.84);
 return mix(sunset,vec3(.106,.169,.277)+vec3(.066,.112,.165)*pow(max(0.,dot(moonPath,dir)),4.),hours.z);
}
vec3 skyColour(vec3 dir){
 float z=clamp(dir.z*.91+.062,0.,1.);
 vec3 zenith=mix(vec3(.186,.434,.672),vec3(.209,.247,.464),hours.y);
 zenith=mix(zenith,vec3(.013,.029,.088),hours.z);
 vec3 c=mix(mist(dir),zenith,sqrt(z));
 float ds=clamp(dot(sunPath,dir),0.,1.);
 float diffuse=ds*ds;diffuse*=diffuse;diffuse*=diffuse;diffuse*=diffuse;
 vec3 rays=mix(vec3(.356,.236,.125),vec3(.474,.18,.053),hours.y);
 c+=rays*(diffuse*.68+.75*pow(diffuse,9.)+pow(diffuse,81.)*.9)*smoothstep(-.115,.057,sunPath.z);
 float dm=clamp(dot(moonPath,dir),0.,1.);
 if(hours.z>0.)c+=vec3(.198,.262,.359)*hours.z*(.44*pow(dm,28.)+.69*pow(dm,380.));
 return c;
}
vec3 aerial(vec3 col,vec3 d,float dist){
 float density=mix(.00074,.00023,smoothstep(62.,300.,eye.z));
 float fog=1.-exp2(-1.31*density*dist*inversesqrt(max(1.,opticalPower)));
 fog=max(fog,smoothstep(.76*hazy,hazy,dist));
 if(eye.z>65.){
    vec2 bank=eye.xy+d.xy*dist;
    float outside=max(max(-1374.-bank.x,bank.x-1252.),max(-1154.-bank.y,bank.y-564.));
    // Mist along the edge of the survey. Keep the inner park untouched.
    if(outside>-166.) {
       float edge=textureLod(noiseTex,bank*.0017,0.).g;
       float margin=mix(16.,143.,smoothstep(78.,450.,eye.z))*(.68+.48*edge);
       float fade=smoothstep(-margin,12.,outside)*smoothstep(65.,152.,eye.z);
       fog=mix(fog,1.,fade);
    }
 }
 return mix(col,mist(d),fog)*airTone;
}
)GLSL";
static const char* const gardenFragment=R"GLSL(
uniform vec4 eye;
uniform vec4 xrFrustum;
uniform vec4 rightAx;
uniform vec4 upAx;
uniform vec4 forwardAx;
uniform vec4 solar;
uniform vec4 shadeCenter;
uniform vec4 lightX;
uniform vec4 lightY;
vec3 sunCoord(vec3 p) {
  vec3 a=(p-shadeCenter.xyz)/shadeCenter.w;
  return vec3(dot(lightX.xyz,a),dot(lightY.xyz,a),-dot(solar.xyz,a)*.57);
}
vec4 vp(vec3 p){
  vec3 g=p-eye.xyz;
  float w=dot(g,forwardAx.xyz);
  return vec4(dot(g,rightAx.xyz)/rightAx.w-w*xrFrustum.x,dot(g,upAx.xyz)/upAx.w-w*xrFrustum.y,w*xrFrustum.z+xrFrustum.w,w);
}

uniform highp sampler2D noiseTex;
uniform float hazy; uniform float opticalPower;
uniform vec3 airTone;
uniform vec4 hours;
uniform vec3 sunPath,moonPath;
vec3 mist(vec3 dir){
 float towards=clamp(.5+.5*dot(sunPath,dir),0.,1.);
 float hot=towards*towards;hot=hot*hot*hot;
 vec3 blue=mix(vec3(.736,.821,.88),vec3(1.,.927,.804),hot);
 vec3 orange=mix(vec3(.618,.572,.664),vec3(1.,.632,.386),towards*towards);
 orange+=vec3(.18,.192,.092)*hot;
 vec3 haze=mix(vec3(.115,.189,.312),blue,.55+.45*hours.x);
 vec3 sunset=mix(haze,orange,hours.y*.84);
 return mix(sunset,vec3(.106,.169,.277)+vec3(.066,.112,.165)*pow(max(0.,dot(moonPath,dir)),4.),hours.z);
}
vec3 skyColour(vec3 dir){
 float z=clamp(dir.z*.91+.062,0.,1.);
 vec3 zenith=mix(vec3(.186,.434,.672),vec3(.209,.247,.464),hours.y);
 zenith=mix(zenith,vec3(.013,.029,.088),hours.z);
 vec3 c=mix(mist(dir),zenith,sqrt(z));
 float ds=clamp(dot(sunPath,dir),0.,1.);
 float diffuse=ds*ds;diffuse*=diffuse;diffuse*=diffuse;diffuse*=diffuse;
 vec3 rays=mix(vec3(.356,.236,.125),vec3(.474,.18,.053),hours.y);
 c+=rays*(diffuse*.68+.75*pow(diffuse,9.)+pow(diffuse,81.)*.9)*smoothstep(-.115,.057,sunPath.z);
 float dm=clamp(dot(moonPath,dir),0.,1.);
 if(hours.z>0.)c+=vec3(.198,.262,.359)*hours.z*(.44*pow(dm,28.)+.69*pow(dm,380.));
 return c;
}
vec3 aerial(vec3 col,vec3 d,float dist){
 float density=mix(.00074,.00023,smoothstep(62.,300.,eye.z));
 float fog=1.-exp2(-1.31*density*dist*inversesqrt(max(1.,opticalPower)));
 fog=max(fog,smoothstep(.76*hazy,hazy,dist));
 if(eye.z>65.){
    vec2 bank=eye.xy+d.xy*dist;
    float outside=max(max(-1374.-bank.x,bank.x-1252.),max(-1154.-bank.y,bank.y-564.));
    // Mist along the edge of the survey. Keep the inner park untouched.
    if(outside>-166.) {
       float edge=textureLod(noiseTex,bank*.0017,0.).g;
       float margin=mix(16.,143.,smoothstep(78.,450.,eye.z))*(.68+.48*edge);
       float fade=smoothstep(-margin,12.,outside)*smoothstep(65.,152.,eye.z);
       fog=mix(fog,1.,fade);
    }
 }
 return mix(col,mist(d),fog)*airTone;
}

in vec2 sprig;
in vec2 sprigBase;
uniform sampler2D twig;
vec4 foliage(){
 // Under multisampling, a fragment covering only a corner can have
 // its pixel centre outside the leaf. Never fetch a neighbouring tile.
 vec2 st=(sprigBase+sprig)*vec2(.25,.5);
 vec4 leaf=texture(twig,st);
 if(any(greaterThan(abs(sprig-.5),vec2(.5))))leaf.a=0.;
 return leaf;
}

#ifdef BAKE
in float cover;
#endif
in vec3 world;
in vec3 shadePos;
in vec4 paint;
uniform highp sampler2DShadow sunMap;
uniform float quality;
uniform int reflected;
uniform vec3 foot[10];uniform vec4 vehicle;uniform vec2 travelAxis;
uniform int footCount;

uniform int lampCount;
uniform vec4 lanterns[6];
uniform sampler2D lampField;
uniform float hasField;
float poolOfLight(vec3 w,vec3 n){
 float lit=0.;
 if(hasField>.5){
    vec2 field=textureLod(lampField,(w.xy+vec2(1376.,1152.))/vec2(2688.,1800.),0.).rg;
    float dz=field.g*24.-w.z;
    lit=field.r*(1.-smoothstep(3.5,6.5,abs(dz)))*(.72+.27*clamp(n.z*dz,-1.,1.));
 }
 float bright=0.;
 for(int k=0;k<6;k++){
    if(k>=lampCount)break;
    vec3 v=lanterns[k].xyz-w;
    float d=dot(v,v);
    float val=clamp(1.-.039*d,0.,1.);
    float angle=max(0.,dot(n,v)*inversesqrt(.013+d));
    float power=lanterns[k].w*val*val*(.34+.66*angle)/(.62+d);
    bright+=power;
 }
 return min(1.82,lit+bright);
}
out vec4 color;
float lightAt(float direct,float dist){
 float border=max(abs(shadePos.x-.5),abs(shadePos.y-.5));
 if(border>.498||shadePos.z<.001||shadePos.z>1.)return .824;
 vec3 v=shadePos-vec3(.0,.0,.00012+.00033*(1.-direct));
 float p=texture(sunMap,v);
 if(quality>.6&&dist<28.){
   float z=.68/float(textureSize(sunMap,0).x);
   p=(p*2.+texture(sunMap,v+vec3(z,z,0.))+texture(sunMap,v-vec3(z,z,0.))+
      texture(sunMap,v+vec3(-z,z,0.))+texture(sunMap,v+vec3(z,-z,0.)))*.166667;
 }
 return mix(p,.824,smoothstep(.39,.495,border));
}
void main(){
 vec3 w=world,d=w-eye.xyz;
 vec3 norm=cross(dFdx(d),dFdy(d));
 vec3 n=norm*inversesqrt(max(1.e-22,dot(norm,norm)));
 if(dot(n,d)>0.)n=-n;
#ifndef SOLID_ONLY
 if(reflected>0&&w.z<-.02)discard;
#endif
 float dist=max(.002,length(d));d/=dist;
 int family=int(paint.a*255.+.5);
 vec4 leafTex=vec4(1.);
#ifndef SOLID_ONLY
 if(sprigBase.x>=0.){
    leafTex=foliage();
    if(leafTex.a<.38-.175*smoothstep(10.,51.,dist))discard;
 }
#endif
 float nd=max(.0,dot(n,solar.xyz)),light=lightAt(nd,dist);
 float gloss=0.;
 float up=clamp(n.z*.5+.5,0.,1.);
 vec3 c=paint.rgb;
 float near=1.-smoothstep(24.,79.,dist);
 float facing=clamp(-dot(d,n),.0,1.);
 vec2 uv=abs(n.z)>.69?w.xy:(abs(n.x)>.69?w.yz:w.xz);
 // Repeatable, mip-filtered world-space grain stays still as the eyes rotate.
 vec2 deriv=fwidth(uv);
 if(family==0&&dist<106.){
    // Warm rammed earth, brick and lime plaster. Detail fades with pixel footprint.
    vec3 grit=texture(noiseTex,uv*vec2(.51,.73)).rgb;
    vec3 patina=texture(noiseTex,uv*vec2(.017,.026)).rgb;
    float fleck=(grit.b-.5)*.128+(grit.r-.5)*.111;
    c*=.986+fleck+(patina.g-.5)*.173+(patina.b-.5)*.072;
    if(n.z>.90&&w.z>.18&&w.z<4.4){
       float step=smoothstep(.018,.09,max(deriv.x,deriv.y));
       vec2 g=uv*vec2(.834,1.668);
       g.x+=mod(floor(g.y),2.)*.5;
       vec2 q=.5-abs(fract(g)-.5);
       float seam=min(q.x,q.y*.5);
       float edge=(1.-smoothstep(.001,.005+.35*max(deriv.x,deriv.y),seam))*(1.-step);
       float stone=texture(noiseTex,(floor(g)+.5)/256.).r-.5;
       c*=.973+.051*stone-.148*edge+.042*smoothstep(.15,.44,seam);
       c+=vec3(.014,.012,.009)*smoothstep(.45,.76,patina.g);
       gloss=.027;
    }
 }else if(family==1){
    vec3 moss=texture(noiseTex,w.xy*.003).rgb;
    vec3 grass=texture(noiseTex,w.xy*vec2(.13,.071)).rgb;
    float g=moss.g*.83+grass.g*.17;
    c=mix(vec3(.228,.336,.165),vec3(.684,.665,.379),g);
    c=mix(vec3(.38,.355,.269),c,smoothstep(.04,.6,w.z+(grass.g-.5)*.3));
    c*=.765+.28*grass.b+.16*grass.r;
    if(dist<27.){
       vec3 tuft=texture(noiseTex,uv*vec2(1.18,2.05)).rgb;
       c*=.89+.16*tuft.g+.063*tuft.r;
    }
 }else if(family==2||family==10){
    vec2 uv2=w.xy+vec2(.47,.83)*w.z;
    vec3 clump=texture(noiseTex,uv2*.045).rgb;
    float detail=clamp(leafTex.g/max(.12,leafTex.a),.15,1.);
    float top=clamp(w.z*.096,.0,1.);
    c=mix(c,vec3(.163,.387,.195),.171)+vec3(.012,.024,.039);
    c*=.302+.37*clump.g+.18*top+.805*detail;
    nd=.28+.29*nd+.14*up;
    c+=vec3(.104,.117,.038)*max(.0,dot(d,solar.xyz))*light;
    gloss=.041;
 }else if(family==3){
    vec3 wave=texture(noiseTex,w.xy*.14+eye.w*vec2(.027,.016)).rgb;
    vec3 refl=reflect(d,normalize(n+vec3((wave.bg-.5)*.26,.0)));
    c=mix(vec3(.135,.347,.313),skyColour(refl),.19+.45*(1.-facing)*(1.-facing))+.041*wave.r;
    gloss=.61;
 }else if(family==4){
    c=vec3(.773,.894,.937);nd=.57+.28*nd;gloss=.12;
 }else if(family==5){
    float x=abs(n.x)>abs(n.y)?w.y:w.x;
    float t=abs(n.x)>abs(n.y)?w.x:w.y;
    float band=1.-smoothstep(.044,.147,fwidth(x)); float courses=1.-smoothstep(1.35,3.7,fwidth(47.5*w.z+8.*t));
    float lap=1.-smoothstep(.8,1.,cos(47.5*w.z+8.*t));
    float pipe=sin(29.845*x);
    float wet=texture(noiseTex,uv*vec2(.038,.112)).g;
    c*=.983+band*(.186*pipe+.122*(wet-.46)) + courses*(.052*lap-.094*(1.-lap));
    gloss=.145;
 }else if(family==6){
    vec3 grain=texture(noiseTex,uv*vec2(.61,.036)).rgb;
    c*=.841+.218*grain.g+.085*grain.b+.03*grain.r;
    if(dist<27.){
       vec3 fine=texture(noiseTex,uv*vec2(1.68,.091)).rgb;
       float curl=sin(254.*uv.x+grain.g*17.+fine.r*2.);
       c*=.94+.113*fine.b+.022*curl*(1.-smoothstep(.002,.014,deriv.x));
    }
    gloss=.071;
 }else if(family==7){
    c*=1.12; gloss=.72;
 }else if(family==8){
    float silk=texture(noiseTex,uv*vec2(1.412,.54)).b;
    float blot=texture(noiseTex,uv*vec2(.043,.079)).g;
    c*=.838+.116*silk+.184*blot;
    c+=vec3(.071,.059,.035)*(1.-facing);
    gloss=.14;
 }
 else if(family==11){
    vec3 m=texture(noiseTex,uv*.04).rgb,n1=texture(noiseTex,uv*.79).rgb;
    c*=.812+.155*m.g+.148*n1.b+.072*n1.r;
    if(n.z>.93&&dist<25.&&w.z<9.&&w.z>.18){
       vec2 block=uv*vec2(1.08,2.16);
       block.x+=mod(floor(block.y),2.)*.5;
       vec2 q=.5-abs(fract(block)-.5);
       float a=1.-smoothstep(.001,.011+deriv.x*.8,min(q.x,q.y*.5));
       c*=1.-.155*a*(1.-smoothstep(.006,.035,max(deriv.x,deriv.y)));
    }
    gloss=.043;
 }else if(family==12){nd=.18+.76*nd;gloss=.041;}
 vec3 ambient=mix(vec3(.412,.411,.404),vec3(.741,.793,.837),up);
 ambient+=vec3(.043,.032,.017)*near*(1.-light);
 vec3 direct=vec3(1.,.881,.672)*nd*light*.776;
#ifdef BAKE
 // Exposure comes from the original eaves, latticework and walls. Cool open
 // shade, warmer skylight bounced into sheltered corridors.
 float ao=smoothstep(.055,.98,cover);
 vec3 bounce=mix(vec3(.086,.113,.125),vec3(.074,.038,.013),ao);
 ambient=(ambient+bounce)*(1.-ao*vec3(.355,.365,.382));
 direct*=1.046-.116*ao;
 if(family==8)ambient+=vec3(.097,.082,.046)*ao;
#endif
 vec3 shade=mix(vec3(.712,.621,.594),vec3(1.),hours.x);
 vec3 beam=mix(vec3(.614,.621,.831),vec3(1.),hours.x);
 shade=mix(shade,vec3(.241,.346,.542),hours.z);
 beam=mix(beam,vec3(.118,.215,.393),hours.z);
 ambient*=shade;
 float sunStrength=smoothstep(.019,.142,sunPath.z)+.76*(1.-smoothstep(-.159,.013,sunPath.z));
 direct*=mix(beam,vec3(1.08,.683,.426)*(.69+.38*hours.x),hours.y*(1.-hours.z))*sunStrength;
 vec3 col=c*(ambient+direct);
 if(hours.w>.0001){
    float lamps=poolOfLight(w,n);
    vec3 amber=vec3(1.,.571,.243)*hours.w;
    col+=(c+.048)*amber*lamps;
    if(family==8&&abs(n.z)<.35){
       float lightIn=textureLod(noiseTex,w.xy*.0083,1.).g;
       float level=.375+.57*smoothstep(.38,.72,lightIn);
       float shape=.86+.125*sin(w.z*1.137+.63);
       vec3 paper=vec3(1.089,.698,.363)*(.42+c*.7)*level*shape;
       if(paint.r<.63)paper*=.79;
       col=mix(col,max(col,paper),hours.w);
    }
 }
 col+=gloss*vec3(1.,.926,.746)*beam*light*sunStrength*pow(max(.0,dot(reflect(d,n),solar.xyz)),family==7?26.:57.);
 col+=vec3(.037,.033,.031)*(1.-facing)*nd;
 if(dist<27.&&n.z>.52&&w.z<12.){
    if(vehicle.w>0.){
       vec3 p=w-vehicle.xyz+vec3(.152,.095,0.);
       vec3 q=vec3(dot(p.xy,vec2(travelAxis.y,-travelAxis.x))*(vehicle.w<1.5?1.27:.64),
          dot(p.xy,travelAxis)/vehicle.w,p.z*2.35);
       float umbra=1.-smoothstep(.007,1.55,dot(q,q));
       col*=1.-vec3(.30,.28,.225)*umbra;
    }
    for(int i=0;i<10;i++){
       if(i>=footCount)break;
       vec3 v=(w-foot[i])*vec3(2.9,2.9,6.7);
       col*=1.-.41*max(.0,1.-dot(v,v)*.42)*max(.0,1.-dot(v,v)*.42);
    }
 }
 col*=.877+.123*smoothstep(-.03,.68,w.z);
 color=vec4(aerial(col,d,dist),1.);
}
)GLSL";
static const char* const shadowFragment=R"GLSL(
in vec2 sprig;
in vec2 sprigBase;
uniform sampler2D twig;
vec4 foliage(){
 // Under multisampling, a fragment covering only a corner can have
 // its pixel centre outside the leaf. Never fetch a neighbouring tile.
 vec2 st=(sprigBase+sprig)*vec2(.25,.5);
 vec4 leaf=texture(twig,st);
 if(any(greaterThan(abs(sprig-.5),vec2(.5))))leaf.a=0.;
 return leaf;
}

void main(){if(sprigBase.x>=0.&&foliage().a<.37)discard;}
)GLSL";
static const char* const farSky=R"GLSL(
uniform vec4 eye;
uniform vec4 xrFrustum;
uniform vec4 rightAx;
uniform vec4 upAx;
uniform vec4 forwardAx;
uniform vec4 solar;
uniform vec4 shadeCenter;
uniform vec4 lightX;
uniform vec4 lightY;
vec3 sunCoord(vec3 p) {
  vec3 a=(p-shadeCenter.xyz)/shadeCenter.w;
  return vec3(dot(lightX.xyz,a),dot(lightY.xyz,a),-dot(solar.xyz,a)*.57);
}
vec4 vp(vec3 p){
  vec3 g=p-eye.xyz;
  float w=dot(g,forwardAx.xyz);
  return vec4(dot(g,rightAx.xyz)/rightAx.w-w*xrFrustum.x,dot(g,upAx.xyz)/upAx.w-w*xrFrustum.y,w*xrFrustum.z+xrFrustum.w,w);
}

uniform highp sampler2D noiseTex;
uniform float hazy; uniform float opticalPower;
uniform vec3 airTone;
uniform vec4 hours;
uniform vec3 sunPath,moonPath;
vec3 mist(vec3 dir){
 float towards=clamp(.5+.5*dot(sunPath,dir),0.,1.);
 float hot=towards*towards;hot=hot*hot*hot;
 vec3 blue=mix(vec3(.736,.821,.88),vec3(1.,.927,.804),hot);
 vec3 orange=mix(vec3(.618,.572,.664),vec3(1.,.632,.386),towards*towards);
 orange+=vec3(.18,.192,.092)*hot;
 vec3 haze=mix(vec3(.115,.189,.312),blue,.55+.45*hours.x);
 vec3 sunset=mix(haze,orange,hours.y*.84);
 return mix(sunset,vec3(.106,.169,.277)+vec3(.066,.112,.165)*pow(max(0.,dot(moonPath,dir)),4.),hours.z);
}
vec3 skyColour(vec3 dir){
 float z=clamp(dir.z*.91+.062,0.,1.);
 vec3 zenith=mix(vec3(.186,.434,.672),vec3(.209,.247,.464),hours.y);
 zenith=mix(zenith,vec3(.013,.029,.088),hours.z);
 vec3 c=mix(mist(dir),zenith,sqrt(z));
 float ds=clamp(dot(sunPath,dir),0.,1.);
 float diffuse=ds*ds;diffuse*=diffuse;diffuse*=diffuse;diffuse*=diffuse;
 vec3 rays=mix(vec3(.356,.236,.125),vec3(.474,.18,.053),hours.y);
 c+=rays*(diffuse*.68+.75*pow(diffuse,9.)+pow(diffuse,81.)*.9)*smoothstep(-.115,.057,sunPath.z);
 float dm=clamp(dot(moonPath,dir),0.,1.);
 if(hours.z>0.)c+=vec3(.198,.262,.359)*hours.z*(.44*pow(dm,28.)+.69*pow(dm,380.));
 return c;
}
vec3 aerial(vec3 col,vec3 d,float dist){
 float density=mix(.00074,.00023,smoothstep(62.,300.,eye.z));
 float fog=1.-exp2(-1.31*density*dist*inversesqrt(max(1.,opticalPower)));
 fog=max(fog,smoothstep(.76*hazy,hazy,dist));
 if(eye.z>65.){
    vec2 bank=eye.xy+d.xy*dist;
    float outside=max(max(-1374.-bank.x,bank.x-1252.),max(-1154.-bank.y,bank.y-564.));
    // Mist along the edge of the survey. Keep the inner park untouched.
    if(outside>-166.) {
       float edge=textureLod(noiseTex,bank*.0017,0.).g;
       float margin=mix(16.,143.,smoothstep(78.,450.,eye.z))*(.68+.48*edge);
       float fade=smoothstep(-margin,12.,outside)*smoothstep(65.,152.,eye.z);
       fog=mix(fog,1.,fade);
    }
 }
 return mix(col,mist(d),fog)*airTone;
}

in vec2 tc;
out vec4 color;
void main(){
 vec2 xy=tc*2.-1.+xrFrustum.xy;
 vec3 dir=normalize(forwardAx.xyz+xy.x*rightAx.xyz*rightAx.w+xy.y*upAx.xyz*upAx.w);
 vec3 c=skyColour(dir);
 // Angular coordinates rather than screen coordinates keep distant stars
 // fixed as either eye moves. Adapt apparent radii to the pixel footprint.
 float rad=clamp(length(fwidth(dir))*.39,.00007,.004);
 float sunD=length(dir-sunPath);
 float disk=1.-smoothstep(.013-rad,.013+rad,sunD);
 c=mix(c,vec3(1.,.997,.883),disk*smoothstep(-.02,.016,dir.z));
 if(hours.z>.01&&dir.z>.0){
    vec2 sphere=dir.xy/(1.+dir.z)*128.;
    vec2 cell=floor(sphere);
    vec3 seed=fract(cell.xyx*vec3(.1073,.1781,.1259));
    seed+=dot(seed,seed.yzx+21.17);
    vec3 star=fract((seed.xxy+seed.yzz)*seed.zyx);
    vec2 diff=(fract(sphere)-.5)-(star.xy-.5)*.64;
    float blur=clamp(94.*rad,.024,.17);
    float point=1.-smoothstep(.008,.03+blur,length(diff));
    c+=vec3(.75,.862,1.)*point*smoothstep(.954,.996,star.z)*hours.z*smoothstep(.03,.48,dir.z);
    float mD=length(dir-moonPath);
    if(mD<.03){
       vec3 a=normalize(cross(moonPath,vec3(0.,0.,1.)));
       vec2 p=vec2(dot(dir,a),dot(dir,cross(a,moonPath)))/.019;
       float grey=textureLod(noiseTex,.033*p+.71,1.3).g;
       float crater=.873+.143*grey-.09*smoothstep(.31,.88,length(p));
       vec3 moon=vec3(1.09,1.046,.919)*crater+.052;
       c=mix(c,moon,hours.z*(1.-smoothstep(.019-rad,.019+rad,mD)));
    }
 }
 vec2 uv=dir.xy/max(.058,dir.z)*vec2(.071,.178)+eye.w*vec2(.00068,.00013);
 float m=texture(noiseTex,uv).g*.73+texture(noiseTex,uv*2.75).b*.27;
 vec3 clouds=mix(vec3(.995,.985,.953),vec3(1.,.655,.439),hours.y*.89);
 clouds=mix(clouds,vec3(.144,.208,.33),hours.z);
 c=mix(c,clouds,.47*smoothstep(.5,.82,m)*smoothstep(.026,.27,dir.z));
 color=vec4(c*airTone,1.);
}
)GLSL";
static const char* const lakeFragment=R"GLSL(
uniform vec4 eye;
uniform vec4 xrFrustum;
uniform vec4 rightAx;
uniform vec4 upAx;
uniform vec4 forwardAx;
uniform vec4 solar;
uniform vec4 shadeCenter;
uniform vec4 lightX;
uniform vec4 lightY;
vec3 sunCoord(vec3 p) {
  vec3 a=(p-shadeCenter.xyz)/shadeCenter.w;
  return vec3(dot(lightX.xyz,a),dot(lightY.xyz,a),-dot(solar.xyz,a)*.57);
}
vec4 vp(vec3 p){
  vec3 g=p-eye.xyz;
  float w=dot(g,forwardAx.xyz);
  return vec4(dot(g,rightAx.xyz)/rightAx.w-w*xrFrustum.x,dot(g,upAx.xyz)/upAx.w-w*xrFrustum.y,w*xrFrustum.z+xrFrustum.w,w);
}

uniform highp sampler2D noiseTex;
uniform float hazy; uniform float opticalPower;
uniform vec3 airTone;
uniform vec4 hours;
uniform vec3 sunPath,moonPath;
vec3 mist(vec3 dir){
 float towards=clamp(.5+.5*dot(sunPath,dir),0.,1.);
 float hot=towards*towards;hot=hot*hot*hot;
 vec3 blue=mix(vec3(.736,.821,.88),vec3(1.,.927,.804),hot);
 vec3 orange=mix(vec3(.618,.572,.664),vec3(1.,.632,.386),towards*towards);
 orange+=vec3(.18,.192,.092)*hot;
 vec3 haze=mix(vec3(.115,.189,.312),blue,.55+.45*hours.x);
 vec3 sunset=mix(haze,orange,hours.y*.84);
 return mix(sunset,vec3(.106,.169,.277)+vec3(.066,.112,.165)*pow(max(0.,dot(moonPath,dir)),4.),hours.z);
}
vec3 skyColour(vec3 dir){
 float z=clamp(dir.z*.91+.062,0.,1.);
 vec3 zenith=mix(vec3(.186,.434,.672),vec3(.209,.247,.464),hours.y);
 zenith=mix(zenith,vec3(.013,.029,.088),hours.z);
 vec3 c=mix(mist(dir),zenith,sqrt(z));
 float ds=clamp(dot(sunPath,dir),0.,1.);
 float diffuse=ds*ds;diffuse*=diffuse;diffuse*=diffuse;diffuse*=diffuse;
 vec3 rays=mix(vec3(.356,.236,.125),vec3(.474,.18,.053),hours.y);
 c+=rays*(diffuse*.68+.75*pow(diffuse,9.)+pow(diffuse,81.)*.9)*smoothstep(-.115,.057,sunPath.z);
 float dm=clamp(dot(moonPath,dir),0.,1.);
 if(hours.z>0.)c+=vec3(.198,.262,.359)*hours.z*(.44*pow(dm,28.)+.69*pow(dm,380.));
 return c;
}
vec3 aerial(vec3 col,vec3 d,float dist){
 float density=mix(.00074,.00023,smoothstep(62.,300.,eye.z));
 float fog=1.-exp2(-1.31*density*dist*inversesqrt(max(1.,opticalPower)));
 fog=max(fog,smoothstep(.76*hazy,hazy,dist));
 if(eye.z>65.){
    vec2 bank=eye.xy+d.xy*dist;
    float outside=max(max(-1374.-bank.x,bank.x-1252.),max(-1154.-bank.y,bank.y-564.));
    // Mist along the edge of the survey. Keep the inner park untouched.
    if(outside>-166.) {
       float edge=textureLod(noiseTex,bank*.0017,0.).g;
       float margin=mix(16.,143.,smoothstep(78.,450.,eye.z))*(.68+.48*edge);
       float fade=smoothstep(-margin,12.,outside)*smoothstep(65.,152.,eye.z);
       fog=mix(fog,1.,fade);
    }
 }
 return mix(col,mist(d),fog)*airTone;
}

uniform sampler2D glass;
uniform vec3 bankEye,bankX,bankY,bankZ;
uniform int mirrorReady;
uniform vec4 wakes[4];
uniform int wakeCount;
uniform vec4 entry[6];
uniform int touches;
in vec3 world;
out vec4 color;
void main(){
 vec3 D=world-eye.xyz;float dist=max(length(D),.01);vec3 d=D/dist;
 vec2 p=world.xy;
 float t=eye.w;
 vec3 grain=texture(noiseTex,p*vec2(.035,.1)+t*vec2(.008,.022)).rgb;
 vec3 grain2=texture(noiseTex,p*vec2(.107,.05)+t*vec2(-.033,.023)).rgb;
 float g=grain.g-.5;
 // At grazing angles the footprint can span many ripples. Attenuate high
 // frequencies first so that the pattern does not crawl as the head turns.
 vec2 footprint=fwidth(p);
 float groundPx=max(footprint.x,footprint.y);
 float detail=1.-smoothstep(.046,.267,groundPx);
 vec2 wave=(grain.bg+grain2.gb-1.)*vec2(.099,.103);
 wave+=detail*.017*vec2(sin(dot(p,vec2(4.51,10.))+g*5.8+t*1.78),sin(dot(p,vec2(18.,-6.7))+grain2.g*5.13-t*2.61));
 wave*=.36+.64*detail;
 float light=.0;
 for(int i=0;i<4;i++){
    if(i>=wakeCount)break;
    vec2 dv=p-wakes[i].xy,dir=wakes[i].zw;
    float aft=-dot(dv,dir),spread=abs(dot(dv,vec2(dir.y,-dir.x)));
    float crest=spread-.54-clamp(aft+1.64,0.,19.)*.278;
    float shape=exp(-abs(crest)*3.)*smoothstep(-1.61,.77,aft)*(1.-smoothstep(3.,16.,aft));
    wave.x+=.037*shape*sin(crest*24.+g*2.-t*3.31);
    light+=.11*shape*grain.r;
 }
 for(int i=0;i<6;i++){
    if(i>=touches)break;
    vec4 q=entry[i];vec2 dv=p-q.xy;
    float len=max(length(dv),.001);
    float a=len-.92*q.z;
    float ring=exp(-abs(a)*6.6)*(1.-smoothstep(.13,2.,q.z))*q.w;
    wave+=.038*sin(a*43.)*ring*dv/len;
    light+=ring*.073;
 }
 float damp=.033+.86*exp(-.022*dist);
 vec3 n=normalize(vec3(wave*damp,1.));
 float f=1.-max(.0,dot(-d,n));f=f*f*f;
 float sheen=pow(max(.0,dot(reflect(d,n),solar.xyz)),440.);
 vec3 dir=reflect(d,n),img=skyColour(dir);
 if(mirrorReady==1){
    vec3 rel=world-bankEye;
    float depth=dot(bankZ,rel);
    vec2 uv=vec2(dot(bankX,rel),dot(bankY,rel))/max(depth,.01);
    vec2 at=uv*.5+.5+vec2(dot(n,normalize(bankX)),n.x+n.y)*(.21+.35*f);
    float edge=max(abs(uv.x),abs(uv.y));
    img=mix(img,texture(glass,clamp(at,.002,.998)).rgb,(1.-smoothstep(.86,1.,edge))*step(.0,depth));
 }
 vec3 lake=mix(vec3(.089,.255,.271),vec3(.245,.449,.411),.7*grain2.g+.3*grain.g);
 
 vec3 tint=mix(vec3(.786,.633,.674),vec3(1.),hours.x);
 tint=mix(tint,vec3(.159,.216,.361),hours.z);
 lake*=tint;
 vec3 c=mix(lake,img,.255+.179*hours.w+f*(.615-.091*hours.w))+vec3(.74,.913,.878)*tint*light;
 c+=hours.w*vec3(.197,.126,.051)*max(0.,img.r-img.b*1.3);
 c+=mix(vec3(1.,.93,.78),vec3(.266,.382,.616),hours.z)*sheen*(.72+.43*detail);
 color=vec4(aerial(c,d,dist),1.);
}
)GLSL";
static const char* const sphereLens=R"GLSL(
uniform vec4 eye;
uniform vec4 xrFrustum;
uniform vec4 rightAx;
uniform vec4 upAx;
uniform vec4 forwardAx;
uniform vec4 solar;
uniform vec4 shadeCenter;
uniform vec4 lightX;
uniform vec4 lightY;
vec3 sunCoord(vec3 p) {
  vec3 a=(p-shadeCenter.xyz)/shadeCenter.w;
  return vec3(dot(lightX.xyz,a),dot(lightY.xyz,a),-dot(solar.xyz,a)*.57);
}
vec4 vp(vec3 p){
  vec3 g=p-eye.xyz;
  float w=dot(g,forwardAx.xyz);
  return vec4(dot(g,rightAx.xyz)/rightAx.w-w*xrFrustum.x,dot(g,upAx.xyz)/upAx.w-w*xrFrustum.y,w*xrFrustum.z+xrFrustum.w,w);
}

in vec2 tc;
uniform highp sampler2D atlas;
vec2 texel;
out vec4 color;
float luma(vec3 a){return dot(a,vec3(.224,.679,.097));}
vec3 photo(vec2 uv){return textureLod(atlas,uv,0.).rgb;}
vec3 pic(vec2 uv){
 // A separable, interpolating cubic reconstruction with bounded edge contrast.
 vec2 a=uv/texel-.5, v=fract(a), o=(floor(a)+.5)*texel;
 vec2 m0=-.5*v*(1.-v)*(1.-v), m3=-.5*v*v*(1.-v);
 vec2 m2=v*(.5+v*(2.-1.5*v)),m1=1.-m0-m2-m3;
 vec2 a0=o-texel,a1=o+texel*m2/(m1+m2),a2=o+2.*texel;
 vec3 mid=photo(a1);
 vec3 L=photo(vec2(a0.x,a1.y)),R=photo(vec2(a2.x,a1.y));
 vec3 U=photo(vec2(a1.x,a0.y)),D=photo(vec2(a1.x,a2.y));
 vec3 hi=mid+m0.x*(L-mid)+m3.x*(R-mid)+m0.y*(U-mid)+m3.y*(D-mid);
 vec3 avg=.25*(L+R+D+U);
 vec3 dx=mid-avg;
 float edge=abs(luma(dx));
 return clamp(hi+dx*(.32-.22*smoothstep(.065,.24,edge)),0.,1.);
}

void main(){
 vec2 xy=tc*2.-1.+xrFrustum.xy;
 vec3 d=forwardAx.xyz+xy.x*rightAx.xyz*rightAx.w+xy.y*upAx.xyz*upAx.w;
 vec2 uv=vec2(.5+atan(d.x,d.y)*.15915494309,.5-atan(d.z,length(d.xy))*.31830988618);
 texel=1./vec2(textureSize(atlas,0));
 color=vec4(pic(uv),1.);
}
)GLSL";
