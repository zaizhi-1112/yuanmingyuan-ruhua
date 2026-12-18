#pragma once
#include "fingers.hpp"
namespace ru {
template<class Fn> static inline Fn proc(XrInstance x,const char* name){
 PFN_xrVoidFunction fn=nullptr;
 return XR_SUCCEEDED(xrGetInstanceProcAddr(x,name,&fn))?(Fn)fn:nullptr;
}
struct Tracking{
 PFN_xrCreateHandTrackerEXT create=nullptr;
 PFN_xrDestroyHandTrackerEXT destroy=nullptr;
 PFN_xrLocateHandJointsEXT locate=nullptr;
 XrHandTrackerEXT tracker[2]{};
 XrAction ray{};XrSpace aim[2]{};
 Pinches actor[2];
 float inactive=0,waiting=0,lockout=0;
 bool natural=false;
 void bind(XrInstance x,XrSystemId sys,XrActionSet set,const XrPath* sides,bool interaction){
    auto properties=proc<PFN_xrGetSystemProperties>(x,"xrGetSystemProperties");
    XrSystemHandTrackingPropertiesEXT available{XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT};
    XrSystemProperties system{XR_TYPE_SYSTEM_PROPERTIES};system.next=&available;
    if(!properties||XR_FAILED(properties(x,sys,&system))||!available.supportsHandTracking)return;
    locate=proc<PFN_xrLocateHandJointsEXT>(x,"xrLocateHandJointsEXT");
    destroy=proc<PFN_xrDestroyHandTrackerEXT>(x,"xrDestroyHandTrackerEXT");
    create=proc<PFN_xrCreateHandTrackerEXT>(x,"xrCreateHandTrackerEXT");
    if(!create||!locate||!destroy||!interaction)return;
    XrActionCreateInfo c{XR_TYPE_ACTION_CREATE_INFO};
    strcpy(c.actionName,"finger_ray");strcpy(c.localizedActionName,"手指指向");
    c.countSubactionPaths=2;c.subactionPaths=sides;c.actionType=XR_ACTION_TYPE_POSE_INPUT;
    XrAction extra{};
    if(XR_FAILED(xrCreateAction(set,&c,&extra)))return;
    XrActionSuggestedBinding a[2]{{extra},{extra}};
    XrInteractionProfileSuggestedBinding info{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
    if(XR_FAILED(xrStringToPath(x,"/interaction_profiles/ext/hand_interaction_ext",&info.interactionProfile))||
       XR_FAILED(xrStringToPath(x,"/user/hand/left/input/aim/pose",&a[0].binding))||
       XR_FAILED(xrStringToPath(x,"/user/hand/right/input/aim/pose",&a[1].binding)))return;
    info.countSuggestedBindings=2;info.suggestedBindings=a;
    if(XR_SUCCEEDED(xrSuggestInteractionProfileBindings(x,&info)))ray=extra;
 }
 void attach(XrSession s,const XrPath* sides){
    if(!locate||!create||!destroy)return;
    for(int i=0;i<2;i++){
       XrHandTrackerCreateInfoEXT c{XR_TYPE_HAND_TRACKER_CREATE_INFO_EXT};
       c.hand=i?XR_HAND_RIGHT_EXT:XR_HAND_LEFT_EXT;c.handJointSet=XR_HAND_JOINT_SET_DEFAULT_EXT;
       if(XR_FAILED(create(s,&c,&tracker[i]))){tracker[i]=XR_NULL_HANDLE;continue;}
       if(ray){
          XrActionSpaceCreateInfo a{XR_TYPE_ACTION_SPACE_CREATE_INFO};
          a.action=ray;a.subactionPath=sides[i];a.poseInActionSpace=zeroPose;
          if(XR_FAILED(xrCreateActionSpace(s,&a,&aim[i])))aim[i]=XR_NULL_HANDLE;
       }
    }
    logMessage("手势追踪可用 %d · 系统指向 %d",int(!!tracker[0]+!!tracker[1]),int(!!aim[0]+!!aim[1]));
 }
 bool jointFrame(int i,XrTime t,XrSpace base,Fingers& f){
    XrHandJointLocationEXT q[XR_HAND_JOINT_COUNT_EXT]{};
    static_assert(count(q)==26&&int(ThumbTip)==int(XR_HAND_JOINT_THUMB_TIP_EXT)&&int(IndexTip)==int(XR_HAND_JOINT_INDEX_TIP_EXT)&&
        int(MiddleTip)==int(XR_HAND_JOINT_MIDDLE_TIP_EXT)&&int(LittleBase)==int(XR_HAND_JOINT_LITTLE_PROXIMAL_EXT));
    XrHandJointLocationsEXT where{XR_TYPE_HAND_JOINT_LOCATIONS_EXT};
    where.jointCount=26;where.jointLocations=q;
    XrHandJointsLocateInfoEXT info{XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT};
    info.baseSpace=base;info.time=t;
    if(!tracker[i]||XR_FAILED(locate(tracker[i],&info,&where))||!where.isActive||where.jointCount!=26)return false;
    U32 tracked=0;
    for(int j=0;j<26;j++)if(q[j].locationFlags&XR_SPACE_LOCATION_POSITION_VALID_BIT){
       V3 point=engine(q[j].pose.position);
       if(!(point.mag2()<1.e6f))continue;
       f.valid|=1u<<j;f.at[j]=point;
       if(q[j].locationFlags&XR_SPACE_LOCATION_POSITION_TRACKED_BIT)tracked|=1u<<j;
    }
    // The runtime may extrapolate the wrist, but a wholly predicted hand
    // is never permission to drop a grab, teleport, walk, or press a button.
    return (tracked&3u)&&(tracked&((1u<<ThumbTip)|(1u<<IndexTip)|(1u<<MiddleTip)));
 }
 bool point(int i,XrSession s,XrPath path,XrTime t,XrSpace base,Pose& dest){
    if(!aim[i])return false;
    XrActionStateGetInfo query{XR_TYPE_ACTION_STATE_GET_INFO};query.subactionPath=path;query.action=ray;
    XrActionStatePose p{XR_TYPE_ACTION_STATE_POSE};
    if(XR_FAILED(xrGetActionStatePose(s,&query,&p))||!p.isActive)return false;
    XrSpaceLocation where{XR_TYPE_SPACE_LOCATION};
    auto mask=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_VALID_BIT;
    if(XR_FAILED(xrLocateSpace(aim[i],base,t,&where))||(where.locationFlags&mask)!=mask)return false;
    dest=roomPose(where.pose);return true;
 }
 void pause(){
    for(auto& hand:actor)hand.reset();
    inactive=waiting=lockout=0;natural=false;
 }
 void sample(XrSession s,const XrPath* sides,XrSpace base,XrTime t,Input& in,bool synced){
    if(!tracker[0]&&!tracker[1])return;
    if(in.reset)pause();
    bool controllers=false,manual=false;
    for(auto& h:in.hand)if(h.tracked){controllers=true;manual|=h.buttons||h.stick.mag2()>.067f||h.pull>.18f||h.squeeze>.18f;}
    // An idle controller is still in the player's hand during the lesson.
    // Switching to fingers and back would debounce away their first B or Y.
    if(manual||(in.controllerLesson&&controllers)){
       pause();lockout=.35f;return;
    }
    lockout=hi(0.f,lockout-in.dt);
    if(lockout>0&&controllers)return;
    Palm hand[2]{};
    bool live=false,profile=false;
    for(int i=0;i<2;i++){
       Fingers f;Pose pose;
       if(!jointFrame(i,t,base,f)){actor[i].reset();continue;}
       bool official=synced&&point(i,s,sides[i],t,base,pose);
       bool seen=actor[i].sample(hand[i],i,f,official?&pose:nullptr,in.head,in.dt);
       live|=seen;profile|=seen&&official;
    }
    if(live){
       inactive=0;waiting+=in.dt;
       if(!controllers||profile||waiting>.30f)natural=true;
    }else{
       waiting=0;inactive+=in.dt;
       if(inactive>(controllers?.10f:.65f))natural=false;
    }
    if(natural){in.natural=true;in.hand[0]=hand[0];in.hand[1]=hand[1];}
 }
 void drop(){
    for(auto& a:aim)if(a){xrDestroySpace(a);a=XR_NULL_HANDLE;}
    for(auto& q:tracker)if(q){destroy(q);q=XR_NULL_HANDLE;}
    pause();
 }
};
} // namespace ru
