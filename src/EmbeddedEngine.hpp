#pragma once
#include <jni.h>
#include <android/log.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

// Trusted archive is linked into this mod, never fetched or loaded from the network.
extern "C" {
extern const unsigned char lm_embedded_start[];
extern const unsigned char lm_embedded_end[];
}
namespace lm_embedded {
inline std::mutex activeLock;
inline jclass activeClass=nullptr;
inline void cancelActive(JNIEnv* env){
    std::lock_guard lock(activeLock);if(!activeClass)return;
    auto fn=env->GetStaticMethodID(activeClass,"cancel","()V");
    if(!env->ExceptionCheck()&&fn)env->CallStaticVoidMethod(activeClass,fn);
    if(env->ExceptionCheck())env->ExceptionClear();
}
class Engine {
    JNIEnv* env_;
    const std::atomic<bool>& enabled_;
    jclass klass_=nullptr;
    std::string archive_;
    std::chrono::steady_clock::time_point retry_{};
    bool clear(const char* step){
        if(!env_->ExceptionCheck())return false;
        env_->ExceptionClear();__android_log_print(ANDROID_LOG_WARN,"LeviMusicEmbedded","JNI failure: %s",step);return true;
    }
    std::string privateCache(){
        auto sys=env_->FindClass("java/lang/System");
        if(clear("System")||!sys)return {};
        auto get=env_->GetStaticMethodID(sys,"getProperty","(Ljava/lang/String;)Ljava/lang/String;");
        if(clear("getProperty")||!get)return {};
        auto key=env_->NewStringUTF("java.io.tmpdir");
        auto dir=static_cast<jstring>(env_->CallStaticObjectMethod(sys,get,key));
        if(clear("tmpdir")||!dir)return {};
        const char* p=env_->GetStringUTFChars(dir,nullptr);
        if(!p||clear("cache path"))return {};
        std::string out(p);env_->ReleaseStringUTFChars(dir,p);
        // Require Android app-private storage; never execute a shared-storage archive.
        if(out.rfind("/data/user/",0)!=0&&out.rfind("/data/data/",0)!=0&&out.rfind("/data/user_de/",0)!=0)return {};
        struct stat st{};if(stat(out.c_str(),&st)||!S_ISDIR(st.st_mode)||st.st_uid!=getuid()||(st.st_mode&0002))return {};
        return out;
    }
    bool writeArchive(const std::string& dir){
        const size_t size=static_cast<size_t>(reinterpret_cast<uintptr_t>(lm_embedded_end)-reinterpret_cast<uintptr_t>(lm_embedded_start));
        if(size<100000||size>64000000)return false;
        std::string name=dir+"/levimusic-engine-XXXXXX.jar";
        std::vector<char> path(name.begin(),name.end());path.push_back(0);
        int fd=mkstemps(path.data(),4);if(fd<0)return false;
        // Android 14+ dynamic-code-loading requires a read-only file before loading.
        // Open descriptor remains writable after chmod; no path supplied by the user.
        bool ok=fchmod(fd,0400)==0;
        size_t at=0;
        while(ok&&at<size){ssize_t n=write(fd,lm_embedded_start+at,size-at);
            if(n<0&&errno==EINTR)continue;if(n<=0){ok=false;break;}at+=static_cast<size_t>(n);}
        if(close(fd))ok=false;
        if(!ok){unlink(path.data());return false;}
        archive_=path.data();return true;
    }
    bool init(){
        if(!enabled_.load())return false;
        if(klass_)return true;
        if(std::chrono::steady_clock::now()<retry_)return false;
        retry_=std::chrono::steady_clock::now()+std::chrono::seconds(30);
        if(env_->PushLocalFrame(32)<0){clear("local frame");return false;}
        bool ok=false;
        do {
            auto cache=privateCache();if(cache.empty()||!writeArchive(cache))break;
            auto cl=env_->FindClass("java/lang/ClassLoader");
            if(clear("ClassLoader")||!cl)break;
            auto getParent=env_->GetStaticMethodID(cl,"getSystemClassLoader","()Ljava/lang/ClassLoader;");
            auto load=env_->GetMethodID(cl,"loadClass","(Ljava/lang/String;)Ljava/lang/Class;");
            if(clear("ClassLoader methods")||!getParent||!load)break;
            auto parent=env_->CallStaticObjectMethod(cl,getParent);
            if(clear("parent"))break;
            auto dex=env_->FindClass("dalvik/system/DexClassLoader");
            if(clear("DexClassLoader")||!dex)break;
            auto ctor=env_->GetMethodID(dex,"<init>","(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/ClassLoader;)V");
            if(clear("DexClassLoader ctor")||!ctor)break;
            auto path=env_->NewStringUTF(archive_.c_str());auto opt=env_->NewStringUTF(cache.c_str());
            auto loader=env_->NewObject(dex,ctor,path,opt,nullptr,parent);
            if(clear("load local archive")||!loader)break;
            auto name=env_->NewStringUTF("com.reaaurelis.levimusic.embedded.LocalEngine");
            auto c=static_cast<jclass>(env_->CallObjectMethod(loader,load,name));
            if(clear("LocalEngine class")||!c)break;
            auto fn=env_->GetStaticMethodID(c,"initialize","()Z");
            if(clear("initialize method")||!fn)break;
            auto started=env_->CallStaticBooleanMethod(c,fn);
            if(clear("initialize")||!started)break;
            klass_=static_cast<jclass>(env_->NewGlobalRef(c));ok=klass_!=nullptr;
            if(ok){std::lock_guard lock(activeLock);activeClass=klass_;}
            if(ok&&!enabled_.load())cancelActive(env_);
        }while(false);
        clear("setup");env_->PopLocalFrame(nullptr);
        if(!ok&&!archive_.empty()){unlink(archive_.c_str());archive_.clear();}
        __android_log_print(ok?ANDROID_LOG_INFO:ANDROID_LOG_WARN,"LeviMusicEmbedded","Local engine %s",ok?"ready":"unavailable; fallback permitted");
        return ok;
    }
public:
    explicit Engine(JNIEnv* env,const std::atomic<bool>& enabled):env_(env),enabled_(enabled){}
    Engine(const Engine&)=delete;Engine& operator=(const Engine&)=delete;
    ~Engine(){reset();}
    void reset(){
        if(klass_){
            auto fn=env_->GetStaticMethodID(klass_,"close","()V");
            if(!clear("close method")&&fn){env_->CallStaticVoidMethod(klass_,fn);clear("close");}
            {std::lock_guard lock(activeLock);if(activeClass==klass_)activeClass=nullptr;env_->DeleteGlobalRef(klass_);klass_=nullptr;}
        }
        if(!archive_.empty()){unlink(archive_.c_str());archive_.clear();}
        retry_={};
    }
    bool warm(){return init();}
    void setContext(jobject context){
        if(!context||!init())return;
        auto fn=env_->GetStaticMethodID(klass_,"setContext","(Landroid/content/Context;)V");
        if(!clear("setContext method")&&fn){env_->CallStaticVoidMethod(klass_,fn,context);clear("setContext");}
    }
    std::string call(const char* method,const std::string& input){
        if(!init()||!enabled_.load()||input.size()>2048)return {};
        if(env_->PushLocalFrame(16)<0){clear("call frame");return {};}
        std::string out;
        do {
            auto fn=env_->GetStaticMethodID(klass_,method,"(Ljava/lang/String;)Ljava/lang/String;");
            if(clear("operation")||!fn)break;
            // Standard UTF-8 bytes: NewStringUTF would corrupt supplementary Unicode.
            auto bytes=env_->NewByteArray(static_cast<jsize>(input.size()));
            if(!bytes||clear("input bytes"))break;
            if(!input.empty())env_->SetByteArrayRegion(bytes,0,static_cast<jsize>(input.size()),reinterpret_cast<const jbyte*>(input.data()));
            if(clear("copy input"))break;
            auto str=env_->FindClass("java/lang/String");if(clear("String")||!str)break;
            auto ctor=env_->GetMethodID(str,"<init>","([BLjava/lang/String;)V");
            auto utf=env_->NewStringUTF("UTF-8");
            if(clear("String ctor")||!ctor||!utf)break;
            auto arg=env_->NewObject(str,ctor,bytes,utf);if(clear("argument")||!arg)break;
            auto result=static_cast<jstring>(env_->CallStaticObjectMethod(klass_,fn,arg));
            if(clear(method)||!result)break;
            auto get=env_->GetMethodID(str,"getBytes","(Ljava/lang/String;)[B");
            if(clear("getBytes")||!get)break;
            auto data=static_cast<jbyteArray>(env_->CallObjectMethod(result,get,utf));
            if(clear("result bytes")||!data)break;
            jsize n=env_->GetArrayLength(data);
            if(n>0&&n<=1000000){out.resize(n);env_->GetByteArrayRegion(data,0,n,reinterpret_cast<jbyte*>(out.data()));if(clear("result copy"))out.clear();}
        }while(false);
        clear("call");env_->PopLocalFrame(nullptr);return out;
    }
};
}
