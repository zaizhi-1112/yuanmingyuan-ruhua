#pragma once
#include "pads.hpp"
#include <openxr/openxr.h>
namespace ru {
static inline bool checked(XrResult rc,const char* what){
 if(XR_SUCCEEDED(rc))return true;
 logMessage("%s 失败 %d",what,(int)rc);return false;
}
static constexpr XrPosef zeroPose={{0,0,0,1},{0,0,0}};
static inline V3 engine(XrVector3f p){return {p.x,-p.z,p.y};}
static inline Pose roomPose(XrPosef p){
 auto q=p.orientation;V3 v{q.x,-q.z,q.y};
 auto rotate=[&](V3 d){return d+v.cross(v.cross(d)+d*q.w)*2;};
 return {engine(p.position),rotate(east),rotate(north),rotate(up)};
}
static inline Eye field(XrView v){
 auto f=v.fov;
 float l=tanf(f.angleLeft),r=tanf(f.angleRight),d=tanf(f.angleDown),u=tanf(f.angleUp);
 return {roomPose(v.pose),(r-l)*.5f,(u-d)*.5f,(r+l)/(r-l),(u+d)/(u-d)};
}
} // namespace ru
#include "tracking.hpp"
namespace ru {
struct Hands{
 Tracking tracking;
 enum Key{Aim,Handle,Button1,Button2,Squeeze,Pull,Stick,Push,Haptic,Simple,BookMenu,N};
 XrInstance xr{};XrActionSet set{};XrAction keys[N]{};XrPath sides[2]{};
 XrSpace space[2][2]{};XrSession session{};
 bool full[2][2]{};
 XrPath path(const char* text){
    XrPath p=XR_NULL_PATH;
    if(XR_FAILED(xrStringToPath(xr,text,&p)))return XR_NULL_PATH;
    return p;
 }
 bool suggest(const char* profile,bool simple){
    XrActionSuggestedBinding bindings[24];U32 n=0;bool valid=true;
    for(int side=0;side<2;side++){
       auto put=[&](int key,const char* suffix){
          char buf[160];snprintf(buf,sizeof(buf),"/user/hand/%s/%s",side?"right":"left",suffix);
          auto b=path(buf);if(!b)valid=false;else bindings[n++]={keys[key],b};
       };
       put(Aim,"input/aim/pose");put(Handle,"input/grip/pose");put(Haptic,"output/haptic");
       if(simple){put(Simple,"input/select/click");put(BookMenu,"input/menu/click");}
       else{
          put(Button1,side?"input/a/click":"input/x/click");
          put(Button2,side?"input/b/click":"input/y/click");
          put(Pull,"input/trigger/value");put(Squeeze,"input/squeeze/value");
          put(Stick,"input/thumbstick");put(Push,"input/thumbstick/click");
       }
    }
    XrInteractionProfileSuggestedBinding a{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
    a.interactionProfile=path(profile);a.countSuggestedBindings=n;a.suggestedBindings=bindings;
    if(!valid||!a.interactionProfile)return false;
    if(!simple){
       auto menu=path("/user/hand/left/input/menu/click");
       if(menu){
          bindings[n]={keys[BookMenu],menu};a.countSuggestedBindings=n+1;
          if(XR_SUCCEEDED(xrSuggestInteractionProfileBindings(xr,&a)))return true;
          a.countSuggestedBindings=n;
       }
    }
    return XR_SUCCEEDED(xrSuggestInteractionProfileBindings(xr,&a));
 }
 bool create(XrInstance instance,bool bd,bool ultra){
    xr=instance;
    XrActionSetCreateInfo group{XR_TYPE_ACTION_SET_CREATE_INFO};
    strcpy(group.actionSetName,"garden");strcpy(group.localizedActionSetName,"游园");
    if(!checked(xrCreateActionSet(xr,&group,&set),"建立控制组"))return false;
    sides[0]=path("/user/hand/left");sides[1]=path("/user/hand/right");
    const char* names[]={"aim","grip","menu","back","hold","select","move","thumb","buzz","click","open_book"};
    const char* desc[]={"指向","握姿","游园册","返回","握持","选取","移动","压下摇杆","振动","确认","菜单"};
    for(int i=0;i<N;i++){
       XrActionCreateInfo c{XR_TYPE_ACTION_CREATE_INFO};
       c.countSubactionPaths=2;c.subactionPaths=sides;
       c.actionType=i==Aim||i==Handle?XR_ACTION_TYPE_POSE_INPUT:
           i==Squeeze||i==Pull?XR_ACTION_TYPE_FLOAT_INPUT:i==Stick?XR_ACTION_TYPE_VECTOR2F_INPUT:
           i==Haptic?XR_ACTION_TYPE_VIBRATION_OUTPUT:XR_ACTION_TYPE_BOOLEAN_INPUT;
       strcpy(c.actionName,names[i]);strcpy(c.localizedActionName,desc[i]);
       if(!checked(xrCreateAction(set,&c,keys+i),"建立手柄操作"))return false;
    }
    // Both spellings are in circulation: PICO Native 3.0 uses pico4s under
    // XR_BD_controller_interaction, current Khronos uses a separate BD extension.
    bool ok=false;
    if(ultra)ok|=suggest("/interaction_profiles/bytedance/pico_ultra_controller_bd",false);
    if(bd){
       ok|=suggest("/interaction_profiles/bytedance/pico4s_controller",false);
       ok|=suggest("/interaction_profiles/bytedance/pico4_controller",false);
    }
    ok|=suggest("/interaction_profiles/oculus/touch_controller",false);
    ok|=suggest("/interaction_profiles/khr/simple_controller",true);
    return ok;
 }
 bool attach(XrSession s){
    session=s;
    XrSessionActionSetsAttachInfo a{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
    a.countActionSets=1;a.actionSets=&set;
    if(!checked(xrAttachSessionActionSets(s,&a),"绑定手柄"))return false;
    for(int i=0;i<2;i++)for(int j=0;j<2;j++){
       XrActionSpaceCreateInfo c{XR_TYPE_ACTION_SPACE_CREATE_INFO};
       c.action=keys[j];c.subactionPath=sides[i];c.poseInActionSpace=zeroPose;
       if(!checked(xrCreateActionSpace(s,&c,&space[i][j]),"定位手柄"))return false;
    }
    tracking.attach(s,sides);
    return true;
 }
 void sample(XrSpace room,XrTime time,Input& frame){
    XrActiveActionSet active{set,XR_NULL_PATH};
    XrActionsSyncInfo s{XR_TYPE_ACTIONS_SYNC_INFO};s.countActiveActionSets=1;s.activeActionSets=&active;
    bool synced=xrSyncActions(session,&s)==XR_SUCCESS;
    if(synced)for(int i=0;i<2;i++){
       auto& h=frame.hand[i];
       XrActionStateGetInfo query{XR_TYPE_ACTION_STATE_GET_INFO};query.subactionPath=sides[i];
       auto locate=[&](int key,Pose& out){
          query.action=keys[key];XrActionStatePose p{XR_TYPE_ACTION_STATE_POSE};
          if(XR_FAILED(xrGetActionStatePose(session,&query,&p))||!p.isActive)return false;
          XrSpaceLocation where{XR_TYPE_SPACE_LOCATION};
          auto mask=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_VALID_BIT;
          if(XR_FAILED(xrLocateSpace(space[i][key],room,time,&where))||(where.locationFlags&mask)!=mask)return false;
          out=roomPose(where.pose);return true;
       };
       h.tracked=locate(Aim,h.aim);h.gripped=locate(Handle,h.handle);
       if(!h.tracked&&h.gripped){h.aim=h.handle;h.tracked=true;}
       if(!h.gripped)h.handle=h.aim;
       if(!h.tracked){full[i][0]=full[i][1]=false;continue;}
       auto digital=[&](Key k){
          query.action=keys[k];XrActionStateBoolean v{XR_TYPE_ACTION_STATE_BOOLEAN};
          return XR_SUCCEEDED(xrGetActionStateBoolean(session,&query,&v))&&v.isActive&&v.currentState;
       };
       auto analog=[&](Key k,int n){
          query.action=keys[k];XrActionStateFloat v{XR_TYPE_ACTION_STATE_FLOAT};
          float strength=XR_SUCCEEDED(xrGetActionStateFloat(session,&query,&v))&&v.isActive?sat(v.currentState):0.f;
          if(n)h.squeeze=strength;else h.pull=strength;
          return full[i][n]=strength>(full[i][n]?.28f:.56f);
       };
       if(analog(Pull,0)||digital(Simple))h.buttons|=Select;
       if(analog(Squeeze,1))h.buttons|=Grab;
       if(digital(Button1))h.buttons|=First;
       if(digital(Button2))h.buttons|=Second;
       if(digital(Push))h.buttons|=Click;
       if(digital(BookMenu))h.buttons|=MenuKey;
       query.action=keys[Stick];XrActionStateVector2f v{XR_TYPE_ACTION_STATE_VECTOR2F};
       if(XR_SUCCEEDED(xrGetActionStateVector2f(session,&query,&v))&&v.isActive)h.stick={v.currentState.x,v.currentState.y};
    }
    tracking.sample(session,sides,room,time,frame,synced);
 }
 void respond(const Response& p){
    if(tracking.natural)return;
    for(int i=0;i<2;i++)if(p.buzz[i]>.001f){
       XrHapticActionInfo a{XR_TYPE_HAPTIC_ACTION_INFO};a.action=keys[Haptic];a.subactionPath=sides[i];
       XrHapticVibration v{XR_TYPE_HAPTIC_VIBRATION};
       v.duration=XrDuration(limit(p.ms[i],10.f,135.f)*1000000);v.frequency=XR_FREQUENCY_UNSPECIFIED;
       v.amplitude=sat(p.buzz[i]);xrApplyHapticFeedback(session,&a,(const XrHapticBaseHeader*)&v);
    }
 }
 void drop(){
    tracking.drop();
    for(auto& pair:space)for(auto& q:pair){if(q)xrDestroySpace(q);q=XR_NULL_HANDLE;}
    if(set)xrDestroyActionSet(set);
    set=XR_NULL_HANDLE;
 }
};
} // namespace ru
