#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_OPENGL_ES
#include <jni.h>
#include <android/asset_manager_jni.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include "runtime.hpp"
namespace ru {
static AAssetManager* archive=nullptr;
static JavaVM* jvm=nullptr;
static JNIEnv* env=nullptr;
static jobject app=nullptr;
static jclass cls=nullptr;
static int foreground=0,closing=0,backEvent=0,occupied=0;
void logMessage(const char* fmt,...){
 va_list args;va_start(args,fmt);__android_log_vprint(ANDROID_LOG_INFO,"RuHua",fmt,args);va_end(args);
}
void Bytes::close(){
 if(token)AAsset_close((AAsset*)token);
 token=nullptr;data=nullptr;length=0;
}
Bytes asset(const char* path){
 if(!archive)return {};
 auto p=AAssetManager_open(archive,path,AASSET_MODE_BUFFER);
 if(!p){logMessage("找不到 %s",path);return {};}
 auto data=(const U8*)AAsset_getBuffer(p);
 if(!data){AAsset_close(p);logMessage("无法读取 %s",path);return {};}
 return {data,(size_t)AAsset_getLength64(p),p};
}
} // namespace ru
#include "device.hpp"
#include "game.hpp"
namespace ru {
static int gardenLoop(bool measure){
 Headset xr;xr.sample.on=measure;
 if(measure)logMessage("RUN start");
 int err=xr.init(jvm,app);
 if(!err){
    Game game;
    if(!game.setup())err=5;
    while(!err&&!xr.finished){
       if(__atomic_load_n(&closing,__ATOMIC_ACQUIRE))xr.requestStop();
       bool active=__atomic_load_n(&foreground,__ATOMIC_ACQUIRE)!=0;
       bool back=__atomic_exchange_n(&backEvent,0,__ATOMIC_ACQ_REL)!=0;
       if(!xr.poll()||!xr.frame(game,active,back))err=6;
    }
    game.focus(false);game.drop();
 }
 xr.close();
 return err;
}
}
using namespace ru;
extern "C" JNIEXPORT jint JNICALL Java_cn_ruhua_garden1786_pico_Garden_enter(JNIEnv* e,jobject activity,jobject sources,jboolean measure){
 if(__atomic_exchange_n(&occupied,1,__ATOMIC_ACQ_REL))return 8;
 env=e;env->GetJavaVM(&jvm);app=env->NewGlobalRef(activity);cls=env->GetObjectClass(activity);
 archive=AAssetManager_fromJava(env,sources);
 auto code=archive?gardenLoop(measure):5;
 if(measure)logMessage("RUN end=%d",code);
 env->DeleteGlobalRef(app);env->DeleteLocalRef(cls);
 app=nullptr;cls=nullptr;archive=nullptr;env=nullptr;
 __atomic_store_n(&occupied,0,__ATOMIC_RELEASE);
 return code;
}
extern "C" JNIEXPORT void JNICALL Java_cn_ruhua_garden1786_pico_Garden_signal(JNIEnv*,jclass,jint code){
 if(code==1)__atomic_store_n(&backEvent,1,__ATOMIC_RELEASE);
 if(code==2||code==3)__atomic_store_n(&foreground,code==2,__ATOMIC_RELEASE);
 if(code==4)__atomic_store_n(&closing,1,__ATOMIC_RELEASE);
 if(code==5&&!__atomic_load_n(&occupied,__ATOMIC_ACQUIRE)){
    __atomic_store_n(&closing,0,__ATOMIC_RELEASE);__atomic_store_n(&backEvent,0,__ATOMIC_RELEASE);
 }
}
#include "strides.hpp"
extern "C" JNIEXPORT jboolean JNICALL Java_cn_ruhua_garden1786_pico_Clip_plane(JNIEnv* e,jclass,jobject src,jint at,jobject dst,jint offset,jint pitch,jint step,jint w,jint h){
 auto n=e->GetDirectBufferCapacity(src),m=e->GetDirectBufferCapacity(dst);
 if(n<=0||m<=0)return false;
 return planeCopy((const U8*)e->GetDirectBufferAddress(src),size_t(n),at,
                  (U8*)e->GetDirectBufferAddress(dst),size_t(m),offset,pitch,step,w,h);
}
