#pragma once
#include "base.hpp"
namespace ru {
// Capture the stereo garden mix before it goes to the device. The AAudio thread
// only writes into this bounded, single-producer ring. No microphone is opened.
struct Tape{
 static constexpr int Frames=32768,Hz=48000;
 Array<I16> pcm;
 U32 start=0,end=0,on=0;
 double phase=0;
 bool setup(){return pcm.set(Frames*2);}
 void listen(bool v){
    __atomic_store_n(&on,U32(v),__ATOMIC_RELEASE);
    if(!v)__atomic_store_n(&start,__atomic_load_n(&end,__ATOMIC_ACQUIRE),__ATOMIC_RELEASE);
 }
 void mix(const float* stereo,int count,float rate){
    if(!__atomic_load_n(&on,__ATOMIC_ACQUIRE)||!pcm.p||rate<8000)return;
    U32 w=__atomic_load_n(&end,__ATOMIC_RELAXED),a=__atomic_load_n(&start,__ATOMIC_ACQUIRE);
    double step=rate/Hz;
    for(;phase<count;phase+=step){
       if(w-a>=Frames){phase=count;break;}
       int x=int(phase),y=lo(x+1,count-1),to=2*int(w&(Frames-1));
       for(int c=0;c<2;c++)pcm[to+c]=I16(limit(ru::mix(stereo[2*x+c],stereo[2*y+c],float(phase-x)),-1.f,1.f)*32767.f);
       w++;
    }
    phase-=count;
    __atomic_store_n(&end,w,__ATOMIC_RELEASE);
 }
 void take(I16* out,int frames,bool sound){
    U32 a=__atomic_load_n(&start,__ATOMIC_RELAXED),b=__atomic_load_n(&end,__ATOMIC_ACQUIRE);
    int available=int(b-a);
    if(available>frames+4800){a=b-frames-960;available=frames+960;}
    int n=lo(available,frames);
    // Small clock differences are spread over a frame, never stall the headset.
    bool adjust=available>frames+2160||available<frames;
    if(available>=frames+2160)n=lo(available,frames+160);
    if(!sound||n==0)memset(out,0,frames*4);
    else if(adjust&&n>0){
       for(int i=0;i<frames;i++){
          int from=((a+(U32)(i*n/frames))&(Frames-1))*2;
          out[2*i]=pcm[from];out[2*i+1]=pcm[from+1];
       }
    }else{
       int offset=a&(Frames-1),first=lo(n,Frames-offset);
       memcpy(out,pcm.p+2*offset,4*first);if(n>first)memcpy(out+2*first,pcm.p,4*(n-first));
    }
    __atomic_store_n(&start,a+n,__ATOMIC_RELEASE);
 }
};
} // namespace ru
