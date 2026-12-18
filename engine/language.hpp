#pragma once
#include "base.hpp"
namespace ru {
// Only the render thread formats interface strings. Artwork, asset keys and
// the on-disk profile remain independent of the selected presentation.
#include "vocabulary.inc"
inline int localeIndex=0;
inline const char* tr(const char* s){
 if(!localeIndex||!s||!*s)return s;
 int start=0,end=count(wordKeys);
 while(start<end){
    int m=(start+end)/2;
    int diff=strcmp(s,wordKeys[m]);
    if(!diff)return translations[localeIndex-1][m];
    if(diff>0)start=m+1;else end=m;
 }
 return s;
}
inline const char* word(const char* x){return tr(x);}
inline const char* word(char* x){return tr(x);}
template<class T> inline T word(T x){return x;}
template<class... Args> inline int phrase(char* dest,size_t max,const char* format,Args...args){
 if constexpr(sizeof...(Args)==0)return snprintf(dest,max,"%s",tr(format));
 else return snprintf(dest,max,tr(format),word(args)...);
}
}
