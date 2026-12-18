#pragma once
#include "base.hpp"
namespace ru {
// Android flexible YUV420 may be planar or interleaved with padded lines.
inline bool planeCopy(const U8* src,size_t sn,int at,U8* dst,size_t dn,int offset,int pitch,int stride,int w,int h){
 if(!src||!dst||w<1||h<1||w>1920||h>1080||at<0||offset<0||stride<1||stride>4||pitch<(w-1)*stride+1)return false;
 if(size_t(at)+w*h>sn||size_t(offset)+size_t(h-1)*pitch+(w-1)*stride>=dn)return false;
 src+=at;dst+=offset;
 if(stride==1&&pitch==w){memcpy(dst,src,w*h);return true;}
 for(int y=0;y<h;y++){
    auto row=dst+size_t(y)*pitch;auto p=src+y*w;
    if(stride==1)memcpy(row,p,w);
    else if(stride==2){for(int x=0;x<w;x++)row[x*2]=p[x];}
    else for(int x=0;x<w;x++)row[x*stride]=p[x];
 }
 return true;
}
} // namespace ru
