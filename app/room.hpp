#pragma once
namespace ru {
// Optional OS compositor layer. We neither request camera access nor obtain
// a texture for the real world. Only start after an explicit in-app action.
struct RoomLayer{
 bool available=false;
 PFN_xrCreatePassthroughFB create=nullptr;
 PFN_xrDestroyPassthroughFB destroy=nullptr;
 PFN_xrCreatePassthroughLayerFB createLayer=nullptr;
 PFN_xrDestroyPassthroughLayerFB destroyLayer=nullptr;
 XrPassthroughFB feature{};XrPassthroughLayerFB layer{};
 XrTime deadline=0;
 void bind(XrInstance x,XrSystemId system){
    auto get=proc<PFN_xrGetSystemProperties>(x,"xrGetSystemProperties");
    XrSystemPassthroughPropertiesFB p{XR_TYPE_SYSTEM_PASSTHROUGH_PROPERTIES_FB};
    XrSystemProperties desc{XR_TYPE_SYSTEM_PROPERTIES};desc.next=&p;
    if(!get||XR_FAILED(get(x,system,&desc))||!p.supportsPassthrough||desc.graphicsProperties.maxLayerCount<2)return;
    create=proc<PFN_xrCreatePassthroughFB>(x,"xrCreatePassthroughFB");
    destroy=proc<PFN_xrDestroyPassthroughFB>(x,"xrDestroyPassthroughFB");
    createLayer=proc<PFN_xrCreatePassthroughLayerFB>(x,"xrCreatePassthroughLayerFB");
    destroyLayer=proc<PFN_xrDestroyPassthroughLayerFB>(x,"xrDestroyPassthroughLayerFB");
    available=create&&destroy&&createLayer&&destroyLayer;
 }
 void stop(){
    if(layer)destroyLayer(layer);
    if(feature)destroy(feature);
    layer=XR_NULL_HANDLE;feature=XR_NULL_HANDLE;deadline=0;
 }
 bool unavailable(){stop();available=false;return false;}
 bool begin(XrSession s,XrTime time){
    if(!available)return false;
    if(layer)return true;
    XrPassthroughCreateInfoFB a{XR_TYPE_PASSTHROUGH_CREATE_INFO_FB};
    a.flags=XR_PASSTHROUGH_IS_RUNNING_AT_CREATION_BIT_FB;
    XrPassthroughFB f{};
    if(XR_FAILED(create(s,&a,&f))||!f)return unavailable();
    feature=f;
    XrPassthroughLayerCreateInfoFB b{XR_TYPE_PASSTHROUGH_LAYER_CREATE_INFO_FB};
    b.passthrough=feature;b.flags=XR_PASSTHROUGH_IS_RUNNING_AT_CREATION_BIT_FB;
    b.purpose=XR_PASSTHROUGH_LAYER_PURPOSE_RECONSTRUCTION_FB;
    XrPassthroughLayerFB l{};
    if(XR_FAILED(createLayer(s,&b,&l))||!l)return unavailable();
    layer=l;deadline=time+8000000000LL;return true;
 }
};
} // namespace ru
