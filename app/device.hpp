#pragma once
#include "media.hpp"
namespace ru {
struct Hooks{
 jmethodID begin{},command{},frame{},stop{},request{},load{},photo{},state{},read{},save{},record{},submit{},complete{},writing{},latest{};
 jfloatArray transform=nullptr;
 bool error(){
    if(!env->ExceptionCheck())return false;
    env->ExceptionClear();logMessage("未能完成本地媒体操作");return true;
 }
} J;
inline bool Device::connect(){
 auto link=[](const char* name,const char* signature){return env->GetMethodID(cls,name,signature);};
 J.begin=link("beginFilm","(II)Z");J.command=link("filmKeys","(ZIF)V");
 J.frame=link("advanceFilm","([FZ)I");J.stop=link("stopFilm","()V");
 J.request=link("request","(Ljava/lang/String;I)Z");J.load=link("transfer","()I");
 J.photo=link("savePhoto","(Ljava/nio/ByteBuffer;II)Z");J.state=link("photoState","()I");
 J.read=link("loadBook","()Ljava/lang/String;");J.save=link("remember","(Ljava/lang/String;)V");
 J.record=link("recordStart","(Z)Z");J.complete=link("recordStop","()V");
 J.submit=link("recordFrame","(Ljava/nio/ByteBuffer;Ljava/nio/ByteBuffer;I)I");
 J.writing=link("recordState","()I");J.latest=link("recordLast","()I");
 J.transform=env->NewFloatArray(16);
 return !J.error()&&J.transform&&J.begin&&J.frame&&J.stop&&J.command&&J.photo&&J.request&&J.load&&J.read&&J.save&&J.record&&J.complete&&J.submit&&J.writing&&J.latest&&J.state;
}
inline bool Device::request(const char* name,int maxEdge){
 jstring key=env->NewStringUTF(name);if(J.error()||!key)return false;
 auto ok=env->CallBooleanMethod(app,J.request,key,maxEdge);env->DeleteLocalRef(key);return !J.error()&&ok;
}
inline int Device::transfer(){
 auto sizes=env->CallIntMethod(app,J.load);return J.error()?-1:sizes;
}
inline bool Device::beginFilm(GLuint tex,int start){
 auto ok=env->CallBooleanMethod(app,J.begin,int(tex),start);return !J.error()&&ok;
}
inline int Device::movieTime(float* transform,bool time){
 auto mask=env->CallIntMethod(app,J.frame,J.transform,jboolean(time));if(J.error())return -1;
 if(mask&(1<<20))env->GetFloatArrayRegion(J.transform,0,16,transform);
 return J.error()?-1:mask;
}
inline void Device::playback(bool play,int ms,float gain){
 env->CallVoidMethod(app,J.command,jboolean(play),ms,gain);J.error();
}
inline void Device::endFilm(){env->CallVoidMethod(app,J.stop);J.error();}
inline bool Device::photo(U8* p,int w,int h){
 auto rgba=env->NewDirectByteBuffer(p,w*h*4);if(J.error()||!rgba)return false;
 auto ok=env->CallBooleanMethod(app,J.photo,rgba,w,h);env->DeleteLocalRef(rgba);
 return !J.error()&&ok;
}
inline int Device::photoState(){auto code=env->CallIntMethod(app,J.state);return J.error()?-1:code;}
inline bool Device::recordStart(bool sound){
 auto ok=env->CallBooleanMethod(app,J.record,jboolean(sound));return !J.error()&&ok;
}
inline int Device::recordFrame(U8* frame,int bytes,I16* pcm,int samples,int frameIndex){
 auto image=env->NewDirectByteBuffer(frame,bytes);if(J.error()||!image)return -1;
 auto audio=env->NewDirectByteBuffer(pcm,samples*4);
 if(J.error()||!audio){env->DeleteLocalRef(image);return -1;}
 auto ok=env->CallIntMethod(app,J.submit,image,audio,frameIndex);
 env->DeleteLocalRef(image);env->DeleteLocalRef(audio);return J.error()?-1:ok;
}
inline void Device::recordStop(){if(J.complete){env->CallVoidMethod(app,J.complete);J.error();}}
inline int Device::recordState(){auto code=env->CallIntMethod(app,J.writing);return J.error()?-1:code;}
inline int Device::recordLast(){auto code=env->CallIntMethod(app,J.latest);return J.error()?0:code;}
inline void Device::saveBook(Passport& book){
 if(!J.save)return;
 char text[Journal::capacity];book.store(text);
 auto value=env->NewStringUTF(text);if(J.error()||!value)return;
 env->CallVoidMethod(app,J.save,value);env->DeleteLocalRef(value);book.dirty=J.error();
}
inline void Device::readBook(Passport& book){
 auto value=(jstring)env->CallObjectMethod(app,J.read);
 if(J.error()||!value)return;
 const char* data=env->GetStringUTFChars(value,nullptr);
 if(!J.error()&&data){book.restore(data);env->ReleaseStringUTFChars(value,data);}
 env->DeleteLocalRef(value);
}
inline void Device::disconnect(){
 if(J.transform)env->DeleteLocalRef(J.transform);
 J={};
}
} // namespace ru
