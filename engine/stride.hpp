#pragma once
namespace ru {
// Always require a return through centre between the two strokes. The
// negative stroke is consumed until release, so braking cannot start reverse.
struct ForwardStroke{
 bool pressed=false,brake=false;
 float first=-9;
 int pace=0;
 float course=0;
 void stop(bool releasing=false){*this={};brake=releasing;}
 int advance(V2 input,float t,float angle,int mode,bool toggle=false){
    if(brake){if(input.mag2()<.065f)brake=false;return 0;}
    if((pace&&input.y<-.28f)||(toggle&&pace)){stop(true);return -1;}
    if(toggle){pace=2;course=angle;first=-9;pressed=true;return 2;}
    if(!mode)return 0;
    if(!pressed&&input.y>=.785f&&fabsf(input.x)<.46f){
       pressed=true;
       bool twice=t-first<.49f;
       first=twice?-9:t;
       if(twice){pace=2;course=angle;return pace;}
    }
    if(pressed&&input.mag2()<.069f){
       pressed=false;
       if(mode==2&&t-first<=.28f&&!pace){pace=1;course=angle;return pace;}
    }
    if(pressed&&(fabsf(input.x)>.66f||input.y<-.14f)){pressed=false;first=-9;}
    return 0;
 }
};
struct Footwork{
 ForwardStroke run;
 float duck=0,applied=0,rise=0,jumpSpeed=0,lastJump=-3;
 bool low=false,tilted=false,tight=false;
 V3 lastFloor{};
 bool jumping()const{return rise>0||jumpSpeed>0;}
 float lift()const{return rise-duck;}
};
} // namespace ru
