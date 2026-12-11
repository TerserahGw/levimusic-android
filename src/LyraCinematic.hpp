#pragma once
#include <string_view>
#include <string>
#include <cstdint>
namespace lyra_camera {
struct View{float x=0,y=0,z=0,fx=0,fy=0,fz=0,ux=0,uy=1,uz=0;int shot=-1;bool valid=false;};
#if defined(__ANDROID__)
void configureIdentity(bool);
void configureLog(std::string);
bool available();
bool compatible();
const char* status();
void configureOwner(std::string);
bool set(std::string_view,int);
int get(std::string_view);
void runtimeStart();
void shutdown();
bool unload();
void prepare();
void observe(void*,float,float,float,float,float,uintptr_t);
void beforeRender(void*);
View view();
void setPlayback(bool,bool);
void activity();
bool hideHud();
#else
inline void configureIdentity(bool){}
inline void configureLog(std::string){}
inline bool available(){return false;}
inline bool compatible(){return false;}
inline const char* status(){return "Unsupported build";}
inline void configureOwner(std::string){}
inline bool set(std::string_view,int){return false;}
inline int get(std::string_view){return 0;}
inline void runtimeStart(){}
inline void shutdown(){}
inline bool unload(){return true;}
inline void prepare(){}
inline void observe(void*,float,float,float,float,float,uintptr_t){}
inline void beforeRender(void*){}
inline View view(){return {};}
inline void setPlayback(bool,bool){}
inline void activity(){}
inline bool hideHud(){return false;}
#endif
}
