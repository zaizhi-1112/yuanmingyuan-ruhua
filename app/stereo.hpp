#pragma once
#include "hands.hpp"
#include "gpu.hpp"
namespace ru {
constexpr auto Stereo=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
struct Resolution{
 int level=0,n=0,bad=0,blocked=0,pressure=0,over=0;
 float reserve=0,clearPeriod=0;
 float value=1,stable=0,probing=0,backoff=0;
 PFN_xrUpdateAdaptiveResolutionPICO adjust=nullptr;
 bool autoScale=true,speed=false;
 void restart(){n=bad=over=pressure=0;reserve=clearPeriod=stable=probing=0;blocked=30;}
 float actual(bool reading)const{return reading||!autoScale?1.f:hi(.774f,value-reserve);}
 void lower(){
    if(level==3){
       over=lo(over+1,10);clearPeriod=0;
       if(over>=4)pressure=hi(pressure,1);
       if(over>=9)pressure=2;
    }
    if(probing>0)backoff=32;
    probing=stable=0;level=lo(3,level+1);
    n=bad=0;blocked=9;
 }
 void sample(XrSession s,XrDuration delta,XrDuration display,int width,int height){
    if(!autoScale){value=1;level=pressure=over=0;reserve=clearPeriod=0;n=bad=0;stable=probing=backoff=0;return;}
    if(blocked){blocked--;return;}
    if(delta<=0||display<=0||delta>display*10){n=bad=0;stable=0;return;}
    const float dt=float(display*1.e-9);
    probing=hi(0.f,probing-dt);backoff=hi(0.f,backoff-dt);
    if(delta*2>display*3)bad++;
    n++;
    // A real miss cluster needs a fast response. Require a long clean stretch
    // before increasing detail; never oscillate back up every four seconds.
    if(n>=31&&bad>=9)lower();
    else if(n*dt>=1.f){
       if(bad>=5)lower();
       else{
          if(bad<=1)clearPeriod+=n*dt;else clearPeriod=0;
          if(clearPeriod>=6.f){
             if(pressure>0){pressure--;backoff=hi(backoff,3.f);stable=0;}
             over=pressure?4:0;clearPeriod=0;
          }
          if(bad<=1&&backoff<=0&&!pressure)stable+=n*dt;else stable=0;
          if(level&&stable>=11.8f){level--;stable=0;probing=4;}
          n=bad=0;
       }
    }
    // Only after repeated missed windows at the previous floor. The
    // binoculars, stills and explicit detail setting keep the full view.
    float targetMargin=pressure==2?.098f:pressure==1?.046f:0;
    reserve=limit(targetMargin,reserve-.0013f,reserve+.0025f);
    constexpr float crisp[]={1,.973f,.94f,.90f},fast[]={.963f,.923f,.88f,.842f};
    float goal=(speed?fast:crisp)[level];
    if(adjust){
       XrExtent2Di current{int(width*value),int(height*value)},target{};
       auto rc=adjust(s,XR_ADAPTIVE_RESOLUTION_SETTING_HIGH_QUALITY_PICO,current,&target);
       if(XR_FAILED(rc))adjust=nullptr;
       else if(target.width>0&&target.height>0){
          const float recommendation=lo(float(target.width)/width,float(target.height)/height);
          goal=lo(goal,limit(recommendation,speed?fast[3]:crisp[3],1.f));
       }
    }
    if(fabsf(goal-value)>.005f||goal==1)value=limit(goal,value-.009f,value+.0018f);
 }
};
struct OpticalProfile{
 PFN_xrUpdateSwapchainFB update=nullptr;
 PFN_xrDestroyFoveationProfileFB destroy=nullptr;
 XrFoveationProfileFB profile{};
 bool make(XrInstance x,XrSession s){
    auto create=proc<PFN_xrCreateFoveationProfileFB>(x,"xrCreateFoveationProfileFB");
    destroy=proc<PFN_xrDestroyFoveationProfileFB>(x,"xrDestroyFoveationProfileFB");
    update=proc<PFN_xrUpdateSwapchainFB>(x,"xrUpdateSwapchainFB");
    if(!create||!destroy||!update)return false;
    XrFoveationLevelProfileCreateInfoFB f{XR_TYPE_FOVEATION_LEVEL_PROFILE_CREATE_INFO_FB};
    f.level=XR_FOVEATION_LEVEL_LOW_FB;f.dynamic=XR_FOVEATION_DYNAMIC_DISABLED_FB;
    XrFoveationProfileCreateInfoFB p{XR_TYPE_FOVEATION_PROFILE_CREATE_INFO_FB};p.next=&f;
    return XR_SUCCEEDED(create(s,&p,&profile))&&profile;
 }
 bool apply(XrSwapchain c)const{
    XrSwapchainStateFoveationFB state{XR_TYPE_SWAPCHAIN_STATE_FOVEATION_FB};
    state.profile=profile;
    return XR_SUCCEEDED(update(c,(const XrSwapchainStateBaseHeaderFB*)&state));
 }
 void drop(){if(profile&&destroy)destroy(profile);profile=XR_NULL_HANDLE;}
};
struct GraphicsContext{
 EGLDisplay display=EGL_NO_DISPLAY;EGLConfig config{};
 EGLContext context=EGL_NO_CONTEXT;EGLSurface surface=EGL_NO_SURFACE;
 bool begin(){
    display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if(display==EGL_NO_DISPLAY||!eglInitialize(display,nullptr,nullptr)||!eglBindAPI(EGL_OPENGL_ES_API))return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_WINDOW_BIT|EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
       EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_DEPTH_SIZE,0,EGL_STENCIL_SIZE,0,EGL_SAMPLES,0,EGL_NONE};
    EGLint n;EGLConfig list[128]{};
    if(!eglChooseConfig(display,want,list,count(list),&n)||n<1)return false;
    config=list[0];
    for(int i=0;i<n;i++){
       EGLint depth=-1,samples=-1;
       eglGetConfigAttrib(display,list[i],EGL_DEPTH_SIZE,&depth);eglGetConfigAttrib(display,list[i],EGL_SAMPLES,&samples);
       if(depth==0&&samples==0){config=list[i];break;}
    }
    const EGLint p[]={EGL_WIDTH,8,EGL_HEIGHT,8,EGL_NONE},api[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    surface=eglCreatePbufferSurface(display,config,p);
    context=eglCreateContext(display,config,EGL_NO_CONTEXT,api);
    if(context==EGL_NO_CONTEXT||surface==EGL_NO_SURFACE||!eglMakeCurrent(display,surface,surface,context))return false;
    logMessage("绘制设备 %s · %s",glGetString(GL_RENDERER),glGetString(GL_VERSION));
    return true;
 }
 void drop(){
    if(display==EGL_NO_DISPLAY)return;
    eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
    if(surface!=EGL_NO_SURFACE)eglDestroySurface(display,surface);
    if(context!=EGL_NO_CONTEXT)eglDestroyContext(display,context);
    eglTerminate(display);eglReleaseThread();display=EGL_NO_DISPLAY;
 }
};
struct Swap{
 XrSwapchain chain{};int w=0,h=0;
 Array<XrSwapchainImageOpenGLESKHR> images;
 Array<GLuint> frame;
 GLuint depth=0;
 bool attach(bool ms){
    PFNGLRENDERBUFFERSTORAGEMULTISAMPLEEXTPROC z=nullptr;
    PFNGLFRAMEBUFFERTEXTURE2DMULTISAMPLEEXTPROC t=nullptr;
    if(ms){
       if(!strstr((const char*)glGetString(GL_EXTENSIONS),"GL_EXT_multisampled_render_to_texture"))return false;
       z=(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEEXTPROC)eglGetProcAddress("glRenderbufferStorageMultisampleEXT");
       t=(PFNGLFRAMEBUFFERTEXTURE2DMULTISAMPLEEXTPROC)eglGetProcAddress("glFramebufferTexture2DMultisampleEXT");
       if(!z||!t)return false;
    }
    if(!depth)glGenRenderbuffers(1,&depth);
    glBindRenderbuffer(GL_RENDERBUFFER,depth);
    if(ms)z(GL_RENDERBUFFER,2,GL_DEPTH_COMPONENT24,w,h);
    else glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
    bool valid=true;
    for(int i=0;i<images.n;i++){
       glBindFramebuffer(GL_FRAMEBUFFER,frame[i]);
       if(ms)t(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,images[i].image,0,2);
       else glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,images[i].image,0);
       glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
       valid&=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    }
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    if(glGetError()!=GL_NO_ERROR){while(glGetError()!=GL_NO_ERROR){}return false;}
    return valid;
 }
 bool init(XrSession s,XrViewConfigurationView c,int64_t format,const OpticalProfile* optics=nullptr){
    w=lo((int)c.recommendedImageRectWidth,2560);
    h=lo((int)c.recommendedImageRectHeight,2560);
    XrSwapchainCreateInfo info{XR_TYPE_SWAPCHAIN_CREATE_INFO};
    info.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT|XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
    info.format=format;info.sampleCount=info.faceCount=info.arraySize=info.mipCount=1;
    info.width=w;info.height=h;
    XrSwapchainCreateInfoFoveationFB f{XR_TYPE_SWAPCHAIN_CREATE_INFO_FOVEATION_FB};
    if(optics){f.flags=XR_SWAPCHAIN_CREATE_FOVEATION_SCALED_BIN_BIT_FB;info.next=&f;}
    if(!checked(xrCreateSwapchain(s,&info,&chain),"分配眼睛画面"))return false;
    if(optics&&!optics->apply(chain))return false;
    U32 n=0;
    if(XR_FAILED(xrEnumerateSwapchainImages(chain,0,&n,nullptr))||n>20||!n||!images.set(n))return false;
    for(auto& im:images)im={XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR};
    if(XR_FAILED(xrEnumerateSwapchainImages(chain,n,&n,(XrSwapchainImageBaseHeader*)images.p)))return false;
    if(!frame.set(n))return false;
    glGenFramebuffers(n,frame.p);
    bool ms=attach(true);
    logMessage("单眼 %d × %d · 抗锯齿 %d",w,h,ms?2:1);
    return ms||attach(false);
 }
 template<class Draw> bool show(XrCompositionLayerProjectionView& layer,const XrView& view,float scale,const Draw& render){
    XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wait.timeout=XR_INFINITE_DURATION;
    XrSwapchainImageReleaseInfo finish{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    U32 idx=0;
    if(XR_FAILED(xrAcquireSwapchainImage(chain,&acquire,&idx))||idx>=(U32)frame.n)return false;
    if(xrWaitSwapchainImage(chain,&wait)!=XR_SUCCESS)return false;
    XrExtent2Di extent{lo(w,((int)(scale*w)+7)&~7),lo(h,((int)(scale*h)+7)&~7)};
    XrOffset2Di offset{(w-extent.width)/2,(h-extent.height)/2};
    glBindFramebuffer(GL_FRAMEBUFFER,frame[idx]);glViewport(offset.x,offset.y,extent.width,extent.height);
    glDisable(GL_SCISSOR_TEST);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_TRUE);
    glClearColor(.076f,.124f,.178f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    render(extent.width);
    GLenum d=GL_DEPTH_ATTACHMENT;glInvalidateFramebuffer(GL_FRAMEBUFFER,1,&d);
    glBindFramebuffer(GL_FRAMEBUFFER,0);glFlush();
    if(XR_FAILED(xrReleaseSwapchainImage(chain,&finish)))return false;
    layer={XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW};
    layer.pose=view.pose;layer.fov=view.fov;layer.subImage={chain,{offset,extent},0};
    return true;
 }
 void drop(){
    if(frame.n)glDeleteFramebuffers(frame.n,frame.p);
    if(depth)glDeleteRenderbuffers(1,&depth);
    depth=0;frame.clear();images.clear();
    if(chain)xrDestroySwapchain(chain);
    chain=XR_NULL_HANDLE;
 }
};
} // namespace ru
