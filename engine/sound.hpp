#pragma once
#include "motion.hpp"
#include "roads.hpp"
#include "tape.hpp"
#ifdef __ANDROID__
#include <aaudio/AAudio.h>
#endif
namespace ru {
static inline int cue(const char* id){for(int i=0;i<count(cues);i++)if(same(cues[i].id,id))return i;return -1;}
struct Mixer{
 Tape recording;
 static constexpr int duskClips=4,nClip=4*24000;
 Bytes bank,evening;const I16* pcm=nullptr;const I16* nights=nullptr;float rate=48000;
 struct Note{int i;float amplitude,pan,cut,pitch;};
 struct Voice{
    int i;double tick;
    float step,left,right,goalL,goalR,filter,previous;
    bool live;
 };
 Note events[128]{};
 Voice voices[23]{};
 U32 head=0,tail=0;
 float gain=0;int master=0;
 bool load(){
    recording.setup();
    evening=asset("evening.pcm");
    if(!evening.data||evening.length!=2*nClip*duskClips)return false;
    nights=(const I16*)evening.data;
    bank=asset("field.pcm");pcm=(const I16*)bank.data;
    for(auto q:cues)if(!pcm||q.n<4||q.pos<0||(q.n+q.pos)*2U>bank.length)return false;
    return true;
 }
 void queue(int id,float volume,float pan=0,float cut=9500,float pitch=1){
    if(id<0||id>=count(cues)+duskClips)return;
    U32 w=__atomic_load_n(&tail,__ATOMIC_RELAXED);
    if(w-__atomic_load_n(&head,__ATOMIC_ACQUIRE)>=U32(count(events)))return;
    events[w%count(events)]={id,volume,limit(pan,-.97f,.97f),cut,pitch};__atomic_store_n(&tail,w+1,__ATOMIC_RELEASE);
 }
 void setVolume(float amplitude){__atomic_store_n(&master,int(sat(amplitude)*4096),__ATOMIC_RELEASE);}
 void apply(Note v){
    int k=v.i;bool loop=k<7;
    if(!loop){
       for(k=7;k<count(voices);k++)if(!voices[k].live)break;
       if(k==count(voices)){k=7;for(int j=8;j<count(voices);j++)if(voices[j].tick>voices[k].tick)k=j;}
    }
    Voice& a=voices[k];
    if(!loop||!a.live){a={};a.i=v.i;a.live=true;}
    a.goalL=v.amplitude*sqrtf(.5f-.5f*v.pan);a.goalR=v.amplitude*sqrtf(.5f+.5f*v.pan);
    a.filter=1-expf(-2*PI*v.cut/rate);a.step=v.pitch*24000/rate;
    if(!loop){a.left=a.goalL;a.right=a.goalR;}
 }
 void fill(float* samples,int n){
    U32 r=__atomic_load_n(&head,__ATOMIC_RELAXED),end=__atomic_load_n(&tail,__ATOMIC_ACQUIRE);
    while(r!=end)apply(events[r++%count(events)]);
    __atomic_store_n(&head,r,__ATOMIC_RELEASE);
    float target=__atomic_load_n(&master,__ATOMIC_ACQUIRE)*(1.f/4096);
    memset(samples,0,sizeof(float)*2*n);
    if(!pcm)return;
    for(auto& a:voices){
       if(!a.live)continue;
       bool extra=a.i>=count(cues);
       auto info=extra?Cue{nullptr,(a.i-count(cues))*nClip,nClip}:cues[a.i];
       auto src=(extra?nights:pcm)+info.pos;bool loop=a.i<7;
       if(loop&&a.goalL+a.goalR==0&&a.left+a.right<.00015f)continue;
       int count=info.n-1,blend=loop?1400:0;
       for(int j=0;j<n;j++){
          if(a.tick>=count){
             if(!loop){a.live=false;break;}
             a.tick-=count-blend;
          }
          int p=int(a.tick);float f=float(a.tick-p);
          float value=mix(src[p],src[p+1],f);
          if(loop&&p>=count-blend){
             int m=p+blend-count;value=mix(value,mix(src[m],src[m+1],f),(m+f)/blend);
          }
          a.tick+=a.step;
          a.previous+=a.filter*(value-a.previous);
          if(loop){
             a.left+=(a.goalL-a.left)*.000245f;a.right+=(a.goalR-a.right)*.000245f;
          }
          float item=a.previous*(1.f/32768);
          samples[2*j]+=a.left*item;samples[2*j+1]+=a.right*item;
       }
    }
    for(int j=0;j<n*2;j++){
       gain+=(target-gain)*.00081f;
       float x=samples[j]*gain*1.52f;
       samples[j]=x/(1+.31f*fabsf(x)+.13f*x*x);
    }
    recording.mix(samples,n,rate);
 }
#ifdef __ANDROID__
 AAudioStream* stream=nullptr;
 int lost=0;
 static aaudio_data_callback_result_t audio(AAudioStream*,void* ptr,void* data,int32_t n){
    ((Mixer*)ptr)->fill((float*)data,n);return AAUDIO_CALLBACK_RESULT_CONTINUE;
 }
 static void error(AAudioStream*,void* ptr,aaudio_result_t){__atomic_store_n(&((Mixer*)ptr)->lost,1,__ATOMIC_RELEASE);}
 void closeStream(){
    if(stream){AAudioStream_requestStop(stream);AAudioStream_close(stream);stream=nullptr;}
 }
 bool start(){
    closeStream();
    __atomic_store_n(&lost,0,__ATOMIC_RELEASE);
    AAudioStreamBuilder* b=nullptr;
    if(!pcm||AAudio_createStreamBuilder(&b)!=AAUDIO_OK)return false;
    AAudioStreamBuilder_setDirection(b,AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setUsage(b,AAUDIO_USAGE_GAME);
    AAudioStreamBuilder_setSharingMode(b,AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setPerformanceMode(b,AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setFormat(b,AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setChannelCount(b,2);
    AAudioStreamBuilder_setDataCallback(b,audio,this);AAudioStreamBuilder_setErrorCallback(b,error,this);
    auto rc=AAudioStreamBuilder_openStream(b,&stream);AAudioStreamBuilder_delete(b);
    if(rc!=AAUDIO_OK||!stream)return false;
    rate=AAudioStream_getSampleRate(stream);
    if(rate<8000||AAudioStream_getChannelCount(stream)!=2||AAudioStream_getFormat(stream)!=AAUDIO_FORMAT_PCM_FLOAT||
       AAudioStream_requestStart(stream)!=AAUDIO_OK){closeStream();return false;}
    return true;
 }
 void resume(bool live){
    if(live){
       if(!stream||__atomic_load_n(&lost,__ATOMIC_ACQUIRE)||AAudioStream_requestStart(stream)<0)start();
    }else if(stream){setVolume(0);AAudioStream_requestPause(stream);}
 }
#else
 void closeStream(){}
 void resume(bool v){if(!v)setVolume(0);}
#endif
 void drop(){closeStream();bank.close();evening.close();nights=pcm=nullptr;}
};
struct Sound{
 Mixer mixdown;
 float nearWater=0,lastWet=-100,nextBird=3.1f,nextChirp=1.7f,next=0,distance=0;
 bool reflecting=false,enabled=true,inFocus=false;
 U32 seed=91248;
 U32 dice(){seed=seed*1664525u+1013904223u;return seed;}
 float random(){return (dice()>>8)*(1.f/16777216);}
 bool setup(){return mixdown.load();}
 void focus(bool play){inFocus=play;mixdown.resume(play);}
 void effect(const char* id,float volume=.34f,float pan=0,float pitch=1){
    if(enabled)mixdown.queue(cue(id),volume,pan,9800,pitch);
 }
 struct Source{float scale,pan,cut;};
 Source locate(const Pose& head,V3 source,const Roads& roads,float reach,float fall)const{
    V3 v=source-head.pos;float d=hi(.01f,v.len());if(d>=reach)return {};
    bool last=false;int walls=0;
    for(float t=.65f;t<d-1.25f;t+=.53f){
       V3 p=head.pos+v*(t/d);
       bool solid=roads.barrier(p.xy())||roads.solid(cell(p.xy()),p.z,p.z+.04f);
       if(!last&&solid)walls++;
       last=solid;if(walls==2)break;
    }
    float pass=walls==0?1:walls==1?.53f:.24f;
    float face=head.f.dot(v)/d;
    return {pass*ease((reach-d)/(.58f*reach))*(.865f+.135f*face)/sqrtf(1+sq(d/fall)),
       limit(head.r.dot(v)/hi(d,.87f),-.93f,.93f),
       limit((8640+4170*face)*(.17f+.83f*pass)/(1+.033f*d),650.f,11700.f)};
 }
 void environment(const Roads& roads,const Model& plants,const Pose& h,float t,bool spray,bool boat,bool quiet,float night=0){
    V2 p=h.pos.xy();float altitude=h.pos.z;
    int roofs=0;
    for(int i=0;i<5;i++)if(roads.solid(cell(p+Roads::foot(i)*2.2f),altitude+.21f,altitude+6))roofs++;
    float room=roofs*.2f,low=ease((35-altitude)/30),shade=1-.79f*room;
    float pan=0,nearest=10000;int leaves=0;
    V3 perch{};
    for(auto& m:plants.mesh)if(m.kind==2||m.kind==6){
       for(U32 k=0;k<m.n;k++){
          auto at=plants.transforms[m.first+k].center;float d=(at.xy()-p).mag2();
          if(d>sq(22.f))continue;
          leaves++;if(d<nearest){nearest=d;pan=h.r.dot((at-h.pos).unit());perch=at;}
       }
    }
    float canopy=ease((22-sqrtf(nearest))/19.8f),thick=sat(leaves/11.f);
    float wind=.72f+.165f*sinf(t*.39f+p.x*.05f)+.115f*sinf(t*.69f+p.y*.031f);
    float amount=quiet?.41f:1;
    mixdown.queue(0,(.092f*canopy+.078f*thick)*wind*shade*low*amount,.47f*pan,9480-6070*room,1.02f);
    mixdown.queue(1,(.066f+.026f*wind-.022f*canopy)*(.98f-.55f*room)*amount,-.21f+.12f*sinf(t*.23f),room>.62f?841:1360,.93f);
    V2 v{};float edge=100;
    if(boat||roads.wet(p))edge=0;
    for(int i=0;i<24&&edge>0;i++){
       auto direction=bearing(i*15.f);
       for(float d=.27f;d<lo(5.41f,edge);d+=.29f){
          V2 q=p+direction*d;
          if(roads.wet(q)){edge=d;v=direction;break;}
          if(roads.barrier(q))break;
       }
    }
    nearWater=ease((5.28f-edge)/5.02f)*ease((6.2f-altitude)/3.7f)*(1-.96f*room);
    float waterPan=.77f*h.r.dot(addZ(v,0));
    float tone=edge>0?.83f+.17f*h.f.dot(addZ(v,0)):1;
    float across=nearWater*tone*amount*(p.x>345&&p.y>198?.32f:1);
    mixdown.queue(2,.215f*across,waterPan-.18f,1900+4100*tone,.925f);
    mixdown.queue(3,.134f*across,waterPan+.27f,3910,.981f);
    V3 a{735,321.887f,1.7f},b{570.416f,308.764f,1.7f};
    bool west=(h.pos-b).mag2()<(h.pos-a).mag2();if(west)a=b;
    for(int j=0;j<3;j++){
       float vol=west?(j==0?.61f:j==1?.319f:.263f):(j==0?.359f:j==1?.482f:.168f);
       auto sound=locate(h,a,roads,j==2?29:48,j==2?7.5f:11.f);
       mixdown.queue(4+j,spray?vol*sound.scale*amount:0,sound.pan,sound.cut*(j==1?.74f:1),j==0?.97f:1.014f);
    }
    if(low>.12f&&t>=nextChirp&&!quiet&&night>.22f&&(leaves||nearWater>.03f)){
       nextChirp=t+2.67f+random()*5.72f;
       float location=leaves?pan:waterPan;
       float amp=night*low*shade*(.012f+.012f*random());
       mixdown.queue(count(cues)+dice()%3,amp,location*.71f+random()*.24f-.12f,8860.f,.956f+.089f*random());
    }
    if(low>.15f&&t>=nextBird&&!quiet&&night<.64f){
       nextBird=t+6.4f+9.3f*random();
       bool aviary=(p-V2{441.205f,309}).len()<24;
       if(aviary)perch={441.205f,309+(random()>.5f?3.1f:-3.1f),3.46f};
       if(aviary||leaves>0){
          auto source=locate(h,perch,roads,29,6.2f);
          mixdown.queue(7+dice()%11,source.scale*.26f*low*(1-night),source.pan,source.cut,.96f+random()*.08f);
       }
    }
    // Probe the visible shore separately. A lake can be visible well outside its audible radius.
    reflecting=boat||edge<6;
    if(!reflecting&&altitude<103)for(int k=0;k<16&&!reflecting;k++){
       V2 dir=bearing(h.f.yaw()-84+k*11.2f);
       for(float d=5;d<=130;d+=2.86f)if(roads.wet(p+dir*d)){reflecting=true;break;}
    }
    if(reflecting)lastWet=t;
    reflecting|=t-lastWet<1;
 }
 void update(const Roads& roads,const Model& model,const Motion& motion,const Pose& head,const Frame& f,float travel,bool flying,bool quiet,bool theater){
    float t=f.time;
    mixdown.setVolume(enabled&&inFocus&&!theater?.94f:0);
    if(t>=next){next=t+.105f;environment(roads,model,head,t,f.fountain,f.boat,quiet,f.light.night);}
    if(!enabled||!inFocus||theater||quiet)return;
    if(!f.boat&&!flying&&travel>0&&travel<.5f){
       distance+=travel;
       if(distance>=.732f){
          distance-=.732f;mixdown.queue(18+dice()%15,.27f,random()*.18f-.09f,9000,.977f+.057f*random());
          if(dice()%3==0)mixdown.queue(cue("silk0")+dice()%8,.11f,0,7400,1);
       }
    }
    for(auto& person:motion.people)if(person.on&&(person.ring==t||person.step==t)){
       auto source=locate(head,person.p,roads,17,3.45f);
       if(source.scale<.011f)continue;
       bool splash=person.ring==t;
       mixdown.queue(splash?cue("drop"):cue("sole0")+int(dice()%7),source.scale*(splash?.38f:.246f),source.pan,source.cut);
    }
 }
};
} // namespace ru
