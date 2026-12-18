#pragma once
#include "waterclock.hpp"
#include "gpu.hpp"
namespace ru {
// Park time is independent of animation time, the headset clock and the
// historical footage. One civil day, with the double hour of Zi straddling midnight.
struct GardenTime{
    double minutes=360;
    int rate=2,resumeRate=2;
    bool carry=true;
    int minute()const{return int(minutes);}
    static int wrapMinute(int n){return (n%1440+1440)%1440;}
    static int branch(int m){return wrapMinute(m+60)/120;}
    static int trial(int k){return k==noon?720:k==6?690:k*120;}
    int branch()const{return branch(minute());}
    // Twelve park minutes is an interpretive viewing window, not a claim
    // about the mechanism's historical duration.
    int face()const{return minute()>=720&&minute()<732?noon:branch();}
    const char* sign()const{return face()==noon?"十二齐喷":zodiac[branch()];}
    void speed(int next){if(rate)resumeRate=rate;rate=limit(next,0,3);}
    void set(int m){minutes=wrapMinute(m);speed(0);}
    void advance(double dt){
       if(!rate||dt<=0)return;
       minutes+=dt*(rate==1?1./60:rate==2?1.:4.);
       if(minutes>=1440.)minutes=fmod(minutes,1440.);
    }
};
struct Daylight{
    V3 source{},sun{},moon{};
    float minute=360,day=1,dusk=0,lamps=0,night=0,watch=0;
    bool carry=true;
    Daylight(){set(GardenTime{});}
    void set(const GardenTime& h){
       minute=float(h.minutes);carry=h.carry;
       float t=(minute-720)*PI/720;
       // An early-summer arc; twilight is deliberately long enough for
       // the architecture and the path to stay readable in a headset.
       V3 pos={-sinf(t),.226f-.538f*cosf(t),.156f+.82f*cosf(t)};
       sun=pos.unit();
       moon=V3{-sun.x,-sun.y,-sun.z+.164f}.unit();
       float altitude=sun.z;
       day=ease((altitude+.111f)/.41f);
       night=1.f-ease((altitude+.177f)/.27f);
       dusk=ease((altitude+.184f)/.221f)*(1.f-ease((altitude-.039f)/.46f));
       lamps=1.f-ease((altitude+.078f)/.215f);
       watch=sat(1.07f*lamps)*ease((.228f-altitude)/.26f);
       source=altitude>=.016f?sun:moon;
       source.z=hi(.075f,source.z);source=source.unit();
    }
    void light(const Shader& program,V3 normal)const{
       V3 a=V3{normal.y,-normal.x,0}.unit();
       V3 b={-normal.z*a.y,normal.z*a.x,-normal.xy().len()};
       Shader::set4(program.sun,normal,day);
       Shader::set4(program.lx,a,0);Shader::set4(program.ly,b,0);
    }
    void apply(const Shader& program)const{
       Shader::set4(program.get("hours"),{day,dusk,night},lamps);
       program.v3("sunPath",sun);program.v3("moonPath",moon);
    }
};
} // namespace ru
