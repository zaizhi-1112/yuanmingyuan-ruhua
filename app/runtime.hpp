#pragma once
#include "stereo.hpp"
#include "sampling.hpp"
#include "room.hpp"
namespace ru {
struct Meter{
 double start=-1;int frames=0,rate=0,w=0,h=0;
 void reset(){*this=Meter{};}
 void sent(double t,XrExtent2Di size){
    if(start<0){start=t;return;}
    frames++;
    if(t-start<1.95)return;
    rate=int(.5+frames/(t-start));w=size.width;h=size.height;
    start=t;frames=0;
 }
};
struct Headset{
 Meter meter;Sampling sample;RoomLayer surroundings;
 XrInstance xr{};XrSystemId sys{};XrSession session{};XrSpace room{};
 XrSessionState state=XR_SESSION_STATE_UNKNOWN;
 GraphicsContext gl;Hands pads;Debounce buttons;Swap eye[2];Resolution res;OpticalProfile optics;
 bool sharpen=false,focusedPixels=false;
 bool running=false,leaving=false,finished=false,wasActive=false,interrupted=true;
 XrTime previous=0,changed=0;double deadline=0;
 int init(JavaVM* vm,jobject activity){
    auto load=proc<PFN_xrInitializeLoaderKHR>(XR_NULL_HANDLE,"xrInitializeLoaderKHR");
    XrLoaderInitInfoAndroidKHR init{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR};
    init.applicationVM=vm;init.applicationContext=activity;
    if(!load||!checked(load((const XrLoaderInitInfoBaseHeaderKHR*)&init),"初始化 PICO"))return 1;
    U32 n=0;Array<XrExtensionProperties> seen;
    if(XR_FAILED(xrEnumerateInstanceExtensionProperties(nullptr,0,&n,nullptr))||n>1500||!seen.set(n))return 1;
    for(auto& p:seen)p={XR_TYPE_EXTENSION_PROPERTIES};
    if(XR_FAILED(xrEnumerateInstanceExtensionProperties(nullptr,n,&n,seen.p)))return 1;
    const char* enabled[16]{};int total=0;
    auto enable=[&](const char* name){
       for(auto& c:seen)if(same(name,c.extensionName)){enabled[total++]=name;return true;}
       return false;
    };
    if(!enable(XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME)||!enable(XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME))return 2;
    bool bd=enable(XR_BD_CONTROLLER_INTERACTION_EXTENSION_NAME);
    bool ultra=enable("XR_BD_ultra_controller_interaction");
    bool adaptive=enable(XR_PICO_ADAPTIVE_RESOLUTION_EXTENSION_NAME);
    const int baseExtensions=total;
    bool hands=enable(XR_EXT_HAND_TRACKING_EXTENSION_NAME);
    bool aim=hands&&enable(XR_EXT_HAND_INTERACTION_EXTENSION_NAME);
    const int withHands=total;
    sharpen=enable(XR_FB_COMPOSITION_LAYER_SETTINGS_EXTENSION_NAME);
    int before=total;
    focusedPixels=enable(XR_FB_SWAPCHAIN_UPDATE_STATE_EXTENSION_NAME)&&
       enable(XR_FB_SWAPCHAIN_UPDATE_STATE_OPENGL_ES_EXTENSION_NAME)&&
       enable(XR_FB_FOVEATION_EXTENSION_NAME)&&enable(XR_FB_FOVEATION_CONFIGURATION_EXTENSION_NAME);
    if(!focusedPixels)total=before;
    const int withoutRoom=total;
    bool realView=enable(XR_FB_PASSTHROUGH_EXTENSION_NAME);
    XrInstanceCreateInfoAndroidKHR android{XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR};
    android.applicationVM=vm;android.applicationActivity=activity;
    XrInstanceCreateInfo create{XR_TYPE_INSTANCE_CREATE_INFO};
    create.next=&android;create.enabledExtensionNames=enabled;create.enabledExtensionCount=total;
    strcpy(create.applicationInfo.applicationName,"Yuanmingyuan 1786");
    strcpy(create.applicationInfo.engineName,"RuHua");
    create.applicationInfo.applicationVersion=3;create.applicationInfo.engineVersion=3;
    create.applicationInfo.apiVersion=XR_MAKE_VERSION(1,0,34);
    auto rc=xrCreateInstance(&create,&xr);
    if(XR_FAILED(rc)&&realView){
       realView=false;create.enabledExtensionCount=withoutRoom;
       rc=xrCreateInstance(&create,&xr);
    }
    if(XR_FAILED(rc)&&withoutRoom>withHands){
       create.enabledExtensionCount=withHands;sharpen=focusedPixels=false;
       rc=xrCreateInstance(&create,&xr);
    }
    if(XR_FAILED(rc)&&aim){
       create.enabledExtensionCount=baseExtensions+1;aim=false;
       rc=xrCreateInstance(&create,&xr);
    }
    if(XR_FAILED(rc)&&hands){
       create.enabledExtensionCount=baseExtensions;hands=false;
       rc=xrCreateInstance(&create,&xr);
    }
    if(!checked(rc,"建立 OpenXR"))return 2;
    if(adaptive)res.adjust=proc<PFN_xrUpdateAdaptiveResolutionPICO>(xr,"xrUpdateAdaptiveResolutionPICO");
    XrSystemGetInfo system{XR_TYPE_SYSTEM_GET_INFO};system.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    if(!checked(xrGetSystem(xr,&system,&sys),"识别头显"))return 2;
    auto need=proc<PFN_xrGetOpenGLESGraphicsRequirementsKHR>(xr,"xrGetOpenGLESGraphicsRequirementsKHR");
    XrGraphicsRequirementsOpenGLESKHR limits{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR};
    if(!need||XR_FAILED(need(xr,sys,&limits))||!gl.begin())return 3;
    GLint major=0,minor=0;glGetIntegerv(GL_MAJOR_VERSION,&major);glGetIntegerv(GL_MINOR_VERSION,&minor);
    if(XR_MAKE_VERSION(major,minor,0)<limits.minApiVersionSupported)return 3;
    if(!pads.create(xr,bd,ultra))return 4;
    if(realView)surroundings.bind(xr,sys);
    if(hands)pads.tracking.bind(xr,sys,pads.set,pads.sides,aim);
    XrGraphicsBindingOpenGLESAndroidKHR gpu{XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR};
    gpu.display=gl.display;gpu.context=gl.context;gpu.config=gl.config;
    XrSessionCreateInfo c{XR_TYPE_SESSION_CREATE_INFO};c.next=&gpu;c.systemId=sys;
    if(!checked(xrCreateSession(xr,&c,&session),"创建头显会话"))return 3;
    XrReferenceSpaceCreateInfo a{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    a.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;a.poseInReferenceSpace=zeroPose;
    if(!checked(xrCreateReferenceSpace(session,&a,&room),"建立空间"))return 3;
    if(!pads.attach(session))return 4;
    XrViewConfigurationView config[2]={{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}};
    if(XR_FAILED(xrEnumerateViewConfigurationViews(xr,sys,Stereo,2,&n,config))||n!=2)return 3;
    int64_t formats[128];
    if(XR_FAILED(xrEnumerateSwapchainFormats(session,128,&n,formats)))return 3;
    int64_t format=0;
    for(U32 i=0;i<n;i++)if(formats[i]==GL_RGBA8)format=GL_RGBA8;
    if(!format)for(U32 i=0;i<n;i++)if(formats[i]==GL_SRGB8_ALPHA8)format=GL_SRGB8_ALPHA8;
    if(!format)return 3;
    if(format==GL_SRGB8_ALPHA8&&strstr((const char*)glGetString(GL_EXTENSIONS),"GL_EXT_sRGB_write_control"))
       glDisable(GL_FRAMEBUFFER_SRGB_EXT);
    auto stereo=[&](const OpticalProfile* filter){
       for(int i=0;i<2;i++)if(!eye[i].init(session,config[i],format,filter))return false;
       return true;
    };
    if(focusedPixels)focusedPixels=optics.make(xr,session);
    if(focusedPixels&&!stereo(&optics)){
       // Never leave two different image pipelines in the user's eyes.
       for(auto& e:eye)e.drop();
       optics.drop();focusedPixels=false;
    }
    if(!focusedPixels&&!stereo(nullptr))return 3;
    logMessage("画面中心优先 %d · 合成锐化 %d",int(focusedPixels),int(sharpen));
    return 0;
 }
 void requestStop(){
    if(leaving)return;
    leaving=true;deadline=seconds()+2.25;
    if(!running||XR_FAILED(xrRequestExitSession(session)))finished=true;
 }
 bool poll(){
    if(leaving&&seconds()>deadline)finished=true;
    for(int i=0;i<128&&!finished;i++){
       XrEventDataBuffer e{XR_TYPE_EVENT_DATA_BUFFER};
       auto r=xrPollEvent(xr,&e);if(r==XR_EVENT_UNAVAILABLE)break;
       if(XR_FAILED(r))return false;
       if(e.type==XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING){finished=true;break;}
       if(e.type==XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING){
          auto& ev=(const XrEventDataReferenceSpaceChangePending&)e;
          if(ev.referenceSpaceType==XR_REFERENCE_SPACE_TYPE_LOCAL)changed=ev.changeTime;
       }
       if(e.type==XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED)buttons.arm();
       if(e.type==XR_TYPE_EVENT_DATA_PASSTHROUGH_STATE_CHANGED_FB){
          const auto& change=(const XrEventDataPassthroughStateChangedFB&)e;
          if(change.flags&(XR_PASSTHROUGH_STATE_CHANGED_REINIT_REQUIRED_BIT_FB|
             XR_PASSTHROUGH_STATE_CHANGED_NON_RECOVERABLE_ERROR_BIT_FB|
             XR_PASSTHROUGH_STATE_CHANGED_RECOVERABLE_ERROR_BIT_FB))surroundings.unavailable();
       }
       if(e.type!=XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)continue;
       state=((const XrEventDataSessionStateChanged&)e).state;
       if(sample.on)logMessage("XR state=%d",int(state));
       if(state!=XR_SESSION_STATE_FOCUSED){surroundings.stop();interrupted=true;previous=0;buttons.arm();}
       if(state==XR_SESSION_STATE_READY&&!running&&!leaving){
          XrSessionBeginInfo b{XR_TYPE_SESSION_BEGIN_INFO};b.primaryViewConfigurationType=Stereo;
          if(!checked(xrBeginSession(session,&b),"开始沉浸"))return false;
          running=true;
       }else if(state==XR_SESSION_STATE_STOPPING&&running){
          if(XR_FAILED(xrEndSession(session)))return false;
          running=false;if(leaving)finished=true;
       }else if(state==XR_SESSION_STATE_EXITING||state==XR_SESSION_STATE_LOSS_PENDING)finished=true;
    }
    return true;
 }
 template<class Game>void silence(Game& game){
    surroundings.stop();if(wasActive){sample.end();game.focus(false);}
    wasActive=false;interrupted=true;previous=0;buttons.arm();pads.tracking.pause();meter.reset();
 }
 template<class Game>bool frame(Game& game,bool active,bool back){
    if(!active||state!=XR_SESSION_STATE_FOCUSED||leaving)silence(game);
    if(!running||finished){usleep(9000);return true;}
    XrFrameState when{XR_TYPE_FRAME_STATE};
    XrFrameWaitInfo wait{XR_TYPE_FRAME_WAIT_INFO};XrFrameBeginInfo begin{XR_TYPE_FRAME_BEGIN_INFO};
    if(!checked(xrWaitFrame(session,&wait,&when),"等待显示")||!checked(xrBeginFrame(session,&begin),"开始绘制"))return false;
    XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};
    end.displayTime=when.predictedDisplayTime;end.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    XrCompositionLayerProjection proj{XR_TYPE_COMPOSITION_LAYER_PROJECTION};proj.space=room;
    XrCompositionLayerSettingsFB detail{XR_TYPE_COMPOSITION_LAYER_SETTINGS_FB};
    if(sharpen){detail.layerFlags=XR_COMPOSITION_LAYER_SETTINGS_NORMAL_SHARPENING_BIT_FB;proj.next=&detail;}
    XrCompositionLayerProjectionView views[2]{};
    const XrCompositionLayerBaseHeader* layer=(const XrCompositionLayerBaseHeader*)&proj;
    XrCompositionLayerPassthroughFB roomLayer{XR_TYPE_COMPOSITION_LAYER_PASSTHROUGH_FB};
    const XrCompositionLayerBaseHeader* paired[]={(const XrCompositionLayerBaseHeader*)&roomLayer,layer};
    bool ok=true,done=false;
    if(!leaving&&when.shouldRender){
       XrViewLocateInfo info{XR_TYPE_VIEW_LOCATE_INFO};info.viewConfigurationType=Stereo;
       info.space=room;info.displayTime=when.predictedDisplayTime;
       XrViewState tracking{XR_TYPE_VIEW_STATE};U32 n=0;
       XrView eyes[2]={{XR_TYPE_VIEW},{XR_TYPE_VIEW}};
       auto rc=xrLocateViews(session,&info,&tracking,2,&n,eyes);
       constexpr auto valid=XR_VIEW_STATE_ORIENTATION_VALID_BIT|XR_VIEW_STATE_POSITION_VALID_BIT;
       if(XR_FAILED(rc))ok=false;
       else if(n==2&&(tracking.viewStateFlags&valid)==valid){
          auto time=when.predictedDisplayTime;Input input;Response output;
          for(int i=0;i<2;i++)input.eyes[i]=field(eyes[i]);
          input.combine();input.focused=state==XR_SESSION_STATE_FOCUSED&&active;
          if(changed&&time>=changed){changed=0;interrupted=true;}
          input.reset=interrupted;input.back=back&&input.focused;
          if(input.focused){
             if(!wasActive){game.focus(true);wasActive=true;}
             if(interrupted){sample.end();res.restart();previous=0;meter.reset();}
             input.rate=meter.rate;input.eyeWidth=meter.w;input.eyeHeight=meter.h;
             XrDuration step=previous?time-previous:when.predictedDisplayPeriod;
             input.dt=limit((float)(step*1.e-9),0.f,.066f);
             previous=time;interrupted=false;
             input.controllerLesson=game.controllerLesson();
             pads.sample(room,time,input);
             res.autoScale=game.automatic();res.speed=game.v.book.quality==1;
             res.sample(session,step,when.predictedDisplayPeriod,eye[0].w,eye[0].h);
          }
          input.canSeeRoom=surroundings.available&&input.focused;
          if(surroundings.layer&&time>=surroundings.deadline)input.canSeeRoom=false;
          buttons.apply(input);
          if(sample.on&&input.focused)sample.start(input);
          ok=game.prepare(input,output,res.level);
          if(sample.on&&input.focused)sample.mark(output);
          if(input.focused)pads.respond(output);
          done=output.quit;
          bool peek=ok&&input.focused&&input.canSeeRoom&&game.pad.peek>0;
          if(peek&&!surroundings.begin(session,time)){
             game.roomUnavailable();peek=false;
          }
          if(peek){
             proj.next=nullptr;proj.layerFlags=XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
             roomLayer.space=XR_NULL_HANDLE;roomLayer.layerHandle=surroundings.layer;
             game.pad.peek=lo(game.pad.peek,float((surroundings.deadline-time)*1.e-9));
             game.roomCaption();
          }else surroundings.stop();
          bool layered=ok&&!peek&&game.layers(eye[0].w,eye[0].h,res.level,res.pressure);
          float scale=game.v.glass.on||game.camera.phase?1.f:res.actual(layered);
          for(int i=0;i<2&&ok;i++){
             if(layered)game.background(i);
             ok=eye[i].show(views[i],eyes[i],scale,[&](int w){
                if(peek)game.drawRoom(i);else game.draw(i,w,layered);
             });
          }
          if(ok){proj.viewCount=2;proj.views=views;end.layerCount=peek?2:1;end.layers=peek?paired:&layer;}
       }else silence(game);
    }else silence(game);
    auto rc=xrEndFrame(session,&end);
    if(end.layerCount==2&&XR_FAILED(rc)){
       surroundings.unavailable();game.roomUnavailable();buttons.arm();
       if(rc==XR_ERROR_LAYER_INVALID||rc==XR_ERROR_LAYER_LIMIT_EXCEEDED||rc==XR_ERROR_VALIDATION_FAILURE||
          rc==XR_ERROR_FEATURE_UNSUPPORTED||rc==XR_ERROR_RUNTIME_FAILURE||rc==XR_ERROR_NOT_PERMITTED_PASSTHROUGH_FB||
          rc==XR_ERROR_UNEXPECTED_STATE_PASSTHROUGH_FB||rc==XR_ERROR_UNKNOWN_PASSTHROUGH_FB){
          logMessage("透视不可用，继续显示手柄键位");return ok;
       }
    }
    if(sharpen&&end.layerCount==1&&(rc==XR_ERROR_LAYER_INVALID||rc==XR_ERROR_VALIDATION_FAILURE)){
       sharpen=false;logMessage("合成器拒绝锐化，下一帧使用标准双眼画面");return ok;
    }
    if(rc==XR_SUCCESS&&end.layerCount&&wasActive){
       double t=seconds();auto size=views[0].subImage.imageRect.extent;meter.sent(t,size);
       if(sample.on)sample.sent(game,t,when.predictedDisplayPeriod*1.e-6,size.width,res.level);
    }
    if(done)requestStop();
    return checked(rc,"提交双眼")&&ok;
 }
 void close(){
    surroundings.stop();sample.end();for(auto& item:eye)item.drop();optics.drop();
    pads.drop();if(room)xrDestroySpace(room);
    if(session)xrDestroySession(session);
    if(xr)xrDestroyInstance(xr);
    gl.drop();
 }
};
} // namespace ru
