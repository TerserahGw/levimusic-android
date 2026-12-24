#pragma once
#include <string_view>
#include <string>
#include <cstdint>
#include <array>
#include "CinematicSmart.hpp"
namespace lyra_camera {
struct LetterCue {std::string line,reading,sung,line2,sung2;float width=0,readingWidth=0,sungWidth=0,width2=0,sungWidth2=0,alpha=1;bool timed=false;bool operator==(const LetterCue&)const=default;};
struct TrackCard {std::string key,title,artist,image;float titleWidth=1.f,artistWidth=1.f;std::array<uint32_t,3> palette{0xff253049u,0xff171b29u,0xff56647du};};
struct View{float x=0,y=0,z=0,fx=0,fy=0,fz=0,ux=0,uy=1,uz=0;int shot=-1;bool valid=false;lyra_cine_smart::Cue cue{};unsigned skyMask=0;float shotProgress=0.f;};
#if defined(__ANDROID__)
void configureIdentity(bool);
void configureLog(std::string);
bool available();
bool compatible();
const char* status();
void configureOwner(std::string);
bool set(std::string_view,int);
void requestManual();
bool studioRequest(bool);
void studioCancel();
void studioOrbit(bool);
void studioRotate(int);
void studioZoomLevel(int);
void studioAspect(float);
int studioStatus();
bool cameraNeeded();
void setVisualBudget(int,int);
int get(std::string_view);
void runtimeStart();
void shutdown();
bool unload();
void prepare();
void observe(void*,float,float,float,float,float,uintptr_t);
void beforeRender(void*);
View view();
void setPlayback(bool,bool);
void expectTrackChange();
void beginTrackChange(TrackCard);
void finishTrackChange();
void cancelTrackChange();
void notifySeek();
void updateTrackCard(TrackCard);
bool trackTransitionVisible();
void setCue(const lyra_cine_smart::Cue&,LetterCue);
void targetLyrics(float,float,float,float);
void publishLyricVisibility(float);
void publishCosmos(unsigned,float,float,float);
bool letterboxLyrics();
void letterboxDiagnostics(int& currentPctX100,int& targetPctX100);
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
inline void requestManual(){}
inline bool studioRequest(bool){return false;}
inline void studioCancel(){}
inline void studioOrbit(bool){}
inline void studioRotate(int){}
inline void studioZoomLevel(int){}
inline void studioAspect(float){}
inline int studioStatus(){return 0;}
inline bool cameraNeeded(){return false;}
inline void setVisualBudget(int,int){}
inline int get(std::string_view){return 0;}
inline void runtimeStart(){}
inline void shutdown(){}
inline bool unload(){return true;}
inline void prepare(){}
inline void observe(void*,float,float,float,float,float,uintptr_t){}
inline void beforeRender(void*){}
inline View view(){return {};}
inline void setPlayback(bool,bool){}
inline void expectTrackChange(){}
inline void beginTrackChange(TrackCard){}
inline void finishTrackChange(){}
inline void cancelTrackChange(){}
inline void notifySeek(){}
inline void updateTrackCard(TrackCard){}
inline bool trackTransitionVisible(){return false;}
inline void setCue(const lyra_cine_smart::Cue&,LetterCue){}
inline void targetLyrics(float,float,float,float){}
inline void publishLyricVisibility(float){}
inline void publishCosmos(unsigned,float,float,float){}
inline bool letterboxLyrics(){return false;}
inline void letterboxDiagnostics(int& currentPctX100,int& targetPctX100){currentPctX100=0;targetPctX100=0;}
inline void activity(){}
inline bool hideHud(){return false;}
#endif
}
