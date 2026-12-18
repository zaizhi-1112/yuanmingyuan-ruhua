#pragma once
#include "language.hpp"
namespace ru {
// A checkpoint contains only the virtual position, never tracking data.
struct Bookmark{
 enum Spot{None,Ground,SkyView,Row,Near};
 int kind=0,site=0,x=0,y=0,z=0,yaw=0,minute=0,rate=0,role=0,lamp=0,jets=0;
 bool valid()const{
    return kind>None&&kind<=Near&&site>=0&&site<count(places)&&
      x>=-137000&&x<=129800&&y>=-118000&&y<=60000&&z>=0&&z<=60000&&
      yaw>=0&&yaw<=3600&&minute>=0&&minute<1440&&rate>=0&&rate<=3&&
      role>=0&&role<6&&lamp>=0&&lamp<=1&&jets>=0&&jets<=1;
 }
 V3 point()const{return {x*.01f,y*.01f,z*.01f};}
 int print(char* to,size_t n)const{
    return snprintf(to,n,"/%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",kind,site,x,y,z,yaw,minute,rate,role,lamp,jets);
 }
 bool scan(const char*& s){
    int used=0;
    if(sscanf(s,"/%1d,%2d,%7d,%7d,%5d,%4d,%4d,%1d,%1d,%1d,%1d%n",
       &kind,&site,&x,&y,&z,&yaw,&minute,&rate,&role,&lamp,&jets,&used)!=11||used<=0)return false;
    s+=used;return kind==None||valid();
 }
};
struct Journal{
 static constexpr int edition=8,capacity=384;
 int language=0,hidden=0,padStep=0,handStep=0;
 Bookmark recent,manual;
 void attach(char (&out)[capacity])const{
    size_t p=strlen(out);
    p+=snprintf(out+p,capacity-p,"|R1/%d/%d",language,hidden);
    p+=recent.print(out+p,capacity-p);
    p+=manual.print(out+p,capacity-p);
    p+=snprintf(out+p,capacity-p,"/%d,%d",padStep,handStep);
    snprintf(out+p,capacity-p,"#%08x",unsigned(crc32(0,(const Bytef*)out,p)));
 }
 bool load(const char* base,const char* s){
    int used=0;unsigned expected=0;
    if(sscanf(s,"|R1/%1d/%6d%n",&language,&hidden,&used)!=2||!used||
       language<0||language>=count(localeNames)||hidden<0)return false;
    s+=used;
    if(!recent.scan(s)||!manual.scan(s))return false;
    if(*s=='/'){
       used=0;
       if(sscanf(s,"/%2d,%1d%n",&padStep,&handStep,&used)!=2||!used||
          padStep<0||padStep>14||handStep<0||handStep>4)return false;
       s+=used;
    }
    if(strlen(s)!=9||s[0]!='#'||strspn(s+1,"0123456789abcdef")!=8||
       sscanf(s,"#%8x",&expected)!=1)return false;
    return expected==crc32(0,(const Bytef*)base,s-base);
 }
};
}
