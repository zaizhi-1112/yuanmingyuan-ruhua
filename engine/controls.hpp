#pragma once
#include "pads.hpp"
namespace ru {
// Bindings apply to the park. The system keys and a way out of every menu
// remain independent of the editable profile, even after a bad assignment.
enum Function {UseTool,HoldTool,QuickTool,UndoTool,MenuTool,CentreTool,MapTool,PhotoTool,
               FlyTool,NextTool,SettingsTool,ExtraTool,NoTool,JumpTool,SprintTool,CrouchTool,ScopeTool,TripTool,NTools};
static constexpr const char* functions[]={"指向互动","抓握","确认 / 开册","返回","游园册","校准","地图","拍照 / 停录","升空 / 落地","下一景","游园设置","情境操作","不使用","跳跃","持续跑停","蹲下 / 起身","望远镜","舟马出行"};
static constexpr const char* keysOnPad[]={"左扳机","左侧握","X","Y","左摇杆按下","右扳机","右侧握","A","B","右摇杆按下"};
static constexpr const char* keyNames[]={"食指扳机","中指侧握","X","Y","按下摇杆","食指扳机","中指侧握","A","B","按下摇杆"};
struct Bindings{
 int action[10]{UseTool,HoldTool,MapTool,ScopeTool,MenuTool,UseTool,HoldTool,JumpTool,UndoTool,CentreTool};
 bool swap=false,invert=false;
 int sensitivity=1,dead=1,forward=1;
 static constexpr int bytes=24;
 void encode(char* p)const{
    for(int i=0;i<10;i++){p[2*i]='0'+action[i]/10;p[2*i+1]='0'+action[i]%10;}
    p[20]='0'+swap;p[21]='0'+invert;p[22]='0'+sensitivity;p[23]='0'+dead;
 }
 bool load(const char* p){
    Bindings b;
    for(int i=0;i<10;i++){
       int k=(p[2*i]-48)*10+p[2*i+1]-48;
       if(k<0||k>=NTools)return false;
       b.action[i]=k;
    }
    if(p[20]>'1'||p[21]>'1'||p[22]>'2'||p[23]>'2')return false;
    b.swap=p[20]=='1';b.invert=p[21]=='1';b.sensitivity=p[22]-48;b.dead=p[23]-48;
    *this=b;return true;
 }
 void bind(int k,int func){
    if(k<0||k>=10||func<0||func>=NTools||action[k]==func)return;
    // The other hand is independent. A duplicate in this hand is exchanged.
    if(func!=NoTool)for(int j=k/5*5;j<k/5*5+5;j++)if(action[j]==func){action[j]=action[k];break;}
    action[k]=func;
 }
 static U32 mapped(int code){
    constexpr U32 mask[]={Select,Grab,First,Second,MenuKey,AlignKey,MapKey,CaptureKey,
                          AirKey,NextKey,SettingsKey,ContextKey,0,JumpKey,SprintKey,CrouchKey,ScopeKey,TripKey};
    static_assert(count(mask)==NTools&&count(functions)==NTools);
    return mask[code];
 }
 U32 convert(int side,U32 raw)const{
    U32 v=raw&MenuKey;
    for(int j=0;j<5;j++)if(raw&(1u<<j))v|=mapped(action[side*5+j]);
    return v;
 }
 V2 axis(V2 v,bool right)const{
    if(right&&invert)v.y=-v.y;
    if(sensitivity==1&&dead==1)return v;
    float r=v.len(),zone=dead==0?.10f:dead==2?.28f:.18f;
    if(r<=zone)return {};
    float t=sat((r-zone)/(1-zone));
    float gain=sensitivity==0?.48f:sensitivity==2?-.54f:0;
    t=t+gain*t*(t-1.f);
    return v*((.18f+.82f*t)/r);
 }
 void apply(const Input& input,Input& mapped)const{
    if(input.natural)return; // A pinch is always a pinch, independently of controller remapping.
    for(int i=0;i<2;i++){
       auto& h=mapped.hand[i];auto& p=input.hand[i];
       h.down=convert(i,p.down);h.buttons=convert(i,p.buttons);h.released=convert(i,p.released);
       h.stick=axis(input.hand[swap?1-i:i].stick,i!=0);
    }
 }
};
} // namespace ru
