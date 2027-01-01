#include "ImmersiveTransition.hpp"
#include "NewEnvironments.hpp"
#include "Profiles.hpp"
#include "StreamPolicy.hpp"
#include "ContextMix.hpp"
#include "Moments.hpp"
// Aurelis Lyra for LeviLauncher Android: Embedded-only music and lyrics.
#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>
#include <pl/Input.hpp>
#include "LucideIcons.hpp"
#include "WorldLyrics3D.hpp"
#include "CinematicTypography.hpp"
#include "HudLyricLayout.hpp"
#include "HudThemeGlow.hpp"
#include "DefaultSettings.hpp"
#include "SettingsReset.hpp"
#include "LyraMigration.hpp"
#include "LyraLibraryStorage.hpp"
#include "LyraRecommendations.hpp"
#include "LyraExtensionPriority.hpp"
#include "LyraLibraryView.hpp"
#include "LyraDeviceProfile.hpp"
#include "LyraVisualQuality.hpp"
#include "UltraVisuals.hpp"
#include "ModernAppearance.hpp"
#include "UniversalKeybind.hpp"
#include "LyraRuntimePressure.hpp"
#include "CosmeticRuntime.hpp"
#include "SnapshotSegments.hpp"
#include "ClassicI18n.hpp"
#include <dlfcn.h>
#include "OreUIProfile.hpp"
#include "OreUINativeProbe.hpp"
#include "OreUIPalette.hpp"
#include "WordTiming.hpp"
#include "OfflineAudio.hpp"
#include "LyricText.hpp"
#include "MusicPanelDex.hpp"
#include "WebActivity.hpp"
#include "EmbeddedEngine.hpp"
#include "DiscordPresence.hpp"
#include <cmath>
#include <jni.h>
#include <iterator>
#include <android/log.h>
#include <sys/system_properties.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <ctime>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <cerrno>
#include <cctype>
#include <utility>
#include <vector>
#include <fstream>
#include <filesystem>
#include <map>
#include <memory>
#include <iomanip>
#include <set>
#include <random>

namespace {
constexpr const char* TAG = "Aurelis Lyra";
constexpr const char* MODULE = "levimusic.player";
constexpr const char* API = "https://api.audius.co/v1";
constexpr const char* APP_NAME = "LeviMusicBedrock";

constexpr std::string_view LibrarySearchPrefix="@library-search:";
constexpr std::string_view LocalFolderPrefix="@folder:";
constexpr std::array<std::string_view,4> SmartMixNames{{"Smart / Daily Mix","Smart / Discover Mix","Smart / On Repeat","Smart / Forgotten Favorites"}};
bool smartMixName(const std::string& name){return std::find(SmartMixNames.begin(),SmartMixNames.end(),name)!=SmartMixNames.end();}
bool libraryReadOnly(const std::string& name){return smartMixName(name)||name.starts_with("Context / ")||name.starts_with("Local Storage")||name.starts_with(LibrarySearchPrefix)||name=="Recently Added"||name=="Most Played"||name=="Recently Played";}
int libraryGroup(const std::string& name,const std::set<std::string>& albums){
    if(albums.contains(name))return 5;
    if(name=="Offline"||name.starts_with("Local Storage"))return 3;
    if(smartMixName(name))return 2;
    if(name=="Favorites"||name=="Recently Added"||name=="Recently Played"||name=="Most Played")return 1;
    return 4;
}
constexpr std::array<std::string_view,5> LibraryGroups{{"@personal","@smart","@device","@playlists","@albums"}};
// 1.9.9 Beta1 Special Environment keys: internal router only (never
// launcher .config, so the 108/128 registry budget is unchanged).
// sp{i}Int/Col/Spd/Beat/Size/Dist/Part map to EnvSettings fields 0..6.
constexpr std::array<std::string_view,7> SpecialSuffixes{{"Int","Col","Spd","Beat","Size","Dist","Part"}};
inline std::string specialKeyName(int env,int field){
    return "sp"+std::to_string(env)+std::string(SpecialSuffixes[size_t(field)]);
}
inline int parseSpecialKey(std::string_view k,int& field){
    field=-1;
    if(k.size()<4||k[0]!='s'||k[1]!='p')return -1;
    size_t at=2;int env=0;
    if(!std::isdigit(static_cast<unsigned char>(k[at])))return -1;
    while(at<k.size()&&std::isdigit(static_cast<unsigned char>(k[at]))){
        env=env*10+(k[at]-'0');++at;if(env>99)return -1;
    }
    if(env>=lyra_special::kCount)return -1;
    const std::string_view suffix=k.substr(at);
    for(int f=0;f<7;++f)if(suffix==SpecialSuffixes[size_t(f)]){field=f;return env;}
    return -1;
}

std::vector<std::string> visibleLibrary(const std::vector<std::string>& names,const std::string& folder,const std::set<std::string>& albums){
    std::vector<std::string> out;std::set<std::string> seen;
    const std::string root="Local Storage";
    if(folder.empty()){
        for(size_t i=0;i<LibraryGroups.size();++i)
            if(i==3||std::any_of(names.begin(),names.end(),[&](const std::string& n){return libraryGroup(n,albums)==int(i+1);}))
                out.push_back("@folder:"+std::string(LibraryGroups[i]));
        return out;
    }
    out.emplace_back("@back");
    auto group=std::find(LibraryGroups.begin(),LibraryGroups.end(),folder);
    if(group!=LibraryGroups.end()){
        int kind=int(std::distance(LibraryGroups.begin(),group))+1;
        std::vector<std::string> items;
        for(const auto& name:names)if(libraryGroup(name,albums)==kind&&!name.starts_with("Local Storage / "))
            if(seen.insert(name).second)items.push_back(name==root?"@folder:"+root:name);
        if(kind==1){for(const auto* preferred:{"Favorites","Recently Played","Recently Added","Most Played"})if(std::find(items.begin(),items.end(),preferred)!=items.end())out.emplace_back(preferred);}
        else{std::sort(items.begin(),items.end());out.insert(out.end(),items.begin(),items.end());}
        return out;
    }
    for(const auto& name:names){
        if(name==folder){if(seen.insert(name).second)out.push_back(name);continue;}
        const std::string prefix=folder==root?root+" / ":folder+"/";
        if(!name.starts_with(prefix))continue;
        auto part=name.substr(prefix.size());auto slash=part.find('/');
        if(folder==root&&part.starts_with("All songs (")&&slash==std::string::npos){if(seen.insert(name).second)out.push_back(name);continue;}
        auto key="@folder:"+prefix+part.substr(0,slash);
        if(seen.insert(key).second)out.push_back(key);
    }
    return out;
}
std::string libraryLabel(const std::string& key,const std::string& folder){
    if(key=="@back")return "Back";
    if(key.starts_with(LocalFolderPrefix)){
        auto path=key.substr(LocalFolderPrefix.size());
        if(path=="@personal")return "Your music";
        if(path=="@smart")return "Smart mixes";
        if(path=="@device")return "Offline & device";
        if(path=="@playlists")return "Your playlists";
        if(path=="@albums")return "Your albums";
        auto slash=path.rfind('/');
        return slash==std::string::npos?path:path.substr(slash+1+(slash+1<path.size()&&path[slash+1]==' '?1:0));
    }
    if(smartMixName(key))return key.substr(8);
    if(key==folder)return key=="Local Storage"?"All songs":"Songs in this folder";
    if(key.starts_with("Local Storage / All songs ("))return key.substr(16);
    return key;
}
std::string libraryLower(std::string s){std::transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return std::tolower(c);});return s;}
struct Track {
    std::string id;
    std::string title;
    std::string artist;
    std::string art;
    std::string imageId;
    std::string album{},kind{},artistId{},albumId{};
    int64_t addedAt=0;
};
int64_t libraryAddedNow(){
    return std::clamp<int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count(),1,lm_library::maxAddedAt);
}
bool catalogEntity(std::string_view id){return id.starts_with("browse:");}
bool saveableCatalogEntity(std::string_view id){return id.starts_with("browse:MPRE")||id.starts_with("browse:VL");}
bool saveableCatalogQuery(std::string_view query){return query.starts_with("@browse:MPRE")||query.starts_with("@browse:VL");}
constexpr std::array<std::string_view,5> DiscoveryCategories{"songs","videos","albums","artists","playlists"};
constexpr std::array<std::string_view,5> DiscoveryLabels{"Songs","Videos","Albums","Artists","Playlists"};
bool localTrack(const Track& track){return track.id.rfind("offline:",0)==0;}
bool allowedAudio(const std::filesystem::path& path){
    auto ext=path.extension().string();
    std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return std::tolower(c);});
    return ext==".mp3"||ext==".m4a"||ext==".aac"||ext==".ogg"||
        ext==".opus"||ext==".flac"||ext==".wav"||ext==".mp4"||ext==".webm";
}
std::vector<Track> offlineTracks(const std::filesystem::path& folder,const std::string& query={}){
    std::vector<Track> found;
    try{
        std::filesystem::create_directories(folder);
        for(const auto& entry:std::filesystem::directory_iterator(folder)){
            if(!entry.is_regular_file()||!allowedAudio(entry.path())||
                entry.file_size()==0||entry.file_size()>200'000'000)continue;
            auto name=entry.path().filename().string();
            if(name.size()>200||name.find('/')!=std::string::npos)continue;
            Track track{"offline:"+name,entry.path().stem().string(),"Local music",""};
            auto meta=entry.path();meta.replace_extension(".meta");
            if(std::filesystem::is_regular_file(meta)&&!std::filesystem::is_symlink(meta)&&
               std::filesystem::file_size(meta)<4000){
                std::ifstream source(meta);
                std::string title,artist,art;
                if(source>>std::quoted(title)>>std::quoted(artist)>>std::quoted(art)){
                    if(!title.empty())track.title=title;
                    if(!artist.empty())track.artist=artist;
                    if(art.rfind("https://",0)==0)track.art=art;
                }
            }
            if(!query.empty()&&query!="offline"&&
               track.title.find(query)==std::string::npos&&
               track.artist.find(query)==std::string::npos&&
               name.find(query)==std::string::npos)continue;
            found.push_back(std::move(track));
            if(found.size()>=5000)break;
        }
    }catch(...){}
    std::sort(found.begin(),found.end(),[](const Track& a,const Track& b){return a.title<b.title;});
    return found;
}
std::filesystem::path cachedAudioPath(const std::filesystem::path& folder,const Track& track){
    try{
        if(localTrack(track)){
            auto name=track.id.substr(8);
            if(name.empty()||name=="."||name==".."||name.find('/')!=std::string::npos||name.find('\\')!=std::string::npos)return {};
            auto path=folder/name;
            if(!std::filesystem::is_symlink(path)&&std::filesystem::is_regular_file(path)&&allowedAudio(path)&&std::filesystem::file_size(path)>0)return path;
        }else if(track.id.size()==11&&std::all_of(track.id.begin(),track.id.end(),[](unsigned char c){return std::isalnum(c)||c=='_'||c=='-';})){
            for(const char* ext:{".m4a",".mp3",".webm",".ogg",".aac",".opus",".flac",".wav",".mp4"}){
                auto path=folder/(track.id+ext);
                if(!std::filesystem::is_symlink(path)&&std::filesystem::is_regular_file(path)&&std::filesystem::file_size(path)>0)return path;
            }
        }
    }catch(...){}
    return {};
}
struct Lyric {
    int ms = 0;
    std::string line;
    std::string romanized;
    std::string romanizedWorld;
    int endMs = 0;
    std::vector<lm_timing::WordCue> words;
};

enum class Action { Search, Suggest, ExtensionRepository, ExtensionProbe, Radio, PlayCollection, SaveCollection, PlayPause, Next, Previous, Stop, SetVolume, Seek, Select, Pair, PlaylistList, PlaylistOpen, PlaylistPlay, PlaylistCreate, PlaylistRename, PlaylistDelete, PlaylistAdd, PlaylistRemove, OfflineSave, OfflineCancel, OpenBrowser, QueueRefresh, QueuePlay, QueueRemove, QueueAdd, QueueEdit, BatchManage, DownloadControl, RepeatCycle, ShuffleToggle, SleepTimer, Backup, Profile, Library };
struct Job {
    Action action;
    std::string query;
    // Seek is kept numeric end-to-end. Touch input must never construct or
    // parse a transient string from a lyric row because a corrupted string
    // length would turn one tap into an unbounded allocation on the UI thread.
    int positionMs=-1;
    std::string context;
};

bool clearException(JNIEnv* env, const char* step) {
    if (!env->ExceptionCheck()) return false;
    env->ExceptionClear();
    __android_log_print(ANDROID_LOG_WARN, TAG, "Java exception at %s", step);
    env->ExceptionDescribe();
    return true;
}

struct EnvScope {
    JavaVM* vm = nullptr;
    JNIEnv* env = nullptr;
    bool attached = false;
    explicit EnvScope(JavaVM* v) : vm(v) {
        if (!vm) return;
        if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_OK) return;
        if (vm->functions->AttachCurrentThread(vm, &env, nullptr) == JNI_OK) attached = true;
    }
    ~EnvScope() { if (attached && vm) vm->DetachCurrentThread(); }
    explicit operator bool() const { return env != nullptr; }
};

// Convert UTF-8 safely; NewStringUTF alone can crash on song-title emojis.
jstring toJava(JNIEnv* env, const std::string& value, size_t limit = 1000000) {
    if (value.size() > limit) return nullptr;
    jclass cls = env->FindClass("java/lang/String");
    if (!cls || clearException(env, "String class")) return nullptr;
    jmethodID ctor = env->GetMethodID(cls, "<init>", "([BLjava/lang/String;)V");
    jbyteArray bytes = env->NewByteArray(static_cast<jsize>(value.size()));
    if (bytes && !value.empty()) {
        env->SetByteArrayRegion(bytes, 0, static_cast<jsize>(value.size()),
                                reinterpret_cast<const jbyte*>(value.data()));
    }
    jstring utf8 = env->NewStringUTF("UTF-8");
    jstring result = (ctor && bytes && utf8) ? (jstring)env->NewObject(cls, ctor, bytes, utf8) : nullptr;
    if (clearException(env, "UTF-8 toJava")) result = nullptr;
    if (utf8) env->DeleteLocalRef(utf8);
    if (bytes) env->DeleteLocalRef(bytes);
    env->DeleteLocalRef(cls);
    return result;
}
std::string fromJava(JNIEnv* env, jstring value) {
    if (!value) return {};
    jclass cls = env->FindClass("java/lang/String");
    if (!cls || clearException(env, "String class")) return {};
    jmethodID get = env->GetMethodID(cls, "getBytes", "(Ljava/lang/String;)[B");
    jstring utf8 = env->NewStringUTF("UTF-8");
    jbyteArray data = (get && utf8) ? (jbyteArray)env->CallObjectMethod(value, get, utf8) : nullptr;
    std::string out;
    if (!clearException(env, "fromJava UTF-8") && data) {
        jsize n = env->GetArrayLength(data);
        if (n > 0 && n <= 1000000) {
            out.resize(static_cast<size_t>(n));
            env->GetByteArrayRegion(data, 0, n, reinterpret_cast<jbyte*>(out.data()));
            if (clearException(env, "fromJava bytes")) out.clear();
        }
    }
    if (data) env->DeleteLocalRef(data);
    if (utf8) env->DeleteLocalRef(utf8);
    env->DeleteLocalRef(cls);
    return out;
}

// Rasterize text off the game render thread. Android Paint supplies the system
// font fallback (including complex shaping) before we turn coverage into quads.
bool rasterizeWorldText(JNIEnv* env,std::string_view line,int font,
                        std::span<const lm_timing::WordCue> words,
                        std::vector<lm_world3d::GlyphMesh>& result,int characters=3,int groupWords=1,bool phrase=false,bool compactRaster=false,int hdTier=0){
    result.clear();
    const auto timedGroups=lm_world3d::timedGroups(line,words,groupWords,phrase);
    auto parts=lm_world3d::unicodeParts(line,words,characters,groupWords,phrase);
    if(!timedGroups.empty()){parts.clear();for(const auto& g:timedGroups)for(const auto& token:g.tokens)parts.push_back(token);}
    if(parts.empty())return false;
    const bool minecraft=font==0;
    auto hasUnicode=[](std::string_view v){return std::any_of(v.begin(),v.end(),[](unsigned char c){return c>=128;});};
    auto mergeTimed=[&](){
        if(timedGroups.empty())return !result.empty();
        std::vector<lm_world3d::GlyphMesh> merged;merged.reserve(timedGroups.size());
        size_t at=0;
        for(const auto& group:timedGroups){
            auto mesh=lm_world3d::joinTimedMeshes(std::span<const lm_world3d::GlyphMesh>(result).subspan(at,group.tokens.size()),group.first,group.spaced);
            if(mesh.pixels.empty()){result.clear();return false;}
            merged.push_back(std::move(mesh));at+=group.tokens.size();
        }
        result=std::move(merged);return true;
    };
    // The native 5x7 font needs no Android Paint, Canvas or bitmap when all
    // parts are Latin. Keep the fast path free of graphics JNI allocations.
    if(minecraft&&std::none_of(parts.begin(),parts.end(),hasUnicode)){
        result.reserve(parts.size());
        for(const auto& part:parts)result.push_back(lm_world3d::bitmapMesh(part));
        if(std::all_of(result.begin(),result.end(),[](const auto& m){return !m.pixels.empty();}))return mergeTimed();
        result.clear();
    }
    // Mixed-script timed groups must use one raster grid, otherwise joining
    // a Latin bitmap and a Unicode fallback with different scales drops the line.
    std::vector<uint8_t> uniformRaster(parts.size(),0);
    if(minecraft){
        size_t at=0;
        for(const auto& group:timedGroups){
            const bool complex=std::any_of(group.tokens.begin(),group.tokens.end(),hasUnicode);
            for(size_t i=0;i<group.tokens.size();++i)uniformRaster[at++]=uint8_t(complex);
        }
    }
    if(env->PushLocalFrame(48)<0){clearException(env,"font local frame");return false;}
    struct FontFrame{JNIEnv* env;~FontFrame(){env->PopLocalFrame(nullptr);}} frame{env};
    jclass paintClass=env->FindClass("android/graphics/Paint");
    jclass faceClass=env->FindClass("android/graphics/Typeface");
    jclass canvasClass=env->FindClass("android/graphics/Canvas");
    jclass bitmapClass=env->FindClass("android/graphics/Bitmap");
    jclass configClass=env->FindClass("android/graphics/Bitmap$Config");
    if(clearException(env,"world font classes")||!paintClass||!faceClass||!canvasClass||
       !bitmapClass||!configClass)return false;
    auto paintCtor=env->GetMethodID(paintClass,"<init>","(I)V");
    auto setSize=env->GetMethodID(paintClass,"setTextSize","(F)V");
    auto setScale=env->GetMethodID(paintClass,"setTextScaleX","(F)V");
    auto setSkew=env->GetMethodID(paintClass,"setTextSkewX","(F)V");
    auto setBold=env->GetMethodID(paintClass,"setFakeBoldText","(Z)V");
    auto setFace=env->GetMethodID(paintClass,"setTypeface",
        "(Landroid/graphics/Typeface;)Landroid/graphics/Typeface;");
    auto setColor=env->GetMethodID(paintClass,"setColor","(I)V");
    auto measure=env->GetMethodID(paintClass,"measureText","(Ljava/lang/String;)F");
    auto textWidths=env->GetMethodID(paintClass,"getTextWidths","(Ljava/lang/String;[F)I");
    auto faceCreate=env->GetStaticMethodID(faceClass,"create",
        "(Ljava/lang/String;I)Landroid/graphics/Typeface;");
    auto bitmapCreate=env->GetStaticMethodID(bitmapClass,"createBitmap",
        "(IILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;");
    auto getPixels=env->GetMethodID(bitmapClass,"getPixels","([IIIIIII)V");
    auto recycle=env->GetMethodID(bitmapClass,"recycle","()V");
    auto canvasCtor=env->GetMethodID(canvasClass,"<init>","(Landroid/graphics/Bitmap;)V");
    auto draw=env->GetMethodID(canvasClass,"drawText",
        "(Ljava/lang/String;FFLandroid/graphics/Paint;)V");
    auto configField=env->GetStaticFieldID(configClass,"ARGB_8888",
        "Landroid/graphics/Bitmap$Config;");
    if(clearException(env,"world font methods")||!paintCtor||!setSize||!setScale||!setSkew||!setBold||!setFace||!setColor||
       !measure||!textWidths||!faceCreate||!bitmapCreate||!getPixels||!recycle||
       !canvasCtor||!draw||!configField)return false;
    jobject config=env->GetStaticObjectField(configClass,configField);
    const bool unicodeLine=std::any_of(line.begin(),line.end(),[](unsigned char c){return c>=128;});
    // Latin was sampled at 36 cells/em; use 60 for HD, and keep existing Unicode density.
    const float rasterEm=minecraft||compactRaster?72.f:hdTier>=3?96.f:hdTier==2?80.f:hdTier==1?72.f:unicodeLine?72.f:60.f;
    const int baseline=hdTier>=3&&!minecraft&&!compactRaster?108:rasterEm>72.f?92:80;
    const int hdStep=compactRaster?2:1;
    // The Minecraft option keeps the proven v1.7.0 Latin renderer. Unsupported
    // scripts switch per-part to the Unicode fallback introduced in v1.7.1.
    jobject paint=env->NewObject(paintClass,paintCtor,3);
    jstring family=toJava(env,minecraft?"sans-serif":"sans-serif-condensed");
    jstring unicodeFamily=toJava(env,"monospace");
    jobject face=family?env->CallStaticObjectMethod(faceClass,faceCreate,family,0):nullptr;
    jobject unicodeFace=unicodeFamily?
        env->CallStaticObjectMethod(faceClass,faceCreate,unicodeFamily,0):nullptr;
    if(paint&&face){
        env->CallVoidMethod(paint,setSize,rasterEm);
        env->CallVoidMethod(paint,setScale,minecraft?1.f:.82f);
        env->CallVoidMethod(paint,setSkew,0.f);
        env->CallVoidMethod(paint,setBold,JNI_FALSE);
        env->CallVoidMethod(paint,setColor,jint(0xFFFFFFFFU));
        jobject old=env->CallObjectMethod(paint,setFace,face);
        if(old)env->DeleteLocalRef(old);
    }
    bool ok=config&&paint&&face&&unicodeFace&&!clearException(env,"world font setup");
    for(size_t partIndex=0;partIndex<parts.size();++partIndex){
        if(!ok)break;
        const auto& part=parts[partIndex];
        const bool complex=hasUnicode(part);
        const bool uniform=minecraft&&uniformRaster[partIndex];
        // Latin glyphs use the blocky 5x7 world font itself. Android's
        // monospace Typeface is antialiased and never looks like Minecraft.
        if(minecraft&&!complex&&!uniform){
            auto mesh=lm_world3d::bitmapMesh(part);
            if(!mesh.pixels.empty()){result.push_back(std::move(mesh));continue;}
        }
        if(minecraft){
            env->CallVoidMethod(paint,setSize,complex?66.f:72.f);
            env->CallVoidMethod(paint,setScale,complex?.94f:1.f);
            env->CallVoidMethod(paint,setBold,complex?JNI_TRUE:JNI_FALSE);
            jobject old=env->CallObjectMethod(paint,setFace,complex?unicodeFace:face);
            if(old)env->DeleteLocalRef(old);
        }
        env->CallVoidMethod(paint,setScale,minecraft?(complex?.94f:1.f):.82f);
        jstring text=toJava(env,part);
        if(!text){ok=false;break;}
        float measured=ok?env->CallFloatMethod(paint,measure,text):0.f;
        if(!std::isfinite(measured)||measured<0.f){ok=false;measured=0.f;}
        if(measured>880.f){env->CallVoidMethod(paint,setScale,(minecraft?(complex?.94f:1.f):.82f)*880.f/measured);measured=env->CallFloatMethod(paint,measure,text);}
        const int width=std::clamp(int(std::ceil(measured))+18,18,900);
        const int height=baseline+20;
        jobject bitmap=ok?env->CallStaticObjectMethod(bitmapClass,bitmapCreate,
            width,height,config):nullptr;
        jobject canvas=bitmap?env->NewObject(canvasClass,canvasCtor,bitmap):nullptr;
        jintArray pixels=canvas?env->NewIntArray(width*height):nullptr;
        if(!bitmap||!canvas||!pixels||clearException(env,"world font bitmap"))ok=false;
        lm_world3d::GlyphMesh mesh;
        if(ok){
            env->CallVoidMethod(canvas,draw,text,8.f,float(baseline),paint);
            env->CallVoidMethod(bitmap,getPixels,pixels,0,width,0,0,width,height);
            if(clearException(env,"world font draw"))ok=false;
            else {
                std::vector<jint> rgba(static_cast<size_t>(width*height));
                env->GetIntArrayRegion(pixels,0,width*height,rgba.data());
                if(clearException(env,"world font coverage"))ok=false;
                else {
                    std::vector<uint8_t> alpha(rgba.size());
                    for(size_t i=0;i<rgba.size();++i)alpha[i]=uint8_t(uint32_t(rgba[i])>>24);
                    const int sampleStep=minecraft?((complex||uniform)?4:2):hdStep;
                    std::vector<float> ends;
                    if(lm_lyrics_glyphs::independentRun(part)){
                        const jsize length=env->GetStringLength(text);
                        if(length>1&&length<=64){
                            jfloatArray advances=env->NewFloatArray(length);
                            if(advances){
                                const jint count=env->CallIntMethod(paint,textWidths,text,advances);
                                if(!clearException(env,"glyph advances")&&count==length){
                                    std::vector<float> widths(static_cast<size_t>(length));
                                    env->GetFloatArrayRegion(advances,0,length,widths.data());
                                    if(!clearException(env,"glyph advance array"))
                                        ends=lm_lyrics_glyphs::boundaries(widths,8.f);
                                }
                                env->DeleteLocalRef(advances);
                            }else clearException(env,"glyph advance allocation");
                        }
                    }
                    mesh=lm_world3d::rasterMesh(alpha,width,height,baseline,sampleStep,ends);
                    if(minecraft&&(complex||uniform))mesh.outline.clear();
                    mesh.scale*=2.f/3.f*(minecraft?1.f:72.f/rasterEm); // preserve apparent world size
                    if(mesh.pixels.empty())ok=false;
                }
            }
        }
        if(bitmap)env->CallVoidMethod(bitmap,recycle);
        if(pixels)env->DeleteLocalRef(pixels);
        if(canvas)env->DeleteLocalRef(canvas);
        if(bitmap)env->DeleteLocalRef(bitmap);
        env->DeleteLocalRef(text);
        if(ok)result.push_back(std::move(mesh));
    }
    if(unicodeFace)env->DeleteLocalRef(unicodeFace);
    if(unicodeFamily)env->DeleteLocalRef(unicodeFamily);
    if(face)env->DeleteLocalRef(face);
    if(family)env->DeleteLocalRef(family);
    if(paint)env->DeleteLocalRef(paint);
    if(config)env->DeleteLocalRef(config);
    env->DeleteLocalRef(configClass);env->DeleteLocalRef(bitmapClass);
    env->DeleteLocalRef(canvasClass);env->DeleteLocalRef(faceClass);
    env->DeleteLocalRef(paintClass);
    if(clearException(env,"world font cleanup"))ok=false;
    if(!ok||result.size()!=parts.size())result.clear();
    if(!result.empty()&&!mergeTimed())return false;
    if(!minecraft&&!compactRaster&&!result.empty()){
        size_t total=0,largest=0;
        for(const auto& m:result){const size_t n=m.pixels.size()+m.outline.size();total+=n;largest=std::max(largest,n);}
        // Avoid losing a complete long line to the renderer's whole-panel limit.
        if(largest>(hdTier>=3?30000:20000)||total>(hdTier>=3?80000:56000)){
            std::vector<lm_world3d::GlyphMesh>().swap(result);
            return rasterizeWorldText(env,line,font,words,result,characters,groupWords,phrase,true);
        }
    }
    return !result.empty();
}


// Shape non-Latin titles using the existing Android font path, then quantize
// into a small set of horizontal coverage spans for the native world card.
lm_world3d::HoloTextPtr shapeHoloText(JNIEnv* env,std::string_view value,int tier){
    if(!env||value.empty())return {};
    const std::string owned(value.substr(0,std::min<size_t>(value.size(),192)));
    value=std::string_view(owned).substr(0,lm_hud_layout::safePrefix(owned,std::min<size_t>(owned.size(),96)));
    std::vector<lm_world3d::GlyphMesh> meshes;
    if(!rasterizeWorldText(env,value,1,{},meshes,6,4,true,tier<2,std::min(tier,2)))return {};
    float width=0.f,yMin=0.f,yMax=0.f;
    for(const auto& mesh:meshes){
        width+=mesh.width*mesh.scale+.03f;
        for(const auto& pixel:mesh.pixels){yMin=std::min(yMin,(pixel.y-1.f)*mesh.scale);yMax=std::max(yMax,pixel.y*mesh.scale);}
    }
    if(width<=0.f||yMax-yMin<=.001f)return {};
    const int maxCols=std::array<int,4>{200,300,400,600}[size_t(std::clamp(tier,0,3))],maxRows=std::array<int,4>{28,42,56,84}[size_t(std::clamp(tier,0,3))];
    const float step=std::max(width/maxCols,(yMax-yMin)/maxRows);
    const int cols=std::clamp(int(std::ceil(width/step)),1,maxCols),rows=std::clamp(int(std::ceil((yMax-yMin)/step)),1,maxRows);
    std::vector<uint8_t> cells(size_t(maxCols)*maxRows);
    std::vector<float> coverage(tier>0?cells.size():0,0.f);
    float cursor=0.f;
    for(const auto& mesh:meshes){
        for(const auto& pixel:mesh.pixels){
            const float px=cursor+(pixel.x+mesh.width*.5f)*mesh.scale,py=(pixel.y-1.f)*mesh.scale-yMin;
            const int x0=std::clamp(int(std::floor(px/step)),0,cols-1),x1=std::clamp(int(std::floor((px+mesh.scale*.8f)/step)),x0,cols-1);
            const int y0=std::clamp(int(std::floor(py/step)),0,rows-1),y1=std::clamp(int(std::floor((py+mesh.scale*.8f)/step)),y0,rows-1);
            if(pixel.coverage<20)continue;
            if(tier==0){
                if(pixel.coverage<40)continue;
                const uint8_t ink=pixel.coverage>=150?255:160;
                for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)cells[size_t(y)*maxCols+x]=std::max(cells[size_t(y)*maxCols+x],ink);
            }else{
                // Integrate source glyph coverage over the target cell rather
                // than inflating every touched pixel to a full opaque block.
                const float right=px+mesh.scale*.98f,top=py+mesh.scale*.98f;
                const int ex=std::clamp(int(std::floor(right/step)),x0,cols-1),ey=std::clamp(int(std::floor(top/step)),y0,rows-1);
                for(int y=y0;y<=ey;++y)for(int x=x0;x<=ex;++x){
                    const float w=std::max(0.f,std::min(right,(x+1)*step)-std::max(px,x*step));
                    const float h=std::max(0.f,std::min(top,(y+1)*step)-std::max(py,y*step));
                    auto& dst=coverage[size_t(y)*maxCols+x];dst=std::min(255.f,dst+float(pixel.coverage)*w*h/(step*step));
                }
            }
        }
        cursor+=mesh.width*mesh.scale+.03f;
    }
    if(tier>0)for(size_t i=0;i<cells.size();++i)
        cells[i]=uint8_t(std::clamp(int(std::round(coverage[i]/16.f))*16,0,255));
    auto shape=std::make_shared<lm_world3d::HoloText>();shape->width=float(cols);shape->height=float(rows);
    shape->runs.reserve(256);
    for(int y=0;y<rows;++y)for(int x=0;x<cols;){
        const auto ink=cells[size_t(y)*maxCols+x];int end=x+1;
        while(end<cols&&cells[size_t(y)*maxCols+end]==ink)++end;
        if(ink)shape->runs.push_back({float(x),float(y),float(end-x),1.f,ink});
        x=end;
    }
    if(shape->runs.size()>size_t(tier==0?1920:4800))return tier>0?shapeHoloText(env,value,tier-1):lm_world3d::HoloTextPtr{};
    if(shape->runs.empty())return {};
    return shape;
}

// Remove share/tracking suffixes only for the exact Spotify origin.
std::string canonicalSpotifyShare(std::string value){
    if(value.rfind("https://open.spotify.com/",0)==0){
        auto suffix=value.find_first_of("?#");if(suffix!=std::string::npos)value.resize(suffix);
    }
    return value;
}
std::string encode(JNIEnv* env, const std::string& value) {
    jclass cl = env->FindClass("java/net/URLEncoder");
    if (!cl || clearException(env, "URLEncoder class")) return {};
    jmethodID method = env->GetStaticMethodID(cl, "encode", "(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;");
    if (!method || clearException(env, "encode method")) { env->DeleteLocalRef(cl); return {}; }
    jstring str = toJava(env, value);
    jstring utf8 = env->NewStringUTF("UTF-8");
    jstring result = (jstring)env->CallStaticObjectMethod(cl, method, str, utf8);
    std::string out;
    if (!clearException(env, "url encode")) out = fromJava(env, result);
    if (result) env->DeleteLocalRef(result);
    if (str) env->DeleteLocalRef(str);
    if (utf8) env->DeleteLocalRef(utf8);
    env->DeleteLocalRef(cl);
    return out;
}

// No external binaries / local MP3s. Java's platform HTTPS stack performs fetches.
std::string getHttp(JNIEnv* env, const std::string& url,
                    const std::string& postBody={}) {
    if (url.rfind("https://", 0) != 0) return {};
    jclass urlClass = env->FindClass("java/net/URL");
    if (!urlClass || clearException(env, "URL class")) return {};
    jmethodID ctor = env->GetMethodID(urlClass, "<init>", "(Ljava/lang/String;)V");
    jmethodID open = env->GetMethodID(urlClass, "openConnection", "()Ljava/net/URLConnection;");
    jstring jurl = toJava(env, url);
    jobject u = (ctor && jurl) ? env->NewObject(urlClass, ctor, jurl) : nullptr;
    jobject conn = u && open ? env->CallObjectMethod(u, open) : nullptr;
    bool ok = !clearException(env, "open HTTPS") && conn;
    std::string content;
    jobject stream = nullptr;
    jbyteArray bytes = nullptr;
    if (ok) {
        jclass connClass = env->FindClass("java/net/URLConnection");
        if (connClass) {
            jmethodID connectTimeout = env->GetMethodID(connClass, "setConnectTimeout", "(I)V");
            jmethodID readTimeout = env->GetMethodID(connClass, "setReadTimeout", "(I)V");
            jmethodID input = env->GetMethodID(connClass, "getInputStream", "()Ljava/io/InputStream;");
            if (connectTimeout) env->CallVoidMethod(conn, connectTimeout, 8000);
            if (readTimeout) env->CallVoidMethod(conn, readTimeout, 8000);
            if(!postBody.empty()&&postBody.size()<24000){
                jclass http=env->FindClass("java/net/HttpURLConnection");
                auto method=http?env->GetMethodID(http,"setRequestMethod","(Ljava/lang/String;)V"):nullptr;
                auto enable=env->GetMethodID(connClass,"setDoOutput","(Z)V");
                auto header=env->GetMethodID(connClass,"setRequestProperty",
                    "(Ljava/lang/String;Ljava/lang/String;)V");
                auto output=env->GetMethodID(connClass,"getOutputStream","()Ljava/io/OutputStream;");
                jstring post=env->NewStringUTF("POST");
                jstring name=env->NewStringUTF("Content-Type");
                jstring mime=env->NewStringUTF("application/json; charset=utf-8");
                if(method)env->CallVoidMethod(conn,method,post);
                if(enable)env->CallVoidMethod(conn,enable,JNI_TRUE);
                if(header)env->CallVoidMethod(conn,header,name,mime);
                if(output){
                    jobject streamOut=env->CallObjectMethod(conn,output);
                    if(streamOut&&!clearException(env,"HTTPS POST stream")){
                        jclass outClass=env->FindClass("java/io/OutputStream");
                        auto write=outClass?env->GetMethodID(outClass,"write","([B)V"):nullptr;
                        auto close=outClass?env->GetMethodID(outClass,"close","()V"):nullptr;
                        jbyteArray data=env->NewByteArray(static_cast<jsize>(postBody.size()));
                        if(data){env->SetByteArrayRegion(data,0,static_cast<jsize>(postBody.size()),
                            reinterpret_cast<const jbyte*>(postBody.data()));
                            if(write)env->CallVoidMethod(streamOut,write,data);
                            env->DeleteLocalRef(data);
                        }
                        if(close)env->CallVoidMethod(streamOut,close);
                        if(outClass)env->DeleteLocalRef(outClass);
                        env->DeleteLocalRef(streamOut);
                    }
                }
                clearException(env,"HTTPS POST request");
                if(post)env->DeleteLocalRef(post);
                if(name)env->DeleteLocalRef(name);
                if(mime)env->DeleteLocalRef(mime);
                if(http)env->DeleteLocalRef(http);
            }
            // LRCLIB encourages a descriptive client header; some edges reject
            // default Java URLConnection clients.
            if(url.find("lrclib.net")!=std::string::npos){
                jmethodID header=env->GetMethodID(connClass,"setRequestProperty",
                    "(Ljava/lang/String;Ljava/lang/String;)V");
                jstring k=env->NewStringUTF("User-Agent");
                jstring v=env->NewStringUTF("LeviMusic/1.0.1 (https://github.com/TerserahGw/levimusic-android)");
                if(header && k && v)env->CallVoidMethod(conn,header,k,v);
                clearException(env,"LRCLIB user agent");
                if(k)env->DeleteLocalRef(k);
                if(v)env->DeleteLocalRef(v);
            }
            if (input) stream = env->CallObjectMethod(conn, input);
            clearException(env, "getInputStream");
            env->DeleteLocalRef(connClass);
        }
    }
    if (stream) {
        jclass streamClass = env->FindClass("java/io/InputStream");
        jmethodID read = streamClass ? env->GetMethodID(streamClass, "read", "([B)I") : nullptr;
        jmethodID close = streamClass ? env->GetMethodID(streamClass, "close", "()V") : nullptr;
        bytes = env->NewByteArray(8192);
        if (read && bytes) {
            content.reserve(24000);
            const size_t limit=url.find("youtube.com/playlist?")!=std::string::npos?
                4'000'000:750'000;
            while (content.size() < limit) {
                jint n = env->CallIntMethod(stream, read, bytes);
                if (clearException(env, "read HTTPS") || n <= 0) break;
                if (content.size() + static_cast<size_t>(n) > limit) break;
                char buf[8192];
                env->GetByteArrayRegion(bytes, 0, n, reinterpret_cast<jbyte*>(buf));
                if (clearException(env, "byte copy")) break;
                content.append(buf, static_cast<size_t>(n));
            }
        }
        if (close) env->CallVoidMethod(stream, close);
        clearException(env, "close stream");
        if (streamClass) env->DeleteLocalRef(streamClass);
    }
    if (bytes) env->DeleteLocalRef(bytes);
    if (stream) env->DeleteLocalRef(stream);
    if (conn) env->DeleteLocalRef(conn);
    if (u) env->DeleteLocalRef(u);
    if (jurl) env->DeleteLocalRef(jurl);
    env->DeleteLocalRef(urlClass);
    return content;
}

// Stream directly to disk so a song never occupies the game process's heap.
std::filesystem::path downloadAudio(JNIEnv* env,const std::string& url,
                                    const std::filesystem::path& folder,
                                    const std::string& id){
    if(url.rfind("https://",0)!=0||id.size()<4||id.size()>80||
       !std::all_of(id.begin(),id.end(),[](unsigned char c){
           return std::isalnum(c)||c=='_'||c=='-';}))return {};
    try{std::filesystem::create_directories(folder);}catch(...){return {};}
    jclass urlClass=env->FindClass("java/net/URL");
    auto ctor=urlClass?env->GetMethodID(urlClass,"<init>","(Ljava/lang/String;)V"):nullptr;
    auto open=urlClass?env->GetMethodID(urlClass,"openConnection","()Ljava/net/URLConnection;"):nullptr;
    auto jurl=toJava(env,url);
    jobject address=ctor&&jurl?env->NewObject(urlClass,ctor,jurl):nullptr;
    jobject connection=address&&open?env->CallObjectMethod(address,open):nullptr;
    if(clearException(env,"offline connection"))connection=nullptr;
    std::filesystem::path saved;
    if(connection){
        jclass cl=env->FindClass("java/net/URLConnection");
        auto timeout=cl?env->GetMethodID(cl,"setConnectTimeout","(I)V"):nullptr;
        auto readTimeout=cl?env->GetMethodID(cl,"setReadTimeout","(I)V"):nullptr;
        auto contentType=cl?env->GetMethodID(cl,"getContentType","()Ljava/lang/String;"):nullptr;
        auto streamMethod=cl?env->GetMethodID(cl,"getInputStream","()Ljava/io/InputStream;"):nullptr;
        if(timeout)env->CallVoidMethod(connection,timeout,15000);
        if(readTimeout)env->CallVoidMethod(connection,readTimeout,30000);
        jstring type=contentType?(jstring)env->CallObjectMethod(connection,contentType):nullptr;
        std::string mime=type?fromJava(env,type):"";
        if(type)env->DeleteLocalRef(type);
        std::transform(mime.begin(),mime.end(),mime.begin(),[](unsigned char c){return std::tolower(c);});
        jobject stream=streamMethod?env->CallObjectMethod(connection,streamMethod):nullptr;
        if(clearException(env,"offline stream"))stream=nullptr;
        auto temporary=folder/(id+".part");
        bool valid=false;std::string signature;
        if(stream){
            jclass sc=env->FindClass("java/io/InputStream");
            auto read=sc?env->GetMethodID(sc,"read","([B)I"):nullptr;
            auto close=sc?env->GetMethodID(sc,"close","()V"):nullptr;
            jbyteArray buffer=env->NewByteArray(16384);
            std::ofstream file(temporary,std::ios::binary|std::ios::trunc);
            size_t total=0;bool failed=!file||!read||!buffer;
            while(!failed){
                jint n=env->CallIntMethod(stream,read,buffer);
                if(clearException(env,"offline read")){failed=true;break;}
                if(n<0)break;
                if(n==0){failed=true;break;}
                total+=static_cast<size_t>(n);
                if(total>150'000'000){failed=true;break;}
                char bytes[16384];env->GetByteArrayRegion(buffer,0,n,reinterpret_cast<jbyte*>(bytes));
                if(clearException(env,"offline copy")){failed=true;break;}
                if(signature.empty())signature.assign(bytes,std::min<int>(n,32));
                file.write(bytes,n);
                if(!file){failed=true;break;}
            }
            file.close();
            if(close)env->CallVoidMethod(stream,close);
            clearException(env,"offline close");
            if(buffer)env->DeleteLocalRef(buffer);
            if(sc)env->DeleteLocalRef(sc);
            valid=!failed&&total>0;
            env->DeleteLocalRef(stream);
        }
        auto ext=lm_offline::extension(signature,mime);
        valid=valid&&!ext.empty();
        __android_log_print(ANDROID_LOG_INFO,TAG,"Offline audio type %s, format %s, valid %d",
            mime.c_str(),ext.c_str(),int(valid));
        if(valid){
            try{auto target=folder/(id+ext);
                std::filesystem::rename(temporary,target);saved=std::move(target);
            }catch(...){}
        }
        if(saved.empty()){try{std::filesystem::remove(temporary);}catch(...){}}
        if(cl)env->DeleteLocalRef(cl);
        env->DeleteLocalRef(connection);
    }
    if(address)env->DeleteLocalRef(address);
    if(jurl)env->DeleteLocalRef(jurl);
    if(urlClass)env->DeleteLocalRef(urlClass);
    return saved;
}

std::string optString(JNIEnv* env, jobject obj, const char* field) {
    if (!obj) return {};
    jclass cl = env->FindClass("org/json/JSONObject");
    if (!cl) { clearException(env, "JSONObject class"); return {}; }
    jmethodID method = env->GetMethodID(cl, "optString", "(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;");
    jstring key = env->NewStringUTF(field);
    jstring fallback = env->NewStringUTF("");
    jstring value = method ? (jstring)env->CallObjectMethod(obj, method, key, fallback) : nullptr;
    std::string out;
    if (!clearException(env, "optString")) out = fromJava(env, value);
    if (value) env->DeleteLocalRef(value);
    if (key) env->DeleteLocalRef(key);
    if (fallback) env->DeleteLocalRef(fallback);
    env->DeleteLocalRef(cl);
    return out;
}

jobject optObject(JNIEnv* env, jobject obj, const char* field) {
    if (!obj) return nullptr;
    jclass cl = env->FindClass("org/json/JSONObject");
    if (!cl) { clearException(env, "JSONObject class"); return nullptr; }
    jmethodID method = env->GetMethodID(cl, "optJSONObject", "(Ljava/lang/String;)Lorg/json/JSONObject;");
    jstring key = env->NewStringUTF(field);
    jobject result = method ? env->CallObjectMethod(obj, method, key) : nullptr;
    if (clearException(env, "optJSONObject")) result = nullptr;
    if (key) env->DeleteLocalRef(key);
    env->DeleteLocalRef(cl);
    return result;
}

jobject optArray(JNIEnv* env, jobject obj, const char* field) {
    if (!obj) return nullptr;
    jclass cl = env->FindClass("org/json/JSONObject");
    if (!cl) { clearException(env, "JSONObject class"); return nullptr; }
    jmethodID method = env->GetMethodID(cl, "optJSONArray", "(Ljava/lang/String;)Lorg/json/JSONArray;");
    jstring key = env->NewStringUTF(field);
    jobject result = method ? env->CallObjectMethod(obj, method, key) : nullptr;
    if (clearException(env, "optJSONArray")) result = nullptr;
    if (key) env->DeleteLocalRef(key);
    env->DeleteLocalRef(cl);
    return result;
}

jobject makeJson(JNIEnv* env, const std::string& text) {
    if (text.empty()) return nullptr;
    jclass cl = env->FindClass("org/json/JSONObject");
    if (!cl) { clearException(env, "JSONObject class"); return nullptr; }
    jmethodID ctor = env->GetMethodID(cl, "<init>", "(Ljava/lang/String;)V");
    jstring src = toJava(env, text);
    jobject result = ctor && src ? env->NewObject(cl, ctor, src) : nullptr;
    if (clearException(env, "JSON parse")) result = nullptr;
    if (src) env->DeleteLocalRef(src);
    env->DeleteLocalRef(cl);
    return result;
}

std::vector<Track> searchAudiusFrom(JNIEnv* env, const std::string& query, const std::string& baseUrl, const std::string& key={}) {
    std::vector<Track> tracks;
    if (query.empty()) return tracks;
    std::string url=baseUrl+"/tracks/search?query="+encode(env,query)+"&limit=20&app_name="+APP_NAME;
    if(!key.empty())url+="&api_key="+encode(env,key);
    std::string text=getHttp(env,url);
    jobject root = makeJson(env, text);
    if (!root) return tracks;
    jobject array = optArray(env, root, "data");
    if (array) {
        jclass arrClass = env->FindClass("org/json/JSONArray");
        jmethodID length = env->GetMethodID(arrClass, "length", "()I");
        jmethodID get = env->GetMethodID(arrClass, "optJSONObject", "(I)Lorg/json/JSONObject;");
        jint count = length ? env->CallIntMethod(array, length) : 0;
        if (clearException(env, "JSON array")) count = 0;
        for (jint i = 0; get && i < std::min(count, 20); ++i) {
            jobject obj = env->CallObjectMethod(array, get, i);
            if (clearException(env, "track") || !obj) continue;
            Track tr;
            tr.id = optString(env, obj, "id");
            tr.title = optString(env, obj, "title");
            jobject user = optObject(env, obj, "user");
            tr.artist = optString(env, user, "name");
            if (tr.artist.empty()) tr.artist = optString(env, user, "handle");
            if (user) env->DeleteLocalRef(user);
            if (!tr.id.empty() && !tr.title.empty() && optString(env, obj, "is_streamable") != "false") tracks.push_back(std::move(tr));
            env->DeleteLocalRef(obj);
        }
        env->DeleteLocalRef(arrClass);
        env->DeleteLocalRef(array);
    }
    env->DeleteLocalRef(root);
    return tracks;
}

std::vector<Track> searchAudius(JNIEnv* env, const std::string& query) {
    return searchAudiusFrom(env, query, API);
}


std::vector<Lyric> parseLrc(const std::string& raw);
#if defined(LEVI_STANDALONE)
// Beta15: the hosted Aurelis API was removed. The embedded engine is
// the sole online path (search/stream/lyrics/romanize/import); the
// helpers below are local/direct only (YouTube oEmbed + playlist page
// scrape as an import fallback when the embedded browse path fails).
struct ImportedPlaylist {std::string name;std::vector<Track> tracks;bool partial=false;};
bool youtubeUrl(const std::string& url){
    return url.rfind("https://www.youtube.com/",0)==0||url.rfind("https://youtube.com/",0)==0||
           url.rfind("https://m.youtube.com/",0)==0||url.rfind("https://music.youtube.com/",0)==0||
           url.rfind("https://youtu.be/",0)==0;
}
std::string youtubeVideoId(const std::string& url){
    if(!youtubeUrl(url))return {};
    size_t at=url.find("v=");size_t skip=2;
    if(at==std::string::npos){at=url.find("youtu.be/");skip=9;}
    if(at==std::string::npos){at=url.find("/shorts/");skip=8;}
    if(at==std::string::npos){at=url.find("/live/");skip=6;}
    if(at==std::string::npos)return {};
    auto id=url.substr(at+skip,11);
    if(id.size()!=11||!std::all_of(id.begin(),id.end(),[](unsigned char c){
        return std::isalnum(c)||c=='_'||c=='-';}))return {};
    return id;
}
Track resolveYoutubeTrack(JNIEnv* env,const std::string& url){
    const auto id=youtubeVideoId(url);if(id.empty())return {};
    Track track{id,id,"YouTube","https://i.ytimg.com/vi/"+id+"/hqdefault.jpg"};
    auto root=makeJson(env,getHttp(env,"https://www.youtube.com/oembed?format=json&url="+
        encode(env,"https://www.youtube.com/watch?v="+id)));
    if(root){
        auto title=optString(env,root,"title"),artist=optString(env,root,"author_name");
        auto art=optString(env,root,"thumbnail_url");
        if(!title.empty())track.title=title;if(!artist.empty())track.artist=artist;
        if(art.rfind("https://",0)==0)track.art=art;
        env->DeleteLocalRef(root);
    }
    return track;
}
std::string youtubePlaylistId(const std::string& url){
    if(url.size()>512||!youtubeUrl(url))return {};
    const auto pos=url.find("list=");
    if(pos==std::string::npos)return {};
    auto id=url.substr(pos+5);id=id.substr(0,id.find('&'));
    if(id.size()<10||id.size()>100||!std::all_of(id.begin(),id.end(),[](unsigned char c){
        return std::isalnum(c)||c=='_'||c=='-';}))return {};
    return id;
}
ImportedPlaylist importYoutubePlaylist(JNIEnv* env,const std::string& url){
    ImportedPlaylist imported;
    const auto id=youtubePlaylistId(url);
    if(id.empty())return imported;
    imported.name="YouTube "+id.substr(0,16);
    // Local fallback only: scrape the public playlist page. This sees
    // just the first page of entries (no continuation), so the result
    // is marked partial; the embedded InnerTube browse path in
    // localPlaylist() is the primary import route and returns the
    // full list when it works.
    auto page=getHttp(env,"https://www.youtube.com/playlist?list="+id);
    if(page.empty())return imported;
    std::set<std::string> seen;
    const std::string marker="\"playlistVideoRenderer\":{";
    size_t at=0;
    while((at=page.find(marker,at))!=std::string::npos&&imported.tracks.size()<5000){
        auto next=page.find(marker,at+marker.size());
        std::string_view block(page.data()+at,std::min<size_t>(
            std::min(next==std::string::npos?page.size():next,page.size())-at,5000));
        auto v=block.find("\"videoId\":\"");
        if(v!=std::string_view::npos){
            v+=11;auto end=block.find('"',v);
            if(end!=std::string_view::npos){
                std::string video(block.substr(v,end-v));
                if(video.size()==11&&seen.insert(video).second){
                    std::string title=video,artist="YouTube";
                    auto label=block.find("\"title\":");
                    if(label!=std::string_view::npos){
                        auto text=block.find("\"text\":\"",label);
                        if(text!=std::string_view::npos){
                            text+=8;auto stop=block.find('"',text);
                            if(stop!=std::string_view::npos&&stop-text<400)
                                title=std::string(block.substr(text,stop-text));
                        }
                    }
                    imported.tracks.push_back({video,title,artist,
                        "https://i.ytimg.com/vi/"+video+"/hqdefault.jpg"});
                }
            }
        }
        at+=marker.size();
    }
    imported.partial=!imported.tracks.empty();
    return imported;
}
#endif

std::vector<Lyric> parseLrc(const std::string& raw) {
    std::vector<Lyric> lines;
    std::istringstream input(raw);
    std::string row;
    while (std::getline(input, row) && lines.size() < 1000) {
        if (row.empty() || row[0] != '[') continue;
        const auto end = row.find(']');
        if (end == std::string::npos || end > 16) continue;
        const auto colon = row.find(':');
        if (colon == std::string::npos || colon > end) continue;
        try {
            const int minutes = std::stoi(row.substr(1, colon - 1));
            const double seconds = std::stod(row.substr(colon + 1, end - colon - 1));
            if (minutes < 0 || minutes > 240 || seconds < 0 || seconds >= 60) continue;
            const int lineMs=static_cast<int>(minutes*60000+seconds*1000);
            const std::string body=row.substr(end+1);
            std::vector<lm_timing::WordCue> words;
            for(size_t at=0;at<body.size();){
                if(body[at]!='<'){++at;continue;}
                const size_t close=body.find('>',at+1);
                const size_t markColon=body.find(':',at+1);
                if(close==std::string::npos||markColon==std::string::npos||markColon>close){
                    ++at;continue;
                }
                int marker=-1;
                try{
                    const int mm=std::stoi(body.substr(at+1,markColon-at-1));
                    const double ss=std::stod(body.substr(markColon+1,close-markColon-1));
                    if(mm>=0&&mm<=240&&ss>=0&&ss<60)marker=int(mm*60000+ss*1000);
                }catch(...){marker=-1;}
                if(marker<0){++at;continue;}
                if(marker<lineMs-500&&marker<60000)marker+=lineMs;
                const size_t next=body.find('<',close+1);
                std::string token=body.substr(close+1,(next==std::string::npos?body.size():next)-close-1);
                if(!words.empty()&&words.back().endMs<=words.back().startMs)words.back().endMs=std::max(words.back().startMs,marker);
                if(!token.empty()){
                    std::string word=token;
                    const auto first=word.find_first_not_of(" \t\r\n");
                    if(first!=word.npos){
                        const auto last=word.find_last_not_of(" \t\r\n");
                        word=word.substr(first,last-first+1);
                    }else word.clear();
                    if(!word.empty())words.push_back({marker,marker,std::move(word)});
                }
                at=next==std::string::npos?body.size():next;
            }
            // Normalize the marker-bearing body itself. This lets LyricText
            // restore missing Latin spaces from marker boundaries.
            std::string line = lm_lyric::normalize(body);
            if (line.empty()) continue;
            Lyric lyric;lyric.ms=lineMs;lyric.line=std::move(line);lyric.words=std::move(words);
            lines.push_back(std::move(lyric));
        } catch (...) { /* skip invalid timestamps */ }
    }
    std::sort(lines.begin(), lines.end(), [](const Lyric& a, const Lyric& b) { return a.ms < b.ms; });
    for(size_t i=0;i<lines.size();++i){
        const int next=i+1<lines.size()?lines[i+1].ms:lines[i].ms+4000;
        lines[i].endMs=std::max(lines[i].ms+1,next);
        if(!lines[i].words.empty()){
            auto& last=lines[i].words.back();
            if(last.endMs<=last.startMs+1)last.endMs=std::max(last.startMs+80,next);
        }
    }
    return lines;
}

std::vector<Lyric> searchLyricsRaw(JNIEnv* env, const std::string& songTitle, const std::string& songArtist,
                                  int trackDurationMs,bool broad=false) {
    const std::string url = broad?
             ("https://lrclib.net/api/search?q="+encode(env,songTitle+" "+songArtist)):
             ("https://lrclib.net/api/search?track_name="+encode(env,songTitle)+
                (songArtist.empty()?"":"&artist_name="+encode(env,songArtist)));
    const std::string text = getHttp(env, url);
    if (text.empty()) return {};
    jclass arrayClass = env->FindClass("org/json/JSONArray");
    if (!arrayClass) { clearException(env, "lyrics array class"); return {}; }
    jmethodID ctor = env->GetMethodID(arrayClass, "<init>", "(Ljava/lang/String;)V");
    jmethodID length = env->GetMethodID(arrayClass, "length", "()I");
    jmethodID get = env->GetMethodID(arrayClass, "optJSONObject", "(I)Lorg/json/JSONObject;");
    jstring source = toJava(env, text);
    jobject array = ctor && source ? env->NewObject(arrayClass, ctor, source) : nullptr;
    if (clearException(env, "lyrics parse")) array = nullptr;
    std::vector<Lyric> result;
    std::string bestPlain;
    if (array && length && get) {
        jint count = env->CallIntMethod(array, length);
        if (clearException(env, "lyrics length")) count = 0;
        int bestSyncedScore = -999999;
        int bestPlainScore = -999999;
        for (int i = 0; i < std::min(count, 20); i++) {
            jobject obj = env->CallObjectMethod(array, get, i);
            if (clearException(env, "lyrics entry") || !obj) continue;
            auto lrc = optString(env, obj, "syncedLyrics");
            auto plainLyrics = optString(env, obj, "plainLyrics");
            if(optString(env,obj,"instrumental")=="true"){env->DeleteLocalRef(obj);continue;}
            const std::string actualTitle=optString(env,obj,"trackName");
            const std::string actualArtist=optString(env,obj,"artistName");
            auto lower=[](std::string str){
                for(char& c:str)if(c>='A'&&c<='Z')c=static_cast<char>(c+32);
                return str;
            };
            int score=0;
            if(!actualTitle.empty()){
                const auto a=lower(actualTitle),b=lower(songTitle);
                const bool titleMatch=a==b || (std::min(a.size(),b.size())>=4 &&
                    (a.find(b)!=std::string::npos || b.find(a)!=std::string::npos));
                if(!titleMatch){env->DeleteLocalRef(obj);continue;}
                score+=a==b?30000:9000;
            } else {env->DeleteLocalRef(obj);continue;}
            if(!songArtist.empty()&&!actualArtist.empty()){
                const auto a=lower(actualArtist),b=lower(songArtist);
                score += a==b?18000:(a.find(b)!=std::string::npos ||
                                      b.find(a)!=std::string::npos?5500:-8000);
            }
            if(trackDurationMs > 0) {
                try {
                    int seconds = static_cast<int>(std::stod(optString(env,obj,"duration")));
                    int delta = std::abs(seconds * 1000 - trackDurationMs);
                    score += 30000 - delta;
                    if(delta > 15000) {env->DeleteLocalRef(obj);continue;}
                } catch(...) { score = -100000; }
            }
            env->DeleteLocalRef(obj);
            if(!lrc.empty() && score>0){
                auto candidate = parseLrc(lrc);
                if(!candidate.empty() && score > bestSyncedScore) {
                    bestSyncedScore=score;
                    result=std::move(candidate);
                }
            }
            if(!plainLyrics.empty()&&score>bestPlainScore){
                bestPlainScore=score;
                bestPlain=std::move(plainLyrics);
            }
        }
    }
    if (array) env->DeleteLocalRef(array);
    if (source) env->DeleteLocalRef(source);
    env->DeleteLocalRef(arrayClass);
    if(!result.empty()||bestPlain.empty())return result;
    // LRCLIB also carries valid plain lyrics for recordings without an LRC.
    // Keep those songs usable by assigning conservative line timestamps; a
    // real synced result always wins before this fallback is considered.
    std::istringstream input(bestPlain);
    std::vector<std::string> lines;
    std::string line;
    while(std::getline(input,line)&&lines.size()<400){
        line=lm_lyric::normalize(line);
        if(!line.empty()&&line.front()!='[')lines.push_back(std::move(line));
    }
    if(lines.empty())return {};
    const int available=trackDurationMs>0?std::max(trackDurationMs-1200,1000):
        static_cast<int>(lines.size())*3600;
    const int step=std::clamp(available/std::max<int>(1,lines.size()),1800,6500);
    result.reserve(lines.size());
    for(size_t i=0;i<lines.size();++i){
        Lyric item;item.ms=600+static_cast<int>(i)*step;
        item.endMs=item.ms+step;item.line=std::move(lines[i]);
        result.push_back(std::move(item));
    }
    return result;
}



// Different uploads often append "[Official Audio]", "(Music Video)", uploader "- Topic",
// or use "Artist - Song" for the recording title. Never substitute a lyric with a
// substantially different duration when the real duration is known.
std::string cleanLyricTitle(const std::string& original) {
    std::string out=original;
    auto lower=[](std::string v){
        for(char& c:v)if(c>='A'&&c<='Z')c=static_cast<char>(c+32);
        return v;
    };
    static constexpr std::array<std::string_view,13> tags{
        "official","music video","visualizer","lyrics video","lyric video",
        "official audio","audio","4k","hd","with lyrics","lirik","romaji","romanized"};
    auto promotional=[&](std::string_view value){
        const auto text=lower(std::string(value));
        return std::any_of(tags.begin(),tags.end(),[&](auto tag){return text.find(tag)!=text.npos;});
    };
    // Remove complete bracket decorations first, even when several labels are
    // combined, e.g. "[4K Official Lyrics Video]".
    for(size_t open=0;(open=out.find_first_of("([",open))!=std::string::npos;){
        const char closeChar=out[open]=='('?')':']';
        const size_t close=out.find(closeChar,open+1);
        if(close==std::string::npos)break;
        if(promotional(std::string_view(out).substr(open+1,close-open-1)))out.erase(open,close-open+1);
        else open=close+1;
    }
    // Strip unbracketed upload labels at the end. Repeating handles strings
    // such as "[4K] Lyrics Video" after the bracket has been removed.
    for(bool changed=true;changed;){
        changed=false;const auto current=lower(out);
        for(const auto tag:tags){
            const size_t where=current.rfind(tag);
            if(where==std::string::npos||where==0||where+tag.size()+24<current.size())continue;
            const char before=current[where-1];
            const bool boundary=std::isspace(static_cast<unsigned char>(before))||before=='/'||
                before=='|'||before=='-'||before==':'||before=='+';
            if(!boundary)continue;
            bool promoTail=true;
            for(size_t i=where+tag.size();i<current.size();++i){
                const unsigned char ch=static_cast<unsigned char>(current[i]);
                if(!std::isspace(ch)&&ch!='/'&&ch!='|'&&ch!='-'&&ch!='+'&&ch!=':'&&
                   current.compare(i,10,"terjemahan")!=0){promoTail=false;break;}
                if(current.compare(i,10,"terjemahan")==0)i+=9;
            }
            if(promoTail){out.erase(where);changed=true;break;}
        }
    }
    auto start=out.find_first_not_of(" \t-/|:");
    if(start==std::string::npos)return {};
    auto end=out.find_last_not_of(" \t-/|:");
    return out.substr(start,end-start+1);
}

std::vector<Lyric> searchLyrics(JNIEnv* env,const Track& tr,int duration=0,
                                const std::string& legacyKey={},int preferred=0) {
    if(tr.title.empty())return {};
    (void)legacyKey; // Embedded LyricsFinder handles local and provider LRC.
    if(preferred!=0)return {};
    // Then use LRCLIB's exact-match endpoint when title, artist and duration are known.
    if(duration>0&&!tr.artist.empty()) {
        const std::string url="https://lrclib.net/api/get?track_name="+encode(env,tr.title)+
             "&artist_name="+encode(env,tr.artist)+"&album_name=&duration="+
             std::to_string(std::max(1,(duration+500)/1000));
        const std::string response=getHttp(env,url);
        if(!response.empty()) {
            jobject root=makeJson(env,response);
            if(root){
                auto result=parseLrc(optString(env,root,"syncedLyrics"));
                env->DeleteLocalRef(root);
                if(!result.empty())return result;
            }
        }
    }
    auto first=searchLyricsRaw(env,tr.title,tr.artist,duration);
    if(!first.empty())return first;
    std::string cleaned=cleanLyricTitle(tr.title);
    if(cleaned.empty())return {};
    if(cleaned!=tr.title) {
        auto improved=searchLyricsRaw(env,cleaned,tr.artist,duration);
        if(!improved.empty())return improved;
    }
    const auto split=cleaned.find(" - ");
    if(split!=std::string::npos && split+3<cleaned.size()) {
        auto inferredArtist=cleanLyricTitle(cleaned.substr(0,split));
        auto withoutPrefix=cleanLyricTitle(cleaned.substr(split+3));
        if(!inferredArtist.empty() && !withoutPrefix.empty()) {
            auto inferred=searchLyricsRaw(env,withoutPrefix,inferredArtist,duration);
            if(!inferred.empty())return inferred;
        }
        auto result=searchLyricsRaw(env,withoutPrefix,tr.artist,duration);
        if(!result.empty())return result;
        return searchLyricsRaw(env,withoutPrefix,"",duration);
    }
    auto byTitle=searchLyricsRaw(env,cleaned,"",duration);
    if(!byTitle.empty())return byTitle;
    return searchLyricsRaw(env,cleaned,tr.artist,duration,true);
}

std::string romanizeLine(JNIEnv* env,const std::string& line){
    bool nonLatin=false;
    for(unsigned char c:line)if(c>=128){nonLatin=true;break;}
    if(!nonLatin)return line;
    jclass cls=env->FindClass("android/icu/text/Transliterator");
    if(!cls||env->ExceptionCheck()){env->ExceptionClear();return line;}
    jmethodID get=env->GetStaticMethodID(cls,"getInstance",
        "(Ljava/lang/String;)Landroid/icu/text/Transliterator;");
    jmethodID transliterate=env->GetMethodID(cls,"transliterate",
        "(Ljava/lang/String;)Ljava/lang/String;");
    if(!get||!transliterate||env->ExceptionCheck()){
        env->ExceptionClear();env->DeleteLocalRef(cls);return line;
    }
    jstring rule=env->NewStringUTF("Any-Latin; Latin-ASCII");
    jobject object=env->CallStaticObjectMethod(cls,get,rule);
    std::string result=line;
    if(object&&!env->ExceptionCheck()){
        jstring input=toJava(env,line);
        jstring output=(jstring)env->CallObjectMethod(object,transliterate,input);
        if(output&&!env->ExceptionCheck()){
            const char* chars=env->GetStringUTFChars(output,nullptr);
            if(chars){result=chars;env->ReleaseStringUTFChars(output,chars);}
        }
        if(env->ExceptionCheck())env->ExceptionClear();
        if(output)env->DeleteLocalRef(output);
        env->DeleteLocalRef(input);env->DeleteLocalRef(object);
    }
    if(env->ExceptionCheck())env->ExceptionClear();
    env->DeleteLocalRef(rule);env->DeleteLocalRef(cls);
    return result;
}
void romanizeLyrics(JNIEnv* env,std::vector<Lyric>& lines){
    // Bridge readings from the Japanese dictionary take precedence over generic ICU.
    // Never overwrite the original line; fallback avoids reading kanji as Mandarin.
    for(auto& lyric:lines)if(lyric.romanized.empty()){
        bool han=false;
        for(size_t i=0;i+2<lyric.line.size();++i){
            const auto a=static_cast<unsigned char>(lyric.line[i]);
            if(a>=0xe4&&a<=0xe9)han=true;
        }
        if(!han){
            auto result=romanizeLine(env,lyric.line);
            if(result!=lyric.line)lyric.romanized=std::move(result);
        }
    }
    for(auto& lyric:lines)if(!lyric.romanized.empty())
        lyric.romanizedWorld=romanizeLine(env,lyric.romanized);
}
#if defined(LEVI_STANDALONE)
std::string jsonQuoted(std::string_view value){
    std::string out="\"";
    for(unsigned char ch:value){
        if(ch=='\"'||ch=='\\'){out+='\\';out+=static_cast<char>(ch);}
        else if(ch=='\n')out+="\\n";
        else if(ch=='\r')out+="\\r";
        else if(ch=='\t')out+="\\t";
        else if(ch<32)out+=' ';
        else out+=static_cast<char>(ch);
    }
    return out+'\"';
}
#endif

// Probe Audius redirects on the music worker (never on the game UI thread).
// Android's MediaPlayer is more reliable when given the final HTTPS audio URL.
std::string resolveStreamUrl(JNIEnv* env, const std::string& url) {
    if(url.rfind("https://",0)!=0)return {};
    jclass urlClass=env->FindClass("java/net/URL");
    if(!urlClass||clearException(env,"stream URL class"))return {};
    jmethodID ctor=env->GetMethodID(urlClass,"<init>","(Ljava/lang/String;)V");
    jmethodID open=env->GetMethodID(urlClass,"openConnection","()Ljava/net/URLConnection;");
    jstring jurl=toJava(env,url);
    jobject addr=ctor&&jurl?env->NewObject(urlClass,ctor,jurl):nullptr;
    jobject conn=addr&&open?env->CallObjectMethod(addr,open):nullptr;
    if(clearException(env,"stream connection"))conn=nullptr;
    std::string finalUrl;
    if(conn){
        jclass base=env->FindClass("java/net/URLConnection");
        jclass http=env->FindClass("java/net/HttpURLConnection");
        jmethodID ct=base?env->GetMethodID(base,"setConnectTimeout","(I)V"):nullptr;
        jmethodID rt=base?env->GetMethodID(base,"setReadTimeout","(I)V"):nullptr;
        jmethodID getUrl=base?env->GetMethodID(base,"getURL","()Ljava/net/URL;"):nullptr;
        jmethodID getType=base?env->GetMethodID(base,"getContentType","()Ljava/lang/String;"):nullptr;
        jmethodID follow=http?env->GetMethodID(http,"setInstanceFollowRedirects","(Z)V"):nullptr;
        jmethodID response=http?env->GetMethodID(http,"getResponseCode","()I"):nullptr;
        jmethodID disconnect=http?env->GetMethodID(http,"disconnect","()V"):nullptr;
        if(ct)env->CallVoidMethod(conn,ct,7000);
        if(rt)env->CallVoidMethod(conn,rt,7000);
        if(follow)env->CallVoidMethod(conn,follow,JNI_TRUE);
        jint status=response?env->CallIntMethod(conn,response):0;
        if(clearException(env,"stream HTTP headers"))status=0;
        if(status>=200&&status<300) {
            jobject redirected=getUrl?env->CallObjectMethod(conn,getUrl):nullptr;
            jstring mime=getType?(jstring)env->CallObjectMethod(conn,getType):nullptr;
            std::string mimeType=fromJava(env,mime);
            if(redirected){
                jmethodID toString=env->GetMethodID(urlClass,"toString","()Ljava/lang/String;");
                jstring str=toString?(jstring)env->CallObjectMethod(redirected,toString):nullptr;
                if(!clearException(env,"stream redirect"))finalUrl=fromJava(env,str);
                if(str)env->DeleteLocalRef(str);
                env->DeleteLocalRef(redirected);
            }
            if(mime)env->DeleteLocalRef(mime);
            __android_log_print(ANDROID_LOG_INFO,TAG,"Stream HTTP %d type %s",status,mimeType.c_str());
            if(mimeType.find("json")!=std::string::npos)finalUrl.clear();
        } else {
            __android_log_print(ANDROID_LOG_WARN,TAG,"Audius stream HTTP status %d",status);
        }
        if(disconnect)env->CallVoidMethod(conn,disconnect);
        clearException(env,"stream disconnect");
        if(base)env->DeleteLocalRef(base);
        if(http)env->DeleteLocalRef(http);
        env->DeleteLocalRef(conn);
    }
    if(addr)env->DeleteLocalRef(addr);
    if(jurl)env->DeleteLocalRef(jurl);
    env->DeleteLocalRef(urlClass);
    return finalUrl.rfind("https://",0)==0?finalUrl:std::string{};
}

// All MediaPlayer method calls occur on a single attached worker thread.

std::vector<Track> parseCatalogSearch(JNIEnv* env,const std::string& source,int limit=5000) {
    std::vector<Track> tracks;
    jobject root=makeJson(env,source);
    if(!root)return tracks;
    jobject array=optArray(env,root,"tracks");
    if(array) {
        jclass cls=env->FindClass("org/json/JSONArray");
        jmethodID size=cls?env->GetMethodID(cls,"length","()I"):nullptr;
        jmethodID item=cls?env->GetMethodID(cls,"optJSONObject","(I)Lorg/json/JSONObject;"):nullptr;
        jint count=size?env->CallIntMethod(array,size):0;
        if(clearException(env,"Catalog results count"))count=0;
        for(jint i=0;item && i<std::min(count,limit);i++) {
            jobject object=env->CallObjectMethod(array,item,i);
            if(clearException(env,"Catalog result")||!object)continue;
            Track song;
            song.id=optString(env,object,"id");
            song.title=optString(env,object,"title");
            song.artist=optString(env,object,"artist");
            song.art=optString(env,object,"art");song.album=optString(env,object,"album");song.kind=optString(env,object,"kind");song.artistId=optString(env,object,"artistId");song.albumId=optString(env,object,"albumId");
            if(!song.id.empty()&&!song.title.empty())tracks.push_back(std::move(song));
            env->DeleteLocalRef(object);
        }
        if(cls)env->DeleteLocalRef(cls);
        env->DeleteLocalRef(array);
    }
    env->DeleteLocalRef(root);
    return tracks;
}

bool registerCover(JNIEnv* env,const std::string& url,const std::string& id,const std::string& localBytes={}){
    if(localBytes.empty()&&(url.rfind("https://",0)!=0 || url.size()>2048))return false;
    const std::string raw=localBytes.empty()?getHttp(env,url):localBytes;
    if(raw.empty() || raw.size()>750000)return false;
    const int dimension=lm_world3d::needsHoloCover(url)?lyra_world_music::coverSourceDimension:lyra_world_music::coverThumbnailDimension;
    jbyteArray bytes=env->NewByteArray(static_cast<jsize>(raw.size()));
    if(!bytes)return false;
    env->SetByteArrayRegion(bytes,0,static_cast<jsize>(raw.size()),reinterpret_cast<const jbyte*>(raw.data()));
    jclass decoder=env->FindClass("android/graphics/BitmapFactory");
    jmethodID decode=decoder?env->GetStaticMethodID(decoder,"decodeByteArray","([BII)Landroid/graphics/Bitmap;"):nullptr;
    jobject bitmap=decode?env->CallStaticObjectMethod(decoder,decode,bytes,0,static_cast<jint>(raw.size())):nullptr;
    bool okay=!clearException(env,"BitmapFactory decode") && bitmap!=nullptr;
    if(decoder)env->DeleteLocalRef(decoder);
    env->DeleteLocalRef(bytes);
    if(!okay)return false;
    jclass bmp=env->FindClass("android/graphics/Bitmap");
    jmethodID scale=bmp?env->GetStaticMethodID(bmp,"createScaledBitmap","(Landroid/graphics/Bitmap;IIZ)Landroid/graphics/Bitmap;"):nullptr;
    jobject reduced=scale?env->CallStaticObjectMethod(bmp,scale,bitmap,dimension,dimension,JNI_TRUE):nullptr;
    okay=!clearException(env,"scale cover") && reduced!=nullptr;
    jmethodID recycle=bmp?env->GetMethodID(bmp,"recycle","()V"):nullptr;
    clearException(env,"cover recycle method");
    if(recycle&&(!reduced||!env->IsSameObject(bitmap,reduced))){env->CallVoidMethod(bitmap,recycle);clearException(env,"recycle original cover");}
    env->DeleteLocalRef(bitmap);
    if(!okay){if(reduced)env->DeleteLocalRef(reduced);if(bmp)env->DeleteLocalRef(bmp);return false;}
    jintArray pixels=env->NewIntArray(dimension*dimension);
    jmethodID getPixels=bmp?env->GetMethodID(bmp,"getPixels","([IIIIIII)V"):nullptr;
    if(pixels && getPixels)env->CallVoidMethod(reduced,getPixels,pixels,0,dimension,0,0,dimension,dimension);
    okay=pixels && getPixels && !clearException(env,"getPixels");
    std::vector<unsigned char> rgba(dimension*dimension*4);
    if(okay){
        std::vector<jint> argb(dimension*dimension);
        env->GetIntArrayRegion(pixels,0,dimension*dimension,argb.data());
        okay=!clearException(env,"cover pixels");
        if(okay)for(int i=0;i<dimension*dimension;i++){
            uint32_t pixel=static_cast<uint32_t>(argb[static_cast<size_t>(i)]);
            rgba[static_cast<size_t>(i)*4+0]=static_cast<unsigned char>((pixel>>16)&255);
            rgba[static_cast<size_t>(i)*4+1]=static_cast<unsigned char>((pixel>>8)&255);
            rgba[static_cast<size_t>(i)*4+2]=static_cast<unsigned char>(pixel&255);
            rgba[static_cast<size_t>(i)*4+3]=static_cast<unsigned char>((pixel>>24)&255);
        }
        // Preloader images have no clip-path primitive. Bake smooth rounded
        // corners into the registered cover so large 1:1 artwork remains clean.
        if(okay){
            const float radius=dimension*(22.f/192.f);
            for(int y=0;y<dimension;++y)for(int x=0;x<dimension;++x){
                const float dx=x<radius?radius-x:(x>dimension-1-radius?x-(dimension-1-radius):0.f);
                const float dy=y<radius?radius-y:(y>dimension-1-radius?y-(dimension-1-radius):0.f);
                if(dx<=0.f||dy<=0.f)continue;
                const float coverage=std::clamp(radius+.5f-std::sqrt(dx*dx+dy*dy),0.f,1.f);
                auto& alpha=rgba[(static_cast<size_t>(y)*dimension+x)*4+3];
                alpha=static_cast<unsigned char>(std::round(float(alpha)*coverage));
            }
        }
    }
    if(pixels)env->DeleteLocalRef(pixels);
    if(recycle){env->CallVoidMethod(reduced,recycle);clearException(env,"recycle scaled cover");}
    env->DeleteLocalRef(reduced);
    if(bmp)env->DeleteLocalRef(bmp);
    if(okay){
        // Preserve the existing 96x96 palette/UI contract; only the hologram uses the 192px source.
        if(dimension==lyra_world_music::coverSourceDimension){
            lm_world3d::rememberHoloCover(url,rgba,dimension);
            rgba=lyra_world_music::thumbnail(rgba,dimension);
        }
        lm_oreui::rememberPalette(url,rgba);
    }
    // Palette-only extraction is independent of launcher texture slots.
    return okay && (id.empty()||pl::modmenu::registerImage(id,rgba,96,96));
}

class AndroidPlayer {
    jobject player_ = nullptr;
    jobject echo_ = nullptr;
    jobject equalizer_ = nullptr;
    jobject reverb_ = nullptr;
    std::string playableUrl_;
    int volume_ = 75;
    int environment_ = 0;
    void releasePlayer(JNIEnv* env,jobject& object,const char* label){
        if(!object)return;
        jclass cls=env->GetObjectClass(object);
        auto release=env->GetMethodID(cls,"release","()V");
        if(release)env->CallVoidMethod(object,release);
        clearException(env,label);env->DeleteLocalRef(cls);
        env->DeleteGlobalRef(object);object=nullptr;
    }
    void releaseEffect(JNIEnv* env,jobject& effect,const char* label){
        if(!effect)return;
        jclass cls=env->GetObjectClass(effect);
        auto releaseFx=env->GetMethodID(cls,"release","()V");
        if(releaseFx)env->CallVoidMethod(effect,releaseFx);
        clearException(env,label);env->DeleteLocalRef(cls);
        env->DeleteGlobalRef(effect);effect=nullptr;
    }
    void releaseEnvironmentEffects(JNIEnv* env){
        releasePlayer(env,echo_,"cave PCM echo release");
        if(player_){
            jclass media=env->GetObjectClass(player_);
            auto attach=env->GetMethodID(media,"attachAuxEffect","(I)V");
            auto send=env->GetMethodID(media,"setAuxEffectSendLevel","(F)V");
            if(attach)env->CallVoidMethod(player_,attach,0);
            if(send)env->CallVoidMethod(player_,send,0.f);
            clearException(env,"MediaPlayer clear environment effect");
            env->DeleteLocalRef(media);
        }
        releaseEffect(env,equalizer_,"Equalizer release");
        releaseEffect(env,reverb_,"EnvironmentalReverb release");
    }
public:
    ~AndroidPlayer() = default;
    void release(JNIEnv* env) {
        releaseEnvironmentEffects(env);
        environment_=0;
        if (!player_) return;
        jclass cls = env->GetObjectClass(player_);
        jmethodID release = env->GetMethodID(cls, "release", "()V");
        if (release) env->CallVoidMethod(player_, release);
        clearException(env, "MediaPlayer release");
        env->DeleteLocalRef(cls);
        env->DeleteGlobalRef(player_);
        player_ = nullptr;
        playableUrl_.clear();
    }
    bool startUrl(JNIEnv* env, const std::string& url, int volume,
                  bool trustedFirstParty=false) {
        release(env);
        const std::string playableUrl=trustedFirstParty&&
            (url.rfind("https://",0)==0||url.rfind("/",0)==0)?
            url:resolveStreamUrl(env,url);
        if(playableUrl.empty())return false;
        jclass cls = env->FindClass("android/media/MediaPlayer");
        if (!cls || clearException(env, "MediaPlayer class")) return false;
        jmethodID ctor = env->GetMethodID(cls, "<init>", "()V");
        jobject local = ctor ? env->NewObject(cls, ctor) : nullptr;
        if (!local || clearException(env, "MediaPlayer ctor")) { env->DeleteLocalRef(cls); return false; }
        player_ = env->NewGlobalRef(local);
        env->DeleteLocalRef(local);
        jmethodID setAudioStreamType = env->GetMethodID(cls, "setAudioStreamType", "(I)V");
        jmethodID setDataSource = env->GetMethodID(cls, "setDataSource", "(Ljava/lang/String;)V");
        jmethodID prepare = env->GetMethodID(cls, "prepare", "()V");
        jmethodID start = env->GetMethodID(cls, "start", "()V");
        jstring jurl = toJava(env, playableUrl);
        if (setAudioStreamType) env->CallVoidMethod(player_, setAudioStreamType, 3); // STREAM_MUSIC
        if (setDataSource && jurl) env->CallVoidMethod(player_, setDataSource, jurl);
        bool ok = !clearException(env, "setDataSource") && prepare && start;
        if (ok) env->CallVoidMethod(player_, prepare); // blocking: isolated from game main thread
        ok = ok && !clearException(env, "prepare");
        if (ok) env->CallVoidMethod(player_, start);
        ok = ok && !clearException(env, "start");
        if (jurl) env->DeleteLocalRef(jurl);
        env->DeleteLocalRef(cls);
        if (!ok) release(env);
        if (ok) {playableUrl_=playableUrl;setVolume(env, volume);}
        return ok;
    }
    bool isPlaying(JNIEnv* env) {
        if (!player_) return false;
        jclass cls = env->GetObjectClass(player_);
        jmethodID fn = env->GetMethodID(cls, "isPlaying", "()Z");
        jboolean playing = fn ? env->CallBooleanMethod(player_, fn) : JNI_FALSE;
        if (clearException(env, "isPlaying")) playing = JNI_FALSE;
        env->DeleteLocalRef(cls);
        return playing == JNI_TRUE;
    }
    void toggle(JNIEnv* env) {
        if (!player_) return;
        jclass cls = env->GetObjectClass(player_);
        const bool playing = isPlaying(env);
        jmethodID fn = env->GetMethodID(cls, playing ? "pause" : "start", "()V");
        if (fn) env->CallVoidMethod(player_, fn);
        if(echo_){
            jclass echoClass=env->GetObjectClass(echo_);
            if(!playing){
                auto seekTo=env->GetMethodID(echoClass,"seekTo","(I)V");
                auto start=env->GetMethodID(echoClass,"start","()V");
                if(seekTo)env->CallVoidMethod(echo_,seekTo,std::max(0,position(env)-135));
                if(start)env->CallVoidMethod(echo_,start);
            }else{
                auto pause=env->GetMethodID(echoClass,"pause","()V");
                if(pause)env->CallVoidMethod(echo_,pause);
            }
            env->DeleteLocalRef(echoClass);
        }
        clearException(env, "toggle");
        env->DeleteLocalRef(cls);
    }
    int position(JNIEnv* env) {
        if (!player_) return 0;
        jclass cls = env->GetObjectClass(player_);
        jmethodID fn = env->GetMethodID(cls, "getCurrentPosition", "()I");
        jint pos = fn ? env->CallIntMethod(player_, fn) : 0;
        if (clearException(env, "position")) pos = 0;
        env->DeleteLocalRef(cls);
        return std::max(0, static_cast<int>(pos));
    }
    void setVolume(JNIEnv* env, int volume) {
        volume_=std::clamp(volume,0,100);
        if (!player_) return;
        jclass cls = env->GetObjectClass(player_);
        jmethodID fn = env->GetMethodID(cls, "setVolume", "(FF)V");
        const float v = std::clamp(volume, 0, 100) / 100.f;
        if (fn) env->CallVoidMethod(player_, fn, v, v);
        if(echo_){
            jclass echoClass=env->GetObjectClass(echo_);
            auto echoVolume=env->GetMethodID(echoClass,"setVolume","(FF)V");
            if(echoVolume)env->CallVoidMethod(echo_,echoVolume,v*.24f,v*.24f);
            env->DeleteLocalRef(echoClass);
        }
        clearException(env, "volume");
        env->DeleteLocalRef(cls);
    }
    void setEnvironment(JNIEnv* env,int environment){
        environment=std::clamp(environment,0,2);
        if(environment==environment_&&
           (environment==0||(equalizer_&&reverb_)))return;
        releaseEnvironmentEffects(env);
        environment_=environment;if(!player_||environment==0)return;
        jclass media=env->GetObjectClass(player_);
        auto sessionFn=env->GetMethodID(media,"getAudioSessionId","()I");
        auto attach=env->GetMethodID(media,"attachAuxEffect","(I)V");
        auto send=env->GetMethodID(media,"setAuxEffectSendLevel","(F)V");
        const int session=sessionFn?env->CallIntMethod(player_,sessionFn):0;
        if(session<=0||clearException(env,"MediaPlayer audio session")){
            env->DeleteLocalRef(media);return;
        }

        jclass eq=env->FindClass("android/media/audiofx/Equalizer");
        auto eqCtor=eq?env->GetMethodID(eq,"<init>","(II)V"):nullptr;
        jobject localEq=eqCtor?env->NewObject(eq,eqCtor,0,session):nullptr;
        if(localEq&&!clearException(env,"Equalizer create")){
            equalizer_=env->NewGlobalRef(localEq);
            auto enable=env->GetMethodID(eq,"setEnabled","(Z)I");
            auto count=env->GetMethodID(eq,"getNumberOfBands","()S");
            auto rangeFn=env->GetMethodID(eq,"getBandLevelRange","()[S");
            auto center=env->GetMethodID(eq,"getCenterFreq","(S)I");
            auto set=env->GetMethodID(eq,"setBandLevel","(SS)V");
            const short bands=count?env->CallShortMethod(equalizer_,count):0;
            short limits[2]{-1500,1500};
            auto range=rangeFn?reinterpret_cast<jshortArray>(env->CallObjectMethod(equalizer_,rangeFn)):nullptr;
            if(range&&env->GetArrayLength(range)>=2)env->GetShortArrayRegion(range,0,2,limits);
            if(range)env->DeleteLocalRef(range);
            for(short band=0;set&&band<bands;++band){
                const int hz=center?env->CallIntMethod(equalizer_,center,band)/1000:band*1000;
                int requested=0;
                if(environment==2){
                    if(hz<250)requested=600;
                    else if(hz<800)requested=250;
                    else if(hz<2000)requested=-350;
                    else if(hz<4000)requested=-1250;
                    else requested=-2300;
                }else requested=hz<250?220:hz<1000?100:hz>6000?-280:0;
                const short level=static_cast<short>(std::clamp(requested,
                    static_cast<int>(limits[0]),static_cast<int>(limits[1])));
                env->CallVoidMethod(equalizer_,set,band,level);
            }
            if(enable)env->CallIntMethod(equalizer_,enable,JNI_TRUE);
        }
        if(localEq)env->DeleteLocalRef(localEq);
        if(eq)env->DeleteLocalRef(eq);
        clearException(env,"Equalizer configure");

        jclass rv=env->FindClass("android/media/audiofx/EnvironmentalReverb");
        auto rvCtor=rv?env->GetMethodID(rv,"<init>","(II)V"):nullptr;
        jobject localRv=rvCtor?env->NewObject(rv,rvCtor,0,0):nullptr;
        if(localRv&&!clearException(env,"EnvironmentalReverb create")){
            reverb_=env->NewGlobalRef(localRv);
            auto setShort=[&](const char* name,short value){
                auto method=env->GetMethodID(rv,name,"(S)V");
                if(method)env->CallVoidMethod(reverb_,method,value);
            };
            auto setInt=[&](const char* name,int value){
                auto method=env->GetMethodID(rv,name,"(I)V");
                if(method)env->CallVoidMethod(reverb_,method,value);
            };
            const bool underwater=environment==2;
            setShort("setRoomLevel",underwater?-2200:-250);
            setShort("setRoomHFLevel",underwater?-6500:-700);
            setInt("setDecayTime",underwater?650:3400);
            setShort("setDecayHFRatio",underwater?250:900);
            setShort("setReflectionsLevel",underwater?-2400:200);
            setInt("setReflectionsDelay",underwater?12:38);
            setShort("setReverbLevel",underwater?-1800:900);
            setInt("setReverbDelay",underwater?18:65);
            setShort("setDiffusion",underwater?650:1000);
            setShort("setDensity",underwater?700:1000);
            auto enable=env->GetMethodID(rv,"setEnabled","(Z)I");
            auto getId=env->GetMethodID(rv,"getId","()I");
            if(enable)env->CallIntMethod(reverb_,enable,JNI_TRUE);
            const int id=getId?env->CallIntMethod(reverb_,getId):0;
            if(id>0&&attach)env->CallVoidMethod(player_,attach,id);
            if(id>0&&send)env->CallVoidMethod(player_,send,underwater?.16f:1.f);
        }
        if(localRv)env->DeleteLocalRef(localRv);
        if(rv)env->DeleteLocalRef(rv);
        clearException(env,"EnvironmentalReverb configure");
        env->DeleteLocalRef(media);
        if(environment==1&&!playableUrl_.empty()){
            // A quiet delayed copy is an early reflection in the actual PCM
            // playback path. It remains audible in internal screen recordings
            // that omit Android auxiliary effects; EnvironmentalReverb supplies
            // the longer decay when the device supports it.
            jclass cls=env->FindClass("android/media/MediaPlayer");
            auto ctor=cls?env->GetMethodID(cls,"<init>","()V"):nullptr;
            jobject local=ctor?env->NewObject(cls,ctor):nullptr;
            if(local&&!clearException(env,"cave echo ctor")){
                echo_=env->NewGlobalRef(local);
                auto stream=env->GetMethodID(cls,"setAudioStreamType","(I)V");
                auto source=env->GetMethodID(cls,"setDataSource","(Ljava/lang/String;)V");
                auto prepare=env->GetMethodID(cls,"prepare","()V");
                auto seekTo=env->GetMethodID(cls,"seekTo","(I)V");
                auto volume=env->GetMethodID(cls,"setVolume","(FF)V");
                auto start=env->GetMethodID(cls,"start","()V");
                jstring url=toJava(env,playableUrl_);
                if(stream)env->CallVoidMethod(echo_,stream,3);
                if(source&&url)env->CallVoidMethod(echo_,source,url);
                if(prepare)env->CallVoidMethod(echo_,prepare);
                if(!clearException(env,"cave echo prepare")){
                    const int behind=std::max(0,position(env)-135);
                    if(seekTo)env->CallVoidMethod(echo_,seekTo,behind);
                    const float level=(volume_/100.f)*.24f;
                    if(volume)env->CallVoidMethod(echo_,volume,level,level);
                    if(start&&isPlaying(env))env->CallVoidMethod(echo_,start);
                    clearException(env,"cave echo start");
                }else releasePlayer(env,echo_,"cave echo cleanup");
                if(url)env->DeleteLocalRef(url);
            }
            if(local)env->DeleteLocalRef(local);
            if(cls)env->DeleteLocalRef(cls);
        }
    }
    int duration(JNIEnv* env) {
        if(!player_) return 0;
        jclass cls=env->GetObjectClass(player_);
        jmethodID m=env->GetMethodID(cls,"getDuration","()I");
        jint n=m?env->CallIntMethod(player_,m):0;
        if(clearException(env,"duration")) n=0;
        env->DeleteLocalRef(cls);
        return std::max(0,static_cast<int>(n));
    }
    void seek(JNIEnv* env,int ms) {
        if(!player_)return;
        jclass cls=env->GetObjectClass(player_);
        jmethodID m=env->GetMethodID(cls,"seekTo","(I)V");
        if(m)env->CallVoidMethod(player_,m,std::max(0,ms));
        if(echo_){
            jclass echoClass=env->GetObjectClass(echo_);
            auto echoSeek=env->GetMethodID(echoClass,"seekTo","(I)V");
            if(echoSeek)env->CallVoidMethod(echo_,echoSeek,std::max(0,ms-135));
            env->DeleteLocalRef(echoClass);
        }
        clearException(env,"seek");
        env->DeleteLocalRef(cls);
    }

};


// Embedded audio commands run on Java's dedicated player looper. Only the mod worker
// owns this adapter; the legacy MediaPlayer path remains available for fallback.
class HybridPlayer {
    lm_embedded::Engine& engine_;
    AndroidPlayer legacy_;
    bool embedded_=false;
    std::string state_="idle",backend_,source_,error_;
    int pos_=0,dur_=0,env_=0,quality_=-1,analysisHz_=-1;
    std::string bands_;
    bool playing_=false,dsp_=false,norm_=false,meter_=false,buffering_=false;
    float intensity_=0;
    lm_lyrics_visualizer::Signal visualSignal_{};
    bool spectrumAvailable_=false;float bass_=0,mid_=0,treble_=0,onset_=0,bpm_=0,confidence_=0,energy_=0;uint64_t beats_=0;int spectrumAge_=1000,beatAge_=-1;float offlineAhead_=-1.f;lyra_music_signal::FrameAge spectrumClock_{};
    std::string cmd(const std::string& body){return engine_.call("playback",body);}
    static const char* yes(bool v){return v?"true":"false";}
public:
    explicit HybridPlayer(lm_embedded::Engine& e):engine_(e){}
    bool embedded()const{return embedded_;}
    bool pending()const{return embedded_&&(state_=="loading"||buffering_);}
    bool failed()const{return embedded_&&state_=="error";}
    bool ended()const{return embedded_&&state_=="ended";}
    bool ready()const{return embedded_&&(state_=="ready"||state_=="paused");}
    bool loadedPaused()const{return embedded_&&(state_=="paused"||state_=="ready");}
    bool dsp()const{return embedded_&&dsp_;}
    float intensity()const{return embedded_?intensity_:0.f;}
    bool spectrumAvailable()const{return embedded_&&playing_&&!buffering_&&spectrumAvailable_&&spectrumAge_<=350&&visualSignal_.valid;}
    void publishSpectrum()const{lm_world3d::publishVisualSignal(visualSignal_);lm_world3d::publishSpectrum(bass_,mid_,treble_,onset_,bpm_,confidence_,beats_,energy_,spectrumAge_,offlineAhead_,beatAge_);}
    const std::string& backend()const{return backend_;}
    const std::string& resolveError()const{return error_;}
    bool externalAudio()const{return embedded_&&source_=="Extension";}
    void poll(JNIEnv* e){
        if(!embedded_)return;
        lyra_perf::Scope timing(lyra_perf::Audio);
        const int tier=lm_lyrics_fx::qualityTier(lm_world3d::lyricQualityProfile.load(),lm_world3d::lyricFxQuality.load());
        const int pressure=lm_world3d::effectivePressure();
        const int hz=meter_?std::array<int,4>{15,20,30,45}[size_t(std::clamp(tier-pressure,0,3))]:0;
        if(hz!=analysisHz_&&cmd("{\"cmd\":\"analysisRate\",\"hz\":"+std::to_string(hz)+"}")=="ok")analysisHz_=hz;
        spectrumAvailable_=false;
        auto body=cmd("{\"cmd\":\"status\"}");if(body.empty()){state_="error";playing_=false;return;}
        auto j=makeJson(e,body);if(!j)return;
        auto st=optString(e,j,"state");if(!st.empty())state_=st;
        backend_=optString(e,j,"backend");source_=optString(e,j,"source");error_=optString(e,j,"error");if(error_.size()>240)error_.resize(240);buffering_=optString(e,j,"buffering")=="true";playing_=optString(e,j,"playing")=="true";dsp_=optString(e,j,"dsp")=="true";
        try{pos_=std::max(0,std::stoi(optString(e,j,"position")));dur_=std::max(0,std::stoi(optString(e,j,"duration")));}catch(...){}
        try{intensity_=std::clamp(std::stof(optString(e,j,"intensity")),0.f,1.f);}catch(...){intensity_=0.f;}
        spectrumAvailable_=optString(e,j,"spectrumAvailable")=="true";
        spectrumAge_=1000;beatAge_=-1;offlineAhead_=-1.f;
        try{spectrumAge_=spectrumClock_.update(std::stoull(optString(e,j,"spectrumStamp")),std::stoi(optString(e,j,"spectrumAgeMs")),uint64_t(lm_world3d::nowMs()));offlineAhead_=std::stof(optString(e,j,"offlineEnergyAhead"));beatAge_=std::stoi(optString(e,j,"beatAgeMs"));}catch(...){}
        visualSignal_=spectrumAvailable_?lm_lyrics_visualizer::decode(optString(e,j,"bands"),optString(e,j,"trace")):lm_lyrics_visualizer::Signal{};
        if(spectrumAvailable_)try{bass_=std::stof(optString(e,j,"bass"));mid_=std::stof(optString(e,j,"mid"));treble_=std::stof(optString(e,j,"treble"));onset_=std::stof(optString(e,j,"onset"));bpm_=std::stof(optString(e,j,"bpm"));confidence_=std::stof(optString(e,j,"confidence"));beats_=std::stoull(optString(e,j,"beatCount"));energy_=std::stof(optString(e,j,"energy"));}catch(...){spectrumAvailable_=false;}
        e->DeleteLocalRef(j);
    }
    bool startEmbedded(JNIEnv* e,const std::string& id,int vol,int resume,bool media3,bool fade,int sec,bool norm,bool meter,const std::string& localPath={},const std::string& extensionSlots="[]"){
        if(localPath.empty()&&(id.size()!=11||id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos))return false;
        std::string body="{\"cmd\":\"start\",\"id\":"+jsonQuoted(id)+",\"localPath\":"+jsonQuoted(localPath)+",\"volume\":"+std::to_string(vol)+",\"seek\":"+std::to_string(resume)+
            ",\"media3\":"+yes(media3)+",\"fade\":"+yes(fade)+",\"seconds\":"+std::to_string(sec)+",\"normalize\":"+yes(norm)+",\"meter\":"+yes(meter)+",\"environment\":"+std::to_string(env_)+",\"extensions\":"+extensionSlots+"}";
        if(cmd(body)!="ok")return false;
        spectrumClock_.invalidate();lm_world3d::invalidateSpectrum();legacy_.release(e);embedded_=true;state_="loading";source_.clear();buffering_=false;playing_=false;pos_=dur_=0;norm_=norm;meter_=meter;return true;
    }
    bool startUrl(JNIEnv* e,const std::string& url,int vol,bool trusted=false){release(e);return legacy_.startUrl(e,url,vol,trusted);}
    void release(JNIEnv* e){if(embedded_)cmd("{\"cmd\":\"stop\"}");spectrumClock_.invalidate();lm_world3d::invalidateSpectrum();quality_=analysisHz_=-1;bands_.clear();embedded_=false;state_="idle";playing_=dsp_=false;pos_=dur_=0;legacy_.release(e);}
    bool isPlaying(JNIEnv* e){return embedded_?playing_:legacy_.isPlaying(e);}
    int position(JNIEnv* e){return embedded_?pos_:legacy_.position(e);}
    int duration(JNIEnv* e){return embedded_?dur_:legacy_.duration(e);}
    void toggle(JNIEnv* e){if(embedded_){spectrumClock_.invalidate();lm_world3d::invalidateSpectrum();cmd("{\"cmd\":\"toggle\"}");}else legacy_.toggle(e);}
    void seek(JNIEnv* e,int ms){if(embedded_){spectrumClock_.invalidate();lm_world3d::invalidateSpectrum();cmd("{\"cmd\":\"seek\",\"value\":"+std::to_string(std::max(0,ms))+"}");}else legacy_.seek(e,ms);}
    void setVolume(JNIEnv* e,int vol){if(embedded_)cmd("{\"cmd\":\"volume\",\"value\":"+std::to_string(vol)+"}");else legacy_.setVolume(e,vol);}
    void setEnvironment(JNIEnv* e,int env){if(!embedded_)legacy_.setEnvironment(e,env);effects(env,norm_,meter_);}
    void effects(int env,bool norm,bool meter){
        if(env==env_&&norm==norm_&&meter==meter_)return;
        env_=env;norm_=norm;meter_=meter;if(!embedded_)return;
        cmd("{\"cmd\":\"effects\",\"env\":"+std::to_string(env)+",\"normalize\":"+yes(norm)+",\"meter\":"+yes(meter)+"}");
    }
    void tuning(int quality,const std::string& bands){if(quality==quality_&&bands==bands_)return;if(cmd("{\"cmd\":\"tuning\",\"quality\":"+std::to_string(quality)+",\"bands\":"+jsonQuoted(bands)+"}")=="ok"){quality_=quality;bands_=bands;}}
    void prefetch(const std::string& id){if(embedded_)cmd("{\"cmd\":\"prefetch\",\"id\":"+jsonQuoted(id)+"}");}
};

// A lightweight, in-game UI rendered by the official preloader HUD primitives.
// No external LeviLauncher buttons are registered.
std::string shorten(const std::string& value,size_t bytes) {
    if(value.size()<=bytes)return value;
    const size_t n=lm_hud_layout::safePrefix(value,bytes>3?bytes-3:bytes);
    return value.substr(0,n)+"...";
}

/**
 * Loads a Java WebView panel directly from browser.dex bundled in the standalone
 * .levipack. No companion APK is needed. This is experimental and opt-in; it
 * uses Android ActivityThread reflection and cannot assume every launcher
 * exposes an Activity. Never loads arbitrary downloaded dex or a remote APK.
 */
bool openEmbeddedBrowser(JNIEnv* env,const std::filesystem::path& modDir){
    const auto file=modDir/"browser.dex";
    if(!std::filesystem::is_regular_file(file)) {
        __android_log_print(ANDROID_LOG_WARN,TAG,
            "Standalone browser.dex missing from package: %s",file.c_str());
        return false;
    }
    jclass threadClass=env->FindClass("java/lang/Thread");
    if(!threadClass||clearException(env,"WebView Thread"))return false;
    jmethodID current=env->GetStaticMethodID(threadClass,"currentThread",
                                              "()Ljava/lang/Thread;");
    jobject thread=current?env->CallStaticObjectMethod(threadClass,current):nullptr;
    jmethodID getLoader=env->GetMethodID(threadClass,"getContextClassLoader",
                                          "()Ljava/lang/ClassLoader;");
    jobject parent=thread&&getLoader?env->CallObjectMethod(thread,getLoader):nullptr;
    if(clearException(env,"WebView parent class loader")||!parent) {
        if(thread)env->DeleteLocalRef(thread);
        env->DeleteLocalRef(threadClass);
        return false;
    }
    jclass loaderClass=env->FindClass("dalvik/system/DexClassLoader");
    if(!loaderClass||clearException(env,"DexClassLoader")) {
        env->DeleteLocalRef(parent);env->DeleteLocalRef(thread);
        env->DeleteLocalRef(threadClass);return false;
    }
    jmethodID ctor=env->GetMethodID(loaderClass,"<init>",
          "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/ClassLoader;)V");
    jstring dexPath=toJava(env,file.string());
    jstring optimized=toJava(env,modDir.string());
    jobject loader=ctor?env->NewObject(loaderClass,ctor,dexPath,optimized,nullptr,parent):nullptr;
    bool ok=false;
    if(loader && !clearException(env,"WebView DexClassLoader init")){
        jmethodID load=env->GetMethodID(loaderClass,"loadClass",
                                         "(Ljava/lang/String;)Ljava/lang/Class;");
        jstring className=toJava(env,"com.reaaurelis.levimusic.standalone.NativeBrowser");
        jobject loaded=load?env->CallObjectMethod(loader,load,className):nullptr;
        if(loaded && !clearException(env,"WebView loadClass")){
            jclass c=static_cast<jclass>(loaded);
            jmethodID open=env->GetStaticMethodID(c,"open","()V");
            if(open){
                env->CallStaticVoidMethod(c,open);
                ok=!clearException(env,"NativeBrowser.open");
            }else clearException(env,"NativeBrowser.open missing");
            env->DeleteLocalRef(loaded);
        }
        env->DeleteLocalRef(className);
    }else{
        clearException(env,"DexClassLoader init failed");
    }
    if(loader)env->DeleteLocalRef(loader);
    if(dexPath)env->DeleteLocalRef(dexPath);
    if(optimized)env->DeleteLocalRef(optimized);
    env->DeleteLocalRef(loaderClass);
    env->DeleteLocalRef(parent);
    env->DeleteLocalRef(thread);
    env->DeleteLocalRef(threadClass);
    __android_log_print(ok?ANDROID_LOG_INFO:ANDROID_LOG_WARN,TAG,
        "Embedded Android WebView open request %s",ok?"posted":"failed");
    return ok;
}

std::string marqueeTitle(const std::string& value,size_t width,float seconds) {
    std::vector<std::string> symbols;
    for(size_t i=0;i<value.size();) {
        unsigned char c=static_cast<unsigned char>(value[i]);
        size_t n=c<0x80?1:c<0xE0?2:c<0xF0?3:4;
        n=std::min(n,value.size()-i);
        symbols.push_back(value.substr(i,n));i+=n;
    }
    if(symbols.size()<=width)return value;
    size_t offset=static_cast<size_t>(std::max(0.f,seconds*.85f)) % (symbols.size()+7);
    std::string view;
    for(size_t i=0;i<width;i++) {
        size_t index=offset+i;
        view += index<symbols.size()?symbols[index]:" ";
    }
    return view;
}

std::string clockText(int ms) {
    int n=std::max(0,ms/1000);
    return std::to_string(n/60)+":"+(n%60<10?"0":"")+std::to_string(n%60);
}
float lyricTextWidth(std::string_view value,float size){
    float units=0.f;
    for(size_t i=0;i<value.size();){
        const unsigned char lead=static_cast<unsigned char>(value[i]);
        uint32_t cp=lead;size_t bytes=1;
        if((lead&0xE0)==0xC0&&i+1<value.size()){cp=((lead&0x1F)<<6)|(value[i+1]&0x3F);bytes=2;}
        else if((lead&0xF0)==0xE0&&i+2<value.size()){
            cp=((lead&0x0F)<<12)|((value[i+1]&0x3F)<<6)|(value[i+2]&0x3F);bytes=3;
        }else if((lead&0xF8)==0xF0&&i+3<value.size()){
            cp=((lead&7)<<18)|((value[i+1]&0x3F)<<12)|((value[i+2]&0x3F)<<6)|(value[i+3]&0x3F);bytes=4;
        }
        i+=bytes;
        if(cp==' ')units+=.31f;
        else if(cp<128){
            const char ch=static_cast<char>(cp);
            if(std::string("ilI.,'!|:;").find(ch)!=std::string::npos)units+=.29f;
            else if(std::string("MW@#%&").find(ch)!=std::string::npos)units+=.78f;
            else units+=.54f;
        }else if((cp>=0x300&&cp<=0x36f)||(cp>=0xfe00&&cp<=0xfe0f)){
            // Combining marks do not advance the text cursor.
        }else if((cp>=0x3040&&cp<=0x30ff)||(cp>=0x3400&&cp<=0x9fff)||
                 (cp>=0xac00&&cp<=0xd7af)||(cp>=0xff01&&cp<=0xff60))units+=.96f;
        else units+=.68f;
    }
    return units*size;
}
std::string keyName(int code){
    if(code==0)return "Unbound";
    std::string prefix;if(code&1024)prefix+="Ctrl + ";if(code&2048)prefix+="Alt + ";if(code&4096)prefix+="Shift + ";code&=1023;
    if(code>=29&&code<=54)return prefix+char('A'+code-29);
    if(code>=7&&code<=16)return prefix+char('0'+code-7);
    if(code>=131&&code<=142)return prefix+"F"+std::to_string(code-130);
    if(code>=144&&code<=153)return prefix+"Num "+std::to_string(code-144);
    switch(code){case 19:return prefix+"Up";case 20:return prefix+"Down";case 21:return prefix+"Left";case 22:return prefix+"Right";case 55:return prefix+",";case 56:return prefix+".";case 57:case 58:return prefix+"Alt";case 59:case 60:return prefix+"Shift";case 61:return prefix+"Tab";case 62:return prefix+"Space";case 66:return prefix+"Enter";case 67:return prefix+"Backspace";case 68:return prefix+"`";case 69:return prefix+"-";case 70:return prefix+"=";case 71:return prefix+"[";case 72:return prefix+"]";case 73:return prefix+"\\";case 74:return prefix+";";case 75:return prefix+"'";case 76:return prefix+"/";case 85:return prefix+"Media Play/Pause";case 86:return prefix+"Media Stop";case 87:return prefix+"Media Next";case 88:return prefix+"Media Previous";case 92:return prefix+"Page Up";case 93:return prefix+"Page Down";case 111:return prefix+"Esc";case 112:return prefix+"Delete";case 113:case 114:return prefix+"Ctrl";case 115:return prefix+"Caps Lock";case 116:return prefix+"Scroll Lock";case 117:case 118:return prefix+"Meta";case 120:return prefix+"Print Screen";case 121:return prefix+"Pause";case 122:return prefix+"Home";case 123:return prefix+"End";case 124:return prefix+"Insert";case 143:return prefix+"Num Lock";case 154:return prefix+"Num /";case 155:return prefix+"Num *";case 156:return prefix+"Num -";case 157:return prefix+"Num +";case 158:return prefix+"Num .";case 160:return prefix+"Num Enter";}
    return prefix+"Key "+std::to_string(code);
}
struct Rect {
    float x{},y{},w{},h{};
    bool contains(float a,float b)const{return a>=x&&b>=y&&a<=x+w&&b<=y+h;}
};
struct UI {
    float w{},h{},s{},m{};
    Rect mini,outer,left,lyrics,right,close,settings,pair,library,addSong,searchBox,searchGo,repeat,shuffle,prev,play,next,stop,seek,pagePrev,pageNext;
    Rect tabSearch,tabQueue,tabLyrics,tabPlaylist,lyricsFollow,queueNow,queueSaved,savedInput,savedCreate;
    std::vector<Rect> rows;
    bool ok()const{return w>0&&h>0;}
};
struct SettingRow {const char* key;const char* label;int page,low,high;bool toggle;};
inline bool showSettingRow(const SettingRow& row){
    const std::string_view k=row.key;
    // Old keys remain in the ordered preset schema, not in the visible settings.
    if(k=="firstPlacement"||k=="otherPlacement"||k=="lyricsPreset"||k=="lyricGlobalScale"||k=="lyricFontSize"||k=="otherFontSize"||k=="lyricLayoutMode")return false;
    if(k=="lyricScaleAll"&&lm_world3d::lyricScaleMode.load()==1)return false;
    if((k=="lyricScaleFirst"||k=="lyricScaleBack"||k=="lyricScaleFront")&&lm_world3d::lyricScaleMode.load()!=1)return false;
    if(k=="lyricDistanceAll"&&lm_world3d::lyricDistanceMode.load()==1)return false;
    if((k=="lyricDistanceFirst"||k=="lyricDistanceBack"||k=="lyricDistanceFront")&&lm_world3d::lyricDistanceMode.load()!=1)return false;
    if(k=="lyricTrailFollow"&&lm_world3d::lyricTrackingMode.load()!=0)return false;
    if(k=="lyricBelow")return false; // old alias, still restored from saved configurations
    if((k=="lyricV4TravelTime"||k=="lyricV4Distance")&&lm_world3d::lyricV5Dynamic.load())return false;
    if((k=="lyricV5Time"||k=="lyricV5Max")&&!lm_world3d::lyricV5Dynamic.load())return false;
    if(k=="lyricV3Lead"&&!lm_world3d::lyricV3Prediction.load())return false;
    if((k=="lyricV2PreviewOpacity"||k=="lyricV2PreviewDistance")&&!lm_world3d::lyricV2Next.load())return false;
    if((k=="lyricFlightStabilizer"||k=="lyricFlightPreset")&&!lm_world3d::lyricV3Enabled.load())return false;
    if(k=="lyricFlightStabilizer"&&lm_world3d::lyricFlightPreset.load()!=0)return false;
    if(k=="lyricPalette"&&lm_world3d::lyricFxColorMode.load()!=0)return false;
    if(row.page==14&&k!="lyricBeats"&&!lm_world3d::experimentalBeats.load())return false;
    if((k=="lyricIntroStyle"||k=="lyricIntroArtist"||k=="lyricIntroSeconds"||k=="lyricIntroPlacement")&&!lm_world3d::lyricIntro.load())return false;
    if(k=="lyricEndingStyle"&&!lm_world3d::lyricEnding.load())return false;
    if(k=="lyricFocusStrength"&&!lm_world3d::lyricFocusMode.load())return false;
    if(k=="lyricOutlineStrength"&&(lm_world3d::lyricTypography.load()==0||lm_world3d::lyricTypography.load()==3))return false;
    if((k.starts_with("lyricV3")||k.starts_with("lyricV4")||k.starts_with("lyricV5"))&&k!="lyricV3Enabled"&&!lm_world3d::lyricV3Enabled.load())return false;
    return true;
}
constexpr auto quickSettings=std::to_array<SettingRow>({
    {"lyricV2Words","Words per group",13,1,4,false},
    {"lyricV2Chars","East Asian characters per group",13,1,6,false},
    {"lyricV2Phrase","Phrase grouping (line timing)",13,0,1,true},
    {"lyricV2Next","Next line preview",13,0,1,true},
    {"lyricV2PreviewOpacity","Next line opacity (%)",13,10,60,false},
    {"lyricV2PreviewDistance","Next line distance (0.1 block)",13,12,40,false},
    {"lyricV2PreviousOpacity","Previous lyric opacity (%)",13,0,100,false},
    {"lyricV2Lifetime","Extra lyric lifetime (ms)",13,0,1800,false},
    {"lyricV2Persistent","Persistent previous groups",13,0,1,true},
    {"lyricV2Radius","World placement radius (0.1 block)",12,8,40,false},
    {"lyricV3Enabled","Adaptive high-speed placement",16,0,1,true},
    {"lyricV3Mode","Movement adaptation mode",16,0,3,false},
    {"lyricV3Sensitivity","Movement sensitivity (%)",16,0,100,false},
    {"lyricV3Lag","Maximum follow lag (0.1 block)",16,1,10,false},
    {"lyricV3Prediction","Velocity prediction",16,0,1,true},
    {"lyricV3Lead","Prediction lead (ms)",16,0,75,false},
    {"lyricV3Readability","Adaptive readability",16,0,1,true},
    {"lyricV3Budget","Adaptive effect budget",16,0,1,true},
    {"lyricV3Compact","High-speed composition (%)",16,0,100,false},
    {"lyricV4Style","Movement spawn style",16,0,3,false},
    {"lyricV4Forward","Forward spawn distance",16,0,1,true},
    {"lyricV4TravelTime","Forward look-ahead (0.1 sec)",16,1,8,false},
    {"lyricV4Distance","Maximum forward distance (blocks)",16,6,24,false},
    {"lyricV4Near","Minimum readable distance (0.1 block)",16,15,50,false},
    {"lyricV4Spread","Spatial spread (%)",16,100,300,false},
    {"lyricV4Stability","Motion stability (%)",16,0,100,false},
    {"lyricV5Cone","Dynamic cone placement",16,0,1,true},
    {"lyricV5Vertical","Vertical motion adaptation",16,0,1,true},
    {"lyricV5Glide","Glide posture (0 Auto / 1 Standing / 2 Low)",16,0,2,false},
    {"lyricV5Dynamic","Dynamic forward distance",16,0,1,true},
    {"lyricV5Time","Flight look-ahead (0.1 sec)",16,3,12,false},
    {"lyricV5Max","Flight maximum distance (blocks)",16,12,64,false},
    {"lyricV5Angle","Cone full angle (degrees)",16,10,36,false},
    {"lyricV5Depth","Cone depth variation (%)",16,0,100,false},
    {"lyricV5Height","Flight screen height offset (%)",16,-15,15,false},
    {"lyricV5VerticalSpread","Vertical spread (%)",16,60,130,false},
    {"lyricV5Spacing","Minimum lyric spacing (%)",16,0,100,false},
    {"lyricV5Cinematic","Cinematic depth intensity (%)",16,0,100,false},
    {"lyricV5Guardian","Visibility guardian",16,0,1,true},
    {"lyricV5Scale","Dynamic text scaling",16,0,1,true},
    {"lyricV5Debug","Flight debug log",16,0,1,true},
    {"lyricV2Motion","Independent animations",9,0,1,true},
    {"lyricV2Entrance","Entrance animation",9,0,5,false},
    {"lyricV2Idle","Idle animation",9,0,4,false},
    {"lyricV2Exit","Exit animation",9,0,4,false},
    {"lyricV2EntranceMs","Entrance duration (ms)",9,100,1600,false},
    {"lyricV2IdleMs","Idle cycle (ms)",9,250,5000,false},
    {"lyricV2ExitMs","Exit duration (ms)",9,150,1800,false},
    {"lyricV2EntranceStrength","Entrance intensity (%)",9,0,100,false},
    {"lyricV2IdleStrength","Idle intensity (%)",9,0,100,false},
    {"lyricV2ExitStrength","Exit intensity (%)",9,0,100,false},
    {"lyricV2HoldMs","Previous lyric hold (ms)",13,0,1200,false},
    {"lyricV2WordSize","Dynamic word emphasis (%)",13,0,100,false},
    {"lyricV2Rotation","Dynamic rotation (%)",13,0,100,false},
    {"lyricV2Shake","Text shake (%)",10,0,100,false},
    {"lyricV2Pulse","Text impact pulse (%)",10,0,100,false},
    {"lyricV2Echo","Impact echo",10,0,1,true},
    {"lyricV2Glitch","Impact RGB glitch",10,0,1,true},
    {"lyricV2Glow","Impact glow",10,0,1,true},
    {"lyricV2Director","Auto Director composition",14,0,1,true},
    {"lyricV2Preset","Motion preset",11,0,6,false},
    {"worldLyrics3D","3D Floating Lyrics",8,0,1,true},
    {"lyricsOffset","Song lyric offset (ms)",0,-3000,3000,false},
    {"lyricSource","Lyrics source (0 Auto / 1 Local / 2 lrc.red / 3 TTML / 4 LRCLIB / 5 NetEase / 6 QQ / 7 LiriQo / 8 Captions / 9 Unison)",0,0,9,false},
    {"lyricTrailFollow","Legacy tracking: follow and rise",12,0,1,true},
    {"lyricAnimationStyle","3D animation style",9,0,8,false},
    {"lyricExpressiveWords","Expressive word karaoke",9,0,1,true},
    {"lyricExpressiveReactive","Expressive music response",9,0,1,true},
    {"lyricExpressiveStrength","Expressive intensity (%)",9,0,100,false},
    {"lyricExpressiveStyle","Expressive animation",9,0,5,false},
    {"lyricAnimationSpeed","Animation speed (%)",9,50,200,false},
    {"lyricMotionStrength","Motion strength (%)",9,0,100,false},
    {"lyricIdleMotion","Idle motion (new styles)",9,0,1,true},
    {"lyricExitAnimation","Exit animation (new styles)",9,0,1,true},
    {"lyricSmoothTransition","Smooth transitions (new styles)",9,0,1,true},
    {"romanizeLyrics","Romanized subtitles",0,0,1,true},
    {"hud","Show compact player HUD",3,0,1,true},
    {"hudLyrics","Show HUD lyrics",15,0,1,true},
    {"hudFullKaraoke","Full line karaoke",15,0,1,true},
    {"hudInactiveOpacity","Inactive word opacity (%)",15,10,90,false},
    {"hudHighlightMs","Highlight smoothing (ms)",15,0,500,false},
    {"hudKaraokeStyle","Karaoke style",15,0,3,false},
    {"settingsAdvancedMode","Advanced settings mode",6,0,1,true},
    {"uiLanguage","Language (0 Auto, 1-12)",6,0,12,false},
    {"hudContextLyrics","Previous and next lyric",15,0,1,true},
    {"hudPresetSlot","Custom HUD preset slot",15,1,3,false},
    {"hudPresetSave","Save current HUD to slot",15,0,1,true},
    {"hudPresetApply","Apply HUD preset slot",15,0,1,true},
    {"hudPresetDelete","Delete HUD preset slot",15,0,1,true},
    {"lyricFlightVerticalDamping","Vertical damping (%)",16,0,100,false},
    {"lyricFlightTurnDamping","Turn damping (%)",16,0,100,false},
    {"lyricFlightDepthDamping","Depth damping (%)",16,0,100,false},
    {"lyricElytraBoost","High-speed / Elytra boost (%)",16,0,100,false},
    {"hudLyricWidth","Maximum lyric width (%)",15,30,100,false},
    {"hudLyricPadding","Lyric horizontal padding (%)",15,0,200,false},
    {"hudLyricWrap","Lyric wrapping: Fit / Two lines",15,0,1,false},
    {"hudLyricExitMs","Lyric exit duration (ms)",15,0,1500,false},
    {"hudLyricEmphasis","Active word emphasis (%)",15,0,100,false},
    {"lyricFlightStabilizer","Flight stabilizer (%)",16,0,100,false},
    {"lyricFlightPreset","Stabilizer: Custom / Responsive / Balanced / Cinematic",16,0,3,false},
    {"hudLyricReadingGap","Romanized line spacing (%)",15,60,200,false},
    {"hudLyricMotion","HUD animation: Fade / Slide / Scale / Smooth / Float",15,0,4,false},
    {"hudLyricRomanized","HUD romanized line",15,0,1,true},
    {"hudLyricReadingSize","Romanized size (%)",15,40,100,false},
    {"hudLyricTransition","Lyric transition (ms)",15,0,1000,false},
    {"hudLyricSlide","Lyric slide distance (%)",15,0,100,false},
    {"hudLyricMaxChars","Lyric maximum characters",15,20,100,false},
    {"hudLyricCorner","Lyric background rounding (%)",15,0,100,false},
    {"hudShowEqualizer","HUD equalizer",3,0,1,true},
    {"hudPanelOpacity","HUD panel opacity (%)",3,0,100,false},
    {"hudLyricFree","Independent lyric position",15,0,1,true},
    {"hudLyricX","Lyric horizontal (%)",15,0,100,false},
    {"hudLyricY","Lyric vertical (%)",15,0,100,false},
    {"hudLyricSize","Capsule Size (%)",15,60,200,false},
    {"hudLyricOpacity","Lyric opacity (%)",15,10,100,false},
    {"hudLyricAlign","Lyric alignment: Left / Center / Right",15,0,2,false},
    {"hudLyricColor","Lyric color: White / Aqua / Gold / Rose",15,0,3,false},
    {"hudLyricBackdrop","Lyric background (%)",15,0,100,false},
    {"hudLyricOutline","Lyric outline (%)",15,0,100,false},
    {"hudShowCover","HUD cover artwork",3,0,1,true},
    {"hudShowArtist","HUD artist name",3,0,1,true},
    {"hudShowProgress","HUD progress bar",3,0,1,true},
    {"hudLyricPosition","HUD lyric: Up L / Up R / Lower L / Lower R",15,0,3,false},
    {"animation","Smooth animation",3,0,1,true},
    {"lyricDistance","First-person distance (0.1 block)",12,12,120,false},
    {"lyricHeight","First-person height (0.1 block)",12,0,30,false},
    {"lyricVerticalRange","First-person vertical range (0.1 block)",12,0,15,false},
    {"lyricGlobalScale","3D Lyrics Size (%)",12,50,200,false},
    {"lyricFontSize","Text size (%)",1,60,200,false},
    {"lyricScatterFov","First-person scatter FOV (degrees)",12,0,140,false},
    {"firstPlacement","Legacy layout: grid / fan / stagger",1,0,2,false},
    {"otherDistance","Third-person distance (0.1 block)",12,12,120,false},
    {"otherHeight","Third-person height (0.1 block)",12,0,40,false},
    {"otherVerticalRange","Third-person vertical range (0.1 block)",12,0,15,false},
    {"otherFontSize","Text size (%)",2,60,200,false},
    {"otherArcSpread","Third-person arc (degrees)",12,60,360,false},
    {"otherPlacement","Legacy layout: arc / ring / scatter",2,0,2,false},
    {"lyricsPreset","Camera layout preset",12,0,5,false},
    {"lyricIntensityPreset","Intensity preset",11,0,5,false},
    {"lyricPresetSlot","Custom preset slot",11,1,3,false},
    {"lyricPresetSave","Save current 3D settings",11,0,1,true},
    {"lyricPresetApply","Apply saved 3D settings",11,0,1,true},
    {"lyricPresetDelete","Delete saved 3D settings",11,0,1,true},
    {"lyricIntro","Song introduction",13,0,1,true},
    {"lyricIntroArtist","Show artist",13,0,1,true},
    {"lyricIntroStyle","Introduction style",13,0,2,false},
    {"lyricIntroSeconds","Intro duration (seconds)",13,1,5,false},
    {"lyricIntroPlacement","Intro placement",13,0,1,false},
    {"lyricInstrumentStyle","Instrumental style",13,0,8,false},
    {"lyricEnding","Song ending",13,0,1,true},
    {"lyricEndingStyle","Ending style",13,0,3,false},
    {"lyricTransitionMs","Transition duration (ms)",13,250,1200,false},
    {"lyricPreview","Preview (8 seconds, idle)",13,0,1,true},
    {"lyricLayoutMode","Layout",12,0,10,false},
    {"lyricPlacementStyle","Layout",12,1,10,false},
    {"lyricSkyDarkness","Lyric background darkness (%)",12,0,40,false},
    {"lyricHoppingNote","Hopping note",12,0,1,true},
    {"lyricScaleMode","Scaling mode",1,0,1,false},
    {"lyricScaleAll","3D Lyrics Size (%)",1,25,600,false},
    {"lyricScaleFirst","First Person Size (%)",1,25,600,false},
    {"lyricScaleBack","Third Person Back Size (%)",1,25,600,false},
    {"lyricScaleFront","Third Person Front Size (%)",1,25,600,false},
    {"lyricDistanceMode","Distance mode",1,0,1,false},
    {"lyricDistanceAll","3D Lyrics Distance (0.1 block)",1,12,120,false},
    {"lyricDistanceFirst","First Person Distance (0.1 block)",1,12,120,false},
    {"lyricDistanceBack","Third Person Back Distance (0.1 block)",1,12,120,false},
    {"lyricDistanceFront","Third Person Front Distance (0.1 block)",1,12,120,false},
    {"lyricAroundPlayer","Third person: surrounding world layout",12,0,1,true},
    {"lyricTypography","Typography",10,0,3,false},
    {"lyricOutlineStrength","Shadow / outline intensity (%)",10,0,100,false},
    {"lyricFocusMode","Lyrics focus",13,0,4,false},
    {"lyricFocusStrength","Focus strength (%)",13,0,100,false},
    {"lyricEnvironment","Environmental lyrics",13,0,1,true},
    {"cineEnabled","Cinematic AFK View",20,0,1,true},
    {"cineDelay","AFK delay (seconds)",20,10,180,false},
    {"cineStyle","Shot family",21,0,4,false},
    {"cineSpeed","Camera speed (%)",21,50,200,false},
    {"cineSmoothing","Camera motion smoothing (%)",26,0,100,false},
    {"cineTransitionMs","Shot transition duration (ms)",25,400,5000,false},
    {"cineDuration","Shot duration (seconds)",23,8,60,false},
    {"cineMusicOnly","Only while playing music",20,0,1,true},
    {"cineResume","Auto Resume",20,0,1,true},
    {"cineFade","Black Fade",25,0,1,true},
    {"cineBars","Cinematic Letterbox",25,0,1,true},
    {"cineBarSize","Letterbox size per edge (%)",25,3,15,false},
    {"cineFadeMs","Fade duration (ms)",25,300,2000,false},
    {"cineRadius","Camera radius (0.1 block)",21,25,50,false},
    {"cineHeight","Height offset (0.1 block)",21,-3,30,false},
    {"cineRoll","Dynamic Camera Roll",21,0,1,true},
    {"cineComposition","Camera composition",23,0,3,false},
    {"cineLyrics","Cinematic 3D Lyrics",24,0,1,true},
    {"cineLyricSize","Cinematic lyric size (%)",24,50,1000,false},
    {"cineLyricAdaptive","Adaptive lyric distance scaling",24,0,1,true},
    {"cineLyricTarget","Target lyric height (% reference)",24,2,12,false},
    {"cineLyricLens","Lyrics lens compensation (match FOV)",24,45,110,false},
    {"cinePlacement","Smart 3D placement (0 Auto, 1 Screen, 2 World, 3 Spatial, 4 Hybrid)",24,0,4,false},
    {"cineWorldChance","World placement probability (%)",24,0,100,false},
    {"cineSpatialSpread","Spatial spread (%)",24,50,150,false},
    {"cineComposeSmooth","Composition smoothing (%)",26,0,100,false},
    {"cineAware","Lyrics-aware camera",23,0,1,true},
    {"cineAudioAware","Audio reactive camera",22,0,1,true},
    {"cineSmartTiming","Smart shot timing",23,0,1,true},
    {"cineDynamics","Camera dynamics (%)",21,0,100,false},
    {"cineDirector","Intelligent director",23,0,1,true},
    {"cineMoodStyle","Cinematic style",23,0,5,false},
    {"cinePredictBeat","Predictive beat tracking",22,0,1,true},
    {"cineOrchestrate","Visual orchestration",23,0,1,true},
    {"cineSmartType","Adaptive 3D typography",24,0,1,true},
    {"cineAdaptiveComposition","Adaptive composition",23,0,1,true},
    {"cineTypography","Intelligent Typography",24,0,1,true},
    {"cineTypeFlyby","Cinematic lyric fly-by",24,0,1,true},
    {"cineTypeSpatial","Spatial word composition",24,0,1,true},
    {"cineTypeMotion","Typography motion intensity (%)",24,0,100,false},
    {"cineTypeProtect","Lyric readability protection",24,0,1,true},
    {"cineDynamicBars","Dynamic letterbox",25,0,1,true},
    {"cineInstrumentDirector","Instrumental director",23,0,1,true},
    {"cineVisualSync","Cinematic visual synchronization",23,0,1,true},
    {"cineFx","Cinematic lyric FX",24,0,1,true},
    {"cineFxScale","Adaptive FX scale",24,0,1,true},
    {"cineFxIntensity","Cinematic FX intensity (%)",24,0,200,false},
    {"cineInstrumentIntensity","Instrumental FX intensity (%)",24,0,200,false},
    {"cineBeatMotion","Beat camera motion (%)",22,0,100,false},
    {"cineBeatDelay","Beat cut delay (ms)",22,0,500,false},
    {"cineProcedural","Procedural camera engine",21,0,1,true},
    {"cineVariation","Procedural variation (%)",21,0,100,false},
    {"cineRhythmRoll","Rhythmic roll (%)",22,0,100,false},
    {"cineBassImpact","Bass impact (%)",22,0,100,false},
    {"cineBeatSway","Beat sway (%)",22,0,100,false},
    {"cineContinuity","Continuous shot transition",26,0,1,true},
    {"cinePredictAim","Predictive camera tracking",26,0,1,true},
    {"cineManual","Manual cinematic mode",20,0,1,true},
    {"cineEnvironmentAware","Environment awareness",23,0,1,true},
    {"cineRollStrength","Roll strength (%)",21,0,100,false},
    {"cineLetterLyrics","Letterbox lyrics",25,0,1,true},
    {"cineLetterSize","Letterbox lyrics size (%)",25,50,150,false},
    {"cineLetterRoman","Romanization size (%)",25,40,100,false},
    {"cineLetterKaraoke","Letterbox karaoke highlight",25,0,1,true},
    {"cineLetterOpacity","Letterbox lyrics opacity (%)",25,20,100,false},
    {"cineLetterDuration","Letterbox duration bar",25,0,1,true},
    {"cineBarBreath","Letterbox beat breath",25,0,1,true},
    {"cineHideHud","Hide Music HUD",25,0,1,true},
    {"cineTrackTransition","Track Transition",25,0,1,true},
    {"cineTrackDuration","Track transition duration (ms)",25,1000,6000,false},
    {"cineTrackCover","Track cover size (%)",25,50,150,false},
    {"cineTrackAmbient","Track ambient intensity (%)",25,0,100,false},
    {"cineTrackStyle","Track transition style (0 Ambient, 1 Zoom, 2 Minimal)",25,0,2,false},
    {"ambientEnvironment","Ambient Environment",17,0,1,true},
    {"specialEnvEnabled","Special Environment (31 song scenes)",17,0,1,true},
    {"specialAnchorMode","Special anchor (0 World, 1 Follow, 2 Orbit)",17,0,2,false},
    {"specialFollowDistance","Special follow distance",17,8,32,false},
    {"specialFestivity","Special festivity (%)",17,0,200,false},
    {"specialGlowLuxury","Special luxury glow (%)",17,0,200,false},
    {"specialIntro","Special grand intro",17,0,1,true},
    {"specialChorusMoment","Special chorus moment",17,0,1,true},
    {"specialFloorReflection","Special floor reflection",17,0,1,true},
    {"specialCoverColor","Special cover color",17,0,1,true},
    {"specialAnimSpeed","Special anim speed (%)",17,25,200,false},
    {"specialDomain","Special domain",17,0,1,true},
    {"specialDomainRadius","Special domain radius (%)",17,50,300,false},
    {"specialHeroDistance","Special hero distance (%)",17,50,300,false},
    {"specialPerimeterWave","Special perimeter wave",17,0,1,true},
    {"specialFootsteps","Special footsteps",17,0,1,true},
    {"ambientStyle","Atmosphere style",17,0,10,false},
    {"ambientComposition","Environment preset",17,0,14,false},
    {"ambientAutoTheme","Environment auto-theme (cave/water)",17,0,1,true},
    {"ambientCaveTheme","Cave theme preset",17,0,14,false},
    {"ambientWaterTheme","Underwater theme preset",17,0,14,false},
    {"ambientLivingBeat","Living Beat ambient",17,0,1,true},
    {"envSakuraEnabled","Sakura Grove",17,0,1,true},
    {"envSakuraDensity","Sakura Grove Petal density (%)",17,0,200,false},
    {"envSakuraSize","Sakura Grove Petal size (%)",17,25,250,false},
    {"envSakuraSpeed","Sakura Grove Wind (%)",17,0,200,false},
    {"envSakuraColor","Sakura Grove Petal color",17,0,5,false},
    {"envSakuraExtra","Sakura Grove Ground petals",17,0,1,true},
    {"envSakuraReactive","Sakura Grove Music reactive",17,0,1,true},
    {"envSakuraColorReact","Sakura Grove Color reaction (%)",17,0,200,false},
    {"envOceanEnabled","Ocean Depths",17,0,1,true},
    {"envOceanDensity","Ocean Depths Bubble density (%)",17,0,200,false},
    {"envOceanSize","Ocean Depths Caustic intensity (%)",17,25,250,false},
    {"envOceanSpeed","Ocean Depths Rise speed (%)",17,0,200,false},
    {"envOceanColor","Ocean Depths Water color",17,0,5,false},
    {"envOceanExtra","Ocean Depths Blue tint",17,0,1,true},
    {"envOceanReactive","Ocean Depths Music reactive",17,0,1,true},
    {"envOceanColorReact","Ocean Depths Color reaction (%)",17,0,200,false},
    {"envEmberEnabled","Ember Volcano",17,0,1,true},
    {"envEmberDensity","Ember Volcano Ember density (%)",17,0,200,false},
    {"envEmberSize","Ember Volcano Ground glow (%)",17,25,250,false},
    {"envEmberSpeed","Ember Volcano Rise speed (%)",17,0,200,false},
    {"envEmberColor","Ember Volcano Ember color",17,0,5,false},
    {"envEmberExtra","Ember Volcano Drifting ash",17,0,1,true},
    {"envEmberReactive","Ember Volcano Bass reactive",17,0,1,true},
    {"envEmberColorReact","Ember Volcano Color reaction (%)",17,0,200,false},
    {"envCrystalEnabled","Crystal Cave",17,0,1,true},
    {"envCrystalDensity","Crystal Cave Crystal count (%)",17,0,200,false},
    {"envCrystalSize","Crystal Cave Glint intensity (%)",17,25,250,false},
    {"envCrystalSpeed","Crystal Cave Rotation speed (%)",17,0,200,false},
    {"envCrystalColor","Crystal Cave Crystal color",17,0,5,false},
    {"envCrystalExtra","Crystal Cave Light drips",17,0,1,true},
    {"envCrystalReactive","Crystal Cave Music reactive",17,0,1,true},
    {"envCrystalColorReact","Crystal Cave Color reaction (%)",17,0,200,false},
    {"envSnowEnabled","Snowfall",17,0,1,true},
    {"envSnowDensity","Snowfall Snow density (%)",17,0,200,false},
    {"envSnowSize","Snowfall Flake size (%)",17,25,250,false},
    {"envSnowSpeed","Snowfall Wind (%)",17,0,200,false},
    {"envSnowColor","Snowfall Snow color",17,0,5,false},
    {"envSnowExtra","Snowfall Frost vignette",17,0,1,true},
    {"envSnowReactive","Snowfall Music reactive",17,0,1,true},
    {"envSnowColorReact","Snowfall Color reaction (%)",17,0,200,false},
    {"envRainEnabled","Rainstorm",17,0,1,true},
    {"envRainDensity","Rainstorm Rain intensity (%)",17,0,200,false},
    {"envRainSize","Rainstorm Rain angle (%)",17,25,250,false},
    {"envRainSpeed","Rainstorm Lightning frequency (%)",17,0,200,false},
    {"envRainColor","Rainstorm Rain color",17,0,5,false},
    {"envRainExtra","Rainstorm Lightning",17,0,1,true},
    {"envRainReactive","Rainstorm Onset reactive",17,0,1,true},
    {"envRainColorReact","Rainstorm Color reaction (%)",17,0,200,false},
    {"envSculkEnabled","Deep Dark Sculk",17,0,1,true},
    {"envSculkDensity","Deep Dark Sculk Soul density (%)",17,0,200,false},
    {"envSculkSize","Deep Dark Sculk Sensor glow (%)",17,25,250,false},
    {"envSculkSpeed","Deep Dark Sculk Pulse speed (%)",17,0,200,false},
    {"envSculkColor","Deep Dark Sculk Soul color",17,0,5,false},
    {"envSculkExtra","Deep Dark Sculk Dark fog",17,0,1,true},
    {"envSculkReactive","Deep Dark Sculk Bass reactive",17,0,1,true},
    {"envSculkColorReact","Deep Dark Sculk Color reaction (%)",17,0,200,false},
    {"envVoidEnabled","End Void",17,0,1,true},
    {"envVoidDensity","End Void Chorus density (%)",17,0,200,false},
    {"envVoidSize","End Void Star size (%)",17,25,250,false},
    {"envVoidSpeed","End Void Drift speed (%)",17,0,200,false},
    {"envVoidColor","End Void Chorus color",17,0,5,false},
    {"envVoidExtra","End Void Void fog",17,0,1,true},
    {"envVoidReactive","End Void Music reactive",17,0,1,true},
    {"envVoidColorReact","End Void Color reaction (%)",17,0,200,false},
    {"envFireflyEnabled","Mangrove Fireflies",17,0,1,true},
    {"envFireflyDensity","Mangrove Fireflies Firefly density (%)",17,0,200,false},
    {"envFireflySize","Mangrove Fireflies Glow size (%)",17,25,250,false},
    {"envFireflySpeed","Mangrove Fireflies Wander speed (%)",17,0,200,false},
    {"envFireflyColor","Mangrove Fireflies Firefly color",17,0,5,false},
    {"envFireflyExtra","Mangrove Fireflies Swamp fog",17,0,1,true},
    {"envFireflyReactive","Mangrove Fireflies Melody reactive",17,0,1,true},
    {"envFireflyColorReact","Mangrove Fireflies Color reaction (%)",17,0,200,false},
    {"ambientCaveEnv","Cave auto environment (0 None, 1 Ember, 2 Crystal, 3 Sculk)",17,0,3,false},
    {"ambientWaterEnv","Underwater auto environment (0 None, 1 Ocean)",17,0,1,false},
    {"ambientNightEnv","Night auto environment (0 None, 1 Fireflies)",17,0,1,false},
    {"accentHue","Accent hue (-1 auto)",17,-1,359,false},
    {"cosmeticPresetSlot","Cosmetic preset slot",17,1,3,false},
    {"cosmeticPresetSave","Save cosmetic preset",17,0,1,true},
    {"cosmeticPresetApply","Apply cosmetic preset",17,0,1,true},
    {"cosmeticPresetDelete","Delete cosmetic preset",17,0,1,true},
    {"hudCardShape","HUD card shape",3,0,2,false},
    {"ambientIntensity","Atmosphere intensity (%)",17,0,100,false},
    {"holoEnabled","Holographic Now Playing",17,0,1,true},
    {"holoStyle","Hologram style",17,0,3,false},
    {"holoResolution","Hologram resolution (Custom)",17,0,4,false},
    {"holoCinematicMode","Cinematic hologram",17,0,2,false},
    {"holoAlways","Always show hologram",17,0,1,true},
    {"holoIntro","World music intro & outro",17,0,1,true},
    {"holoStay","Stay anchored in world",17,0,1,true},
    {"holoFacing","Face camera",17,0,1,true},
    {"holoSize","Hologram size (%)",17,50,150,false},
    {"holoDistance","Hologram distance (0.1 block)",17,25,80,false},
    {"holoHeight","Hologram height (0.1 block)",17,-10,30,false},
    {"holoOpacity","Hologram opacity (%)",17,20,100,false},
    {"holoGlow","Hologram edge glow (%)",17,0,100,false},
    {"holoDuration","Intro duration (seconds)",17,1,20,false},
    {"holoReactive","Music reactivity",17,0,1,true},
    {"ambientGround","Ground Visualizer",17,0,1,true},
    {"ambientGroundMix","Ground intensity (%)",17,0,100,false},
    {"ambientGroundStyle","Ground style",17,0,19,false},
    {"ambientGroundLayers","Ground layers",17,1,4,false},
    {"ambientGroundGlow","Ground glow (%)",17,0,100,false},
    {"ambientGroundFadeDistance","Anchor fade distance (%)",17,100,400,false},
    {"ambientGroundPlacement","Ground placement",17,0,1,false},
    {"ambientGroundOffset","Ground vertical offset (0.1 block)",17,-40,20,false},
    {"ambientAdaptiveGround","Adaptive ground height (Experimental)",17,0,1,true},
    {"ambientTrails","Motion trails",17,0,1,true},
    {"ambientMusicalTrails","Musical Trails",17,0,1,true},
    {"ambientTrailCount","Trail count",17,1,6,false},
    {"ambientTrailRadius","Trail radius (blocks)",17,2,24,false},
    {"ambientTrailLength","Trail length (%)",17,25,200,false},
    {"ambientTrailSize","Trail width (%)",17,25,200,false},
    {"ambientTrailSpeed","Trail speed (%)",17,0,200,false},
    {"ambientTrailIntensity","Trail intensity (%)",17,0,200,false},
    {"ambientColorSeconds","Cover color transition (s)",18,1,10,false},
    {"ambientGroundHeight","Visualizer height (%)",17,25,200,false},
    {"ambientGroundThickness","Visualizer thickness (%)",17,25,200,false},
    {"ambientGroundRotation","Rotation speed (%)",17,0,200,false},
    {"ambientGroundBeat","Beat sensitivity (%)",17,0,200,false},
    {"ambientFlightAura","Flight aura",17,0,1,true},
    {"ambientAuroraStabilizer","Aurora Stabilizer",19,0,1,true},
    {"ambientAuroraContinuity","Aurora Continuity",19,0,1,true},
    {"ambientMotionStabilizer","Spatial Motion Stabilizer",17,0,1,true},
    {"ambientLyricsProtection","Smart Lyrics Protection",17,0,1,true},
    {"ambientGroundHideWater","Hide while swimming",17,0,1,true},
    {"ambientGroundHideGlide","Hide while gliding",17,0,1,true},
    {"ambientGroundHideFlight","Hide during sustained flight",17,0,1,true},
    {"ambientSmoothQuality","Smooth Quality Transition",17,0,1,true},
    {"ambientDensity","Particle density (%)",17,10,100,false},
    {"ambientRadius","Particle radius (%)",17,25,100,false},
    {"ambientAuroraMode","Aurora style (0 Realistic / 1 Classic)",19,0,1,false},
    {"ambientDeepSpaceMode","Deep Space (0 World / 1 Classic)",19,0,1,false},
    {"ambientMeteorMode","Meteor style",19,0,1,false},
    {"ambientAstronomyMode","Constellation style",19,0,1,false},
    {"ambientAstronomyTime","Sky time mode",19,0,2,false},
    {"ambientAstronomyLatitude","Observer latitude (degrees)",19,-90,90,false},
    {"ambientAstronomyLongitude","Observer longitude (degrees)",19,-180,180,false},
    {"ambientAstronomyLines","Constellation lines",19,0,1,true},
    {"ambientAstronomyLineThickness","Line thickness (%)",19,25,300,false},
    {"ambientAstronomyLineOpacity","Line opacity (%)",19,0,100,false},
    {"ambientAstronomyMilkyWay","Milky Way",19,0,1,true},
    {"ambientAstronomyNames","Constellation names",19,0,1,true},
    {"ambientAstronomyBrightness","Star brightness (%)",19,0,200,false},
    {"ambientRealAuroraIntensity","Realistic intensity (%)",19,0,200,false},
    {"ambientRealAuroraThickness","Volume thickness (%)",19,10,300,false},
    {"ambientRealAuroraLength","Curtain length (%)",19,50,200,false},
    {"ambientRealAuroraWidth","Curtain fold width (%)",19,25,150,false},
    {"ambientRealAuroraSpeed","Realistic wave speed (%)",19,0,200,false},
    {"ambientRealAuroraWave","Wave strength (%)",19,0,200,false},
    {"ambientRealAuroraRays","Vertical ray detail (%)",19,0,100,false},
    {"ambientRealAuroraLayers","Realistic layers",19,1,3,false},
    {"ambientRealAuroraGlow","Underside glow (%)",19,0,200,false},
    {"ambientRealAuroraOpacity","Opacity (%)",19,0,100,false},
    {"ambientRealAuroraColor","Realistic color mode",19,0,3,false},
    {"ambientRealAuroraMusic","Realistic music response (%)",19,0,100,false},
    {"ambientRealAuroraVolume","Volumetric Aurora",19,0,1,true},
    {"ambientEnvironmentStable","Environment stabilization",17,0,1,true},
    {"ambientRealAuroraSeed","Realistic generation seed",19,0,9999,false},
    {"ambientRealAuroraDistance","Realistic render distance (blocks)",19,128,768,false},
    {"ambientRealAuroraAltitude","Realistic world altitude (Y)",19,40,400,false},
    {"ambientRealAuroraHeight","Realistic curtain height (blocks)",19,20,200,false},
    {"ambientRealAuroraDensity","Realistic curtain density (%)",19,10,100,false},
    {"ambientAuroraRadius","Aurora radius (%)",19,25,400,false},
    {"ambientSpread","Vertical spread (%)",17,25,100,false},
    {"ambientSize","Particle size (%)",17,50,200,false},
    {"ambientGroundRadius","Ground radius (0.1 block)",17,10,60,false},
    {"resonanceEnabled","Resonance Engine",17,0,1,true},
    {"resonanceMode","Response style",17,0,3,false},
    {"resonanceSensitivity","Resonance beat sensitivity (%)",17,0,100,false},
    {"resonanceIntensity","Resonance intensity (%)",17,0,100,false},
    {"resonanceSmoothing","Resonance smoothing (%)",17,0,100,false},
    {"resonanceBalance","Automatic frequency balance",17,0,1,true},
    {"ambientReactivity","Music reactivity",17,0,1,true},
    {"ambientMusicMode","Music mode: Manual / Adaptive / Hybrid",17,0,2,false},
    {"ambientMusicStrength","Music reaction strength (%)",17,0,200,false},
    {"ambientAtmosphereDirector","Dynamic music atmosphere",17,0,1,true},
    {"ambientAtmosphereStrength","Atmosphere choreography (%)",17,0,100,false},
    {"ambientBeatWaves","Spatial beat waves",17,0,1,true},
    {"ambientMusicSensitivity","Beat sensitivity (%)",17,0,100,false},
    {"ambientMusicSmoothing","Music smoothing (%)",17,0,100,false},
    {"ambientMusicAurora","Classic music response (%)",19,0,100,false},
    {"ambientMusicNebula","Nebula music response (%)",17,0,100,false},
    {"ambientMusicMeteor","Meteor music response (%)",17,0,100,false},
    {"ambientMusicConstellation","Constellation music response (%)",17,0,100,false},
    {"ambientMusicHalo","Halo music response (%)",17,0,100,false},
    {"ambientMusicStream","Stream music response (%)",17,0,100,false},
    {"ambientMusicGround","Ground music response (%)",17,0,100,false},
    {"ambientGlow","Soft glow",17,0,1,true},
    {"ambientStars","Custom: stars",17,0,1,true},
    {"ambientPetals","Custom: petals",17,0,1,true},
    {"ambientFireflies","Custom: fireflies",17,0,1,true},
    {"ambientAurora","Custom: aurora",17,0,1,true},
    {"ambientDust","Custom: stardust",17,0,1,true},
    {"ambientColorMode","Color mode",18,0,2,false},
    {"ambientAuroraColor","Classic Aurora color",19,0,7,false},
    {"ambientNebulaColor","Nebula color",19,0,7,false},
    {"ambientMeteorColor","Meteor color",19,0,7,false},
    {"ambientConstellationColor","Constellation color",19,0,7,false},
    {"ambientHaloColor","Halo color",19,0,7,false},
    {"ambientStreamColor","Stream color",19,0,7,false},
    {"ambientGroundColor","Ground color",17,0,7,false},
    {"ambientVibrancy","Color vibrancy (%)",18,50,150,false},
    {"ambientSaturation","Color saturation (%)",18,25,150,false},
    {"ambientBrightness","Color brightness (%)",18,40,150,false},
    {"ambientAuroraEnabled","Aurora",19,0,1,true},
    {"ambientAuroraHeight","Aurora curtain size (%)",19,25,400,false},
    {"ambientAuroraSpeed","Aurora wave speed (%)",19,0,200,false},
    {"ambientAuroraBrightness","Aurora brightness (%)",19,25,150,false},
    {"ambientAuroraLayers","Aurora layers",19,1,3,false},
    {"ambientNebula","Celestial Nebula",19,0,1,true},
    {"ambientMeteor","Meteor Shower",19,0,1,true},
    {"ambientConstellation","Dynamic Constellation",19,0,1,true},
    {"ambientHaloMode","Halo style (0 Classic / 1 Reworked)",19,0,1,false},
    {"ambientHaloLayers","Halo ring count",19,1,4,false},
    {"ambientHaloWidth","Halo width (%)",19,25,250,false},
    {"ambientStreamMode","Stream style (0 Classic / 1 Reworked)",19,0,1,false},
    {"ambientStreamLayers","Stream lane count",19,1,4,false},
    {"ambientStreamWidth","Stream width (%)",19,25,250,false},
    {"ambientHalo","Astral Halo",19,0,1,true},
    {"ambientStream","Celestial Stream",19,0,1,true},
    {"ambientSkyAltitude","Fixed sky altitude",19,0,1,true},
    {"ambientSkyEnvironment","Environment-aware sky",19,0,1,true},
    {"ambientLivingWind","Procedural wind (%)",17,0,100,false},
    {"ambientLivingAdaptive","Adaptive particle atmosphere",17,0,1,true},
    {"ambientFireflyIntensity","Fireflies intensity (%)",17,0,150,false},
    {"ambientPetalIntensity","Petals intensity (%)",17,0,150,false},
    {"ambientStardustIntensity","Stardust intensity (%)",17,0,150,false},
    {"ambientSpiritIntensity","Spirit Lights intensity (%)",17,0,150,false},
    {"ambientSpiritLights","Custom: Spirit Lights",17,0,1,true},
    {"ambientParticleSpeed","Particle speed (%)",17,25,200,false},
    {"ambientParticleLifetime","Particle lifetime (%)",17,50,200,false},
    {"ambientCelestialIntensity","Celestial intensity (%)",19,10,100,false},
    {"ambientNebulaMix","Nebula intensity (%)",19,0,100,false},
    {"ambientNebulaSpeed","Nebula speed (%)",19,0,200,false},
    {"ambientNebulaDensity","Nebula density (%)",19,10,100,false},
    {"ambientMeteorMix","Meteor intensity (%)",19,0,100,false},
    {"ambientMeteorSpeed","Meteor speed (%)",19,0,200,false},
    {"ambientMeteorDensity","Meteor density (%)",19,10,100,false},
    {"ambientConstellationMix","Constellation intensity (%)",19,0,100,false},
    {"ambientConstellationSpeed","Constellation speed (%)",19,0,200,false},
    {"ambientConstellationDensity","Constellation density (%)",19,10,100,false},
    {"ambientHaloMix","Halo intensity (%)",19,0,100,false},
    {"ambientHaloSpeed","Halo speed (%)",19,0,200,false},
    {"ambientHaloDensity","Halo density (%)",19,10,100,false},
    {"ambientStreamMix","Stream intensity (%)",19,0,100,false},
    {"ambientStreamSpeed","Stream speed (%)",19,0,200,false},
    {"ambientStreamDensity","Stream density (%)",19,10,100,false},
    {"ambientAuroraAltitude","Aurora base altitude (blocks)",19,-20,160,false},
    {"ambientNebulaDepth","Nebula depth (%)",19,50,300,false},
    {"ambientNebulaHeight","Nebula altitude (blocks)",19,-20,160,false},
    {"ambientNebulaRadius","Nebula radius (blocks)",19,8,220,false},
    {"ambientNebulaSize","Nebula size (%)",19,25,400,false},
    {"ambientMeteorHeight","Meteor altitude (blocks)",19,-20,160,false},
    {"ambientMeteorRadius","Meteor radius (blocks)",19,8,220,false},
    {"ambientMeteorSize","Meteor size (%)",19,25,400,false},
    {"ambientConstellationHeight","Constellation altitude (blocks)",19,-20,160,false},
    {"ambientConstellationRadius","Constellation radius (blocks)",19,8,220,false},
    {"ambientConstellationSize","Constellation size (%)",19,25,400,false},
    {"ambientHaloHeight","Halo altitude (blocks)",19,-20,160,false},
    {"ambientHaloRadius","Halo radius (blocks)",19,8,220,false},
    {"ambientHaloSize","Halo size (%)",19,25,400,false},
    {"ambientStreamHeight","Stream altitude (blocks)",19,-20,160,false},
    {"ambientStreamRadius","Stream radius (blocks)",19,8,220,false},
    {"ambientStreamSize","Stream size (%)",19,25,400,false},
    {"lyricTrackingMode","Tracking mode",12,0,4,false},
    {"lyricSpacing","Adaptive spacing (%)",1,0,100,false},
    {"lyricTrackingSmoothness","Tracking smoothness (%)",12,0,100,false},
    {"lyricAntiOverlap","Intelligent anti-overlap",12,0,1,true},
    {"lyricSmartDepth","Smart depth",12,0,1,true},
    {"worldFont","3D font: Minecraft Style / Smooth",8,0,1,false},
    {"lyricPalette","Original palette (0-9)",10,0,9,false},
    {"lyricFxColorMode","Color mode",10,0,6,false},
    {"lyricFxDirection","Gradient direction",10,0,2,false},
    {"lyricFxSpeed","Color transition speed (%)",10,50,200,false},
    {"lyricFxColorA","Custom color A",10,0,8,false},
    {"lyricFxColorB","Custom color B",10,0,8,false},
    {"lyricFxSmoothColor","Smooth album color change",10,0,1,true},
    {"lyricFxGlow","Simulated glow",10,0,1,true},
    {"lyricFxSplit","RGB split",10,0,1,true},
    {"lyricFxParticles","Sparkle particles",10,0,1,true},
    {"lyricFxTrail","Motion trail",10,0,1,true},
    {"lyricFxIntensity","Effects intensity (%)",10,0,100,false},
    {"lyricFxQuality","Effect quality",10,0,3,false},
    {"hudSize","Compact HUD size (%)",3,55,125,false},
    {"hudX","Compact HUD horizontal (%)",3,0,100,false},
    {"hudY","Compact HUD vertical (%)",3,0,100,false},
    {"hudTheme","HUD: Classic / Minimal / Glass / Vinyl / Lyrics / Bar / Neon / Sunset",3,0,7,false},
    {"menuRenderer","Menu renderer: Classic / Modern",3,0,1,false},
    {"performanceMode","Adaptive performance",6,0,1,true},
    {"performanceDiagnostics","Performance diagnostics",6,0,1,true},
    {"performanceReport","Export performance report",6,0,1,true},
    {"globalVisualQuality","Global Visual Quality",6,0,4,false},
    {"uiQualityMode","Modern quality: Auto / Full / Lite / Minimal",6,0,3,false},
    {"engineProfile","Engine: Efficiency / Balanced / Performance",6,0,2,false},
    {"discoveryMode","Discovery: Auto / Music / YouTube",6,0,2,false},
    {"engineWarmup","Engine warm-up",6,0,1,true},
    {"smartPrefetch","Smart prefetch",6,0,1,true},
    {"asyncPreparation","Async audio preparation",6,0,1,true},
    {"embeddedMedia3","Embedded Media3 (experimental)",6,0,1,true},
    {"extensionEdit0","Catalog source 1 - edit HTTPS URL",6,0,1,true},
    {"extensionToggle0","Catalog source 1 - enable",6,0,1,true},
    {"extensionStream0","Catalog source 1 - allow audio fallback",6,0,1,true},
    {"extensionDelete0","Catalog source 1 - remove",6,0,1,true},
    {"extensionPriority0","Source 1 priority (1 = first)",6,1,6,false},
    {"extensionProbe0","Source 1 - refresh & check",6,0,1,true},
    {"extensionEdit1","Catalog source 2 - edit HTTPS URL",6,0,1,true},
    {"extensionToggle1","Catalog source 2 - enable",6,0,1,true},
    {"extensionStream1","Catalog source 2 - allow audio fallback",6,0,1,true},
    {"extensionDelete1","Catalog source 2 - remove",6,0,1,true},
    {"extensionPriority1","Source 2 priority (1 = first)",6,1,6,false},
    {"extensionProbe1","Source 2 - refresh & check",6,0,1,true},
    {"extensionEdit2","Catalog source 3 - edit HTTPS URL",6,0,1,true},
    {"extensionToggle2","Catalog source 3 - enable",6,0,1,true},
    {"extensionStream2","Catalog source 3 - allow audio fallback",6,0,1,true},
    {"extensionDelete2","Catalog source 3 - remove",6,0,1,true},
    {"extensionPriority2","Source 3 priority (1 = first)",6,1,6,false},
    {"extensionProbe2","Source 3 - refresh & check",6,0,1,true},
    {"extensionEdit3","Catalog source 4 - edit HTTPS URL",6,0,1,true},
    {"extensionToggle3","Catalog source 4 - enable",6,0,1,true},
    {"extensionStream3","Catalog source 4 - allow audio fallback",6,0,1,true},
    {"extensionDelete3","Catalog source 4 - remove",6,0,1,true},
    {"extensionPriority3","Source 4 priority (1 = first)",6,1,6,false},
    {"extensionProbe3","Source 4 - refresh & check",6,0,1,true},
    {"extensionEdit4","Catalog source 5 - edit HTTPS URL",6,0,1,true},
    {"extensionToggle4","Catalog source 5 - enable",6,0,1,true},
    {"extensionStream4","Catalog source 5 - allow audio fallback",6,0,1,true},
    {"extensionDelete4","Catalog source 5 - remove",6,0,1,true},
    {"extensionPriority4","Source 5 priority (1 = first)",6,1,6,false},
    {"extensionProbe4","Source 5 - refresh & check",6,0,1,true},
    {"extensionEdit5","Catalog source 6 - edit HTTPS URL",6,0,1,true},
    {"extensionToggle5","Catalog source 6 - enable",6,0,1,true},
    {"extensionStream5","Catalog source 6 - allow audio fallback",6,0,1,true},
    {"extensionDelete5","Catalog source 6 - remove",6,0,1,true},
    {"extensionPriority5","Source 6 priority (1 = first)",6,1,6,false},
    {"extensionProbe5","Source 6 - refresh & check",6,0,1,true},
    {"extensionRepoEdit","Extension repository - browse URL",6,0,1,true},
    {"extensionRepoTarget","Install into source slot",6,0,1,true},
    {"extensionRepoPick0","Repository extension 1",6,0,1,true},
    {"extensionRepoPick1","Repository extension 2",6,0,1,true},
    {"extensionRepoPick2","Repository extension 3",6,0,1,true},
    {"extensionRepoPick3","Repository extension 4",6,0,1,true},
    {"extensionRepoPick4","Repository extension 5",6,0,1,true},
    {"extensionRepoPick5","Repository extension 6",6,0,1,true},
    {"extensionRepoPick6","Repository extension 7",6,0,1,true},
    {"extensionRepoPick7","Repository extension 8",6,0,1,true},
    {"audioQuality","Audio quality: Auto / Low / Normal / High",4,0,3,false},
    {"eqPreset","Equalizer preset: Flat / Bass / Vocal / Rock / Pop",7,0,4,false},
    {"eqBand0","EQ 31 Hz (dB)",7,-12,12,false},
    {"eqBand1","EQ 62 Hz (dB)",7,-12,12,false},
    {"eqBand2","EQ 125 Hz (dB)",7,-12,12,false},
    {"eqBand3","EQ 250 Hz (dB)",7,-12,12,false},
    {"eqBand4","EQ 500 Hz (dB)",7,-12,12,false},
    {"eqBand5","EQ 1000 Hz (dB)",7,-12,12,false},
    {"eqBand6","EQ 2000 Hz (dB)",7,-12,12,false},
    {"eqBand7","EQ 4000 Hz (dB)",7,-12,12,false},
    {"eqBand8","EQ 8000 Hz (dB)",7,-12,12,false},
    {"eqBand9","EQ 16000 Hz (dB)",7,-12,12,false},
    {"normalization","Loudness normalization [Embedded Media3]",4,0,1,true},
    {"ambientReactive","Reactive ambient [Embedded Media3]",4,0,1,true},
    {"lyricBeats","Audio Reactive (Embedded Media3)",14,0,1,true},
    {"audioProfile","Reactive profile",14,0,3,false},
    {"audioBassSensitivity","Bass sensitivity (%)",14,0,100,false},
    {"audioMidSensitivity","Mid sensitivity (%)",14,0,100,false},
    {"audioTrebleSensitivity","Treble sensitivity (%)",14,0,100,false},
    {"audioBeatStrength","Beat strength (%)",14,0,100,false},
    {"audioPulse","Bass pulse",14,0,1,true},
    {"audioBounce","Beat bounce",14,0,1,true},
    {"audioGlow","Reactive glow",14,0,1,true},
    {"audioSplit","Reactive RGB split",14,0,1,true},
    {"audioParticles","Reactive particles",14,0,1,true},
    {"audioTrail","Reactive trail",14,0,1,true},
    {"audioWave","Reactive wave / instrumental",14,0,1,true},
    {"crossfade","Crossfade [Embedded Media3]",4,0,1,true},
    {"crossfadeSeconds","Crossfade duration (seconds)",4,1,10,false},
    {"immersiveSound","Immersive Sound [Embedded Media3]",4,0,1,true},
    {"immersiveMode","Environment: Auto / Cave / Underwater",4,0,2,false},
    {"compactUi","Compact UI [WIP]",3,0,1,true},
    {"hudCapsuleLength","Capsule length (% of old width)",15,30,150,false},
    {"hudCapsuleHeight","Capsule height (%)",15,80,150,false},
    {"hudCapsuleOverflow","Capsule overflow: Smart Split / Smooth Scroll / Auto",15,0,2,false},
    {"hudCapsuleIntensity","Capsule animation intensity (%)",15,0,100,false},
    {"hudCapsuleMusic","Capsule music glow (%)",15,0,100,false},
    {"hudCapsuleWordHeight","Highlight height (%)",15,80,150,false},
    {"hudCapsuleWordOpacity","Highlight opacity (%)",15,30,100,false},
    {"hudCapsuleWordColor","Highlight color: Aqua / Gold / Rose / White",15,0,3,false},
    {"lyricFlightAnimStrength","Flight animation strength (%)",16,30,100,false},
    {"lyricFlightFxStrength","Flight visual effects (%)",16,20,100,false},
    {"lyricContinuityMs","Motion transition duration (ms)",16,100,800,false},
    {"lyricDirectorMode","Animation director: Auto / Chill / Balanced / Energetic",14,0,3,false},
    {"hudCapsuleWeight","Capsule text weight",15,0,2,false},
    {"lyricSpatialVariation","Spatial variation (%)",14,0,100,false},
    {"lyricSpatialWordScale","Dynamic word scale (%)",14,0,100,false},
    {"lyricSpatialRotation","Cinematic rotation (%)",14,0,100,false},
    {"lyricSpatialDepth","Depth variation (%)",14,0,100,false},
    {"lyricSpatialSpread","Motion adaptive spread (%)",16,0,100,false},
    {"lyricSmartLifetime","Smart lyric lifetime",14,0,1,true},
    {"lyricSmartPrefetch","Lyrics prefetch",0,0,1,true},
    {"lyricUniversalStabilizer","Universal stabilizer",16,0,1,true},
    {"lyricAdaptiveDamping","Adaptive damping",16,0,1,true},
    {"lyricVocalExpression","Vocal expression",14,0,1,true},
    {"lyricExpressionStrength","Expression strength (%)",14,0,100,false},
    {"lyricReactiveGlow","Reactive glow (%)",14,0,100,false},
    {"lyricReactiveStardust","Reactive stardust (%)",14,0,100,false},
    {"lyricReactiveTrail","Motion trail strength (%)",14,0,100,false},
    {"lyricAdaptiveQuality","Adaptive visual quality",14,0,1,true},
    {"lyricQualityProfile","Visual quality profile",10,0,4,false},
    {"lyricFrequencyWave","Frequency wave strength (%)",14,0,100,false},
    {"lyricThirdStabilization","Third person stabilization (%)",16,0,100,false},
    {"lyricScreenFraming","Third person framing (%)",16,0,100,false},
    // Beta5 appended at the end: preset tokens are positional.
    {"discordPresence","Discord Rich Presence",27,0,1,true},
    {"discordCover","Discord cover artwork",27,0,1,true},
    {"discordProgress","Discord progress / end time",27,0,1,true},
    {"lyric3dRomanized","3D Lyrics romanized line",8,0,1,true},
    // Beta9 appended at the end: preset tokens are positional.
    {"discordActivityType","Discord activity type: Playing / Listening",27,0,1,false},
    // Beta11 KEYBIND appended at the end: preset tokens are positional.
    // Page 5 (KEYBINDS) renders these as its own toggle rows in Classic;
    // the snapshot settings loop exposes them to Modern UI.
    {"keybindToast","Keybind action toast",5,0,1,true},
    {"keybindTestMode","Keybind test mode (report, do not execute)",5,0,1,true},
});
// Beta11 Classic KEYBINDS layout: header/last-key card, toast toggle,
// test-mode toggle, 48 binding rows, Clear All, Reset All.
inline constexpr int keybindClassicHeaderRows=3;
inline constexpr int keybindClassicCount=
    keybindClassicHeaderRows+int(lyra_keys::actions.size())+2;
inline Rect classicBulkButton(const UI& l,int index,int count){
    const float u=l.m;const float width=std::min(67*u,(l.right.w-22*u)/float(count));
    return {l.right.x+l.right.w-11*u-(count-index)*width,l.right.y+103*u,width-3*u,19*u};
}
inline Rect settingsSidebar(const UI& l){
    const float u=l.m;
    return {l.outer.x+20*u,l.outer.y+82*u,std::min(158*u,l.outer.w*.25f),l.outer.h-130*u};
}
inline constexpr const char* settingsTopNames[]={"AUDIO","LYRICS HUD","LYRICS 3D","FLIGHT & MOTION","ENVIRONMENT VISUAL","GENERAL / HUD","CINEMATIC CAMERA","ADVANCED"};
inline constexpr int settingsTopCount=8,settingsSubCount=9,settingsSidebarCount=settingsTopCount+settingsSubCount;
inline constexpr int settingsSubPages[settingsTopCount][settingsSubCount]={{4,7,-1,-1,-1,-1,-1,-1,-1},{15,0,-1,-1,-1,-1,-1,-1,-1},{8,12,1,9,13,10,14,11,-1},{16,-1,-1,-1,-1,-1,-1,-1,-1},{17,18,19,-1,-1,-1,-1,-1,-1},{3,-1,-1,-1,-1,-1,-1,-1,-1},{20,21,22,23,24,25,26,-1,-1},{6,5,27,-1,-1,-1,-1,-1,-1}};
inline constexpr const char* settingsPageNames[]={"LYRIC SOURCE","3D SIZE & SCALE","RETIRED","MUSIC HUD / UI","PLAYBACK","KEYBINDS","ENGINE","EQUALIZER","3D GENERAL","ANIMATION","VISUAL EFFECTS","PRESETS","PLACEMENT","3D EXPERIENCE","AUDIO REACTIVE","LYRIC HUD","FLIGHT & MOTION","AMBIENT ENVIRONMENT","AMBIENT COLORS","CELESTIAL SKY","CINEMATIC AFK","CAMERA MOVEMENT","MUSIC REACTIVITY","SMART SHOT DIRECTOR","CINEMATIC LYRICS","TRANSITIONS / BARS","STABILIZATION","DISCORD"};
inline constexpr bool cameraSettingsPage(int page){return page>=20&&page<=26;}
inline int settingsGroupFor(int page){for(int g=0;g<settingsTopCount;++g)for(int p:settingsSubPages[g])if(p==page)return g;return 0;}
inline int settingsTopVisible(){return settingsTopCount-(lyra_camera::compatible()?0:1);}
inline int settingsTopGroupAt(int row){return !lyra_camera::compatible()&&row>=6?row+1:row;}
inline int settingsSidebarPage(int current,int row){if(row<0||row>=settingsSidebarCount)return -1;const int top=settingsTopVisible();if(row>=top+settingsSubCount)return -1;const int p=row<top?settingsSubPages[settingsTopGroupAt(row)][0]:settingsSubPages[settingsGroupFor(current)][row-top];return cameraSettingsPage(p)&&!lyra_camera::compatible()?-1:p;}
inline int settingsVisibleRows(int page){int n=settingsTopVisible();for(int p:settingsSubPages[settingsGroupFor(page)])if(p>=0)++n;return n;}
inline Rect settingsCategoryRow(const UI& l,int index,int page){
    const float u=l.m;const Rect side=settingsSidebar(l);
    // All current categories always fit; on shorter surfaces the rows compact
    // themselves instead of disappearing below the panel.
    const float step=std::max(1.f,std::min(36*u,(side.h-12*u)/float(settingsVisibleRows(page))));
    return {side.x+6*u,side.y+6*u+index*step,side.w-12*u,std::max(1.f,step-std::min(5*u,step*.18f))};
}
inline Rect settingsContent(const UI& l){
    const float u=l.m;const Rect side=settingsSidebar(l);
    return {side.x+side.w+10*u,side.y,l.outer.x+l.outer.w-20*u-(side.x+side.w+10*u),side.h};
}
inline Rect settingsContentRow(const UI& l,int index){
    const float u=l.m;const Rect content=settingsContent(l);
    const float step=std::max(34*u,(content.h-12*u)/7.f);
    return {content.x+6*u,content.y+6*u+index*step,content.w-12*u,step-5*u};
}
inline Rect settingsResetCamera(const UI& l){const float u=l.m;return {l.outer.x+20*u,l.outer.y+l.outer.h-43*u,155*u,30*u};}
inline Rect settingsAdvanced(const UI& l){
    const float u=l.m;return {l.outer.x+l.outer.w-180*u,
        l.outer.y+l.outer.h-43*u,155*u,30*u};
}
UI measure(int hudScale=84,int hudX=3,int hudY=93,int panelTop=15,bool compact=false) {
    UI p;
    const auto surface=pl::modmenu::getHudSurfaceSize();
    p.w=surface.width;p.h=surface.height;
    if(!p.ok())return p;
    p.s=std::clamp(p.h/540.f,.65f,2.5f);
    const float u=p.s,factor=std::clamp(hudScale,55,125)/100.f;
    const float miniW=std::min(267*u*factor,p.w*.45f);
    const float miniH=50*u*factor;
    p.mini={
        std::clamp((p.w-miniW)*std::clamp(hudX,0,100)/100.f,4*u,p.w-miniW-4*u),
        std::clamp((p.h-miniH)*std::clamp(hudY,0,100)/100.f,4*u,p.h-miniH-4*u),
        miniW,miniH
    };
    p.m=p.s*(compact?.82f:1.f);
    const float m=p.m;
    const float topPercent=std::clamp(panelTop,12,32)/100.f;
    p.outer=compact?Rect{p.w*.18f,p.h*.12f,p.w*.64f,p.h*.78f}:
                    Rect{p.w*.055f,p.h*topPercent,p.w*.89f,p.h*(.967f-topPercent)};
    const float contentY=p.outer.y+48*m,contentH=p.outer.h-59*m;
    const float contentX=p.outer.x+13*m,contentW=p.outer.w-26*m;
    const float gutter=8*m,playerW=contentW*(compact?.42f:.365f);
    p.left={contentX,contentY,playerW,contentH};
    p.right={contentX+playerW+gutter,contentY,
             contentW-playerW-gutter,contentH};
    // Search, queue, synchronized lyrics and playlists are equal top-level views.
    const float tabGap=4*m;
    const float tabW=(p.right.w-20*m-tabGap*3.f)/4.f;
    const float tabY=p.right.y+6*m;
    p.tabSearch={p.right.x+10*m,tabY,tabW,27*m};
    p.tabQueue={p.tabSearch.x+tabW+tabGap,tabY,tabW,27*m};
    p.tabLyrics={p.tabQueue.x+tabW+tabGap,tabY,tabW,27*m};
    p.tabPlaylist={p.tabLyrics.x+tabW+tabGap,tabY,tabW,27*m};
    p.lyricsFollow={p.right.x+p.right.w-45*m,p.right.y+39*m,35*m,28*m};
    p.close={p.outer.x+p.outer.w-42*m,p.outer.y+10*m,30*m,30*m};
    p.settings={p.close.x-39*m,p.close.y,30*m,30*m};
    p.pair={p.settings.x-69*m,p.close.y,61*m,30*m};
    p.library={p.right.x+p.right.w-91*m,p.right.y+39*m,81*m,28*m};
    p.queueNow={p.right.x+10*m,p.right.y+39*m,79*m,28*m};
    p.queueSaved={p.library.x,p.right.y+39*m,81*m,28*m};
    p.addSong={p.right.x+p.right.w-45*m,p.right.y+73*m,35*m,25*m};
    p.savedInput={p.right.x+10*m,p.right.y+71*m,p.right.w-82*m,29*m};
    p.savedCreate={p.right.x+p.right.w-58*m,p.right.y+71*m,48*m,29*m};
    p.searchBox={p.right.x+10*m,p.right.y+39*m,p.right.w-80*m,30*m};
    p.searchGo={p.right.x+p.right.w-57*m,p.right.y+39*m,47*m,30*m};
    const float bottom=p.left.y+p.left.h-57*m;
    const float mid=p.left.x+p.left.w*.5f;
    p.stop={-10000.f,-10000.f,0.f,0.f};
    p.prev={mid-87*m,bottom,45*m,44*m};
    p.play={mid-33*m,bottom,66*m,44*m};
    p.next={mid+42*m,bottom,45*m,44*m};
    p.repeat={mid-132*m,bottom+5*m,34*m,34*m};
    p.shuffle={mid+98*m,bottom+5*m,34*m,34*m};
    p.seek={p.left.x+18*m,bottom-41*m,p.left.w-36*m,15*m};
    // Keep metadata and lyrics in separate vertical zones. The lyric block is
    // intentionally lower so the active line can sit in the visual centre.
    p.lyrics={p.left.x+14*m,p.left.y+137*m,p.left.w-28*m,
              std::max(75*m,p.seek.y-(p.left.y+137*m)-16*m)};
    const float rowStart=p.right.y+124*m;
    const float rowBottom=p.right.y+p.right.h-40*m;
    const int rowCount=compact?7:5;
    const float rowStep=std::max(19*m,(rowBottom-rowStart)/float(rowCount));
    for(int i=0;i<rowCount;i++)
        p.rows.push_back({p.right.x+11*m,rowStart+i*rowStep,
                          p.right.w-22*m,std::max(15*m,rowStep-4*m)});
    p.pagePrev={p.right.x+p.right.w-112*m,p.right.y+p.right.h-36*m,37*m,29*m};
    p.pageNext={p.right.x+p.right.w-62*m,p.right.y+p.right.h-36*m,37*m,29*m};
    return p;
}
inline void reserveHudLyricSpace(UI& layout,bool visible,int position){
    if(!visible||!layout.ok())return;
    const float u=layout.s;
    // Keep enough room for the original and romanized lines. This preserves
    // the requested side instead of silently flipping Lower to Up when the
    // HUD was saved near the bottom edge (and vice versa).
    if(position>=2)
        layout.mini.y=std::min(layout.mini.y,layout.h-layout.mini.h-51*u);
    else
        layout.mini.y=std::max(layout.mini.y,42*u);
}
inline Rect hudLyricTouchArea(const UI& layout,int position){
    const float u=layout.s;
    return position>=2
        ?Rect{layout.mini.x-4*u,layout.mini.y+layout.mini.h+2*u,
              layout.mini.w+8*u,39*u}
        :Rect{layout.mini.x-4*u,layout.mini.y-39*u,
              layout.mini.w+8*u,39*u};
}

constexpr uint32_t C_BG=0xF5101114U;
constexpr uint32_t C_PANEL=0xEF1C1E23U;
constexpr uint32_t C_BORDER=0x447C8088U;
constexpr uint32_t C_TEXT=0xFFFFFFFFU;
constexpr uint32_t C_DIM=0xFFA9ABB4U;
constexpr uint32_t C_MINT=0xFFE4E6E8U;

uint32_t paletteColor(std::string_view value,uint8_t alpha=255){
    if(value.size()!=7||value.front()!='#')return (uint32_t(alpha)<<24)|0x435372U;
    auto nibble=[](char c)->int{
        if(c>='0'&&c<='9')return c-'0';
        if(c>='a'&&c<='f')return c-'a'+10;
        if(c>='A'&&c<='F')return c-'A'+10;
        return 0;
    };
    uint32_t rgb=0;
    for(size_t i=1;i<7;++i)rgb=(rgb<<4)|uint32_t(nibble(value[i]));
    return (uint32_t(alpha)<<24)|rgb;
}
uint32_t withAlpha(uint32_t color,uint8_t alpha){
    return (color&0x00FFFFFFU)|(uint32_t(alpha)<<24);
}
uint32_t mixColor(uint32_t a,uint32_t b,float amount,uint8_t alpha=255){
    const float t=std::clamp(amount,0.f,1.f);
    auto channel=[&](int shift){
        return uint32_t(std::round(float((a>>shift)&255U)*(1.f-t)+
                                   float((b>>shift)&255U)*t));
    };
    return (uint32_t(alpha)<<24)|(channel(16)<<16)|(channel(8)<<8)|channel(0);
}
float springEnter(float progress){
    const float t=std::clamp(progress,0.f,1.f);
    // One restrained overshoot: it feels responsive without making text wobble.
    return 1.f-std::exp(-7.8f*t)*std::cos(10.8f*t);
}

class LeviMusic {
    ll::mod::NativeMod& self_;
    JavaVM* vm_=nullptr;
    std::thread worker_;
    std::thread lyricWorker_;
    std::thread drawWorker_;
    std::mutex mu_;
    std::mutex paintMu_;
    struct RasterCacheEntry{
        std::string text;uint32_t style=0;std::vector<lm_timing::WordCue> words;
        std::shared_ptr<const std::vector<lm_world3d::GlyphMesh>> meshes;
        size_t pixels=0;
    };
    std::deque<RasterCacheEntry> rasterCache_; // protected by paintMu_
    size_t rasterCachePixels_=0;
    std::string rasterCacheTrack_;
    std::string lastRasterText_;uint32_t lastRasterStyle_=0;
    std::vector<lm_timing::WordCue> lastRasterWords_;
    std::weak_ptr<const std::vector<lm_world3d::GlyphMesh>> lastRaster_;
    std::condition_variable cv_;
    std::deque<Job> jobs_;
    struct LyricRequest {
        Track track;int duration=0;std::string key;uint64_t serial=0;
        bool standalone=false,rebuild=false;
        std::string language;
        std::vector<Lyric> original;
        int preferred=0;
    };
    LyricRequest lyricRequest_,lyricPrefetchRequest_;
    bool lyricPrefetchPending_=false;
    std::string prefetchedLyricId_,prefetchedTitle_,prefetchedArtist_;
    bool prefetchedStandalone_=false,prefetchedRomanized_=false;
    std::vector<Lyric> prefetchedLyrics_,prefetchedDisplay_;
    std::chrono::steady_clock::time_point prefetchedLyricAt_{},prefetchRequestedAt_{};
    uint64_t lyricSerial_=0;
    bool lyricPending_=false;
    // Beta14: request currently executing on the lyric thread, so an
    // identical re-queue joins it instead of a second network lookup.
    LyricRequest lyricInFlight_;bool lyricInFlightActive_=false;
    std::condition_variable lyricCv_;
    std::vector<Track> results_;
    std::vector<Track> searchCache_;
    std::vector<Track> queueTracks_;
    std::vector<Track> playlistOrder_;
    bool standaloneQueueSelection_=false;
    bool standalonePlaylistQueue_=false;
    int rightTab_=0; // 0 Search, 1 Up Next, 2 Lyrics, 3 Playlist
    std::vector<std::string> playlistNames_;
    std::string localFolder_;
    bool librarySearchTyping_=false;
    std::atomic<int> librarySortMode_{0};
    std::string activePlaylist_;
    std::string renameTarget_,pendingDelete_;
    int libraryMode_=0; // 0 Search, 1 saved playlists, 2 saved tracks, 3 Up Next radio/playlist queue
    std::vector<Lyric> lyrics_, lyricsSource_,lyricsDisplayBase_;
    std::string lyricDiag_;  // Beta22 source/sync/attribution diagnostics
    uint64_t lyricPaintRevision_=1,paintedLyricRevision_=0;
    std::vector<Lyric> paintLyricsCache_;
    std::string lyricTrackKey_;
    std::atomic<int> songLyricOffset_{0},lyricsPreset_{5},lyricPreferred_{0},audioQuality_{0},eqPreset_{0};
    std::array<std::atomic<int>,10> eqBands_{};
    LyricRequest lastLyricTrack_;
    std::string bandsCsv()const{std::string out;for(size_t i=0;i<eqBands_.size();++i){if(i)out+=',';out+=std::to_string(eqBands_[i].load());}return out;}
    std::atomic<bool> normalization_{false},ambientReactive_{false};
    std::atomic<float> ambientLevel_{0.f};
    std::string query_="lofi", title_="Aurelis Lyra", artist_="Online Music";
    std::string info_="Tap to open your music library", lyric_, apiKey_, bridgeKey_;
#if defined(LEVI_STANDALONE)
    std::string romanizationLanguage_="auto";
#endif
    std::string coverUrl_,coverImageId_,offlineStatus_,ambientPaletteKey_,offlineActiveId_,offlineQueuedIds_;
    std::string offlineQueueJson_="[]"; // Beta10 pending downloads [{id,title,artist,art}], mu_
    std::atomic<bool> offlineBusy_{false},offlinePaused_{false};
    std::atomic<bool> ambientAutoTheme_{false},ambientLivingBeat_{false},autoThemeBaselineDirty_{false};
    std::atomic<bool> specialEnvEnabled_{false}; // 1.9.10 default OFF
    std::string specialToastTitle_,specialToastSub_;int specialToastSeq_=0;bool specialToastSongShown_=false;int specialToastIndex_=-1; // mu_
    std::atomic<int> ambientCaveEnv_{0},ambientWaterEnv_{0},ambientNightEnv_{0};
    std::atomic<int> ambientCaveTheme_{3},ambientWaterTheme_{5},autoThemeAppliedEnv_{-1},accentHue_{-1},cosmeticPresetSlot_{1},hudCardShape_{0};
    std::atomic<int> sleepRemainingSec_{-1};std::atomic<bool> sleepEndOfTrack_{false};
    // Beta10 sleep end-of-playlist: tracks left incl. current (-1 = off).
    std::atomic<bool> sleepEndOfPlaylist_{false};std::atomic<int> sleepTracksLeft_{-1};
    std::atomic<int64_t> sleepDeadlineMs_{0};
    std::atomic<int64_t> sleepFadeStartMs_{0};
    std::map<std::string,int> localPlayCounts_;
    // Beta4 Library enrich: cached offline-id set for playlistTracks
    // (one directory scan per TTL, never a per-track stat storm).
    mutable std::mutex offlineIdsMu_;
    std::set<std::string> offlineIdsCache_;
    std::string offlineIdsDir_;
    std::chrono::steady_clock::time_point offlineIdsAt_{};
    std::set<std::string> offlineIdsSnapshot(){
        const auto dir=profileMusicDir();
        const auto now=std::chrono::steady_clock::now();
        std::lock_guard lock(offlineIdsMu_);
        if(dir.string()==offlineIdsDir_&&
           now-offlineIdsAt_<std::chrono::seconds(5))
            return offlineIdsCache_;
        std::set<std::string> ids;
        try{
            std::error_code ec;
            for(const auto& entry:
                std::filesystem::directory_iterator(dir,ec)){
                if(ids.size()>=10000)break;
                std::error_code fec;
                if(!entry.is_regular_file(fec)||entry.is_symlink(fec)||
                   !allowedAudio(entry.path())||
                   entry.file_size(fec)==0||fec)continue;
                const auto name=entry.path().filename().string();
                if(name.empty()||name.size()>200)continue;
                ids.insert("offline:"+name);
                const auto stem=entry.path().stem().string();
                if(stem.size()==11&&std::all_of(stem.begin(),stem.end(),
                    [](unsigned char c){
                        return std::isalnum(c)||c=='_'||c=='-';}))
                    ids.insert(stem);
            }
        }catch(...){}
        offlineIdsCache_=ids;
        offlineIdsDir_=dir.string();
        offlineIdsAt_=now;
        return ids;
    }
    std::map<long long,long long> listeningDays_;
    long long listeningTotal_=0;
    std::string listeningStats_;
    std::vector<Track> discoveryTracks_;
    // Profiles (Beta8, local-only since Beta9: no account login). Music data
    // in memory always belongs to profiles_.active(); switching saves/loads
    // per-profile files.
    lyra_profiles::Registry profiles_;
    // Beta14 profile-switch cache: in-memory snapshot of each already-opened
    // inactive profile (at most 2, profiles cap at 3), so switching back
    // skips re-reading/parsing its files. Writes still persist to disk on
    // every switch-away exactly as before; the snapshot is overwritten with
    // the latest state at that moment, and erased whenever a profile's
    // files are mutated outside the active slot (backup import, delete).
    struct ProfileSnapshot{
        std::map<std::string,std::vector<Track>> playlists;
        std::map<std::string,lm_library::CollectionMeta> collectionMeta;
        std::map<std::string,int> playCounts;
        std::map<long long,long long> listeningDays;
        long long listeningTotal=0;
        std::map<std::string,std::string> importedSources,playlistCovers;
        std::string sleepChoice;
        lyra_context::Store contextStore;
        lyra_moments::Store momentsStore;
        bool readFromBackup=false,storageBlocked=false;
    };
    std::map<std::string,ProfileSnapshot> profileCache_;
    // Beta9 per-profile extras + cached state JSON (see loadProfileExtras /
    // refreshProfileStats / refreshOfflineStorage). profileExtraMu_ guards
    // the maps, sleepChoice_ and the preview JSON; the stats/storage JSON
    // strings are guarded by mu_ like listeningStats_.
    mutable std::mutex profileExtraMu_;
    std::map<std::string,std::string> importedSources_,playlistCovers_;
    std::string sleepChoice_;
    // Beta10 Classic parity + diagnostics bridge: parent wires Context Mix /
    // Moments state via beta10ClassicState(). Guarded by mu_ (classicLibrary-
    // Locked is called with mu_ held). See /tmp/beta10-classic-notes.md.
    std::vector<std::pair<std::string,std::string>> classicContextMixes_,classicMoments_; // {id,label}
    std::string classicActiveContext_,classicRecapText_;
    std::string importPreviewJson_="{\"url\":\"\",\"name\":\"\",\"count\":0,\"tracks\":[]}";
    std::string prunePreviewJson_="[]";
    std::string profileStatsJson_="{\"minutes\":0,\"weekMinutes\":0,\"topTrack\":\"\",\"topArtist\":\"\"}";
    std::string offlineStorageJson_="{\"profileBytes\":0,\"totalBytes\":0,\"playlists\":{}}";
    std::filesystem::path profileDir(const std::string& id)const{
        auto base=self_.getConfigDir();
        return id==lyra_profiles::kDefaultProfileId?base:base/"profiles"/id;
    }
    std::filesystem::path profileMusicDir()const{
        auto id=profiles_.activeId();
        return id==lyra_profiles::kDefaultProfileId?self_.getConfigDir()/"music":self_.getConfigDir()/"profiles"/id/"music";
    }
    bool saveProfiles(){
        try{auto dir=self_.getConfigDir();std::filesystem::create_directories(dir);
            auto path=dir/"profiles.dat",tmp=dir/"profiles.dat.tmp";
            std::ofstream f(tmp,std::ios::trunc);f<<profiles_.serialize();f.flush();
            if(!f)return false;f.close();if(!f)return false;
            std::filesystem::rename(tmp,path);return true;}catch(...){return false;}
    }
    void loadProfiles(){
        try{auto path=self_.getConfigDir()/"profiles.dat";
            if(std::filesystem::is_regular_file(path)&&std::filesystem::file_size(path)<=8192){
                std::ifstream f(path);std::string text((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());
                if(auto reg=lyra_profiles::Registry::deserialize(text)){profiles_=*reg;return;}
                std::error_code ec;std::filesystem::rename(path,self_.getConfigDir()/"profiles.dat.corrupt",ec);
            }
        }catch(...){}
        profiles_=lyra_profiles::Registry{};
        saveProfiles();
    }
    void savePlayCounts(){
        try{auto dir=profileDir(profiles_.activeId());std::filesystem::create_directories(dir);
            std::ofstream counts(dir/"play-counts.dat",std::ios::trunc);
            for(const auto& [id,n]:localPlayCounts_)counts<<std::quoted(id)<<' '<<n<<'\n';}catch(...){}
    }
    void loadPlayCounts(){
        localPlayCounts_.clear();
        try{std::ifstream counts(profileDir(profiles_.activeId())/"play-counts.dat");std::string id;int count;
            while(localPlayCounts_.size()<5000&&counts>>std::quoted(id)>>count)if(id.size()<351&&count>0)localPlayCounts_[id]=std::min(count,1000000);}catch(...){}
    }
    void saveListening(){
        try{auto dir=profileDir(profiles_.activeId());std::filesystem::create_directories(dir);
            auto path=dir/"listening-v1.dat",tmp=dir/"listening-v1.tmp";
            std::ofstream file(tmp,std::ios::trunc);file<<listeningTotal_<<'\n';
            for(const auto& [d,n]:listeningDays_)file<<d<<' '<<n<<'\n';file.flush();
            bool okay=bool(file);file.close();if(okay&&file)std::filesystem::rename(tmp,path);}catch(...){}
    }
    void loadListening(){
        listeningDays_.clear();listeningTotal_=0;
        try{std::ifstream data(profileDir(profiles_.activeId())/"listening-v1.dat");long long day=0,ms=0;
            data>>listeningTotal_;listeningTotal_=std::max(0LL,listeningTotal_);
            while(listeningDays_.size()<32&&data>>day>>ms)if(day>0&&ms>=0&&ms<=86400000LL)listeningDays_[day]=ms;}catch(...){}
    }
    // Beta9: account login removed. Delete any Beta8 token files on
    // startup/upgrade (per-profile and stray root copies); never read them.
    void purgeAccountTokens(){
        std::error_code ec;auto base=self_.getConfigDir();
        std::filesystem::remove(base/"account.token",ec);
        std::filesystem::remove(base/"account.token.tmp",ec);
        auto root=base/"profiles";
        if(std::filesystem::is_directory(root,ec)){
            for(const auto& entry:std::filesystem::directory_iterator(root,ec)){
                if(ec)break;
                if(entry.is_directory(ec)){
                    std::filesystem::remove(entry.path()/"account.token",ec);
                    std::filesystem::remove(entry.path()/"account.token.tmp",ec);
                }
            }
        }
    }
    // Beta9 per-profile extras (imported playlist sources, playlist covers,
    // last sleep-timer choice) in profileDir()/library-extra-v1.dat.
    // Line format: LYRAEXT1 / sleep "<choice>" / source "<name>" "<url>" /
    // cover "<name>" "<value>".
    bool saveProfileExtras(){
        std::map<std::string,std::string> sources,covers;std::string sleep;
        {std::lock_guard lock(profileExtraMu_);sources=importedSources_;covers=playlistCovers_;sleep=sleepChoice_;}
        try{auto dir=profileDir(profiles_.activeId());std::filesystem::create_directories(dir);
            auto path=dir/"library-extra-v1.dat",tmp=dir/"library-extra-v1.tmp";
            std::ofstream f(tmp,std::ios::trunc);f<<"LYRAEXT1\n";
            if(!sleep.empty())f<<"sleep "<<std::quoted(sleep)<<'\n';
            for(const auto& [n,u]:sources)f<<"source "<<std::quoted(n)<<' '<<std::quoted(u)<<'\n';
            for(const auto& [n,v]:covers)f<<"cover "<<std::quoted(n)<<' '<<std::quoted(v)<<'\n';
            f.flush();if(!f)return false;f.close();if(!f)return false;
            std::filesystem::rename(tmp,path);return true;}catch(...){return false;}
    }
    void loadProfileExtras(){
        std::map<std::string,std::string> sources,covers;std::string sleep;
        try{auto path=profileDir(profiles_.activeId())/"library-extra-v1.dat";
            if(std::filesystem::is_regular_file(path)&&std::filesystem::file_size(path)<=1'000'000){
                std::ifstream f(path);std::string magic,op,a,b;
                if(f>>magic&&magic=="LYRAEXT1"){
                    while(f>>op){
                        if(op=="sleep"&&f>>std::quoted(a)){if(a.size()<=16)sleep=a;}
                        else if(op=="source"&&f>>std::quoted(a)>>std::quoted(b)){
                            if(!a.empty()&&a.size()<=120&&b.size()<=600&&sources.size()<500)sources[a]=b;}
                        else if(op=="cover"&&f>>std::quoted(a)>>std::quoted(b)){
                            if(!a.empty()&&a.size()<=120&&b.size()<=120&&covers.size()<500)covers[a]=b;}
                        else break;
                    }
                }
            }
        }catch(...){}
        std::lock_guard lock(profileExtraMu_);
        importedSources_=std::move(sources);playlistCovers_=std::move(covers);sleepChoice_=std::move(sleep);
        importPreviewJson_="{\"url\":\"\",\"name\":\"\",\"count\":0,\"tracks\":[]}";
        prunePreviewJson_="[]";
    }
    void rememberImportedSource(const std::string& name,const std::string& url){
        if(name.empty()||url.empty())return;
        {std::lock_guard lock(profileExtraMu_);importedSources_[name]=url;}
        saveProfileExtras();
    }
    std::string importedSourceFor(const std::string& name){
        std::lock_guard lock(profileExtraMu_);
        auto it=importedSources_.find(name);return it==importedSources_.end()?"":it->second;
    }
    // Cached profileStats JSON for state, refreshed by the worker and on
    // profile switch so oreSnapshot never scans playlists/disk.
    // Listening minutes for a trailing window. Recorded per-day
    // buckets win; when they hold nothing for the window but context
    // play events exist (sessions from before the Beta15 credit fix,
    // or a lost listening file), estimate from event spacing so the
    // recap is not stuck at 0 min despite recorded plays.
    long long listeningMinutesWindow(int days)const{
        const long long day=std::chrono::duration_cast<std::chrono::hours>(
            std::chrono::system_clock::now().time_since_epoch()).count()/24;
        long long ms=0;
        for(const auto& [d,n]:listeningDays_)if(d<=day&&d>day-days)ms+=n;
        if(ms>=60000)return ms/60000;
        const int64_t now=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        std::vector<int64_t> stamps;
        for(const auto& e:contextStore_.events())stamps.push_back(e.tsMs);
        const long long estimate=
            lyra_stream::estimateMinutesFromEvents(stamps,now,days);
        return std::max(ms/60000,estimate);
    }
    void refreshProfileStats(){
        const long long weekMinutes=listeningMinutesWindow(7);
        std::string topTrack,topArtist;
        std::map<std::string,long long> artists;
        auto countArtist=[&](const Track& t){
            auto it=localPlayCounts_.find(t.id);
            if(it!=localPlayCounts_.end()&&!t.artist.empty())artists[t.artist]+=it->second;};
        if(auto most=localPlaylists_.find("Most Played");
           most!=localPlaylists_.end()&&!most->second.empty()){
            topTrack=most->second.front().title;
            for(const auto& t:most->second)countArtist(t);
        }else{
            int best=0;
            for(const auto& [name,tracks]:localPlaylists_)for(const auto& t:tracks){
                countArtist(t);
                auto it=localPlayCounts_.find(t.id);
                if(it!=localPlayCounts_.end()&&it->second>best){best=it->second;topTrack=t.title;}
            }
        }
        long long bestArtist=0;
        for(const auto& [artist,n]:artists)if(n>bestArtist){bestArtist=n;topArtist=artist;}
        std::string json="{\"minutes\":"+std::to_string(listeningTotal_/60000)+
            ",\"weekMinutes\":"+std::to_string(weekMinutes)+
            ",\"topTrack\":"+jsonQuoted(topTrack)+",\"topArtist\":"+jsonQuoted(topArtist)+"}";
        std::lock_guard lock(mu_);profileStatsJson_=std::move(json);
    }
    // Beta10 Context Mix + Moments + recap (see ContextMix.hpp /
    // Moments.hpp). Per-profile files profileDir()/context-v1.dat and
    // moments-v1.dat; cached state JSON guarded by profileExtraMu_ like
    // the Beta9 extras. Stores are touched on the worker (record,
    // commands, profile switch) and at load, like localPlaylists_.
    lyra_context::Store contextStore_;
    lyra_moments::Store momentsStore_;
    std::string contextMixesJson_="[]",momentsJson_="[]";
    std::string recapJson_="{\"weekly\":{},\"monthly\":{}}";
    uint64_t momentSeq_=0;
    bool saveContextMoments(){
        bool ok=true;
        auto write=[&](const char* name,const std::string& text){
            try{auto dir=profileDir(profiles_.activeId());
                std::filesystem::create_directories(dir);
                auto path=dir/name,tmp=path;tmp+=".tmp";
                std::ofstream f(tmp,std::ios::trunc);f<<text;f.flush();
                if(!f)return false;f.close();if(!f)return false;
                std::filesystem::rename(tmp,path);return true;}
            catch(...){return false;}};
        ok=write("context-v1.dat",contextStore_.serialize())&&ok;
        ok=write("moments-v1.dat",momentsStore_.serialize())&&ok;
        return ok;
    }
    void loadContextMoments(){
        contextStore_=lyra_context::Store{};momentsStore_=lyra_moments::Store{};
        auto read=[&](const char* name,size_t cap)->std::string{
            try{auto path=profileDir(profiles_.activeId())/name;
                if(std::filesystem::is_regular_file(path)&&
                   std::filesystem::file_size(path)<=cap){
                    std::ifstream f(path);
                    return std::string((std::istreambuf_iterator<char>(f)),
                                       std::istreambuf_iterator<char>());}
                if(std::filesystem::exists(path)){
                    std::error_code ec;
                    auto corrupt=path;corrupt+=".corrupt";
                    std::filesystem::rename(path,corrupt,ec);}
            }catch(...){}
            return {};};
        if(auto text=read("context-v1.dat",4000000);!text.empty()){
            if(auto store=lyra_context::Store::deserialize(text))
                contextStore_=std::move(*store);
            else{std::error_code ec;auto path=profileDir(profiles_.activeId())/"context-v1.dat";
                auto corrupt=path;corrupt+=".corrupt";
                std::filesystem::rename(path,corrupt,ec);}}
        if(auto text=read("moments-v1.dat",2000000);!text.empty()){
            if(auto store=lyra_moments::Store::deserialize(text))
                momentsStore_=std::move(*store);
            else{std::error_code ec;auto path=profileDir(profiles_.activeId())/"moments-v1.dat";
                auto corrupt=path;corrupt+=".corrupt";
                std::filesystem::rename(path,corrupt,ec);}}
        refreshContextJson();
    }
    // Existing environment signals, sampled at track start / capture:
    // cave+underwater+open from the immersive terrain probe, gliding
    // from the world-lyrics motion diagnostics, night from the local
    // clock (Beta10 convention), cinematic AFK from the camera view.
    lyra_context::Signals contextSignals()const{
        lyra_context::Signals signals;
        const auto snap=lm_immersive::snapshot();
        signals.underwater=snap.waterKnown&&snap.inWater;
        signals.cave=snap.enclosed;
        signals.known=snap.sampled!=0||snap.waterKnown;
        const int64_t stamp=lm_world3d::motionDiagnosticStamp.load();
        signals.gliding=stamp&&lm_world3d::nowMs()-stamp<2000&&
            lm_world3d::motionDiagnosticGlide.load()==1;
        signals.night=lyra_context::isNightHour(lm_world3d::seasonClock().hour);
        signals.cinematicAfk=lyra_camera::view().valid;
        signals.special=lm_world3d::specialActiveForContext();
        return signals;
    }
    void recordContextPlay(const Track& track){
        if(track.id.empty()||catalogEntity(track.id))return;
        const auto signals=contextSignals();
        const int64_t now=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        if(contextStore_.record(track.id,track.title,track.artist,track.art,
                lyra_context::classify(signals),signals.cinematicAfk,now,
                lm_world3d::seasonClock().hour,
                // Match the recorded track directly: paint() feed may
                // not have recognised it yet at track start.
                specialEnvEnabled_.load()&&
                    lyra_special::matchSpecial(track.title,track.artist)>=0)){
            saveContextMoments();refreshContextJson();}
    }
    std::vector<Track> contextMixTracks(lyra_context::Context context)const{
        std::vector<Track> out;
        for(const auto* entry:contextStore_.mix(context)){
            Track track;track.id=entry->id;track.title=entry->title;
            track.artist=entry->artist;track.art=entry->art;
            out.push_back(std::move(track));}
        return out;
    }
    void refreshContextJson(){
        std::string mixes="[";
        for(int i=0;i<lyra_context::kMixCount;++i){
            const auto context=static_cast<lyra_context::Context>(i);
            const auto entries=contextStore_.mix(context);
            if(i)mixes+=',';
            mixes+="{\"id\":"+jsonQuoted(lyra_context::contextId(context))+
                ",\"name\":"+jsonQuoted(lyra_context::mixName(context))+
                ",\"count\":"+std::to_string(entries.size())+
                ",\"plays\":"+std::to_string(contextStore_.contextPlays(context))+
                ",\"cover\":"+jsonQuoted(entries.empty()?"":entries.front()->art)+"}";
        }
        mixes+="]";
        std::string moments="[";
        const auto& list=momentsStore_.moments();
        for(size_t i=0;i<std::min<size_t>(list.size(),60);++i){
            const auto& m=list[i];if(i)moments+=',';
            moments+="{\"id\":"+jsonQuoted(m.id)+",\"ts\":"+std::to_string(m.tsMs)+
                ",\"trackId\":"+jsonQuoted(m.trackId)+",\"title\":"+jsonQuoted(m.title)+
                ",\"artist\":"+jsonQuoted(m.artist)+",\"art\":"+jsonQuoted(m.art)+
                ",\"lyric\":"+jsonQuoted(m.lyric)+",\"profile\":"+jsonQuoted(m.profileName)+
                ",\"context\":"+jsonQuoted(m.context)+"}";
        }
        moments+="]";
        const int64_t now=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        auto minutes=[&](int days){return listeningMinutesWindow(days);};
        auto recap=[&](int days){
            const auto r=lyra_context::recap(contextStore_,now,days,minutes(days));
            return std::string("{\"minutes\":")+std::to_string(r.minutes)+
                ",\"plays\":"+std::to_string(r.plays)+
                ",\"topTrack\":"+jsonQuoted(r.topTrack)+
                ",\"topArtist\":"+jsonQuoted(r.topArtist)+
                ",\"favoriteContext\":"+jsonQuoted(r.favoriteContext)+
                ",\"peakHour\":"+std::to_string(r.peakHour)+
                ",\"newTracks\":"+std::to_string(r.newTracks)+
                ",\"afkPlays\":"+std::to_string(r.afkPlays)+
                ",\"specialPlays\":"+std::to_string(r.specialPlays)+"}";};
        std::string recapJson="{\"weekly\":"+recap(7)+",\"monthly\":"+recap(30)+"}";
        {std::lock_guard lock(profileExtraMu_);
        contextMixesJson_=std::move(mixes);momentsJson_=std::move(moments);
        recapJson_=std::move(recapJson);}
        // Beta10 part C: Classic parity + diagnostics bridge (mu_).
        std::vector<std::pair<std::string,std::string>> classicMixes,classicMoments;
        for(int i=0;i<lyra_context::kMixCount;++i){
            const auto context=static_cast<lyra_context::Context>(i);
            classicMixes.emplace_back(std::string(lyra_context::contextId(context)),
                lyra_context::mixName(context)+" ("+
                std::to_string(contextStore_.mix(context).size())+")");}
        for(const auto& m:momentsStore_.moments())
            classicMoments.emplace_back(m.id,m.title);
        const auto primary=lyra_context::classify(contextSignals());
        const auto week=lyra_context::recap(contextStore_,now,7,minutes(7));
        std::string recapText=std::to_string(week.minutes)+" min this week";
        if(!week.topTrack.empty())recapText+=" - Top: "+week.topTrack;
        std::lock_guard lock(mu_);
        classicContextMixes_=std::move(classicMixes);
        classicMoments_=std::move(classicMoments);
        classicActiveContext_=primary?std::string(lyra_context::contextId(*primary)):"";
        classicRecapText_=std::move(recapText);
    }
    bool captureMoment(const Track& track){
        if(track.id.empty()||catalogEntity(track.id))return false;
        const auto signals=contextSignals();
        const auto primary=lyra_context::classify(signals);
        const int64_t now=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        lyra_moments::Moment moment;
        moment.id=lyra_moments::makeId(now,++momentSeq_);
        moment.tsMs=now;moment.trackId=track.id;moment.title=track.title;
        moment.artist=track.artist;moment.art=track.art;
        {std::lock_guard lock(mu_);moment.lyric=lyric_;}
        moment.profileName=profiles_.active().name;
        moment.context=primary?std::string(lyra_context::contextId(*primary))
            :signals.special?"special":signals.cinematicAfk?"afk":"";
        if(!momentsStore_.add(std::move(moment)))return false;
        saveContextMoments();refreshContextJson();return true;
    }
    // Webui canvas export: data URL (JPEG/PNG) -> profileDir()/moments/.
    bool saveMomentImage(const std::string& name,const std::string& dataUrl){
        std::string safe;
        for(char c:name){const unsigned char u=static_cast<unsigned char>(c);
            if(std::isalnum(u)||c=='-'||c=='_')safe+=c;}
        if(safe.empty()||safe.size()>40)return false;
        const auto comma=dataUrl.find(',');
        if(comma==std::string::npos||comma>64)return false;
        const std::string_view b64(dataUrl.data()+comma+1,
                                   dataUrl.size()-comma-1);
        if(b64.empty()||b64.size()>1400000)return false;
        auto value=[](char c)->int{
            if(c>='A'&&c<='Z')return c-'A';
            if(c>='a'&&c<='z')return c-'a'+26;
            if(c>='0'&&c<='9')return c-'0'+52;
            if(c=='+')return 62;if(c=='/')return 63;return -1;};
        std::string bytes;bytes.reserve(b64.size()*3/4);
        int acc=0,bits=0;
        for(char c:b64){
            if(c=='=')break;
            const int v=value(c);if(v<0)return false;
            acc=(acc<<6)|v;bits+=6;
            if(bits>=8){bits-=8;bytes+=char((acc>>bits)&0xff);}
        }
        const bool png=bytes.size()>8&&
            bytes.compare(0,4,"\x89PNG")==0;
        const bool jpeg=bytes.size()>3&&
            static_cast<unsigned char>(bytes[0])==0xff&&
            static_cast<unsigned char>(bytes[1])==0xd8;
        if(!png&&!jpeg)return false;
        try{auto dir=profileDir(profiles_.activeId())/"moments";
            std::filesystem::create_directories(dir);
            std::ofstream f(dir/(safe+(png?".png":".jpg")),
                            std::ios::binary|std::ios::trunc);
            f<<bytes;f.flush();return bool(f);}
        catch(...){return false;}
    }
    // Cached offlineStorage JSON: active profile bytes, all-profile total,
    // and per-playlist downloaded bytes (audio files are <trackId>.<ext>).
    void refreshOfflineStorage(){
        auto dirBytes=[](const std::filesystem::path& dir){
            long long total=0;std::error_code ec;
            if(!std::filesystem::is_directory(dir,ec))return total;
            for(const auto& e:std::filesystem::directory_iterator(dir,ec)){
                if(ec)break;
                if(e.is_regular_file(ec)&&!e.is_symlink(ec))
                    total+=static_cast<long long>(e.file_size(ec));
            }
            return total;
        };
        auto activeDir=profileMusicDir();
        long long profileBytes=dirBytes(activeDir);
        long long totalBytes=profileBytes;
        for(const auto& pr:profiles_.profiles()){
            if(pr.id==profiles_.activeId())continue;
            totalBytes+=dirBytes(pr.id==lyra_profiles::kDefaultProfileId
                ?self_.getConfigDir()/"music"
                :self_.getConfigDir()/"profiles"/pr.id/"music");
        }
        std::map<std::string,long long> fileBytes;std::error_code ec;
        if(std::filesystem::is_directory(activeDir,ec)){
            for(const auto& e:std::filesystem::directory_iterator(activeDir,ec)){
                if(ec)break;
                if(e.is_regular_file(ec)&&allowedAudio(e.path()))
                    fileBytes[e.path().stem().string()]=static_cast<long long>(e.file_size(ec));
            }
        }
        std::string json="{\"profileBytes\":"+std::to_string(profileBytes)+
            ",\"totalBytes\":"+std::to_string(totalBytes)+",\"playlists\":{";
        bool first=true;
        for(const auto& [name,tracks]:localPlaylists_){
            long long bytes=0;std::set<std::string> seen;
            for(const auto& t:tracks)if(seen.insert(t.id).second){
                auto it=fileBytes.find(t.id);if(it!=fileBytes.end())bytes+=it->second;}
            if(bytes<=0)continue;
            if(!first)json+=',';first=false;
            json+=jsonQuoted(name)+":"+std::to_string(bytes);
        }
        json+="}}";
        std::lock_guard lock(mu_);offlineStorageJson_=std::move(json);
    }
    void rebuildPlaylistNamesLocked(){
        playlistNames_.clear();playlistNames_.push_back("Offline");playlistNames_.push_back("Recently Added");
        for(auto mix:SmartMixNames)if(!localPlaylists_.contains(std::string(mix)))playlistNames_.emplace_back(mix);
        for(const auto& pl:localPlaylists_)if(pl.first!="Recently Added")playlistNames_.push_back(pl.first);
    }
    // Beta8: switch active profile. Saves current music data, loads target.
    // Download queue/active transfer keep running; their files land in the
    // folder chosen at download start (embedded request carries folder).
    void stashActiveProfile(){
        ProfileSnapshot snap;
        snap.playlists=localPlaylists_;
        {std::lock_guard lock(collectionMetaMu_);snap.collectionMeta=collectionMeta_;}
        snap.playCounts=localPlayCounts_;
        snap.listeningDays=listeningDays_;snap.listeningTotal=listeningTotal_;
        {std::lock_guard lock(profileExtraMu_);
            snap.importedSources=importedSources_;snap.playlistCovers=playlistCovers_;
            snap.sleepChoice=sleepChoice_;}
        snap.contextStore=contextStore_;snap.momentsStore=momentsStore_;
        snap.readFromBackup=libraryReadFromBackup_;
        snap.storageBlocked=libraryStorageBlocked_;
        profileCache_[profiles_.activeId()]=std::move(snap);
    }
    bool restoreCachedProfile(const std::string& id){
        auto it=profileCache_.find(id);
        if(it==profileCache_.end())return false;
        ProfileSnapshot snap=std::move(it->second);
        profileCache_.erase(it);
        localPlaylists_=std::move(snap.playlists);
        {std::lock_guard lock(collectionMetaMu_);collectionMeta_=std::move(snap.collectionMeta);}
        localPlayCounts_=std::move(snap.playCounts);
        listeningDays_=std::move(snap.listeningDays);listeningTotal_=snap.listeningTotal;
        {std::lock_guard lock(profileExtraMu_);
            importedSources_=std::move(snap.importedSources);
            playlistCovers_=std::move(snap.playlistCovers);
            sleepChoice_=std::move(snap.sleepChoice);
            importPreviewJson_="{\"url\":\"\",\"name\":\"\",\"count\":0,\"tracks\":[]}";
            prunePreviewJson_="[]";}
        contextStore_=std::move(snap.contextStore);
        momentsStore_=std::move(snap.momentsStore);
        libraryReadFromBackup_=snap.readFromBackup;
        libraryStorageBlocked_=snap.storageBlocked;
        refreshContextJson();
        ++profileCacheHits_;
        return true;
    }
    bool switchProfile(const std::string& id){
        if(id==profiles_.activeId())return true;
        if(!profiles_.find(id))return false;
        const auto loadStart=std::chrono::steady_clock::now();
        // Persist first (unchanged), then snapshot the outgoing profile so
        // the cache always holds its latest, already-saved state.
        saveLocalPlaylists();savePlayCounts();saveListening();saveProfileExtras();saveContextMoments();
        const std::string outgoing=profiles_.activeId();
        stashActiveProfile();
        if(profiles_.setActive(id)!=lyra_profiles::Status::Ok){
            profileCache_.erase(outgoing);return false;}
        saveProfiles();
        if(!restoreCachedProfile(id)){
            auto dir=profileDir(id);
            localPlaylists_.clear();
            {std::lock_guard lock(collectionMetaMu_);collectionMeta_.clear();}
            bool loaded=readLocalPlaylists(dir/"playlists.dat");
            if(!loaded)loaded=readLocalPlaylists(dir/"playlists.dat.bak");
            libraryReadFromBackup_=loaded&&!std::filesystem::exists(dir/"playlists.dat");
            libraryStorageBlocked_=!loaded&&(std::filesystem::exists(dir/"playlists.dat")||std::filesystem::exists(dir/"playlists.dat.bak"));
            loadPlayCounts();loadListening();loadProfileExtras();loadContextMoments();
        }
        libraryLoadMs_=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now()-loadStart).count();
        refreshProfileStats();refreshOfflineStorage();
        discoveryTracks_.clear();
        std::error_code ec;std::filesystem::create_directories(profileMusicDir(),ec);
        {std::lock_guard lock(mu_);
            activePlaylist_.clear();libraryMode_=1;selected_=-1;page_=0;
            rebuildPlaylistNamesLocked();
            info_="Profile: "+profiles_.active().name;}
        return true;
    }
    std::string createProfile(const std::string& name){
        if(profiles_.size()>=lyra_profiles::kMaxProfiles)return {};
        std::string slug;for(char c:name){char l=char(std::tolower((unsigned char)c));
            if((l>='a'&&l<='z')||(l>='0'&&l<='9'))slug+=l;else if(!slug.empty()&&slug.back()!='-')slug+='-';}
        while(!slug.empty()&&slug.back()=='-')slug.pop_back();
        if(slug.empty())slug="profile";
        if(slug.size()>20)slug.resize(20);
        std::string id=slug;int suffix=2;
        while(profiles_.find(id)){id=slug+"-"+std::to_string(suffix++);if(id.size()>24)return {};}
        int color=int(profiles_.size())%8;
        if(profiles_.add(id,name,color)!=lyra_profiles::Status::Ok)return {};
        saveProfiles();
        std::error_code ec;std::filesystem::create_directories(profileDir(id)/"music",ec);
        return id;
    }
    bool deleteProfile(const std::string& id){
        if(profiles_.size()<=1||!profiles_.find(id))return false;
        if(id==profiles_.activeId()){
            std::string other;for(const auto& pr:profiles_.profiles())if(pr.id!=id){other=pr.id;break;}
            if(other.empty()||!switchProfile(other))return false;
        }
        if(profiles_.remove(id)!=lyra_profiles::Status::Ok)return false;
        profileCache_.erase(id); // Beta14
        saveProfiles();
        std::error_code ec;
        if(id==lyra_profiles::kDefaultProfileId){
            // Default profile files live in config root: remove only its own.
            for(const char* f:{"playlists.dat","playlists.dat.bak","playlists.dat.tmp","play-counts.dat","listening-v1.dat","library-extra-v1.dat","library-extra-v1.tmp","context-v1.dat","context-v1.dat.tmp","moments-v1.dat","moments-v1.dat.tmp","account.token"})
                std::filesystem::remove(self_.getConfigDir()/f,ec);
            std::filesystem::remove_all(self_.getConfigDir()/"music",ec);
            std::filesystem::remove_all(self_.getConfigDir()/"moments",ec);
            std::filesystem::remove_all(self_.getConfigDir()/"profiles"/id,ec);
        }else{
            std::filesystem::remove_all(self_.getConfigDir()/"profiles"/id,ec);
        }
        {std::lock_guard lock(mu_);info_="Profile deleted";}
        return true;
    }
    // Merge imported tracks into a local playlist, dedupe by id. Returns
    // added. A non-empty source URL is remembered per profile for re-sync.
    size_t mergeSyncedTracks(const std::string& name,const std::vector<Track>& incoming,const std::string& source){
        if(name.empty()||name.size()>120)return 0;
        if(!localPlaylists_.contains(name)){
            if(localPlaylists_.size()>=500)return 0;
            localPlaylists_[name]={};
        }
        auto& list=localPlaylists_[name];
        std::set<std::string> seen;for(const auto& t:list)seen.insert(t.id);
        size_t added=0;
        for(const auto& t:incoming){
            if(list.size()>=5000)break;
            if(t.id.empty()||!seen.insert(t.id).second)continue;
            list.push_back(t);++added;
        }
        if(!source.empty())rememberImportedSource(name,source);
        return added;
    }
    std::set<std::string> classicBulkIds_;
    bool classicBulk_=false;
    std::string classicBulkScope_;
    std::string bulkScopeLocked()const{return rightTab_==0?"@search:"+catalogQuery_:rightTab_==3&&libraryMode_==2?activePlaylist_:"";}
    void resetClassicBulkLocked(){classicBulk_=false;classicBulkScope_.clear();classicBulkIds_.clear();}
    bool autoModernDefault_=false;
    lyra_device::Tier deviceTier_=lyra_device::Tier::Mid;
    std::atomic<int> uiQualityMode_{0},globalVisualQuality_{3};
    int coverCount_=0;
    std::map<std::string,std::string> coverImages_;
    // Beta14: bounded LRU cover cache (120 entries, max 240 launcher
    // registrations per session) + 60s negative cache for failed fetches,
    // so long sessions keep getting fresh covers instead of freezing at
    // the first 120, without unbounded texture growth.
    std::deque<std::string> coverLru_; // front = least recently used
    std::map<std::string,std::chrono::steady_clock::time_point> coverFailures_;
    std::atomic<long long> coverCacheHits_{0},coverCacheMisses_{0};
    std::atomic<long long> dedupedRequests_{0},profileCacheHits_{0};
    std::atomic<int64_t> libraryLoadMs_{0}; // last profile/library load
    std::atomic<bool> workerIdle_{false}; // Beta14 merged idle wakeups
    int selected_=-1,page_=0,volume_=75,elapsed_=0,total_=0;
    std::string catalogQuery_,catalogSource_,catalogTitle_,catalogSubtitle_,catalogArt_,catalogError_,hintQuery_,hintJson_="[]",hintFirst_;
    int searchEpoch_=0,pendingCollectionSaveEpoch_=-1,collectionSavePages_=0;
    std::string collectionSaveTitle_,collectionSaveArtist_,collectionSaveArt_;
    std::atomic<int> classicSearchCategory_{0};
    std::atomic<bool> catalogMore_{false},catalogBusy_{false};
    std::chrono::steady_clock::time_point catalogBusySince_{}; // mu_-guarded watchdog
    int repeatMode_=1; // 0 off, 1 all, 2 one; playlists loop by default.
    bool shuffle_=false,bridgePlaylistQueue_=false;
    bool open_=false,typing_=false,hud_=true,lyricsOn_=true,playing_=false,shutdown_=false;
    bool lyricsAutoScroll_=true;
    // The Android dialog is experimental. Never remove the classic UI until JS is ready.
    std::atomic<bool> webVisible_{false},webSearchWanted_{false},modernMenu_{false},webStopping_{false};
    std::atomic<int64_t> menuOpenRequestMs_{0},menuOpenMs_{0}; // Beta7: open->visible latency
    std::atomic<bool> spectrumIdle_{false}; // Beta7: menu closed AND paused (worker-maintained)
    bool webAttempted_=false;
    jclass webClass_=nullptr;
    struct WebCommand {std::string action,setting,value;};
    std::deque<WebCommand> webCommands_;
    bool settingsOpen_=false;int settingsPage_=4,settingsScroll_=0;
    int cameraResetPage_=-1;std::chrono::steady_clock::time_point cameraResetUntil_{};
    std::array<int,sizeof(settingsPageNames)/sizeof(settingsPageNames[0])> classicSettingScroll_{};
    std::atomic<bool> embeddedEnabled_{true},engineWarmup_{true},smartPrefetch_{true},asyncPreparation_{true},embeddedMedia3_{true};
    std::atomic<bool> embeddedDsp_{false},embeddedLoading_{false},externalAudioPlaying_{false};
    std::atomic<int> standaloneSource_{0}; // 0 idle, 1 embedded, 3 offline file
    // Beta15 stream diagnostics (webui state + Classic info line).
    // streamPath_/streamStatus_ are mu_-guarded; the rest atomic.
    std::atomic<long long> streamResolveMs_{-1},streamFirstSoundMs_{-1};
    std::atomic<int> streamRetries_{0};
    std::atomic<int> streamQualityOverride_{-1}; // temporary retry drop
    std::string streamPath_="idle",streamStatus_;
    void setStreamDiag(const std::string& path,const std::string& status){
        std::lock_guard lock(mu_);
        if(!path.empty())streamPath_=path;
        if(!status.empty()){streamStatus_=status;info_=status;}
    }
    std::atomic<bool> adaptivePerformance_{true},crossfade_{false},immersiveSound_{false},compactUi_{true};
    std::atomic<int> crossfadeSeconds_{5},immersiveMode_{0},hudTheme_{0},engineProfile_{1},discoveryMode_{0};
    // Open, Search, Next, Previous, Play/Pause, Stop, Repeat, Shuffle,
    // Volume+, Volume-, Lyrics and HUD.
    lyra_keys::Bindings keybinds_=lyra_keys::defaults();
    int bindingPending_=0,mutedVolume_=75;
    std::set<int> heldModifiers_;
    int loneModifier_=0;
    int bindingAction_=-1;
    std::set<int> pressedKeys_;
    // Beta11 KEYBIND: toast/test-mode settings (default off), Modern text
    // input focus reported by WebUI, last-key diagnostic (real physical
    // native events and WebUI-forwarded physical keys only), held-key
    // timestamps for stuck-modifier expiry, capture start, and a short
    // cross-source dedupe so one physical press delivered by both the
    // launcher and the WebView cannot fire twice. All mu_ except atomics.
    std::atomic<bool> keybindToast_{false},keybindTestMode_{false};
    std::atomic<bool> webTyping_{false};
    int keyLastCode_=0;std::string keyLastName_,keyLastAction_,keyLastTime_,keyLastSource_;
    std::map<int,std::chrono::steady_clock::time_point> pressedAt_,modifierAt_;
    std::chrono::steady_clock::time_point bindingSince_{};
    int lastDispatchCode_=0;std::string lastDispatchSource_;
    std::chrono::steady_clock::time_point lastDispatchAt_{};
    std::set<int> menuPointers_;
    std::set<int> hudGesturePointers_;
    std::set<int> lyricPointers_;
    std::map<int,float> pointerStartX_;
    std::map<int,float> pointerStartY_;
    std::map<int,int> pointerStartPage_;
    std::set<int> pointerDragged_;
    int playerLyricOffset_=0;
    std::atomic<bool> enabled_{false};
    std::atomic<int> hudSize_{84},hudX_{3},hudY_{93},panelTop_{15};
    std::atomic<int> hudLyricPosition_{0};
    std::atomic<bool> hudLyrics_{true},hudLyricFree_{false},hudShowCover_{true},hudShowArtist_{true},hudShowProgress_{true};
    std::atomic<int> hudLyricX_{50},hudLyricY_{78},hudLyricSize_{100},hudLyricOpacity_{100},hudLyricAlign_{1},hudLyricColor_{0},hudLyricBackdrop_{0},hudLyricOutline_{100};
    std::atomic<bool> hudLyricRomanized_{true},hudShowEqualizer_{true};
    std::atomic<int> hudLyricReadingGap_{100},hudLyricMotion_{3};
    std::atomic<int> hudLyricWidth_{85},hudLyricPadding_{70},hudLyricWrap_{1},hudLyricExitMs_{420},hudLyricEmphasis_{75};
    std::map<std::string,float> hudTextMetrics_;
    std::atomic<bool> hudFullKaraoke_{true},settingsAdvancedMode_{false},hudContextLyrics_{false};
    std::atomic<int> uiLanguage_{0}; // Beta18: 0 Auto, 1..12 fixed UI language
    std::atomic<int> hudCapsuleWeight_{1},hudCapsuleMusic_{0};
    std::atomic<bool> lyricSmartPrefetch_{true};
    std::atomic<int> hudCapsuleWordHeight_{115},hudCapsuleWordOpacity_{95},hudCapsuleWordColor_{0};
    std::atomic<int> hudCapsuleLength_{50},hudCapsuleHeight_{100},hudCapsuleOverflow_{0},hudCapsuleIntensity_{75};
    std::atomic<int> hudInactiveOpacity_{35},hudHighlightMs_{140},hudKaraokeStyle_{1},hudPresetSlot_{1};
    std::string webSession_; // game-process lifetime only, never persisted to disk
    int webKeyNavigation_=-1;
    uint64_t webLyricsRevision_=0;
    std::shared_ptr<const std::string> webLyricsJson_; // revision-cached, only one current track
    // Beta11 snapshot segment revisions + cache: each segment's
    // revision bumps iff its JSON content changes, and unchanged
    // track/playlist segments reuse the cached JSON instead of
    // rebuilding it every poll. Output is byte-identical apart
    // from the additive rev/revs fields (web only). The WebUI
    // already consumes state.rev to skip its settings stringify;
    // revs.* lets it skip the other segments the same way.
    struct SnapshotSegment{
        std::shared_ptr<const std::string> json;
        uint64_t rev=0;
    };
    struct TrackSegmentCache{
        SnapshotSegment seg;
        std::vector<Track> key;
        std::map<std::string,int> counts;
        std::set<std::string> offline;
        bool enrich=false;
    };
    TrackSegmentCache tracksSeg_,queueSeg_,playlistTracksSeg_;
    SnapshotSegment namesSeg_;
    std::vector<std::string> namesKey_;
    // Beta12: remaining segments resolve through the input-keyed
    // cache in SnapshotSegments.hpp instead of rebuilding their
    // JSON on every snapshot poll. Revisions bump only when the
    // rebuilt bytes actually change.
    lm_snapshot::SegmentCache settingsSeg_[2]; // [ore, web]
    lm_snapshot::SegmentCache savedCollectionsSeg_,extensionsSeg_,
        cosmeticsSeg_,profilesSeg_;
    uint64_t playlistsRev_=0;
    uint64_t playlistsNamesRev_=~uint64_t(0);
    uint64_t playlistsTracksRev_=~uint64_t(0);
    std::mutex snapshotSegMu_;
    mutable std::mutex settingsFileMu_;
    bool settingsWritePending_=true; // guarded by settingsFileMu_
    std::atomic<int64_t> settingsFlushAtMs_{0}; // Beta10 coalesced write deadline
    int64_t settingsFlushRetryMs_=1000; // Beta11 write-failure retry backoff (settingsFileMu_)
    inline static thread_local bool deferSettingWrites_=false;
    std::atomic<int> hudLyricReadingSize_{70},hudLyricTransition_{270},hudLyricSlide_{20},hudLyricMaxChars_{70},hudLyricCorner_{50},hudPanelOpacity_{100};
    std::atomic<bool> animation_{true};
    std::atomic<bool> browserEnabled_{false},worldLyrics3D_{true},romanizeLyrics_{true};
    // Beta5: Discord default OFF; 3D romanization is its own opt-in,
    // independent of HUD romanization, also default OFF.
    std::atomic<bool> discordPresence_{false},discordCover_{true},discordProgress_{true};
    std::atomic<int> discordActivityType_{1}; // Beta9: 0 Playing, 1 Listening (default, device-proven visible)
    std::atomic<bool> lyric3dRomanized_{false};
    lm_discord::Bridge discord_;
    std::atomic<int> worldFont_{0},worldTextScript_{0};
    std::atomic<bool> lyricsRebuild_{false};
    std::map<std::string,std::string> savedSettings_;
    std::map<std::string,std::vector<Track>> localPlaylists_;
    using CollectionMeta=lm_library::CollectionMeta;
    mutable std::mutex collectionMetaMu_;
    std::map<std::string,CollectionMeta> collectionMeta_;
    std::string collectionRefreshName_,classicCollectionMenu_;
    int classicExtensionEdit_=-1;
    mutable std::mutex extensionRepoMu_;
    std::vector<Track> extensionRepoEntries_;
    std::atomic<int> extensionRepoCount_{0},extensionRepoTarget_{0};
    std::atomic<bool> extensionRepoBusy_{false},extensionProbeBusy_{false};
    std::string extensionProbeUrl_;
    std::string extensionRepoUrl_,extensionRepoError_;
    int extensionPriority(int i)const{
        try{return std::clamp(std::stoi(remembered(("extensionPriority"+std::to_string(i)).c_str(),std::to_string(i+1).c_str())),1,lyra_extensions::slots);}catch(...){return i+1;}
    }
    std::string enabledCatalogExtensions(bool audioOnly=true)const{
        std::vector<lyra_extensions::Source> sources;
        for(int i=0;i<lyra_extensions::slots;++i){const auto slot=std::to_string(i);
            sources.push_back({i,extensionPriority(i),remembered(("extensionEnabled"+slot).c_str(),"false")=="true",remembered(("extensionStreamEnabled"+slot).c_str(),"false")=="true",remembered(("extensionUrl"+slot).c_str(),"")});
        }
        std::string extensions="[";
        for(const auto& source:lyra_extensions::ordered(std::move(sources),audioOnly)){
            if(extensions.size()>1)extensions+=',';extensions+=jsonQuoted(source.url);
        }
        return extensions+"]";
    }
    bool requestExtensionRepository(const std::string& url){
        if(url.size()>300||!url.starts_with("https://")||url.size()<=8||url.find_first_of(" @?#\\\r\t\n")!=std::string::npos)return false;
        std::lock_guard lock(mu_);
        if(shutdown_||jobs_.size()>=30||extensionRepoBusy_||extensionProbeBusy_)return false;
        {std::lock_guard repoLock(extensionRepoMu_);extensionRepoEntries_.clear();extensionRepoUrl_=url;extensionRepoError_.clear();extensionRepoCount_=0;extensionRepoBusy_=true;}
        persistSetting("extensionRepoUrl",url);
        jobs_.push_back({Action::ExtensionRepository,url});cv_.notify_one();return true;
    }
    bool installRepositoryEntry(size_t index,int slot){
        if(slot<0||slot>=lyra_extensions::slots)return false;
        std::string url;
        {std::lock_guard lock(extensionRepoMu_);if(extensionRepoBusy_||index>=extensionRepoEntries_.size())return false;url=extensionRepoEntries_[index].id;}
        return extensionCommand("extensionSet",std::to_string(slot),url);
    }
    std::map<std::string,std::string> extensionHealth_;
    bool requestExtensionProbe(const std::string& url){
        if(url.empty())return false;
        std::lock_guard lock(mu_);
        if(shutdown_||jobs_.size()>=30||extensionRepoBusy_||extensionProbeBusy_)return false;
        extensionProbeUrl_=url;extensionProbeBusy_=true;extensionHealth_[url]="Checking...";
        jobs_.push_back({Action::ExtensionProbe,url});cv_.notify_one();return true;
    }
    std::string extensionHealth(const std::string& url){std::lock_guard lock(mu_);auto i=extensionHealth_.find(url);return i==extensionHealth_.end()?"Not tested":i->second;}
    std::vector<std::string> classicLibraryLocked()const{
        std::set<std::string> albums;{std::lock_guard lock(collectionMetaMu_);for(const auto& [name,m]:collectionMeta_)if(m.source.starts_with("@browse:MPRE"))albums.insert(name);}
        auto out=visibleLibrary(playlistNames_,localFolder_,albums);
        if(localFolder_.empty()){
            std::vector<std::string> head;
            for(const auto& pr:profiles_.profiles())
                head.push_back(std::string(pr.id==profiles_.activeId()?"Profile: ":"Switch profile: ")+pr.name+" ["+pr.id+"]");
            // Beta10 Classic parity (mu_ held by caller): Context Mix,
            // import sync, weekly recap, Moments. No rename/delete zones.
            for(size_t i=0;i<std::min<size_t>(classicContextMixes_.size(),12);++i){
                const auto& [id,label]=classicContextMixes_[i];
                const bool active=!classicActiveContext_.empty()&&
                    (classicActiveContext_==id||classicActiveContext_==label);
                head.push_back(std::string(active?"Context Mix (active): ":"Context Mix: ")+label+" ["+id+"]");}
            {std::unique_lock extra(profileExtraMu_,std::try_to_lock);
             if(extra){size_t shown=0;
                for(const auto& [name,url]:importedSources_){
                    if(shown++>=20)break;
                    head.push_back("Sync import: "+name);}}}
            {std::string recap=classicRecapText_;
             if(recap.empty()&&!listeningStats_.empty()){
                auto at=listeningStats_.find("Last 7 days:");
                recap=at==std::string::npos?listeningStats_.substr(0,listeningStats_.find('\n'))
                    :listeningStats_.substr(at,listeningStats_.find('\n',at)-at);}
             if(!recap.empty()){
                if(recap.size()>56)recap.resize(56);
                head.push_back("Weekly recap: "+recap);}}
            if(!streamStatus_.empty()){
                std::string stream="Stream: "+streamStatus_;
                if(stream.size()>56)stream.resize(56);
                head.push_back(stream);}
            head.push_back("Moment: Capture");
            for(size_t i=0;i<std::min<size_t>(classicMoments_.size(),20);++i)
                head.push_back("Moment: "+classicMoments_[i].second+" ["+classicMoments_[i].first+"]");
            out.insert(out.begin(),head.begin(),head.end());
        }
        return out;
    }
    std::string savedCollectionName(std::string_view source)const{
        std::lock_guard lock(collectionMetaMu_);
        for(const auto& [name,m]:collectionMeta_)if(m.source==source)return name;
        return {};
    }
    bool restoringSettings_=false;
    std::atomic<int> lyricPresetSlot_{1};
    const std::atomic<bool> useBridge_{false}; // immutable Embedded-only routing
    std::atomic<bool> lyricsBelow_{false},floatingLyrics_{false};
    std::chrono::steady_clock::time_point lyricChanged_{std::chrono::steady_clock::now()};
    std::chrono::steady_clock::time_point bridgePositionStamp_{std::chrono::steady_clock::now()};
    std::chrono::steady_clock::time_point playerPositionStamp_{std::chrono::steady_clock::now()};
    std::chrono::steady_clock::time_point panelToggled_{std::chrono::steady_clock::now()};
    std::chrono::steady_clock::time_point contentChanged_{std::chrono::steady_clock::now()};
    std::chrono::steady_clock::time_point lastHiddenHudTap_{};
    std::string playbackError_;

public:
    LeviMusic():self_(*ll::mod::NativeMod::current()){}
    static LeviMusic& instance(){static LeviMusic mod;return mod;}

    // Transport-independent model for the future verified Gameface host.
    // Never exposes bridge credentials, local paths or arbitrary native calls.
    std::string oreProbeSnapshot(){
        if(!enabled_)return "{}";
        std::string title,artist,art;
        int pos,dur;bool playing;
        {
            std::lock_guard lock(mu_);
            title=title_;artist=artist_;art=coverUrl_;pos=elapsed_;dur=total_;playing=playing_;
            if(playing){
                auto stamp=useBridge_?bridgePositionStamp_:playerPositionStamp_;
                auto age=std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now()-stamp).count();
                pos=int(std::min<int64_t>(dur>0?dur:INT32_MAX,int64_t(pos)+
                    std::clamp<int64_t>(age,0,useBridge_?1300:30000)));
            }
        }
        auto palette=lm_oreui::paletteFor(art);
        return "{\"version\":1,\"title\":"+jsonQuoted(title)+",\"artist\":"+jsonQuoted(artist)+
            ",\"playing\":"+(playing?"true":"false")+",\"compact\":"+(compactUi_?"true":"false")+
            ",\"elapsed\":"+std::to_string(pos)+",\"duration\":"+std::to_string(dur)+
            ",\"art\":"+jsonQuoted(lm_oreui::thumbnailFor(art))+
            ",\"palette\":["+jsonQuoted(palette[0])+","+jsonQuoted(palette[1])+","+jsonQuoted(palette[2])+"]}";
    }
    std::string oreSnapshot(bool web=false){
        if(!enabled_||(!web&&!lm_oreui::profileSupported))return "{}";
        std::string title,artist,art,playlist,language,info,stats,session,lyricDiag;
        lyra_keys::Bindings webKeys{};
        std::vector<Track> search,queue,songs;
        std::map<std::string,int> playCounts;
        std::set<std::string> offlineIds;
        std::vector<std::string> names;
        std::vector<Lyric> cues;
        int pos,dur,vol,repeat,keyNavigation=-1,keyLastCode=0;bool playing,shuffle,hud,lyricsOn,playlistLoaded;
        std::string keyLastName,keyLastAction,keyLastTime,keyLastSource;
        uint64_t lyricsRevision=0;std::shared_ptr<const std::string> lyricsJson;
        {
            std::lock_guard lock(mu_);
            title=title_;artist=artist_;art=coverUrl_;playlist=activePlaylist_;info=info_;stats=listeningStats_;lyricDiag=lyricDiag_;
            webKeys=keybinds_;session=webSession_;if(web)keyNavigation=std::exchange(webKeyNavigation_,-1);
            keyLastCode=keyLastCode_;keyLastName=keyLastName_;keyLastAction=keyLastAction_;
            keyLastTime=keyLastTime_;keyLastSource=keyLastSource_;
#if defined(LEVI_STANDALONE)
            language=romanizationLanguage_;
#endif
            search=searchCache_;queue=queueTracks_;names=playlistNames_;
            playlistLoaded=libraryMode_==2;
            if(playlistLoaded){songs=results_;playCounts=localPlayCounts_;}
            pos=elapsed_;dur=total_;vol=volume_;repeat=repeatMode_;
            playing=playing_;shuffle=shuffle_;hud=hud_;lyricsOn=lyricsOn_;
            if(lyricsOn){
                lyricsRevision=lyricPaintRevision_;
                if(web&&webLyricsRevision_==lyricsRevision&&webLyricsJson_)lyricsJson=webLyricsJson_;
                else cues=lyrics_;
            }else if(web){webLyricsJson_.reset();webLyricsRevision_=0;}
            if(playing){
                const auto stamp=useBridge_?bridgePositionStamp_:playerPositionStamp_;
                auto age=std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now()-stamp).count();
                pos=int(std::min<int64_t>(dur>0?dur:INT32_MAX,int64_t(pos)+
                    std::clamp<int64_t>(age,0,useBridge_?1300:30000)));
            }
        }
        std::string offlineStatus,offlineActiveId,offlineQueuedIds,offlineQueueJson,catalogSource,catalogTitle,catalogSubtitle,catalogArt,catalogError,catalogQuery,hintQuery,hintJson;{std::lock_guard lock(mu_);offlineStatus=offlineStatus_;offlineActiveId=offlineActiveId_;offlineQueuedIds=offlineQueuedIds_;offlineQueueJson=offlineQueueJson_;catalogSource=catalogSource_;catalogTitle=catalogTitle_;catalogSubtitle=catalogSubtitle_;catalogArt=catalogArt_;catalogError=catalogError_;catalogQuery=catalogQuery_;hintQuery=hintQuery_;hintJson=hintJson_;}
        auto boolean=[](bool v){return v?"true":"false";};
        auto diagFloat=[](float v){char buf[32];std::snprintf(buf,sizeof(buf),"%.1f",double(std::isfinite(v)?v:0.f));return std::string(buf);};
        if(playlistLoaded&&!songs.empty())
            offlineIds=offlineIdsSnapshot();
        // Beta4: playlistTracks carry addedAt/playCount/offline so
        // Library Recently-added / Most-played / Offline-only sort
        // and filter work on real data (search/queue stay lean).
        auto list=[&](const std::vector<Track>& tracks,bool enrich=false){
            std::string out;out.reserve(2+std::min<size_t>(tracks.size(),1200)*(enrich?220:170));out="[";
            for(size_t i=0;i<std::min<size_t>(tracks.size(),1200);++i){
                const auto& t=tracks[i];if(i)out+=',';
                out+="{\"id\":"+jsonQuoted(t.id)+",\"title\":"+jsonQuoted(t.title)+
                    ",\"artist\":"+jsonQuoted(t.artist)+",\"art\":"+jsonQuoted(t.art)+",\"album\":"+jsonQuoted(t.album)+",\"kind\":"+jsonQuoted(t.kind)+",\"artistId\":"+jsonQuoted(t.artistId)+",\"albumId\":"+jsonQuoted(t.albumId);
                if(enrich){
                    const auto pc=playCounts.find(t.id);
                    out+=",\"addedAt\":"+std::to_string(t.addedAt)+
                        ",\"playCount\":"+std::to_string(
                            pc==playCounts.end()?0:pc->second)+
                        ",\"offline\":"+
                        std::string(offlineIds.count(t.id)?"true":"false");
                }
                out+="}";
            }
            return out+"]";
        };
        // Beta11: resolve cached segments (exact-output: a cache
        // hit appends the identical bytes the builder would make).
        auto sameTracks=[](const std::vector<Track>& a,
                           const std::vector<Track>& b,bool enrich){
            if(a.size()!=b.size())return false;
            for(size_t i=0;i<a.size();++i){
                const auto& x=a[i];const auto& y=b[i];
                if(x.id!=y.id||x.title!=y.title||x.artist!=y.artist||
                   x.art!=y.art||x.album!=y.album||x.kind!=y.kind||
                   x.artistId!=y.artistId||x.albumId!=y.albumId)
                    return false;
                if(enrich&&x.addedAt!=y.addedAt)return false;
            }
            return true;
        };
        std::shared_ptr<const std::string> tracksJson,queueJson,
            playlistTracksJson,namesJson;
        uint64_t tracksRev=0,queueRev=0,playlistsRev=0;
        {
            std::lock_guard segLock(snapshotSegMu_);
            auto resolve=[&](TrackSegmentCache& cache,
                             const std::vector<Track>& tracks,
                             bool enrich){
                if(cache.seg.json&&cache.enrich==enrich&&
                   sameTracks(cache.key,tracks,enrich)&&
                   (!enrich||(cache.counts==playCounts&&
                              cache.offline==offlineIds)))
                    return cache.seg;
                cache.key=tracks;cache.enrich=enrich;
                cache.counts=enrich?playCounts
                                    :std::map<std::string,int>{};
                cache.offline=enrich?offlineIds
                                     :std::set<std::string>{};
                std::string built=list(tracks,enrich);
                if(!cache.seg.json||*cache.seg.json!=built){
                    cache.seg.json=
                        std::make_shared<const std::string>(
                            std::move(built));
                    ++cache.seg.rev;
                }
                return cache.seg;
            };
            const auto tSeg=resolve(tracksSeg_,search,false);
            const auto qSeg=resolve(queueSeg_,queue,false);
            const auto pSeg=resolve(playlistTracksSeg_,songs,true);
            tracksJson=tSeg.json;queueJson=qSeg.json;
            playlistTracksJson=pSeg.json;
            tracksRev=tSeg.rev;queueRev=qSeg.rev;
            if(!namesSeg_.json||namesKey_!=names){
                namesKey_=names;
                std::string built="[";
                for(size_t i=0;i<std::min<size_t>(names.size(),1200);++i){
                    if(i)built+=',';built+=jsonQuoted(names[i]);}
                built+="]";
                if(!namesSeg_.json||*namesSeg_.json!=built){
                    namesSeg_.json=
                        std::make_shared<const std::string>(
                            std::move(built));
                    ++namesSeg_.rev;
                }
            }
            namesJson=namesSeg_.json;
            if(playlistsNamesRev_!=namesSeg_.rev||
               playlistsTracksRev_!=pSeg.rev){
                playlistsNamesRev_=namesSeg_.rev;
                playlistsTracksRev_=pSeg.rev;
                ++playlistsRev_;
            }
            playlistsRev=playlistsRev_;
        }
        std::string out;out.reserve(4096+tracksJson->size()+
            queueJson->size()+playlistTracksJson->size());
        out="{\"version\":1,\"title\":"+jsonQuoted(title)+",\"artist\":"+jsonQuoted(artist)+
            ",\"art\":"+jsonQuoted(art)+",\"playing\":"+boolean(playing)+
            ",\"compact\":"+boolean(compactUi_)+",\"animation\":"+boolean(animation_)+
            ",\"elapsed\":"+std::to_string(pos)+",\"duration\":"+std::to_string(dur)+
            ",\"volume\":"+std::to_string(vol)+",\"repeat\":"+std::to_string(repeat)+
            ",\"shuffle\":"+boolean(shuffle)+",\"tracks\":"+*tracksJson+",\"queue\":"+*queueJson+
            ",\"playlistTracks\":"+*playlistTracksJson+",\"activePlaylist\":"+jsonQuoted(playlist);
        auto palette=lm_oreui::paletteFor(art);
        out+=",\"palette\":["+jsonQuoted(palette[0])+","+jsonQuoted(palette[1])+","+jsonQuoted(palette[2])+"]";
        if(web)out+=",\"buildVersion\":"+jsonQuoted(LEVI_BUILD_VERSION)+",\"uiSession\":"+jsonQuoted(session);
        if(web)out+=",\"librarySort\":"+std::to_string(librarySortMode_.load())+",\"deviceTier\":"+std::to_string(int(deviceTier_))+",\"qualityFloor\":"+std::to_string(lyra_device::qualityFloor(deviceTier_))+",\"runtimePressure\":"+std::to_string(lm_world3d::effectivePressure());
        if(web)out+=",\"embeddedDsp\":"+std::string(boolean(embeddedDsp_))+",\"loading\":"+boolean(embeddedLoading_)+",\"engine\":"+jsonQuoted(standaloneSource_==1?(externalAudioPlaying_?"Extension audio":"Embedded"):standaloneSource_==3?"Offline":embeddedEnabled_?"Embedded (ready on demand)":"Embedded unavailable")+",\"ambientLevel\":"+diagFloat(ambientLevel_.load())+",\"info\":"+jsonQuoted(info)+",\"playlistLoaded\":"+boolean(playlistLoaded&&!playlist.empty());
        if(web)out+=",\"offlineBusy\":"+std::string(boolean(offlineBusy_))+",\"offlineStatus\":"+jsonQuoted(offlineStatus)+",\"offlineActiveId\":"+jsonQuoted(offlineActiveId)+",\"offlineQueuedIds\":"+jsonQuoted(offlineQueuedIds)+",\"offlineQueue\":"+(offlineQueueJson.empty()?"[]":offlineQueueJson)+",\"offlinePaused\":"+std::string(boolean(offlinePaused_))+",\"sleepRemainingSec\":"+std::to_string(sleepRemainingSec_.load())+",\"sleepEndOfPlaylist\":"+boolean(sleepEndOfPlaylist_.load())+",\"sleepTracksLeft\":"+std::to_string(sleepTracksLeft_.load())+",\"sleepEndOfTrack\":"+std::string(boolean(sleepEndOfTrack_.load()))+",\"searchHasMore\":"+boolean(catalogMore_)+",\"searchLoadingMore\":"+boolean(catalogBusy_)+",\"discoverySource\":"+jsonQuoted(catalogSource)+",\"discoveryTitle\":"+jsonQuoted(catalogTitle)+",\"discoverySubtitle\":"+jsonQuoted(catalogSubtitle)+",\"discoveryArt\":"+jsonQuoted(catalogArt)+",\"discoveryError\":"+jsonQuoted(catalogError)+",\"discoveryQuery\":"+jsonQuoted(catalogQuery)+",\"suggestionQuery\":"+jsonQuoted(hintQuery)+",\"suggestions\":"+(hintJson.empty()?"[]":hintJson);
        if(web)out+=",\"activeParticles\":"+std::to_string(lyra_newenv::activeParticles.load());
        if(web)out+=","+discord_.statusFieldsJson(); // Beta10 structured status + compat fields
        if(web){const auto sp=lm_world3d::specialSnapshot();
            std::string toastTitle,toastSub;int toastSeq;
            {std::lock_guard lock(mu_);toastTitle=specialToastTitle_;toastSub=specialToastSub_;toastSeq=specialToastSeq_;}
            // Beta10: "leaving" lets the WebUI keep the banner/diag
            // during the 0.6s fade-out and clear them right after;
            // specialSnapshot() already zeroes the diag fields when
            // neither active nor leaving, so no stale Incursion
            // skyEvent/flash can reach the banner.
            out+=",\"specialEnv\":{\"active\":"+std::string(boolean(sp.active))+
                 ",\"leaving\":"+std::string(boolean(sp.leaving))+
                 ",\"envName\":"+jsonQuoted(sp.envName)+",\"song\":"+jsonQuoted(sp.song)+
                 ",\"artist\":"+jsonQuoted(sp.artist)+",\"held\":"+boolean(sp.held)+
                 ",\"previewPct\":"+std::to_string(sp.previewPct)+
                 ",\"preview\":"+boolean(sp.preview)+",\"previewVerse\":"+boolean(sp.previewVerse)+",\"master\":"+boolean(sp.master)+
                 ",\"index\":"+std::to_string(sp.index)+",\"phase\":"+std::to_string(sp.phase)+
                 ",\"quads\":"+std::to_string(sp.quads)+
                 ",\"anchorMode\":"+std::to_string(lm_world3d::specialAnchorMode.load())+
                 ",\"anchorDistance\":"+std::to_string(sp.anchorDist)+
                 ",\"chorus\":"+std::to_string(sp.chorusPct)+
                 ",\"material\":"+jsonQuoted(sp.material)+
                 ",\"domainCenter\":["+diagFloat(sp.domainX)+","+diagFloat(sp.domainY)+","+diagFloat(sp.domainZ)+"]"+
                 ",\"domainRadius\":"+diagFloat(sp.domainRadius)+
                 ",\"heroQuads\":"+std::to_string(sp.heroQuads)+
                 ",\"domainQuads\":"+std::to_string(sp.domainQuads)+
                 ",\"particleQuads\":"+std::to_string(sp.particleQuads)+
                 ",\"eyeOffset\":"+diagFloat(sp.eyeOffset)+
                 ",\"eyeCalibrated\":"+std::string(boolean(sp.eyeCalibrated))+
                 ",\"innerFloorQuads\":"+std::to_string(sp.innerFloorQuads)+
                 ",\"steppingStoneQuads\":"+std::to_string(sp.steppingStoneQuads)+
                 ",\"qualityTier\":"+std::to_string(sp.qualityTier)+
                 ",\"incursionUltraLocked\":"+std::string(boolean(sp.incursionUltraLocked))+
                 ",\"effRadius\":"+diagFloat(sp.effRadiusM)+
                 ",\"effHero\":"+diagFloat(sp.effHeroM)+
                 ",\"budget\":"+std::to_string(sp.budget)+
                 ",\"skyEvent\":"+std::string(boolean(sp.skyEvent))+
                 ",\"planetRadius\":"+diagFloat(sp.planetRadius)+
                 ",\"planetSeparation\":"+diagFloat(sp.planetSeparation)+
                 ",\"impact\":"+diagFloat(sp.impact)+
                 ",\"angularDiameter\":"+diagFloat(sp.angularDiameter)+
                 ",\"approach\":"+diagFloat(sp.approach)+
                 ",\"ending\":"+diagFloat(sp.ending)+
                 ",\"flash\":"+diagFloat(sp.flash)+
                 ",\"planetQuads\":"+std::to_string(sp.planetQuads)+
                 ",\"skyQuads\":"+std::to_string(sp.skyQuads)+
                 ",\"impactQuads\":"+std::to_string(sp.impactQuads)+
                 ",\"surroundingsQuads\":"+std::to_string(sp.surroundingsQuads)+
                 ",\"effDomainRadius\":"+std::to_string(sp.effDomainPct)+
                 ",\"effHeroDistance\":"+std::to_string(sp.effHeroPct)+
                 ",\"compClusters\":"+std::to_string(sp.compClusters)+
                 ",\"compSpread\":"+diagFloat(sp.compSpread)+
                 ",\"compBackShare\":"+diagFloat(sp.compBackShare)+
                 ",\"compFocus\":"+diagFloat(sp.compFocus)+
                 ",\"toastSeq\":"+std::to_string(toastSeq)+
                 ",\"toastTitle\":"+jsonQuoted(toastTitle)+",\"toastSub\":"+jsonQuoted(toastSub)+"}";}
        if(web)out+=",\"envReaction\":"+std::to_string(lyra_newenv::diagReaction.load())+",\"envFogCoverage\":"+std::to_string(lyra_newenv::diagFogCoverage.load())+",\"quadsPerFrame\":"+std::to_string(lyra_newenv::diagQuadsPerFrame.load())+",\"renderCacheHits\":"+std::to_string(lyra_newenv::diagCacheHitsPerFrame.load())+",\"renderCacheMisses\":"+std::to_string(lyra_newenv::diagCacheMissesPerFrame.load())+",\"renderCulled\":"+std::to_string(lyra_newenv::diagCulledPerFrame.load());
        if(web){
            // Beta12 segment cache: profiles + per-profile extras.
            const std::string activeId=profiles_.activeId();
            const auto profileList=profiles_.profiles();
            std::string stats,storage,preview,prune,sleep;
            std::map<std::string,std::string> sources,covers;
            {std::lock_guard lock(mu_);stats=profileStatsJson_;storage=offlineStorageJson_;}
            std::string ctxMixes,ctxMoments,ctxRecap;
            {std::lock_guard lock(profileExtraMu_);sources=importedSources_;covers=playlistCovers_;
             sleep=sleepChoice_;preview=importPreviewJson_;prune=prunePreviewJson_;
             ctxMixes=contextMixesJson_;ctxMoments=momentsJson_;ctxRecap=recapJson_;}
            lm_snapshot::KeyBuilder kb;
            kb.add(activeId);
            for(const auto& pr:profileList)
                kb.add(pr.id).add(pr.name).addInt(pr.color)
                  .addInt(pr.icon).addBool(pr.autoDownload);
            kb.add(stats).add(storage).add(preview).add(prune)
              .add(sleep).add(ctxMixes).add(ctxMoments).add(ctxRecap);
            for(const auto& [k,v]:sources)kb.add(k).add(v);
            kb.addInt(-1);
            for(const auto& [k,v]:covers)kb.add(k).add(v);
            std::shared_ptr<const std::string> seg;
            {std::lock_guard segLock(snapshotSegMu_);
             seg=profilesSeg_.resolve(kb.take(),[&]{
                std::string o=",\"activeProfile\":"+jsonQuoted(activeId)+",\"profiles\":[";
                bool first=true;for(const auto& pr:profileList){if(!first)o+=',';first=false;
                    o+="{\"id\":"+jsonQuoted(pr.id)+",\"name\":"+jsonQuoted(pr.name)+",\"color\":"+std::to_string(pr.color)+
                        ",\"icon\":"+std::to_string(pr.icon)+",\"autoDownload\":"+boolean(pr.autoDownload)+"}";}
                o+="]";
                auto stringMap=[](const std::map<std::string,std::string>& m){
                    std::string r="{";bool f=true;
                    for(const auto& [k,v]:m){if(!f)r+=',';f=false;r+=jsonQuoted(k)+":"+jsonQuoted(v);}
                    return r+"}";};
                o+=",\"profileStats\":"+(stats.empty()?"{}":stats)+",\"importedSources\":"+stringMap(sources)+
                     ",\"playlistCovers\":"+stringMap(covers)+",\"offlineStorage\":"+(storage.empty()?"{}":storage)+
                     ",\"sleepChoice\":"+jsonQuoted(sleep)+",\"importPreview\":"+(preview.empty()?"{}":preview)+
                     ",\"prunePreview\":"+(prune.empty()?"[]":prune)+",\"contextMixes\":"+(ctxMixes.empty()?"[]":ctxMixes)+
                     ",\"moments\":"+(ctxMoments.empty()?"[]":ctxMoments)+",\"recap\":"+(ctxRecap.empty()?"{}":ctxRecap);
                return o;
             }).first;}
            out+=*seg;
        }
        if(web&&menuOpenMs_.load()>0)out+=",\"menuOpenMs\":"+std::to_string(menuOpenMs_.load());
        // Beta14 optimization diagnostics (additive, web state only).
        if(web)out+=",\"libraryLoadMs\":"+std::to_string(libraryLoadMs_.load())+
            ",\"coverCacheHits\":"+std::to_string(coverCacheHits_.load())+
            ",\"coverCacheMisses\":"+std::to_string(coverCacheMisses_.load())+
            ",\"dedupedRequests\":"+std::to_string(dedupedRequests_.load())+
            ",\"profileCacheHits\":"+std::to_string(profileCacheHits_.load())+
            ",\"workerIdle\":"+boolean(workerIdle_.load());
        if(web){std::string sp,ss;{std::lock_guard lock(mu_);sp=streamPath_;ss=streamStatus_;}
            out+=",\"streamResolveMs\":"+std::to_string(streamResolveMs_.load())+
                 ",\"streamFirstSoundMs\":"+std::to_string(streamFirstSoundMs_.load())+
                 ",\"streamRetries\":"+std::to_string(streamRetries_.load())+
                 ",\"streamPath\":"+jsonQuoted(sp)+
                 ",\"streamStatus\":"+jsonQuoted(ss);}
        if(web)out+=",\"listeningStats\":"+jsonQuoted(stats)+",\"motionDiagnostics\":"+jsonQuoted(lm_world3d::motionDiagnostics())+",\"ambientDiagnostics\":"+jsonQuoted(lm_world3d::ambientDiagnostics())+",\"performanceDiagnostics\":"+jsonQuoted(lyra_perf::summary());
        // Beta10 diagnostics bridge (filled via beta10ClassicState()).
        if(web){std::string activeContext;size_t momentsCount;{std::lock_guard lock(mu_);
            activeContext=classicActiveContext_;momentsCount=classicMoments_.size();}
            out+=",\"activeContext\":"+jsonQuoted(activeContext)+
                 ",\"momentsCount\":"+std::to_string(momentsCount);}
        out+=",\"playlists\":"+*namesJson;
        if(web){
            // Beta12 segment cache: savedCollections. Key and build
            // read the same locked map; on a hit only the key is
            // walked, no JSON quoting or concatenation runs.
            std::shared_ptr<const std::string> seg;
            {std::lock_guard metaLock(collectionMetaMu_);
             lm_snapshot::KeyBuilder kb;
             for(const auto& [name,m]:collectionMeta_)
                 kb.add(name).add(m.source).add(m.title)
                   .add(m.artist).add(m.art);
             std::lock_guard segLock(snapshotSegMu_);
             seg=savedCollectionsSeg_.resolve(kb.take(),[&]{
                std::string o=",\"savedCollections\":{";
                bool first=true;
                for(const auto& [name,m]:collectionMeta_){
                    if(!first)o+=',';first=false;
                    o+=jsonQuoted(name)+":{\"source\":"+jsonQuoted(m.source)+",\"title\":"+jsonQuoted(m.title)+
                         ",\"artist\":"+jsonQuoted(m.artist)+",\"art\":"+jsonQuoted(m.art)+",\"kind\":"+jsonQuoted(m.source.starts_with("@browse:MPRE")?"album":"playlist")+"}";
                }
                return o+"}";
             }).first;}
            out+=*seg;
        }
        if(web){
            // Beta12 segment cache: extensions + repository. Inputs
            // are gathered once (remembered/health/repo), keyed, and
            // the JSON is rebuilt only when an input changes.
            struct ExtSlot{std::string url,health;bool enabled,stream;int priority;};
            std::vector<ExtSlot> slots;
            for(int i=0;i<lyra_extensions::slots;++i){const auto slot=std::to_string(i);
                const auto url=remembered(("extensionUrl"+slot).c_str(),"");
                slots.push_back({url,extensionHealth(url),
                    remembered(("extensionEnabled"+slot).c_str(),"false")=="true",
                    remembered(("extensionStreamEnabled"+slot).c_str(),"false")=="true",
                    extensionPriority(i)});
            }
            std::string repoUrl,repoError;bool repoBusy;
            std::vector<Track> repoEntries;
            {std::lock_guard lock(extensionRepoMu_);
             repoUrl=extensionRepoUrl_;repoError=extensionRepoError_;
             repoBusy=extensionRepoBusy_.load();repoEntries=extensionRepoEntries_;}
            lm_snapshot::KeyBuilder kb;
            for(const auto& e:slots)
                kb.add(e.url).add(e.health).addBool(e.enabled)
                  .addBool(e.stream).addInt(e.priority);
            kb.add(repoUrl).add(repoError).addBool(repoBusy);
            for(const auto& entry:repoEntries)
                kb.add(entry.id).add(entry.title).add(entry.artist)
                  .add(entry.album).add(entry.kind);
            std::shared_ptr<const std::string> seg;
            {std::lock_guard segLock(snapshotSegMu_);
             seg=extensionsSeg_.resolve(kb.take(),[&]{
                std::string o=",\"extensions\":[";
                for(size_t i=0;i<slots.size();++i){if(i)o+=',';
                    const auto& e=slots[i];
                    o+="{\"url\":"+jsonQuoted(e.url)+
                        ",\"enabled\":"+boolean(e.enabled)+
                        ",\"streamEnabled\":"+boolean(e.stream)+
                        ",\"priority\":"+std::to_string(e.priority)+
                        ",\"health\":"+jsonQuoted(e.health)+"}";
                }
                o+="],\"extensionRepository\":{\"url\":"+jsonQuoted(repoUrl)+",\"error\":"+jsonQuoted(repoError)+",\"busy\":"+boolean(repoBusy)+",\"entries\":[";
                bool first=true;for(const auto& entry:repoEntries){if(!first)o+=',';first=false;o+="{\"url\":"+jsonQuoted(entry.id)+",\"name\":"+jsonQuoted(entry.title)+",\"description\":"+jsonQuoted(entry.artist)+",\"version\":"+jsonQuoted(entry.album)+",\"category\":"+jsonQuoted(entry.kind)+"}";}
                return o+"]}";
             }).first;}
            out+=*seg;
        }
        out+=",\"season\":"+std::to_string(lm_world3d::activeSeason())+",\"keyNavigation\":"+std::to_string(keyNavigation);
        // Beta11 KEYBIND last-key diagnostic: every dispatched physical
        // key (bound or not); zeros/empty until the first one.
        out+=",\"keyLast\":{\"code\":"+std::to_string(keyLastCode)+
             ",\"name\":"+jsonQuoted(keyLastName)+
             ",\"action\":"+jsonQuoted(keyLastAction)+
             ",\"time\":"+jsonQuoted(keyLastTime)+
             ",\"source\":"+jsonQuoted(keyLastSource)+"}";
        // Beta12 segment cache: settings. Inputs are gathered once
        // and keyed; the ~700-row JSON is rebuilt only when an
        // input changes. The revision therefore bumps only on a
        // real settings change (volatile cineStatus/studioStatus/
        // specialEnvPreview included, as before; the WebUI stable
        // settings signature excludes those three itself).
        const bool cineAvail=lyra_camera::available();
        const bool cineCompat=lyra_camera::compatible();
        const std::string cineStatus=lyra_camera::status();
        const int studioStatus=lyra_camera::studioStatus();
        std::vector<std::pair<const SettingRow*,int>> rowValues;
        rowValues.reserve(quickSettings.size());
        for(const auto& row:quickSettings){
            if(std::string_view(row.key).starts_with("cine")&&!cineCompat)continue;
            int value=std::string_view(row.key)=="hud"?int(hud):quickValue(row);
            rowValues.emplace_back(&row,value);
        }
        const auto spSettings=lm_world3d::specialSettingsSnapshot();
        const auto spSnap=lm_world3d::specialSnapshot();
        std::vector<int> spFields;
        spFields.reserve(size_t(lyra_special::kCount)*lyra_special::kSettingFields);
        for(int e=0;e<lyra_special::kCount;++e)
            for(int f=0;f<lyra_special::kSettingFields;++f)
                spFields.push_back(lyra_special::getField(spSettings[e],f));
        std::vector<int> glassValues;
        std::string presetName;
        if(web){
            {std::lock_guard lock(settingsFileMu_);
             for(const auto& option:lyra_glass::options){
                const auto it=savedSettings_.find(option.key);
                glassValues.push_back(it==savedSettings_.end()?option.initial:lyra_glass::parse(option,it->second,option.initial));
            }}
            const auto presetNameKey="custom3d_name"+std::to_string(lyricPresetSlot_.load());
            presetName=remembered(presetNameKey.c_str(),"");
        }
        lm_snapshot::KeyBuilder skb;
        skb.addBool(lyricsOn).addBool(cineAvail).addBool(cineCompat)
           .add(cineStatus).addInt(studioStatus);
        for(const auto& [row,value]:rowValues)
            skb.add(row->key).addInt(value).addBool(row->toggle);
        skb.addInt(spSnap.preview?spSnap.index+1:0)
           .addBool(spSnap.previewVerse);
        for(int v:spFields)skb.addInt(v);
        if(web){
            for(int v:glassValues)skb.addInt(v);
            skb.add(presetName).add(lyricDiag)
               .addBool(floatingLyrics_).addBool(lyricsBelow_)
               .addBool(browserEnabled_).addInt(panelTop_)
               .addInt(worldTextScript_).add(language);
            for(size_t i=0;i<webKeys.size();++i)skb.addInt(webKeys[i]);
        }
        uint64_t settingsRev=0;
        std::shared_ptr<const std::string> settingsJson;
        {std::lock_guard segLock(snapshotSegMu_);
         auto resolved=settingsSeg_[web?1:0].resolve(skb.take(),[&]{
            std::string o;
            o+=",\"settings\":{\"lyrics\":"+std::string(boolean(lyricsOn));
            o+=",\"cineAvailable\":"+std::string(boolean(cineAvail))+",\"cineCompatible\":"+boolean(cineCompat)+",\"cineStatus\":"+jsonQuoted(cineStatus);
            o+=",\"studioStatus\":"+std::to_string(studioStatus);
            for(const auto& [row,value]:rowValues)
                o+=","+jsonQuoted(row->key)+":"+(row->toggle?std::string(boolean(value!=0)):std::to_string(value));
            // 1.9.9 Special Environment per-env settings (internal keys).
            o+=",\"specialEnvPreview\":"+std::to_string(spSnap.preview?spSnap.index+1:0)+",\"specialEnvPreviewVerse\":"+std::string(boolean(spSnap.previewVerse));
            size_t at=0;
            for(int e=0;e<lyra_special::kCount;++e)for(int f=0;f<lyra_special::kSettingFields;++f)
                o+=","+jsonQuoted(specialKeyName(e,f))+":"+
                     std::to_string(spFields[at++]);
            if(web){
                for(size_t i=0;i<glassValues.size();++i)
                    o+=","+jsonQuoted(lyra_glass::options[i].key)+":"+std::to_string(glassValues[i]);
                o+=",\"lyricPresetName\":"+jsonQuoted(presetName);
                o+=",\"lyricDiag\":"+jsonQuoted(lyricDiag);
                o+=",\"floatingLyrics\":"+std::string(boolean(floatingLyrics_))+",\"lyricBelow\":"+boolean(lyricsBelow_)+",\"embeddedBrowser\":"+boolean(browserEnabled_)+",\"panelTop\":"+std::to_string(panelTop_)+",\"worldTextScript\":"+std::to_string(worldTextScript_)+",\"romanizeLanguage\":"+jsonQuoted(language);
                for(size_t i=0;i<webKeys.size();++i)o+=","+jsonQuoted(lyra_keys::actions[i].key)+":"+std::to_string(webKeys[i]);
            }
            return o+"}";
         });
         settingsJson=resolved.first;settingsRev=resolved.second;}
        out+=*settingsJson;
        if(web)out+=",\"rev\":"+std::to_string(settingsRev)+
            ",\"revs\":{\"tracks\":"+std::to_string(tracksRev)+
            ",\"queue\":"+std::to_string(queueRev)+
            ",\"playlists\":"+std::to_string(playlistsRev)+
            ",\"lyrics\":"+std::to_string(lyricsRevision)+
            ",\"settings\":"+std::to_string(settingsRev)+"}";
        // Beta12 segment cache: cosmetics (catalog is static; the
        // per-field remembered values are the inputs).
        {
            std::vector<std::string> values;
            values.reserve(lyra_cosmetic::catalog.size()*lyra_cosmetic::fields.size());
            for(const auto& cosmetic:lyra_cosmetic::catalog)
                for(const auto field:lyra_cosmetic::fields){
                    const auto key=lyra_cosmetic::storageKey(cosmetic.id,field);
                    auto value=remembered(key.c_str(),lyra_cosmetic::initial(field).data());
                    if(!lyra_cosmetic::validValue(field,value))value=std::string(lyra_cosmetic::initial(field));
                    values.push_back(std::move(value));
                }
            lm_snapshot::KeyBuilder kb;
            for(const auto& v:values)kb.add(v);
            std::shared_ptr<const std::string> seg;
            {std::lock_guard segLock(snapshotSegMu_);
             seg=cosmeticsSeg_.resolve(kb.take(),[&]{
                std::string o=",\"cosmetics\":{";
                size_t at=0;
                for(size_t i=0;i<lyra_cosmetic::catalog.size();++i){
                    const auto& cosmetic=lyra_cosmetic::catalog[i];if(i)o+=',';
                    o+=jsonQuoted(cosmetic.id)+":{\"type\":"+jsonQuoted(cosmetic.type);
                    for(const auto field:lyra_cosmetic::fields){
                        const auto& value=values[at++];
                        const bool flag=field=="enabled"||field=="equipped"||field=="reactive"||field=="particles";
                        o+=","+jsonQuoted(field)+":"+(flag?boolean(value=="true"||value=="1"):std::to_string(std::stoi(value)));
                    }
                    o+="}";
                }
                return o+"}";
             }).first;}
            out+=*seg;
        }
        out+=",\"lyrics\":[";
        if(lyricsJson)return out+*lyricsJson+"]}";
        std::string encoded;
        for(size_t i=0;i<std::min<size_t>(cues.size(),1000);++i){
            const auto& c=cues[i];if(i)encoded+=',';
            encoded+="{\"ms\":"+std::to_string(c.ms)+",\"endMs\":"+std::to_string(c.endMs)+
                ",\"line\":"+jsonQuoted(c.line)+",\"romanized\":"+jsonQuoted(romanizeLyrics_.load()?c.romanized:std::string{})+",\"words\":[";
            for(size_t j=0;j<std::min<size_t>(c.words.size(),40);++j){
                const auto& w=c.words[j];if(j)encoded+=',';
                encoded+="{\"text\":"+jsonQuoted(w.text)+",\"startMs\":"+std::to_string(w.startMs)+
                    ",\"endMs\":"+std::to_string(w.endMs)+"}";
            }
            encoded+="]}";
        }
        // Never cache old lyrics if the track or source changed while encoding.
        if(web&&lyricsOn){std::lock_guard lock(mu_);if(webVisible_&&lyricPaintRevision_==lyricsRevision){webLyricsJson_=std::make_shared<const std::string>(encoded);webLyricsRevision_=lyricsRevision;}}
        return out+encoded+"]}";
    }
    // Adapter must call on the verified game UI thread, after authentic view
    // handshake. No public listener or unverified Gameface ABI is installed.
    bool queueSearchLocked(std::string query,bool more=false){
        if(shutdown_||query.empty()||query.size()>1500||jobs_.size()>=30)return false;
        // Beta14 in-flight dedupe: an identical search already running
        // (discovery ticket pending) is reused instead of cancelling and
        // restarting the network request. Callers binding a collection
        // save to searchEpoch_ still bind to that same in-flight search.
        // A repeat after completion (catalogBusy_ false) refreshes as before.
        // Beta15 watchdog: busy >45s with no queued Search job for this
        // epoch is stuck (lost ticket/finish); clear it so the same
        // query can retry instead of deduping forever. A live ticket
        // that old is superseded by the new epoch; its stale finish
        // cannot clear the newer search's busy flag.
        if(catalogBusy_&&std::chrono::steady_clock::now()-catalogBusySince_>std::chrono::seconds(45)&&
           std::none_of(jobs_.begin(),jobs_.end(),[&](const Job& j){return j.action==Action::Search&&j.positionMs==searchEpoch_;})){
            catalogBusy_=false;info_="Search timed out - retrying";}
        if(!more&&catalogBusy_&&query==catalogQuery_){++dedupedRequests_;return true;}
        if(more){if(!catalogMore_||catalogBusy_||query!=catalogQuery_)return false;}
        else {
            ++searchEpoch_;classicCollectionMenu_.clear();pendingCollectionSaveEpoch_=-1;collectionSavePages_=0;collectionSaveTitle_.clear();collectionSaveArtist_.clear();collectionSaveArt_.clear();collectionRefreshName_.clear();catalogQuery_=query;catalogMore_=false;catalogSource_.clear();catalogTitle_.clear();catalogSubtitle_.clear();catalogArt_.clear();catalogError_.clear();
            searchCache_.clear();if(rightTab_==0){results_.clear();page_=0;selected_=-1;}
            resetClassicBulkLocked();hintQuery_.clear();hintJson_="[]";hintFirst_.clear();
            std::erase_if(jobs_,[](const Job& j){return j.action==Action::Search||j.action==Action::Suggest;});
        }
        catalogBusy_=true;catalogBusySince_=std::chrono::steady_clock::now();
        jobs_.push_back({Action::Search,more?"@more:"+query:query,searchEpoch_});cv_.notify_one();return true;
    }
    // A save is bound to one catalog session. Switching searches cancels the
    // pending import rather than saving a different collection.
    bool queueCollectionRefreshLocked(const std::string& name){
        std::string source,title,artist,art;
        {std::lock_guard metaLock(collectionMetaMu_);auto i=collectionMeta_.find(name);if(i==collectionMeta_.end())return false;source=i->second.source;title=i->second.title;artist=i->second.artist;art=i->second.art;}
        if(pendingCollectionSaveEpoch_==searchEpoch_||!queueSearchLocked(source))return false;
        collectionRefreshName_=name;collectionSaveTitle_=title;collectionSaveArtist_=artist;collectionSaveArt_=art;pendingCollectionSaveEpoch_=searchEpoch_;
        info_="Refreshing collection";return true;
    }
    bool hasCollectionMetadata(const std::string& name)const{
        std::lock_guard lock(collectionMetaMu_);return collectionMeta_.contains(name);
    }
    bool queueCollectionSaveLocked(const std::string& id){
        if(shutdown_||jobs_.size()>=30||pendingCollectionSaveEpoch_==searchEpoch_)return false;
        if(!id.empty()){
            if(!saveableCatalogEntity(id)||!savedCollectionName("@browse:"+id.substr(7)).empty())return false;
            auto item=std::find_if(searchCache_.begin(),searchCache_.end(),[&](const Track& t){return t.id==id;});
            if(item==searchCache_.end())return false;
            const auto title=item->title,artist=item->artist,art=item->art;
            if(!queueSearchLocked("@browse:"+id.substr(7)))return false;
            collectionSaveTitle_=title;collectionSaveArtist_=artist;collectionSaveArt_=art;pendingCollectionSaveEpoch_=searchEpoch_;
        }else{
            if(!saveableCatalogQuery(catalogQuery_)||catalogBusy_||!catalogError_.empty()||!savedCollectionName(catalogQuery_).empty())return false;
            collectionSaveTitle_=catalogTitle_;pendingCollectionSaveEpoch_=searchEpoch_;
            if(catalogMore_){
                if(!queueSearchLocked(catalogQuery_,true)){pendingCollectionSaveEpoch_=-1;return false;}
                ++collectionSavePages_;
            }else{jobs_.push_back({Action::SaveCollection,{},searchEpoch_});cv_.notify_one();}
        }
        info_="Loading collection for Library";return true;
    }
    std::string classicQuery(std::string q)const{
        int category=classicSearchCategory_.load();
        if(category>0&&!q.empty()&&!q.starts_with("@")&&!q.starts_with("https://")&&!q.starts_with("http://")&&!q.starts_with("spotify:"))
            return "@cat:"+std::string(DiscoveryCategories[category])+":"+q;
        return q;
    }
    bool extensionCommand(std::string_view action,std::string_view setting,const std::string& value){
        if(setting.size()!=1||setting[0]<'0'||setting[0]>='0'+lyra_extensions::slots)return false;
        const std::string slot(setting),urlKey="extensionUrl"+slot,enableKey="extensionEnabled"+slot,streamKey="extensionStreamEnabled"+slot;
        if(action=="extensionSet"){
            if(value.size()>300||!value.starts_with("https://")||value.size()<=8||value.find_first_of(" @?#\\\r\t")!=std::string::npos)return false;
            persistSetting(enableKey,"false");persistSetting(streamKey,"false");persistSetting(urlKey,value);
            {std::lock_guard lock(mu_);extensionHealth_.erase(value);}
        }else if(action=="extensionEnable"){
            if((value!="true"&&value!="false")||remembered(urlKey.c_str(),"").empty())return false;
            if(value=="true"&&remembered(enableKey.c_str(),"false")!="true"){
                int enabled=0;for(int i=0;i<lyra_extensions::slots;++i)if(remembered(("extensionEnabled"+std::to_string(i)).c_str(),"false")=="true")++enabled;
                if(enabled>=lyra_extensions::activeLimit)return false;
            }
            persistSetting(enableKey,value);if(value=="false")persistSetting(streamKey,"false");
        }else if(action=="extensionProbe"){
            return requestExtensionProbe(remembered(urlKey.c_str(),""));
        }else if(action=="extensionPriority"){
            if(value.size()!=1||value[0]<'1'||value[0]>'0'+lyra_extensions::slots)return false;
            persistSetting("extensionPriority"+slot,value);
        }else if(action=="extensionStream"){
            if((value!="true"&&value!="false")||remembered(enableKey.c_str(),"false")!="true"||remembered(urlKey.c_str(),"").empty())return false;
            persistSetting(streamKey,value);
        }else if(action=="extensionRemove"){persistSetting(enableKey,"false");persistSetting(streamKey,"false");persistSetting(urlKey,"");}
        else return false;
        return true;
    }
    bool finishClassicExtension(const std::string& value){
        int slot=-1;{std::lock_guard lock(mu_);slot=classicExtensionEdit_;classicExtensionEdit_=-1;if(slot>=0)query_.clear();}
        if(slot<0)return false;
        if(slot==lyra_extensions::slots){const bool ok=requestExtensionRepository(value);std::lock_guard lock(mu_);info_=ok?"Loading extension repository":"Repository URL invalid or busy";return true;}
        const bool ok=extensionCommand("extensionSet",std::to_string(slot),value);
        {std::lock_guard lock(mu_);info_=ok?"Catalog source saved disabled; enable explicitly":"Invalid HTTPS catalog URL";}
        return true;
    }
    bool oreCommand(std::string_view action,std::string value={},std::string_view setting={},bool web=false){
        const bool multiLine=action=="batchManage"||action=="queueEdit"||action=="importConfirm"||
            action=="importPreview"||action=="queueRemoveMulti"||action.rfind("profile",0)==0;
        if(!enabled_||value.size()>(action=="momentImage"?size_t(1500000):action=="batchManage"?size_t(1000000)
                :action=="importConfirm"||action=="queueRemoveMulti"?size_t(16384):size_t(2048))||
           (value.find('\n')!=std::string::npos&&!multiLine)||value.find('\0')!=std::string::npos)return false;
        if(action=="hostReady")return value=="true";
        if(action=="visibility"){
            if(value!="true"&&value!="false")return false;
            {std::lock_guard lock(mu_);
                open_=value=="true";
                if(!open_){settingsOpen_=false;typing_=false;classicExtensionEdit_=-1;}
                panelToggled_=std::chrono::steady_clock::now();}
            paint();return true;
        }
        if(!web&&lm_oreui::selectedRenderer()!=lm_oreui::Renderer::Native)return false;
        if(web&&action=="studioPreview")return (value=="true"||value=="false")&&lyra_camera::studioRequest(value=="true");
        if(web&&action=="studioOrbit"){if(value!="true"&&value!="false")return false;lyra_camera::studioOrbit(value=="true");return true;}
        if(web&&action=="studioRotate"){if(value!="-30"&&value!="30")return false;lyra_camera::studioRotate(value=="30"?30:-30);return true;}
        if(web&&action=="studioZoom"){if(value!="-1"&&value!="0"&&value!="1")return false;lyra_camera::studioZoomLevel(value=="1"?1:value=="-1"?-1:0);return true;}
        if(web&&action=="studioAspect"){try{size_t n=0;float f=std::stof(value,&n);if(n!=value.size()||!std::isfinite(f)||f<.4f||f>4.f)return false;lyra_camera::studioAspect(f);return true;}catch(...){return false;}}
        if(web&&action=="extensionRepository")return requestExtensionRepository(value);
        if(web&&action=="extensionInstall"){
            if(setting.size()!=1||setting[0]<'0'||setting[0]>='0'+lyra_extensions::slots||value.empty()||value.size()>300)return false;
            {std::lock_guard lock(extensionRepoMu_);
                if(extensionRepoBusy_||std::none_of(extensionRepoEntries_.begin(),extensionRepoEntries_.end(),[&](const Track& t){return t.id==value;}))return false;
            }
            return extensionCommand("extensionSet",setting,value);
        }
        if(web&&(action=="extensionSet"||action=="extensionEnable"||action=="extensionRemove"||action=="extensionStream"||action=="extensionPriority"||action=="extensionProbe"))return extensionCommand(action,setting,value);
        if(web&&action=="resetOrdinarySettings")return setting=="confirm"&&resetOrdinarySettings(value);
        if(web&&action=="discordRetry"){discord_.requestRetry();cv_.notify_all();return true;}
        if(web&&action=="resetCameraPage"){
            if(value!="confirm"||setting.size()!=2||setting[0]!='2'||setting[1]<'0'||setting[1]>'6')return false;
            return resetCameraPage(20+setting[1]-'0');
        }
        if(web&&action=="resetModernAppearance"){
            if(value!="confirm")return false;
            std::lock_guard lock(settingsFileMu_);
            for(const auto& option:lyra_glass::options)savedSettings_.erase(option.key);
            writeSettingsLocked();return true;
        }
        if(web&&action=="keybindReplace"){int i=lyra_keys::index(setting),v=lyra_keys::parse(value);return i>=0&&v>=0&&assignKey(i,v,true);}
        if(web&&action=="keybindReset"){if(value!="confirm")return false;resetKeys(setting=="clear");return true;}
        // Beta11: a physical key forwarded by the WebView (Modern menu
        // focused) goes through the exact native dispatch: binding match,
        // media fallback, typing gate, test mode, toast, last-key.
        if(web&&action=="keybindInvoke"){int code=lyra_keys::parse(value);if(code<=0)return false;return dispatchKey(code,"webui");}
        // Beta11: WebUI reports text-input focus so plain letter binds do
        // not fire while typing in Modern search/settings fields.
        if(web&&action=="keybindTyping"){if(value!="1"&&value!="0")return false;webTyping_=value=="1";return true;}
        // Beta11 preview scrub: namedCommand('specialPreviewProgress',
        // String(sceneIndex0based), pct0-100). Scrubbing starts the
        // preview (WebUI also sends specialEnvPreview on release).
        if(web&&action=="specialPreviewProgress"){
            try{size_t n=0,m=0;const int index=std::stoi(std::string(setting),&n);
                const int pct=std::stoi(value,&m);
                if(n!=setting.size()||m!=value.size()||index<0||
                   index>=lyra_special::kCount||pct<0||pct>100)return false;
                lm_world3d::specialSetPreviewProgress(index,float(pct)/100.f);
                lm_world3d::request(worldLyrics3D_||immersiveSound_,true);
                return true;}catch(...){return false;}
        }
        if(web&&action=="cosmeticPreview"){
            if(!setting.empty()||value.size()>40)return false;
            const bool accepted=lm_world3d::setCosmeticPreview(value);
            if(accepted&&lm_world3d::cosmeticActive())lm_world3d::request(true,true);
            return accepted;
        }
        if(web&&action=="cosmeticSetting"){
            std::string_view id,name;
            if(!lyra_cosmetic::splitKey(setting,id,name)||!lyra_cosmetic::validValue(name,value))return false;
            auto applyCosmetic=[&](std::string_view target,std::string_view field,std::string_view next){
                lm_world3d::setCosmetic(std::string(target)+"."+std::string(field),next);
                persistSetting(lyra_cosmetic::storageKey(target,field),next);
            };
            if(name=="equipped"&&value=="true"){
                const auto* selected=lyra_cosmetic::find(id);if(!selected)return false;
                for(const auto& item:lyra_cosmetic::catalog)if(item.type==selected->type&&item.id!=id)
                    applyCosmetic(item.id,"equipped","false");
                applyCosmetic(id,"enabled","true");
            }else if(name=="enabled"&&value=="false")applyCosmetic(id,"equipped","false");
            applyCosmetic(id,name,value);
            if(lm_world3d::cosmeticActive())lm_world3d::request(true,true);
            return true;
        }
        if(action=="setting"){
            if(web){
                if(const auto* option=lyra_glass::find(setting)){
                    const int n=lyra_glass::parse(*option,value,-1);
                    if(n<0)return false;
                    persistSetting(setting,std::to_string(n));return true;
                }
                if(setting=="lyricPresetName"&&value.size()<=48&&value.find_first_of("\r\n=")==std::string::npos){setConfig(setting,value);return true;}
                if((setting=="floatingLyrics"||setting=="lyricBelow"||setting=="embeddedBrowser")&&(value=="true"||value=="false")){setConfig(setting,value);return true;}
                if(setting=="romanizeLanguage"&&(value=="auto"||value=="ja"||value=="ko"||value=="zh")){setConfig(setting,value);return true;}
                const int key=lyra_keys::index(setting);
                if(key>=0){const int v=lyra_keys::parse(value);if(v<0)return false;return assignKey(key,v,false);}
                if(setting=="panelTop"||setting=="worldTextScript"){try{size_t n=0;int v=std::stoi(value,&n);int lo=setting=="panelTop"?12:0,hi=setting=="panelTop"?32:1;if(n==value.size()&&v>=lo&&v<=hi){setConfig(setting,value);return true;}}catch(...){}return false;}
            }
            if(setting=="lyrics"&&(value=="true"||value=="false")){setConfig(setting,value);return true;}
            if(web&&setting=="specialEnvPreviewVerse"){
                if(value=="0"||value=="1"){setConfig(setting,value);return true;}
                return false;
            }
            if(web&&setting=="specialEnvPreview"){
                try{size_t n=0;int v=std::stoi(value,&n);
                    if(n==value.size()&&v>=0&&v<=lyra_special::kCount){setConfig(setting,value);return true;}}catch(...){}
                return false;
            }
            if(web&&lm_world3d::specialIsGlobalKey(setting)){
                const std::string canon=lm_world3d::specialSetGlobalSetting(setting,value);
                if(canon.empty())return false;
                persistSetting(setting,canon);
                if(setting=="specialDomainRadius")
                    persistSetting("specialDomainRadiusUserSet","1");
                else if(setting=="specialHeroDistance")
                    persistSetting("specialHeroDistanceUserSet","1");
                return true;
            }
            if(web){int spField=0;const int spEnv=parseSpecialKey(setting,spField);
                if(spEnv>=0){
                    try{size_t n=0;int v=std::stoi(value,&n);
                        if(n==value.size()&&v>=lyra_special::kSettingLows[size_t(spField)]&&
                           v<=lyra_special::kSettingHighs[size_t(spField)]){setConfig(setting,value);return true;}}catch(...){}
                    return false;
                }}
            for(const auto& row:quickSettings)if(setting==row.key){
                if(setting.starts_with("cine")&&!lyra_camera::compatible())return false;
                if(setting=="cineEnabled"&&value=="true"&&!lyra_camera::available())return false;
                if(row.toggle){if(value!="true"&&value!="false")return false;}
                else {try{size_t n=0;int v=std::stoi(value,&n);if(n!=value.size()||v<row.low||v>row.high)return false;}catch(...){return false;}}
                setConfig(setting,value);return true;
            }
            return false;
        }
        std::lock_guard lock(mu_);
        if(shutdown_||jobs_.size()>=30){info_="Busy - try again in a moment";return false;}
        auto enqueue=[&](Action a,std::string arg={}){jobs_.push_back({a,std::move(arg)});cv_.notify_one();return true;};
        auto member=[&](const std::vector<Track>& list){return std::find_if(list.begin(),list.end(),[&](const Track& t){return t.id==value;});};
        if(action=="pair")return false;
        if(web&&action=="playlistDelete"&&value!="Offline"&&!libraryReadOnly(value)&&std::find(playlistNames_.begin(),playlistNames_.end(),value)!=playlistNames_.end())return enqueue(Action::PlaylistDelete,value);
        if(web&&action=="playlistRename"&&setting!="Offline"&&!libraryReadOnly(std::string(setting))&&!libraryReadOnly(value)&&!value.empty()&&setting.find('\n')==setting.npos&&std::find(playlistNames_.begin(),playlistNames_.end(),setting)!=playlistNames_.end())return enqueue(Action::PlaylistRename,std::string(setting)+"\n"+value);
        if(action=="offlineCancel")return enqueue(Action::OfflineCancel);
        if(action=="downloadPause"||action=="downloadResume")return enqueue(Action::DownloadControl,action=="downloadPause"?"pause":"resume");
        // Beta10 download queue reorder: namedCommand("downloadQueueMove",
        // "up"|"down"|"top"|"bottom"|"move", id) ; move value="id\ntargetId".
        // Only pending downloads move; the active transfer is untouched.
        if(action=="downloadQueueMove"){
            if(setting!="up"&&setting!="down"&&setting!="top"&&setting!="bottom"&&setting!="move")return false;
            if(value.empty()||value.size()>400)return false;
            return enqueue(Action::DownloadControl,"move\n"+std::string(setting)+"\n"+value);}
        // Beta10 Classic parity aliases: contextMixPlay id -> contextMix
        // play; momentPlay id plays the moment's track (worker op below).
        // momentCapture/momentDelete use the real ops further down.
        if(action=="contextMixPlay"){
            if(value.empty()||value.size()>64)return false;
            return enqueue(Action::Library,"contextMix\n"+value+"\nplay");}
        if(action=="momentPlay"){
            if(value.empty()||value.size()>200)return false;
            return enqueue(Action::Library,"momentPlay\n\n"+value);}
        if(action=="sleepTimer"&&(value=="0"||value=="-1"||value=="-2"||value=="15"||value=="30"||value=="60"))return enqueue(Action::SleepTimer,value);
        if(action=="backupExport"||action=="backupImport"||action=="backupExportAll")return enqueue(Action::Backup,action=="backupExport"?"export":action=="backupExportAll"?"exportAll":"import");
        if(action.rfind("profile",0)==0){
            if(value.size()>200)return false;
            // Accept both value="id\n<arg>" (existing webui) and
            // namedCommand(action,id,arg) for rename/color/icon.
            std::string arg=value;
            if(!setting.empty()&&value.find('\n')==std::string::npos)
                arg=std::string(setting)+"\n"+value;
            return enqueue(Action::Profile,std::string(action)+"\n"+arg);
        }
        if(action=="contextMix"||action=="momentCapture"||action=="momentDelete"||
           action=="momentImage"||
           action=="importPreview"||action=="importConfirm"||action=="importSync"||
           action=="dedupePlaylist"||action=="playlistCover"||action=="pruneDownloads"){
            // Worker parses "op\nsetting\nvalue..."; value may be multiline
            // (importConfirm URL list). See Action::Library for contracts.
            return enqueue(Action::Library,std::string(action)+"\n"+std::string(setting)+"\n"+value);
        }
        if(action=="queueMove"){
            if(setting!="up"&&setting!="down"&&setting!="next"&&setting!="top"&&setting!="bottom")return false;
            return enqueue(Action::QueueEdit,std::string(setting)+"\n"+value);
        }
        if(action=="queueRemoveMulti"){
            if(value.empty())return false;
            return enqueue(Action::QueueEdit,"removeMulti\n"+value);
        }
        if(action=="queueEdit"){
            if(setting!="next"&&setting!="up"&&setting!="down"&&setting!="move"&&setting!="clear"&&setting!="save"&&setting!="top"&&setting!="bottom"&&setting!="removeMulti")return false;
            if(value.size()>(setting=="removeMulti"?size_t(16384):size_t(400))||(value.find('\n')!=std::string::npos&&setting!="move"&&setting!="removeMulti"))return false;
            return enqueue(Action::QueueEdit,std::string(setting)+"\n"+value);
        }
        if(action=="batchManage"){
            auto split=value.find('\n');if(split==std::string::npos)return false;
            auto op=value.substr(0,split);if(op!="download"&&op!="remove"&&op!="favorite"&&op!="add")return false;
            if((op=="remove"||op=="add")&&(activePlaylist_.empty()||libraryReadOnly(activePlaylist_)||activePlaylist_=="Offline"))return false;
            jobs_.push_back({Action::BatchManage,std::move(value),-1,activePlaylist_});cv_.notify_one();return true;
        }
        if(action=="offlineSave"&&catalogEntity(value))return false;
        if(action=="offlineSave"&&(member(searchCache_)!=searchCache_.end()||member(results_)!=results_.end()||member(queueTracks_)!=queueTracks_.end()))return enqueue(Action::OfflineSave,value);
        if(action=="toggle")return enqueue(Action::PlayPause);
        if(action=="next")return enqueue(Action::Next);
        if(action=="previous")return enqueue(Action::Previous);
        if(action=="stop")return enqueue(Action::Stop);
        if(action=="repeat")return enqueue(Action::RepeatCycle);
        if(action=="shuffle")return enqueue(Action::ShuffleToggle);
        if(action=="seek"||action=="volume"){
            int n;size_t end=0;
            try{n=std::stoi(value,&end);}catch(...){return false;}
            if(end!=value.size()||n<0||n>(action=="seek"?total_:100))return false;
            if(action=="volume"){volume_=n;return enqueue(Action::SetVolume);}
            if(jobs_.size()>=30)return false;
            elapsed_=n;
            lm_world3d::notifySeek();
            bridgePositionStamp_=playerPositionStamp_=std::chrono::steady_clock::now();
            jobs_.push_back({Action::Seek,{},n});cv_.notify_one();return true;
        }
        if(action=="searchMore"){const bool ok=rightTab_==0&&queueSearchLocked(catalogQuery_,true);if(!ok)info_="Cannot load more right now";return ok;}
        if(action=="search"){libraryMode_=0;rightTab_=0;const bool ok=queueSearchLocked(value);if(!ok)info_="Search unavailable right now - retry";return ok;}
        if(action=="suggest"){
            if(value.size()>180)return false;
            // Beta14: identical suggestion already queued -> keep it.
            for(const auto& j:jobs_)if(j.action==Action::Suggest&&j.query==value){++dedupedRequests_;return true;}
            std::erase_if(jobs_,[](const Job& j){return j.action==Action::Suggest;});
            return enqueue(Action::Suggest,value);
        }
        if(action=="radio"){
            if(!value.empty()&&(catalogEntity(value)||(member(searchCache_)==searchCache_.end()&&member(queueTracks_)==queueTracks_.end()&&member(results_)==results_.end())))return false;
            return enqueue(Action::Radio,value);
        }
        if(action=="saveCollection")return queueCollectionSaveLocked(value);
        if(action=="removeCollection"){
            const auto source=value.empty()?catalogQuery_:saveableCatalogEntity(value)?"@browse:"+value.substr(7):std::string{};
            auto name=savedCollectionName(source);if(name.empty())return false;
            return enqueue(Action::PlaylistDelete,name);
        }
        if(action=="refreshCollection")return queueCollectionRefreshLocked(value);
        if(action=="playCollection"){
            if(!catalogQuery_.starts_with("@browse:")||catalogBusy_||(value!="all"&&value!="shuffle"))return false;
            return enqueue(Action::PlayCollection,value);
        }
        if(action=="play"){
            auto i=member(searchCache_);if(i==searchCache_.end()){info_="Track no longer in list - search again";return false;}
            if(catalogEntity(i->id)){libraryMode_=0;rightTab_=0;return queueSearchLocked("@browse:"+i->id.substr(7));}
            auto index=std::distance(searchCache_.cbegin(),std::vector<Track>::const_iterator(i));
            results_=searchCache_;libraryMode_=0;rightTab_=0;selected_=int(index);
            return enqueue(Action::Select,value);
        }
        if(action=="queueRefresh")return enqueue(Action::QueueRefresh);
        if(action=="queuePlay"||action=="queueRemove"){
            if(member(queueTracks_)==queueTracks_.end()){info_="Track no longer in queue";return false;}
            return enqueue(action=="queuePlay"?Action::QueuePlay:Action::QueueRemove,value);
        }
        if(action=="queueAdd"){
            if(catalogEntity(value)||member(searchCache_)==searchCache_.end())return false;
            return enqueue(Action::QueueAdd,value);
        }
        if(action=="playlistList")return enqueue(Action::PlaylistList);
        if(action=="librarySearch"&&!value.empty())return enqueue(Action::PlaylistOpen,std::string(LibrarySearchPrefix)+value);
        if(action=="librarySort"){
            if(libraryMode_!=2||activePlaylist_.empty()||value.size()!=1||value[0]<'0'||value[0]>'3')return false;
            librarySortMode_=value[0]-'0';return enqueue(Action::PlaylistOpen,activePlaylist_);
        }
        if(action=="playlistCreate"&&!value.empty())return enqueue(Action::PlaylistCreate,value);
        if(action=="playlistOpen"){
            if(std::find(playlistNames_.begin(),playlistNames_.end(),value)==playlistNames_.end())return false;
            return enqueue(Action::PlaylistOpen,value);
        }
        if(action=="playlistPlay"||action=="playlistRemove"){
            if(libraryMode_!=2||activePlaylist_.empty()||(action=="playlistRemove"&&libraryReadOnly(activePlaylist_)))return false;
            auto i=member(results_);if(i==results_.end()){info_="Track no longer in playlist - reopen it";return false;}
            return enqueue(action=="playlistPlay"?Action::PlaylistPlay:Action::PlaylistRemove,value);
        }
        if(action=="playlistAdd"){
            if(catalogEntity(value)||activePlaylist_.empty()||libraryReadOnly(activePlaylist_)||member(searchCache_)==searchCache_.end())return false;
            return enqueue(Action::PlaylistAdd,value);
        }
        return false;
    }
    // Called only by the future verified, game-thread-owned native host.
    // Input must be released before ownership is transferred.
    bool oreClaimView(bool routeOwned,bool bindingsReady,bool inputOwned){
        if(!enabled_)return false;
        std::lock_guard lock(mu_);
        if(!menuPointers_.empty()||!hudGesturePointers_.empty()||
           !lyricPointers_.empty()||!pressedKeys_.empty()||typing_)return false;
        if(!lm_oreui::confirmVisible(routeOwned,bindingsReady,inputOwned))return false;
        if(!open_){open_=true;panelToggled_=std::chrono::steady_clock::now();}
        return true;
    }
    bool oreOpenState(){std::lock_guard lock(mu_);return enabled_&&open_;}
    void oreReleaseView(bool closedByUser){
        lm_oreui::resetSession();
        std::lock_guard lock(mu_);
        if(closedByUser){open_=false;settingsOpen_=false;typing_=false;
            panelToggled_=std::chrono::steady_clock::now();}
    }
    bool load(){
        vm_=self_.getJavaVM();
        try{
            auto settingsFile=self_.getConfigDir()/"settings.conf";
            std::ifstream settings(settingsFile);
            if(!settings){settings.clear();settings.open(self_.getConfigDir()/"settings.conf.bak");}
            std::string row;
            while(std::getline(settings,row)){
                auto eq=row.find('=');
                if(eq!=std::string::npos&&eq<40&&row.size()<512)
                    savedSettings_[row.substr(0,eq)]=row.substr(eq+1);
            }
            if(savedSettings_.empty()){
                std::ifstream backup(self_.getConfigDir()/"settings.conf.bak");
                while(std::getline(backup,row)){
                    auto eq=row.find('=');
                    if(eq!=std::string::npos&&eq<40&&row.size()<512)
                        savedSettings_[row.substr(0,eq)]=row.substr(eq+1);
                }
            }
            const bool fresh=savedSettings_.empty();
            savedSettings_.erase("native26703Stage"); // retired diagnostic selector
            lm_defaults::seedFresh(savedSettings_);
            lyra_keys::migrate(savedSettings_);
            lm_lyrics_scale::migrate(savedSettings_,fresh);
            lm_lyrics_distance::migrate(savedSettings_,fresh);
            savedSettings_.try_emplace("ambientEnvironment","true");
            savedSettings_.try_emplace("ambientAutoTheme","false");
            savedSettings_.try_emplace("ambientCaveTheme","3");
            savedSettings_.try_emplace("ambientWaterTheme","5");
            savedSettings_.try_emplace("ambientLivingBeat","false");
            // Beta7: seed from per-env defaults; try_emplace keeps any stored
            // Beta6 values, so only fresh/pre-Beta6 installs see new defaults.
            for(int e=0;e<lyra_newenv::kCount;++e)for(int f=0;f<lyra_newenv::kFields;++f){
                const std::string key=std::string(lyra_newenv::prefixes[size_t(e)])+std::string(lyra_newenv::suffixes[size_t(f)]);
                const int v=lyra_newenv::defaultFor(e,f);
                savedSettings_.try_emplace(key,lyra_newenv::toggles[size_t(f)]?(v?"true":"false"):std::to_string(v));
            }
            // 1.9.10 Special Environment defaults OFF: one-time
            // versioned migration (seeded pre-1.9.10 "true" is
            // indistinguishable from explicit ON, so it becomes
            // OFF once; explicit OFF stays; a later explicit ON is
            // recorded with the marker and respected forever).
            // Per-env keys seeded with signature defaults below.
            lm_defaults::migrateSpecialEnvDefaultOff(savedSettings_);
            for(int e=0;e<lyra_special::kCount;++e)for(int f=0;f<lyra_special::kSettingFields;++f)
                savedSettings_.try_emplace(specialKeyName(e,f),
                    std::to_string(lyra_special::getField(lyra_special::defaultSettings(e),f)));
            savedSettings_.erase("specialEnvPreview");savedSettings_.erase("specialEnvPreviewVerse"); // transient, never restored
            savedSettings_.try_emplace("ambientCaveEnv","0");
            savedSettings_.try_emplace("ambientWaterEnv","0");
            savedSettings_.try_emplace("ambientNightEnv","0");
            savedSettings_.try_emplace("accentHue","-1");
            savedSettings_.try_emplace("cosmeticPresetSlot","1");
            savedSettings_.try_emplace("hudCardShape","0");
            savedSettings_.try_emplace("ambientMusicalTrails","false");
            savedSettings_.try_emplace("ambientTrailCount","3");
            savedSettings_.try_emplace("ambientTrailRadius","8");
            savedSettings_.try_emplace("ambientTrailLength","100");
            savedSettings_.try_emplace("ambientTrailSize","100");
            savedSettings_.try_emplace("ambientTrailSpeed","100");
            savedSettings_.try_emplace("ambientTrailIntensity","80");
            savedSettings_.try_emplace("ambientAtmosphereDirector","true");
            savedSettings_.try_emplace("ambientAtmosphereStrength","70");
            savedSettings_.try_emplace("ambientBeatWaves","true");
            savedSettings_.try_emplace("ambientAuroraMode","0");
            savedSettings_.try_emplace("ambientRealAuroraIntensity","100");
            savedSettings_.try_emplace("ambientRealAuroraThickness","100");
            savedSettings_.try_emplace("ambientRealAuroraLength","100");
            savedSettings_.try_emplace("ambientRealAuroraWidth","100");
            savedSettings_.try_emplace("ambientRealAuroraSpeed","65");
            savedSettings_.try_emplace("ambientRealAuroraWave","100");
            savedSettings_.try_emplace("ambientRealAuroraRays","100");
            savedSettings_.try_emplace("ambientRealAuroraLayers","3");
            savedSettings_.try_emplace("ambientRealAuroraGlow","100");
            savedSettings_.try_emplace("ambientRealAuroraOpacity","75");
            savedSettings_.try_emplace("ambientRealAuroraColor","1");
            savedSettings_.try_emplace("ambientRealAuroraMusic","100");
            savedSettings_.try_emplace("ambientRealAuroraVolume","true");
            savedSettings_.try_emplace("ambientEnvironmentStable","true");
            savedSettings_.try_emplace("ambientDeepSpaceMode","0");
            savedSettings_.try_emplace("ambientMeteorMode","0");
            savedSettings_.try_emplace("ambientAstronomyMode","0");
            savedSettings_.try_emplace("ambientAstronomyTime","0");
            savedSettings_.try_emplace("ambientAstronomyLatitude","0");
            savedSettings_.try_emplace("ambientAstronomyLongitude","0");
            savedSettings_.try_emplace("ambientAstronomyMilkyWay","true");
            savedSettings_.try_emplace("ambientAstronomyNames","false");
            savedSettings_.try_emplace("ambientAstronomyLines","true");
            savedSettings_.try_emplace("ambientAstronomyLineThickness","100");
            savedSettings_.try_emplace("ambientAstronomyLineOpacity","62");
            savedSettings_.try_emplace("ambientAstronomyBrightness","100");
            savedSettings_.try_emplace("ambientRealAuroraSeed","0");
            savedSettings_.try_emplace("ambientRealAuroraDistance","384");
            savedSettings_.try_emplace("ambientRealAuroraAltitude","150");
            savedSettings_.try_emplace("ambientRealAuroraHeight","70");
            savedSettings_.try_emplace("ambientRealAuroraDensity","75");
            // Beta4: gameplay camera beat removed; purge its retired
            // keys before seeding/restoring so they never re-apply.
            lm_defaults::purgeGameplayBeat(savedSettings_);
            lm_defaults::seedCamera(savedSettings_);
            uint64_t ramMiB=0;{std::ifstream memory("/proc/meminfo");std::string key;uint64_t value=0;std::string unit;
                if(memory>>key>>value>>unit&&key=="MemTotal:"&&unit=="kB")ramMiB=value/1024;
            }
            char soc[PROP_VALUE_MAX]{};
            __system_property_get("ro.soc.model",soc);
            deviceTier_=lyra_device::classify(ramMiB,std::thread::hardware_concurrency(),soc);
            if(fresh){savedSettings_.try_emplace("engineProfile",std::to_string(lyra_device::engineDefault(deviceTier_)));}
            lyra_quality::initialize(savedSettings_,fresh,int(deviceTier_));
            extensionRepoUrl_=remembered("extensionRepoUrl","");
            lm_defaults::migrateHud(savedSettings_);
            if(savedSettings_.find("hudLyricPosition")==savedSettings_.end())
                savedSettings_["hudLyricPosition"]=
                    savedSettings_["lyricBelow"]=="true"||savedSettings_["lyricBelow"]=="1"?"2":"0";
            // Beta7 exposed four Android typefaces. Beta8 replaces that
            // experiment with two intentional styles and defaults old values
            // outside the new range to Minecraft Style.
            if(savedSettings_.find("worldFont")==savedSettings_.end()||
               savedSettings_["worldFont"]!="1")savedSettings_["worldFont"]="0";
#if defined(LEVI_STANDALONE) && !defined(LEVI_UNIFIED)
            // These experiments are intentionally Standard-only. Ignore stale
            // values left by an older Standalone installation.
            savedSettings_.erase("lyricBeats");
#elif defined(LEVI_STANDALONE)
            savedSettings_.erase("useBridge");
#endif
            // Beta15: hosted API removed; purge its saved keys on
            // upgrade so no stale server/fallback value can resurface
            // (also stripped from backup export/import below).
            savedSettings_.erase("chruServer");
            savedSettings_.erase("aurelisFallback");
            // Preserve the old token file for rollback, but never read it.
            for(const char* key:{"useBridge","bridgeKey","embeddedEngine"}) savedSettings_.erase(key);
            loadProfiles();
            purgeAccountTokens(); // Beta9: no account login, delete Beta8 tokens
            saveProfiles(); // persist LYRAPROF1 -> LYRAPROF2 migration
            // Beta8: Cinematic AFK on by default; only seed when untouched so
            // existing users who changed it keep their choice. Restore still
            // gates on verified-profile availability. Beta13: seedCamera()
            // now seeds the same "true" load default instead of shadowing
            // this with the reset profile's "false".
            savedSettings_.try_emplace("cineEnabled","true");
            // Beta5 defaults: Discord OFF, cover/progress ON when enabled;
            // 3D romanization OFF even on existing installs with HUD on.
            savedSettings_.try_emplace("discordPresence","false");
            savedSettings_.try_emplace("discordCover","true");
            savedSettings_.try_emplace("discordProgress","true");
            savedSettings_.try_emplace("discordActivityType","1");
            savedSettings_.try_emplace("lyric3dRomanized","false");
            // Beta11 KEYBIND defaults: toast and test mode off.
            savedSettings_.try_emplace("keybindToast","false");
            savedSettings_.try_emplace("keybindTestMode","false");
            savedSettings_.try_emplace("cineDelay","60");
            auto dir=profileDir(profiles_.activeId());
            bool loaded=readLocalPlaylists(dir/"playlists.dat");
            if(!loaded){loaded=readLocalPlaylists(dir/"playlists.dat.bak");libraryReadFromBackup_=loaded;}
            libraryStorageBlocked_=!loaded&&(std::filesystem::exists(dir/"playlists.dat")||std::filesystem::exists(dir/"playlists.dat.bak"));
            // Never replace a corrupt existing library with a migration.
            if(loaded||(!std::filesystem::exists(dir/"playlists.dat")&&!std::filesystem::exists(dir/"playlists.dat.bak"))){
                EnvScope migration(vm_);if(migration)importLegacyPlaylistBackup(migration.env);
            }
            std::filesystem::create_directories(profileMusicDir());
            loadPlayCounts();loadListening();loadProfileExtras();loadContextMoments();
            // Beta14 lazy init: profile-stats + offline-storage directory
            // scans deferred to the worker's first tick (refresh block runs
            // immediately there, spectrumIdle_ starts false), off the load
            // path; state JSON defaults only until that first tick.
            lm_world3d::configureNative26703(self_.getConfigDir().string());
            auto image=lm_world3d::findImage();
            lyra_camera::configureIdentity(image.selected&&(image.selected->name=="1.26.70.3"||image.selected->name=="1.26.71.1"));
            lyra_camera::configureLog((self_.getConfigDir()/"CameraDebug.txt").string());
            {std::ifstream preview(self_.getConfigDir()/"season-preview.txt");std::string mode;preview>>mode;lm_world3d::seasonalPreview=mode=="christmas"?1:mode=="newyear"?2:0;}
            lyra_camera::configureOwner(self_.getId());
            const bool modernGame=image.selected&&(image.selected->name=="1.26.66.1"||image.selected->name=="1.26.70.3"||image.selected->name=="1.26.71.1");
            autoModernDefault_=lyra_device::modernDefault(deviceTier_,modernGame);
            savedSettings_.try_emplace("menuRenderer",autoModernDefault_?"1":"0");
        }catch(...){}
        __android_log_print(ANDROID_LOG_INFO,TAG,"LeviMusic v" LEVI_BUILD_VERSION " embedded-only loaded, vm=%p",(void*)vm_);
        return vm_!=nullptr;
    }
    bool enable(){
        {
            std::lock_guard lock(mu_);
            shutdown_=false;open_=false;settingsOpen_=false;typing_=false;classicExtensionEdit_=-1;menuPointers_.clear();
            hudGesturePointers_.clear();
        }
        restoringSettings_=true;
        // 1.9.10 default OFF: controller starts off until the
        // restored (migrated) setting below says otherwise.
        lm_world3d::specialSetMaster(false);
        lm_world3d::lyricScaleReady=false;
        // The pinned preloader rejects modules with more than 128 configs.
        // Beta2 advanced settings live in quickSettings / in-game UI and are
        // restored from savedSettings_, not registered again with the loader.
        bool ok=pl::modmenu::ModuleBuilder(MODULE,"Aurelis Lyra")
            .modId(self_.getId()).defaultEnabled(true).hideInHudEditor(false)
            .description("Native music HUD with a self-contained Embedded Engine.")
            .config("volume","Volume",pl::modmenu::ConfigType::SliderInt,remembered("volume","75"),"0","100")
            .config("lyricBelow","Show lyric bubble below HUD",pl::modmenu::ConfigType::Toggle,remembered("lyricBelow","false"))
            .config("floatingLyrics","Legacy 2D lyric scatter",pl::modmenu::ConfigType::Toggle,remembered("floatingLyrics","false"))
            .config("worldLyrics3D","3D Floating Lyrics (client-only)",pl::modmenu::ConfigType::Toggle,remembered("worldLyrics3D","true"))
            .config("worldFont","3D Font (0 Minecraft Style / 1 Smooth)",pl::modmenu::ConfigType::SliderInt,remembered("worldFont","0"),"0","1")
            .config("lyricPalette","3D Colors (0 Auto / 1 Pearl / 2 Pastel / 3 Rainbow / 4 Neon / 5 Aurora / 6 Sunset / 7 Ocean / 8 Sakura / 9 Gold)",pl::modmenu::ConfigType::SliderInt,remembered("lyricPalette","0"),"0","9")
            .config("lyricDistance","First Person Distance (0.1 blocks)",pl::modmenu::ConfigType::SliderInt,remembered("lyricDistance","22"),"12","120")
            .config("lyricHeight","First Person Height (0.1 blocks)",pl::modmenu::ConfigType::SliderInt,remembered("lyricHeight","0"),"0","30")
            .config("lyricVerticalRange","First Person Vertical Scatter (+/- 0.1 blocks)",pl::modmenu::ConfigType::SliderInt,remembered("lyricVerticalRange","2"),"0","15")
            .config("lyricScatterFov","First Person Scatter FOV (degrees)",pl::modmenu::ConfigType::SliderInt,remembered("lyricScatterFov","60"),"0","140")
            .config("otherDistance","Other Cameras Distance (0.1 blocks)",pl::modmenu::ConfigType::SliderInt,remembered("otherDistance","18"),"12","120")
            .config("otherHeight","Other Cameras Height (0.1 blocks)",pl::modmenu::ConfigType::SliderInt,remembered("otherHeight","0"),"0","40")
            .config("otherVerticalRange","Other Cameras Vertical Scatter (+/- 0.1 blocks)",pl::modmenu::ConfigType::SliderInt,remembered("otherVerticalRange","4"),"0","15")
            .config("otherArcSpread","Other Cameras Line Arc (degrees)",pl::modmenu::ConfigType::SliderInt,remembered("otherArcSpread","360"),"60","360")
            .config("lyricIntro","3D Song introduction",pl::modmenu::ConfigType::Toggle,remembered("lyricIntro","false"))
            .config("lyricIntroArtist","3D Show artist",pl::modmenu::ConfigType::Toggle,remembered("lyricIntroArtist","true"))
            .config("lyricIntroStyle","3D Introduction style",pl::modmenu::ConfigType::SliderInt,remembered("lyricIntroStyle","0"),"0","2")
            .config("lyricIntroSeconds","3D Intro duration (seconds)",pl::modmenu::ConfigType::SliderInt,remembered("lyricIntroSeconds","3"),"1","5")
            .config("lyricIntroPlacement","3D Intro placement",pl::modmenu::ConfigType::SliderInt,remembered("lyricIntroPlacement","0"),"0","1")
            .config("lyricInstrumentStyle","3D Instrumental style",pl::modmenu::ConfigType::SliderInt,remembered("lyricInstrumentStyle","0"),"0","8")
            .config("lyricEnding","3D Song ending",pl::modmenu::ConfigType::Toggle,remembered("lyricEnding","false"))
            .config("lyricEndingStyle","3D Ending style",pl::modmenu::ConfigType::SliderInt,remembered("lyricEndingStyle","0"),"0","3")
            .config("lyricTransitionMs","3D Transition duration (ms)",pl::modmenu::ConfigType::SliderInt,remembered("lyricTransitionMs","620"),"250","1200")
            .config("lyricPresetSlot","3D Custom preset slot",pl::modmenu::ConfigType::SliderInt,remembered("lyricPresetSlot","1"),"1","3")
            .config("lyricIntensityPreset","3D Intensity preset",pl::modmenu::ConfigType::SliderInt,remembered("lyricIntensityPreset","5"),"0","5")
            .config("lyricTypography","3D Typography",pl::modmenu::ConfigType::SliderInt,remembered("lyricTypography","0"),"0","3")
            .config("lyricOutlineStrength","3D Shadow / outline intensity",pl::modmenu::ConfigType::SliderInt,remembered("lyricOutlineStrength","70"),"0","100")
            .config("lyricAroundPlayer","Third person: surrounding world layout",pl::modmenu::ConfigType::Toggle,remembered("lyricAroundPlayer","true"))
            .config("lyricFocusMode","3D Focus Mode",pl::modmenu::ConfigType::SliderInt,remembered("lyricFocusMode","0"),"0","4")
            .config("lyricFocusStrength","3D Focus Strength",pl::modmenu::ConfigType::SliderInt,remembered("lyricFocusStrength","65"),"0","100")
            .config("lyricEnvironment","Environmental Lyrics",pl::modmenu::ConfigType::Toggle,remembered("lyricEnvironment","false"))
            .config("lyricTrackingMode","3D Tracking mode",pl::modmenu::ConfigType::SliderInt,remembered("lyricTrackingMode","0"),"0","4")
            .config("lyricSpacing","3D Adaptive spacing (%)",pl::modmenu::ConfigType::SliderInt,remembered("lyricSpacing","25"),"0","100")
            .config("lyricTrackingSmoothness","3D Tracking smoothness (%)",pl::modmenu::ConfigType::SliderInt,remembered("lyricTrackingSmoothness","75"),"0","100")
            .config("lyricAntiOverlap","3D Intelligent anti-overlap",pl::modmenu::ConfigType::Toggle,remembered("lyricAntiOverlap","true"))
            .config("lyricSmartDepth","3D Smart depth",pl::modmenu::ConfigType::Toggle,remembered("lyricSmartDepth","true"))
            .config("lyricFxColorMode","3D Color mode (0-6)",pl::modmenu::ConfigType::SliderInt,remembered("lyricFxColorMode","0"),"0","6")
            .config("lyricFxDirection","3D Gradient direction (0-2)",pl::modmenu::ConfigType::SliderInt,remembered("lyricFxDirection","0"),"0","2")
            .config("lyricFxSpeed","3D Color transition speed (%)",pl::modmenu::ConfigType::SliderInt,remembered("lyricFxSpeed","100"),"50","200")
            .config("lyricFxColorA","3D Custom color A (0-8)",pl::modmenu::ConfigType::SliderInt,remembered("lyricFxColorA","1"),"0","8")
            .config("lyricFxColorB","3D Custom color B (0-8)",pl::modmenu::ConfigType::SliderInt,remembered("lyricFxColorB","3"),"0","8")
            .config("lyricFxSmoothColor","3D Smooth album color change",pl::modmenu::ConfigType::Toggle,remembered("lyricFxSmoothColor","true"))
            .config("lyricFxGlow","3D Simulated glow",pl::modmenu::ConfigType::Toggle,remembered("lyricFxGlow","false"))
            .config("lyricFxSplit","3D RGB split",pl::modmenu::ConfigType::Toggle,remembered("lyricFxSplit","false"))
            .config("lyricFxParticles","3D Sparkle particles",pl::modmenu::ConfigType::Toggle,remembered("lyricFxParticles","false"))
            .config("lyricFxTrail","3D Motion trail",pl::modmenu::ConfigType::Toggle,remembered("lyricFxTrail","false"))
            .config("lyricFxIntensity","3D Effects intensity (%)",pl::modmenu::ConfigType::SliderInt,remembered("lyricFxIntensity","60"),"0","100")
            .config("lyricFxQuality","3D Effect quality (0-3)",pl::modmenu::ConfigType::SliderInt,remembered("lyricFxQuality","1"),"0","3")
            .config("lyricAnimationStyle","3D Animation (0 Classic / 1 Edit / 2 Karaoke / 3 Cinematic / 4 Typewriter / 5 Wave / 6 Impact / 7 Elastic / 8 Drift)",pl::modmenu::ConfigType::SliderInt,remembered("lyricAnimationStyle","0"),"0","8")
            .config("lyricAnimationSpeed","3D Animation Speed (%)",pl::modmenu::ConfigType::SliderInt,remembered("lyricAnimationSpeed","100"),"50","200")
            .config("lyricMotionStrength","3D Motion Strength (%)",pl::modmenu::ConfigType::SliderInt,remembered("lyricMotionStrength","60"),"0","100")
            .config("lyricIdleMotion","3D Idle Motion (new styles)",pl::modmenu::ConfigType::Toggle,remembered("lyricIdleMotion","true"))
            .config("lyricExitAnimation","3D Exit Animation",pl::modmenu::ConfigType::Toggle,remembered("lyricExitAnimation","true"))
            .config("lyricSmoothTransition","3D Smooth Transition",pl::modmenu::ConfigType::Toggle,remembered("lyricSmoothTransition","true"))
            .config("lyricTrailFollow","3D Lyrics Follow Player and Rise",pl::modmenu::ConfigType::Toggle,remembered("lyricTrailFollow","true"))
            .config("lyricBeats","3D Audio Reactive (Embedded Media3)",pl::modmenu::ConfigType::Toggle,remembered("lyricBeats","false"))
            .config("audioProfile","3D Reactive profile",pl::modmenu::ConfigType::SliderInt,remembered("audioProfile","1"),"0","3")
            .config("audioBassSensitivity","3D Bass sensitivity (%)",pl::modmenu::ConfigType::SliderInt,remembered("audioBassSensitivity","75"),"0","100")
            .config("audioMidSensitivity","3D Mid sensitivity (%)",pl::modmenu::ConfigType::SliderInt,remembered("audioMidSensitivity","50"),"0","100")
            .config("audioTrebleSensitivity","3D Treble sensitivity (%)",pl::modmenu::ConfigType::SliderInt,remembered("audioTrebleSensitivity","65"),"0","100")
            .config("audioBeatStrength","3D Beat strength (%)",pl::modmenu::ConfigType::SliderInt,remembered("audioBeatStrength","70"),"0","100")
            .config("audioPulse","3D Bass pulse",pl::modmenu::ConfigType::Toggle,remembered("audioPulse","true"))
            .config("audioBounce","3D Beat bounce",pl::modmenu::ConfigType::Toggle,remembered("audioBounce","true"))
            .config("audioGlow","3D Reactive glow",pl::modmenu::ConfigType::Toggle,remembered("audioGlow","true"))
            .config("audioSplit","3D Reactive RGB split",pl::modmenu::ConfigType::Toggle,remembered("audioSplit","false"))
            .config("audioParticles","3D Reactive particles",pl::modmenu::ConfigType::Toggle,remembered("audioParticles","true"))
            .config("audioTrail","3D Reactive trail",pl::modmenu::ConfigType::Toggle,remembered("audioTrail","false"))
            .config("audioWave","3D Reactive wave / instrumental",pl::modmenu::ConfigType::Toggle,remembered("audioWave","true"))
            .config("romanizeLyrics","Romanize lyrics (Latin pronunciation)",pl::modmenu::ConfigType::Toggle,remembered("romanizeLyrics","true"))
#if defined(LEVI_STANDALONE)
            .config("embeddedBrowser","Experimental embedded WebView (visible video)",pl::modmenu::ConfigType::Toggle,remembered("embeddedBrowser","false"))
#endif
#if defined(LEVI_STANDALONE)
            .config("romanizeLanguage","Romanization language (auto / ja / ko / zh)",
                    pl::modmenu::ConfigType::Text,remembered("romanizeLanguage","auto"))
#else
            .config("apiKey","Audius API Key (optional)",pl::modmenu::ConfigType::Text,remembered("apiKey",""))
#endif
            .config("hud","Show compact HUD",pl::modmenu::ConfigType::Toggle,remembered("hud","true"))
            .config("lyrics","Enable lyrics",pl::modmenu::ConfigType::Toggle,remembered("lyrics","true"))
            .config("hudLyrics","Show 2D lyrics near compact HUD",pl::modmenu::ConfigType::Toggle,remembered("hudLyrics","true"))
            .config("hudLyricPosition","HUD Lyrics Position (0 Up Left / 1 Up Right / 2 Down Left / 3 Down Right)",pl::modmenu::ConfigType::SliderInt,remembered("hudLyricPosition","0"),"0","3")
            .config("hudSize","HUD Size (%)",pl::modmenu::ConfigType::SliderInt,remembered("hudSize","84"),"55","125")
            .config("hudX","HUD Horizontal Position (0-100%)",pl::modmenu::ConfigType::SliderInt,remembered("hudX","3"),"0","100")
            .config("hudY","HUD Vertical Position (0-100%)",pl::modmenu::ConfigType::SliderInt,remembered("hudY","93"),"0","100")
            .config("hudTheme","HUD Theme (0 Classic / 1 Minimal / 2 Glass / 3 Vinyl / 4 Lyrics / 5 Bar / 6 Neon / 7 Sunset)",pl::modmenu::ConfigType::SliderInt,remembered("hudTheme","0"),"0","7")
            .config("panelTop","Menu Distance from Top (%)",pl::modmenu::ConfigType::SliderInt,remembered("panelTop","15"),"12","32")
            .config("animation","Subtle Animations",pl::modmenu::ConfigType::Toggle,remembered("animation","true"))
            .config("normalization","Loudness normalization (Embedded Media3)",pl::modmenu::ConfigType::Toggle,remembered("normalization","false"))
            .config("ambientReactive","Reactive ambient (Embedded Media3)",pl::modmenu::ConfigType::Toggle,remembered("ambientReactive","false"))
            .config("engineWarmup","Embedded engine warm-up",pl::modmenu::ConfigType::Toggle,remembered("engineWarmup","true"))
            .config("asyncPreparation","Async audio preparation",pl::modmenu::ConfigType::Toggle,remembered("asyncPreparation","true"))
            .config("smartPrefetch","Smart prefetch",pl::modmenu::ConfigType::Toggle,remembered("smartPrefetch","true"))
            .config("embeddedMedia3","Experimental embedded Media3",pl::modmenu::ConfigType::Toggle,remembered("embeddedMedia3","true"))
            .config("performanceMode","Adaptive performance",pl::modmenu::ConfigType::Toggle,remembered("performanceMode","true"))
            .config("engineProfile","Engine profile: 0 Efficiency / 1 Balanced / 2 Performance",pl::modmenu::ConfigType::SliderInt,remembered("engineProfile","1"),"0","2")
            .config("menuRenderer","Menu renderer (0 Classic / 1 Modern)",pl::modmenu::ConfigType::SliderInt,remembered("menuRenderer",autoModernDefault_?"1":"0"),"0","1")
            .config("compactUi","Compact UI [WIP]",pl::modmenu::ConfigType::Toggle,remembered("compactUi","true"))
            .config("crossfade","Crossfade [Embedded Media3]",pl::modmenu::ConfigType::Toggle,remembered("crossfade","false"))
            .config("audioQuality","Audio quality: 0 Auto / 1 Low / 2 Normal / 3 High",pl::modmenu::ConfigType::SliderInt,remembered("audioQuality","0"),"0","3")
            .config("eqPreset","Equalizer preset: Flat / Bass / Vocal / Rock / Pop",pl::modmenu::ConfigType::SliderInt,remembered("eqPreset","0"),"0","4")
            .config("eqBand0","EQ 31 Hz (dB)",pl::modmenu::ConfigType::SliderInt,remembered("eqBand0","0"),"-12","12")
            .config("eqBand1","EQ 62 Hz (dB)",pl::modmenu::ConfigType::SliderInt,remembered("eqBand1","0"),"-12","12")
            .config("eqBand2","EQ 125 Hz (dB)",pl::modmenu::ConfigType::SliderInt,remembered("eqBand2","0"),"-12","12")
            .config("eqBand3","EQ 250 Hz (dB)",pl::modmenu::ConfigType::SliderInt,remembered("eqBand3","0"),"-12","12")
            .config("eqBand4","EQ 500 Hz (dB)",pl::modmenu::ConfigType::SliderInt,remembered("eqBand4","0"),"-12","12")
            .config("eqBand5","EQ 1000 Hz (dB)",pl::modmenu::ConfigType::SliderInt,remembered("eqBand5","0"),"-12","12")
            .config("eqBand6","EQ 2000 Hz (dB)",pl::modmenu::ConfigType::SliderInt,remembered("eqBand6","0"),"-12","12")
            .config("eqBand7","EQ 4000 Hz (dB)",pl::modmenu::ConfigType::SliderInt,remembered("eqBand7","0"),"-12","12")
            .config("eqBand8","EQ 8000 Hz (dB)",pl::modmenu::ConfigType::SliderInt,remembered("eqBand8","0"),"-12","12")
            .config("eqBand9","EQ 16000 Hz (dB)",pl::modmenu::ConfigType::SliderInt,remembered("eqBand9","0"),"-12","12")
            .config("crossfadeSeconds","Crossfade duration (seconds)",pl::modmenu::ConfigType::SliderInt,remembered("crossfadeSeconds","5"),"1","10")
            .config("immersiveSound","Immersive Sound [Embedded Media3]",pl::modmenu::ConfigType::Toggle,remembered("immersiveSound","false"))
            .config("immersiveMode","Immersive Environment (0 Auto / 1 Cave / 2 Underwater)",pl::modmenu::ConfigType::SliderInt,remembered("immersiveMode","0"),"0","2")
            .onConfigChanged([](std::string_view,std::string_view k,std::string_view v){
                instance().setConfig(k,v);
            }).registerModule();
        if(!ok){restoringSettings_=false;__android_log_print(ANDROID_LOG_ERROR,TAG,"LeviMusic module registration failed (110 launcher configs)");return false;}
        __android_log_print(ANDROID_LOG_INFO,TAG,"LeviMusic v" LEVI_BUILD_VERSION " module registered; restoring settings");
        {auto image=lm_world3d::findImage();lyra_camera::configureIdentity(image.selected&&(image.selected->name=="1.26.70.3"||image.selected->name=="1.26.71.1"));}
        lyra_camera::runtimeStart();
        for(const auto& [key,value]:savedSettings_)setConfig(key,value);
        lm_world3d::lyricDistanceTenths=lm_world3d::distanceTenthsFor(0);
        lm_world3d::otherDistanceTenths=lm_world3d::distanceTenthsFor(1);
        lm_world3d::lyricScaleReady=true;
        lm_immersive::request(immersiveSound_||lm_world3d::lyricEnvironment.load());
        lm_world3d::request(worldLyrics3D_||immersiveSound_,true);
        restoringSettings_=false;
        static std::once_flag registered;
        std::call_once(registered,[](){
            pl::input::registerTouchCallback([](const pl::input::TouchEvent& e){
                try{return instance().touch(e);}
                catch(const std::bad_alloc&){
                    __android_log_print(ANDROID_LOG_ERROR,TAG,
                        "Rejected touch action after allocation failure");
                    return true;
                }catch(const std::exception& error){
                    __android_log_print(ANDROID_LOG_ERROR,TAG,
                        "Rejected touch action: %s",error.what());
                    return true;
                }catch(...){
                    __android_log_print(ANDROID_LOG_ERROR,TAG,
                        "Rejected touch action after unknown native exception");
                    return true;
                }
            });
            pl::input::registerTextInputCallback([](const pl::input::TextInputEvent& e){return instance().input(e);});
            pl::input::registerKeyCallback([](const pl::input::KeyEvent& e){return instance().key(e);});
            pl::input::registerMouseCallback([](const pl::input::MouseEvent& e){
                if(e.isDown)lyra_camera::activity();
                return false; // Never consume gameplay clicks.
            });
        });
        levimusic_icons::registerAll();
        enabled_=true;
        lm_oreui::report();
        // WebView beta: do not install the experimental Gameface route probe.
        lyricWorker_=std::thread([this](){processLyrics();});
        worker_=std::thread([this](){process();});
        paint();
        drawWorker_=std::thread([this](){processDraw();});
        return true;
    }
    bool disable(){
        enabled_=false;
        {EnvScope cancelScope(vm_);if(cancelScope)lm_embedded::cancelActive(cancelScope.env);}
        lm_oreui::probe::stop();
        lm_oreui::resetSession();
        lm_immersive::request(false);
        {std::lock_guard lock(mu_);shutdown_=true;typing_=false;jobs_.clear();
            menuPointers_.clear();hudGesturePointers_.clear();pressedKeys_.clear();
            bindingAction_=-1;++lyricSerial_;}
        cv_.notify_all();lyricCv_.notify_all();
        if(drawWorker_.joinable())drawWorker_.join();
        stopWebPanel(true);
        if(worker_.joinable())worker_.join();
        {EnvScope discordScope(vm_);if(discordScope)discord_.shutdown(discordScope.env);}
        if(lyricWorker_.joinable())lyricWorker_.join();
        // Beta11: coalesced settings flush synchronously on the
        // shutdown path, after every worker that could persist has
        // joined -- a burst inside the 400ms-2s coalesce window is
        // no longer lost when the mod is disabled.
        flushSettingsNow();
        lm_world3d::shutdown();
        {std::lock_guard paintLock(paintMu_);
            rasterCache_.clear();rasterCachePixels_=0;rasterCacheTrack_.clear();lastRaster_.reset();lastRasterText_.clear();lastRasterWords_.clear();
            pl::modmenu::submitDrawCommands(MODULE,std::span<const pl::modmenu::DrawCommand>{});
            pl::modmenu::submitHudEditorElements(MODULE,
                std::span<const pl::modmenu::HudEditorElement>{});}
        pl::modmenu::unregisterModule(MODULE);
        return true;
    }
    bool unload(){lm_oreui::probe::unload();if(!lyra_camera::unload())return false;lm_world3d::unload();return true;}
private:
    static jobject JNICALL webActivity(JNIEnv* e,jclass) {
        try {
            auto activity=lm_web_activity::resolve(e);
            if(!activity)__android_log_print(ANDROID_LOG_WARN,"LeviMusicWebUI","Preloader Activity unavailable; trying Java fallback");
            return activity;
        } catch(...) {return nullptr;}
    }
    static jstring JNICALL webSnapshot(JNIEnv* e,jclass) {
        try {return toJava(e,instance().oreSnapshot(true),4000000);}
        catch(...) {return toJava(e,"{}");}
    }
    static jboolean JNICALL webCommand(JNIEnv* e,jclass,jstring action,jstring setting,jstring value) {
        try {
            auto& mod=instance();
            if(!mod.enabled_||!mod.webVisible_)return JNI_FALSE;
            WebCommand cmd{fromJava(e,action),fromJava(e,setting),fromJava(e,value)};
            if(cmd.action.size()>32||cmd.setting.size()>40||cmd.value.size()>(cmd.action=="momentImage"?size_t(1500000):cmd.action=="batchManage"?size_t(1000000):size_t(2048)))return JNI_FALSE;
            std::lock_guard lock(mod.mu_);
            if(mod.shutdown_)return JNI_FALSE;
            if(cmd.action=="uiSession"){if(cmd.value.size()>2048)return JNI_FALSE;mod.webSession_=std::move(cmd.value);return JNI_TRUE;}
            if(mod.webCommands_.size()>=24)return JNI_FALSE;
            mod.webCommands_.push_back(std::move(cmd));return JNI_TRUE;
        }catch(...){return JNI_FALSE;}
    }
    static void JNICALL webState(JNIEnv*,jclass,jint state) {
        try{
            auto& mod=instance();
            std::lock_guard lock(mod.mu_);
            if(state==4){mod.webStopping_=false;return;}
            mod.webVisible_=state==1&&mod.enabled_&&mod.open_&&mod.modernMenu_;
            if(mod.webVisible_&&mod.menuOpenRequestMs_.load()>0){mod.menuOpenMs_=std::max<int64_t>(1,lm_world3d::nowMs()-mod.menuOpenRequestMs_.load());mod.menuOpenRequestMs_=0;}
            __android_log_print(ANDROID_LOG_INFO,"LeviMusicWebUI","Panel state=%d (0 failed, 1 visible, 2 closed, 3 classic)",int(state));
            // Beta11: menu open/close transitions clear held keys and the
            // reported Modern text focus (stuck-modifier recovery).
            mod.clearHeldKeysLocked();if(state!=1)mod.webTyping_=false;
            if(state==1)mod.typing_=false;
            if(state==0){mod.info_="Modern UI unavailable; switched to Classic";mod.modernMenu_=false;mod.settingsOpen_=false;mod.typing_=false;}
            if(state!=1){lyra_camera::studioCancel();lm_world3d::setCosmeticPreview("");mod.webLyricsJson_.reset();mod.webLyricsRevision_=0;}
            if(state!=1)std::erase_if(mod.webCommands_,[](const auto& cmd){return cmd.action!="setting"&&cmd.action!="cosmeticSetting"&&cmd.action!="cosmeticPreview"&&cmd.action!="resetCameraPage"&&cmd.action!="resetOrdinarySettings"&&cmd.action!="keybindReplace"&&cmd.action!="keybindReset"&&cmd.action!="keybindInvoke"&&cmd.action!="keybindTyping"&&cmd.action!="specialPreviewProgress";});
            if(state==2){mod.open_=false;mod.settingsOpen_=false;mod.typing_=false;
                mod.panelToggled_=std::chrono::steady_clock::now();}
        }catch(...){}
    }
    bool ensureWebClass(JNIEnv* e) {
        if(webClass_)return true;
        if(e->PushLocalFrame(32)<0)return false;
        bool ok=false;
        do {
            // Embedded DEX remains resident for the lifetime of the mod.
            auto buffer=e->NewDirectByteBuffer(const_cast<unsigned char*>(lm_webui::dex),sizeof(lm_webui::dex));
            if(!buffer||clearException(e,"embedded DEX buffer"))break;
            auto cl=e->FindClass("java/lang/ClassLoader");
            if(!cl||clearException(e,"ClassLoader"))break;
            auto system=e->GetStaticMethodID(cl,"getSystemClassLoader","()Ljava/lang/ClassLoader;");
            auto load=e->GetMethodID(cl,"loadClass","(Ljava/lang/String;)Ljava/lang/Class;");
            if(!system||!load||clearException(e,"ClassLoader methods"))break;
            auto parent=e->CallStaticObjectMethod(cl,system);
            if(!parent||clearException(e,"system loader"))break;
            auto dc=e->FindClass("dalvik/system/InMemoryDexClassLoader");
            if(!dc||clearException(e,"InMemoryDexClassLoader"))break;
            auto ctor=e->GetMethodID(dc,"<init>","(Ljava/nio/ByteBuffer;Ljava/lang/ClassLoader;)V");
            if(!ctor||clearException(e,"DEX loader constructor"))break;
            auto loader=e->NewObject(dc,ctor,buffer,parent);
            if(!loader||clearException(e,"DEX loader"))break;
            auto name=toJava(e,"com.reaaurelis.levimusic.standalone.MusicPanel");
            auto panel=static_cast<jclass>(e->CallObjectMethod(loader,load,name));
            if(!panel||clearException(e,"MusicPanel load"))break;
            JNINativeMethod methods[]={
                {const_cast<char*>("nativeActivity"),const_cast<char*>("()Landroid/app/Activity;"),reinterpret_cast<void*>(webActivity)},
                {const_cast<char*>("nativeSnapshot"),const_cast<char*>("()Ljava/lang/String;"),reinterpret_cast<void*>(webSnapshot)},
                {const_cast<char*>("nativeCommand"),const_cast<char*>("(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Z"),reinterpret_cast<void*>(webCommand)},
                {const_cast<char*>("nativeState"),const_cast<char*>("(I)V"),reinterpret_cast<void*>(webState)}
            };
            if(e->RegisterNatives(panel,methods,4)!=JNI_OK||clearException(e,"MusicPanel native registration"))break;
            webClass_=static_cast<jclass>(e->NewGlobalRef(panel));
            ok=webClass_!=nullptr;
            if(!ok)e->UnregisterNatives(panel);
        }while(false);
        clearException(e,"MusicPanel setup");
        e->PopLocalFrame(nullptr);
        __android_log_print(ok?ANDROID_LOG_INFO:ANDROID_LOG_ERROR,"LeviMusicWebUI","Embedded DEX %s",ok?"registered":"failed");
        return ok;
    }
    void stopWebPanel(bool releaseClass=false) {
        if(webClass_){
            EnvScope scope(vm_);
            if(auto e=scope.env){
                auto stop=e->GetStaticMethodID(webClass_,"stop","()V");
                if(stop){webStopping_=!releaseClass;e->CallStaticVoidMethod(webClass_,stop);}
                if(clearException(e,"MusicPanel.stop"))webStopping_=false;
                if(releaseClass){e->UnregisterNatives(webClass_);clearException(e,"MusicPanel unregister");
                    e->DeleteGlobalRef(webClass_);webClass_=nullptr;}
            }
        }
        lyra_camera::studioCancel();lm_world3d::setCosmeticPreview("");webVisible_=false;webAttempted_=false;webSearchWanted_=false;
        if(releaseClass)webStopping_=false;
        std::lock_guard lock(mu_);if(releaseClass)webCommands_.clear();else std::erase_if(webCommands_,[](const auto& cmd){return cmd.action!="setting"&&cmd.action!="cosmeticSetting"&&cmd.action!="cosmeticPreview"&&cmd.action!="resetCameraPage"&&cmd.action!="resetOrdinarySettings"&&cmd.action!="keybindReplace"&&cmd.action!="keybindReset"&&cmd.action!="keybindInvoke"&&cmd.action!="keybindTyping"&&cmd.action!="specialPreviewProgress";});
    }
    void tickWebPanel() {
        bool opened,search,canOpen;
        std::deque<WebCommand> pending;
        {std::lock_guard lock(mu_);
            opened=open_;search=typing_||webSearchWanted_;
            canOpen=menuPointers_.empty()&&hudGesturePointers_.empty()&&lyricPointers_.empty();
            pending.swap(webCommands_);
        }
        // Commit accepted settings even when the panel closes before the draw tick.
        for(auto& cmd:pending){
            if(cmd.action!="setting"&&cmd.action!="cosmeticSetting"&&cmd.action!="cosmeticPreview"&&cmd.action!="resetCameraPage"&&cmd.action!="resetOrdinarySettings"&&cmd.action!="keybindReplace"&&cmd.action!="keybindReset"&&cmd.action!="keybindInvoke"&&cmd.action!="keybindTyping"&&cmd.action!="specialPreviewProgress"&&(!opened||!modernMenu_||!webVisible_||webStopping_))continue;
            try{oreCommand(cmd.action,std::move(cmd.value),cmd.setting,true);}
            catch(...){__android_log_print(ANDROID_LOG_WARN,TAG,"Web panel rejected action");}
        }
        if(webStopping_)return;
        if(!opened||!modernMenu_){if(webAttempted_)stopWebPanel();return;}
        if(!modernMenu_){if(webAttempted_)stopWebPanel();return;}
        if(webAttempted_||!canOpen)return;
        webAttempted_=true;
        EnvScope scope(vm_);
        auto e=scope.env;
        __android_log_print(ANDROID_LOG_INFO,"LeviMusicWebUI","Opening WebView (search=%d)",int(search));
        if(!e||!ensureWebClass(e)){
            std::lock_guard lock(mu_);info_="Modern UI initialization failed; switched to Classic";modernMenu_=false;typing_=false;return;
        }
        menuOpenRequestMs_=lm_world3d::nowMs();
        auto open=e->GetStaticMethodID(webClass_,"open","(Z)Z");
        bool posted=open&&e->CallStaticBooleanMethod(webClass_,open,search?JNI_TRUE:JNI_FALSE);
        if(clearException(e,"MusicPanel.open")||!posted){
            __android_log_print(ANDROID_LOG_ERROR,"LeviMusicWebUI","Main-thread open request failed");
            std::lock_guard lock(mu_);info_="Modern UI open failed; switched to Classic";modernMenu_=false;typing_=false;
        }
    }
    bool spectrumNeeded()const{
        if(spectrumIdle_.load())return false; // Beta7: no spectrum work menu-closed+paused
        return (ambientReactive_&&webVisible_)||
          (lm_world3d::experimentalBeats.load()&&worldLyrics3D_.load())||
          (hudCapsuleMusic_.load()>0&&hudLyrics_.load()&&hudFullKaraoke_.load()&&hudKaraokeStyle_.load()>=3)||
          (lm_world3d::holoEnabled.load()&&lm_world3d::holoReactive.load())||
          (lm_world3d::ambientEnvironment.load()&&lm_world3d::ambientReactivity.load()&&lm_world3d::ambientMusicMode.load()!=0)||
          (lyra_camera::get("cineEnabled")&&lyra_camera::get("cineAudioAware"));
    }
    void processDraw(){
        auto next=std::chrono::steady_clock::now(),pressureAt=next;
        lyra_pressure::Filter pressure;
        // API 30+ thermal manager; dynamic lookup preserves Android 9 compatibility.
        void* thermalLib=dlopen("libandroid.so",RTLD_NOW|RTLD_LOCAL);
        using Acquire=void*(*)();using Status=int(*)(void*);using Release=void(*)(void*);
        auto acquire=thermalLib?reinterpret_cast<Acquire>(dlsym(thermalLib,"AThermal_acquireManager")):nullptr;
        auto status=thermalLib?reinterpret_cast<Status>(dlsym(thermalLib,"AThermal_getCurrentThermalStatus")):nullptr;
        auto release=thermalLib?reinterpret_cast<Release>(dlsym(thermalLib,"AThermal_releaseManager")):nullptr;
        void* thermal=acquire&&status&&release?acquire():nullptr;
        while(enabled_){
            const auto now=std::chrono::steady_clock::now();
            if(!adaptivePerformance_){lm_world3d::runtimePressure=pressure.update(0,false);pressureAt=now;}
            else if(now>=pressureAt){
                uint64_t total=0,available=0;bool found=false;
                try{std::ifstream mem("/proc/meminfo");std::string line;
                    while(std::getline(mem,line)){
                        if(!line.starts_with("MemTotal:")&&!line.starts_with("MemAvailable:"))continue;
                        std::istringstream row(line);std::string key;uint64_t kb=0;
                        if(row>>key>>kb){if(key=="MemTotal:")total=kb/1024;else{available=kb/1024;found=true;}}
                        if(total&&found)break;
                    }
                }catch(...){}
                lm_world3d::runtimePressure=pressure.update(lyra_pressure::requested(thermal?status(thermal):-1,available,found?total:0),true);
                pressureAt=now+std::chrono::seconds(5);
            }
            try{tickWebPanel();}catch(...){__android_log_print(ANDROID_LOG_WARN,TAG,"Web panel unavailable; classic retained");}
            paint();
            bool idle=false;{std::lock_guard lock(mu_);idle=!open_&&!settingsOpen_&&!typing_&&!playing_&&!embeddedLoading_.load();}
            // Avoid a 60 Hz UI worker when idle, while active lyrics and
            // cinematic transitions continue to use their regular cadence.
            const int interval=idle?100:!animation_?250:(adaptivePerformance_&&lm_world3d::effectivePressure()>=2?50:adaptivePerformance_&&webVisible_?33:16);
            next+=std::chrono::milliseconds(interval);
            if(next<std::chrono::steady_clock::now())next=std::chrono::steady_clock::now();
            std::this_thread::sleep_until(next);
        }
        lm_world3d::runtimePressure=0;
        if(thermal)release(thermal);if(thermalLib)dlclose(thermalLib);
    }
    std::string remembered(const char* key,const char* fallback)const{
        std::lock_guard lock(settingsFileMu_);
        auto it=savedSettings_.find(key);
        return it==savedSettings_.end()||it->second.empty()?fallback:it->second;
    }
    void persistSetting(std::string_view k,std::string_view v){
        if(restoringSettings_||k=="bridgeKey"||k.size()>40||v.size()>350||v.find('\n')!=v.npos)return;
        std::lock_guard lock(settingsFileMu_);
        const auto it=savedSettings_.find(std::string(k));
        if(!settingsWritePending_&&it!=savedSettings_.end()&&it->second==v)return;
        savedSettings_[std::string(k)]=std::string(v);
        settingsWritePending_=true;
        if(deferSettingWrites_)return;
        // Beta10: coalesce bursts (slider live preview commits ~20/s)
        // into one file write 400ms after the last change, capped so a
        // continuous drag still flushes within ~2s. In-memory value is
        // already applied; crash window is that 400ms-2s for the file
        // only. Final file content is byte-identical to immediate writes.
        const int64_t nowMs=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        int64_t deadline=settingsFlushAtMs_.load();
        if(deadline<=nowMs)deadline=nowMs+2000;
        settingsFlushAtMs_=std::min(deadline,nowMs+400);
    }
    // Returns true when the file now holds savedSettings_ exactly
    // (byte-identical serialization; coalescing only changes WHEN
    // this runs, never what it writes). On failure the pending flag
    // stays set so the caller can schedule a retry.
    bool writeSettingsLocked(){
        settingsWritePending_=true;
        try{
            std::filesystem::create_directories(self_.getConfigDir());
            auto path=self_.getConfigDir()/"settings.conf";
            auto backup=self_.getConfigDir()/"settings.conf.bak";
            auto tmp=self_.getConfigDir()/"settings.conf.tmp";
            std::ofstream file(tmp,std::ios::trunc);
            for(const auto& [key,value]:savedSettings_)file<<key<<'='<<value<<'\n';
            file.flush();if(!file)return false;
            file.close();if(!file)return false;
            if(std::filesystem::exists(path))std::filesystem::copy_file(path,backup,std::filesystem::copy_options::overwrite_existing);
            // POSIX rename atomically replaces the old settings file.
            std::filesystem::rename(tmp,path);
            settingsWritePending_=false;
            settingsFlushAtMs_=0;
            return true;
        }catch(...){__android_log_print(ANDROID_LOG_WARN,TAG,"Could not persist settings; previous file retained");return false;}
    }
    // Beta11: synchronous flush for shutdown paths. Safe to call
    // when nothing is pending (no file touched).
    void flushSettingsNow(){
        std::lock_guard lock(settingsFileMu_);
        if(settingsWritePending_)writeSettingsLocked();
    }
    bool readLocalPlaylists(const std::filesystem::path& path){
        try{
            if(!std::filesystem::is_regular_file(path)||
               std::filesystem::file_size(path)>64'000'000)return false;
            std::ifstream file(path,std::ios::binary);
            std::map<std::string,CollectionMeta> metadata;
            std::map<std::string,std::vector<Track>> loaded;
            if(!lm_library::read(file,loaded,metadata))return false;
            {std::lock_guard lock(collectionMetaMu_);collectionMeta_=std::move(metadata);}
            localPlaylists_=std::move(loaded);return true;
        }catch(...){return false;}
    }
    bool libraryReadFromBackup_=false,libraryStorageBlocked_=false;
    bool saveLocalPlaylists(){
        if(libraryStorageBlocked_)return false;
        try{
            auto dir=profileDir(profiles_.activeId());std::filesystem::create_directories(dir);
            auto path=dir/"playlists.dat",tmp=dir/"playlists.dat.tmp";
            auto backup=dir/"playlists.dat.bak";
            std::ofstream file(tmp,std::ios::binary|std::ios::trunc);
            {std::lock_guard metadataLock(collectionMetaMu_);if(!lm_library::write(file,localPlaylists_,collectionMeta_))return false;}
            file.flush();if(!file)return false;
            file.close();if(!file||std::filesystem::file_size(tmp)>64'000'000)return false;
            if(std::filesystem::exists(path)&&!libraryReadFromBackup_){
                // Keep a one-time downgrade copy of the last pre-LMPL3 library.
                std::ifstream old(path,std::ios::binary);std::string header;
                if(lm_library::readField(old,header,5)&&(header=="LMPL1"||header=="LMPL2")){
                    auto legacy=dir/"playlists.pre-lmpl3.dat";
                    if(!std::filesystem::exists(legacy))std::filesystem::copy_file(path,legacy);
                }
                std::filesystem::copy_file(path,backup,std::filesystem::copy_options::overwrite_existing);
            }
            std::filesystem::rename(tmp,path);
            libraryReadFromBackup_=false;
            return true;
        }catch(...){return false;}
    }

    // Beta3: apply a composition and persist its keys (auto-theme path).
    // Does not touch ambient_custom_composition, so the user's Custom preset survives.
    void applyCompositionPersisted(const lyra_sky::Composition& next){
        if(lm_world3d::ambientComposition()==next)return;
        lm_world3d::applyAmbientComposition(next);
        std::lock_guard lock(settingsFileMu_);
        for(size_t i=0;i<next.size();++i)savedSettings_[std::string(lyra_sky::compositionKeys[i])]=std::to_string(next[i]);
        writeSettingsLocked();
    }
    // Beta3 backup, Beta8 per-profile.
    std::string playlistsJson(const std::map<std::string,std::vector<Track>>& lists,bool includeHistory){
        std::string out="[";bool firstList=true;
        for(const auto& [name,tracks]:lists){
            if(smartMixName(name)||name=="Recently Added")continue;
            if(!includeHistory&&(name=="Most Played"||name=="Recently Played"))continue;
            if(!firstList)out+=',';firstList=false;
            out+="{\"name\":"+jsonQuoted(name)+",\"tracks\":[";
            bool firstTrack=true;size_t shown=0;
            for(const auto& t:tracks){if(shown++>=5000)break;if(!firstTrack)out+=',';firstTrack=false;
                out+="{\"id\":"+jsonQuoted(t.id)+",\"title\":"+jsonQuoted(t.title)+",\"artist\":"+jsonQuoted(t.artist)+",\"art\":"+jsonQuoted(t.art)+"}";}
            out+="]}";
        }
        return out+"]";
    }
    // Beta15 backup extras: per-profile context (context-v1) and
    // Moments metadata (moments-v1) travel as their serialized text,
    // plus a list of exported moment image files (name + bytes; the
    // images themselves stay on device to keep backups small).
    // Old backups without these fields restore exactly as before;
    // older builds ignore the extra fields.
    std::string profileStoreText(const std::string& pid,const char* name,
                                 size_t cap)const{
        if(pid==profiles_.activeId()){
            if(std::string(name)=="context-v1.dat")return contextStore_.serialize();
            return momentsStore_.serialize();
        }
        try{
            auto path=profileDir(pid)/name;
            if(std::filesystem::is_regular_file(path)&&
               std::filesystem::file_size(path)<=cap){
                std::ifstream f(path);
                return std::string((std::istreambuf_iterator<char>(f)),
                                   std::istreambuf_iterator<char>());
            }
        }catch(...){}
        return {};
    }
    std::string momentFilesJson(const std::string& pid)const{
        std::string out="[";bool first=true;size_t shown=0;
        try{
            auto dir=profileDir(pid)/"moments";
            std::error_code ec;
            if(std::filesystem::is_directory(dir,ec)){
                std::vector<std::pair<std::string,long long>> files;
                for(const auto& e:std::filesystem::directory_iterator(dir,ec)){
                    if(ec)break;
                    if(!e.is_regular_file(ec)||e.is_symlink(ec))continue;
                    auto name=e.path().filename().string();
                    if(name.size()>80)continue;
                    files.emplace_back(name,
                        static_cast<long long>(e.file_size(ec)));
                }
                std::sort(files.begin(),files.end());
                for(const auto& [name,bytes]:files){
                    if(shown++>=200)break;
                    if(!first)out+=',';first=false;
                    out+="{\"name\":"+jsonQuoted(name)+
                         ",\"bytes\":"+std::to_string(bytes)+"}";
                }
            }
        }catch(...){}
        return out+"]";
    }
    std::string profileExtrasJson(const std::string& pid)const{
        return ",\"context\":"+jsonQuoted(
                   profileStoreText(pid,"context-v1.dat",4000000))+
               ",\"moments\":"+jsonQuoted(
                   profileStoreText(pid,"moments-v1.dat",2000000))+
               ",\"momentFiles\":"+momentFilesJson(pid);
    }
    // Merge two serialized stores line-wise: header once, existing
    // lines first, incoming lines that are not exact duplicates
    // appended. Context deserialize keeps the larger counts for a
    // duplicated track and Moments deserialize keeps the first of a
    // duplicated id, so existing data wins ties.
    static std::string mergeStoreText(const std::string& existing,
                                      const std::string& incoming){
        auto lines=[](const std::string& text){
            std::vector<std::string> out;std::istringstream in(text);
            std::string line;
            while(std::getline(in,line))if(!line.empty())out.push_back(line);
            return out;};
        auto base=lines(existing),extra=lines(incoming);
        if(extra.empty())return existing;
        if(base.empty())return incoming;
        std::set<std::string> seen(base.begin(),base.end());
        std::string out;
        for(const auto& line:base)out+=line+'\n';
        for(size_t i=1;i<extra.size();++i)
            if(seen.insert(extra[i]).second)out+=extra[i]+'\n';
        return out;
    }
    bool writeProfileStore(const std::string& pid,const char* name,
                           const std::string& text){
        try{
            auto dir=profileDir(pid);std::filesystem::create_directories(dir);
            auto path=dir/name,tmp=path;tmp+=".tmp";
            std::ofstream f(tmp,std::ios::trunc);f<<text;f.flush();
            if(!f)return false;f.close();if(!f)return false;
            std::filesystem::rename(tmp,path);return true;
        }catch(...){return false;}
    }
    // Restore context/moments extras for one profile from a backup
    // object. Missing fields (old backups) are a no-op. Returns
    // false only on a write failure for present, valid data.
    bool restoreProfileExtras(JNIEnv* env,jobject item,const std::string& pid){
        if(!item)return true;
        bool ok=true;
        const std::string context=optString(env,item,"context");
        if(!context.empty()&&context.size()<=4000000&&
           lyra_context::Store::deserialize(context)){
            const std::string merged=mergeStoreText(
                profileStoreText(pid,"context-v1.dat",4000000),context);
            if(auto store=lyra_context::Store::deserialize(merged)){
                ok=writeProfileStore(pid,"context-v1.dat",merged)&&ok;
                if(pid==profiles_.activeId())contextStore_=std::move(*store);
            }
        }
        const std::string moments=optString(env,item,"moments");
        if(!moments.empty()&&moments.size()<=2000000&&
           lyra_moments::Store::deserialize(moments)){
            const std::string merged=mergeStoreText(
                profileStoreText(pid,"moments-v1.dat",2000000),moments);
            if(auto store=lyra_moments::Store::deserialize(merged)){
                ok=writeProfileStore(pid,"moments-v1.dat",merged)&&ok;
                if(pid==profiles_.activeId())momentsStore_=std::move(*store);
            }
        }
        // Moment image files are listed, not embedded: report how
        // many are missing locally so the gap is visible in logs.
        if(auto files=optArray(env,item,"momentFiles")){
            auto cls=env->GetObjectClass(files);
            auto length=cls?env->GetMethodID(cls,"length","()I"):nullptr;
            auto get=cls?env->GetMethodID(cls,"optJSONObject",
                                         "(I)Lorg/json/JSONObject;"):nullptr;
            const int count=length?env->CallIntMethod(files,length):0;
            int missing=0,listed=0;
            if(!clearException(env,"backup moment files")&&get&&
               count>=0&&count<=200){
                for(int i=0;i<count;++i){
                    auto row=env->CallObjectMethod(files,get,i);
                    if(clearException(env,"backup moment file")||!row)continue;
                    const std::string name=optString(env,row,"name");
                    env->DeleteLocalRef(row);
                    if(name.empty()||name.size()>80||
                       name.find_first_of("/\\")!=std::string::npos)continue;
                    ++listed;
                    std::error_code ec;
                    if(!std::filesystem::is_regular_file(
                           profileDir(pid)/"moments"/name,ec))++missing;
                }
            }
            if(listed)__android_log_print(ANDROID_LOG_INFO,TAG,
                "Backup moment files for %s: %d listed, %d not on device",
                pid.c_str(),listed,missing);
            if(cls)env->DeleteLocalRef(cls);
            env->DeleteLocalRef(files);
        }
        if(pid==profiles_.activeId())refreshContextJson();
        else profileCache_.erase(pid);
        return ok;
    }
    bool exportBackup(bool allProfiles=false){
        try{
            std::string out=allProfiles?"{\"format\":\"levimusic-backup-2\",\"version\":2,\"settings\":["
                                        :"{\"format\":\"levimusic-backup-1\",\"version\":1,\"settings\":[";
            {std::lock_guard lock(settingsFileMu_);bool first=true;
             for(const auto& [k,v]:savedSettings_){if(k=="bridgeKey"||k=="apiKey"||k=="chruServer"||k=="aurelisFallback"||lm_defaults::isGameplayBeatKey(k))continue;if(!first)out+=',';first=false;
                out+="{\"k\":"+jsonQuoted(k)+",\"v\":"+jsonQuoted(v)+"}";}}
            out+="]";
            // 1.9.9: explicit Special Environment backup (also in settings[]).
            out+=",\"specialEnvEnabled\":"+std::string(specialEnvEnabled_.load()?"true":"false")+
                 ",\"specialEnv\":"+jsonQuoted(lyra_special::serializeSettings(
                     lm_world3d::specialSettingsSnapshot()));
            if(!allProfiles){
                out+=",\"playlists\":"+playlistsJson(localPlaylists_,false)+
                     profileExtrasJson(profiles_.activeId())+"}";
            }else{
                out+=",\"profiles\":[";
                bool firstProfile=true;
                for(const auto& pr:profiles_.profiles()){
                    if(!firstProfile)out+=',';firstProfile=false;
                    std::map<std::string,std::vector<Track>> lists;
                    if(pr.id==profiles_.activeId())lists=localPlaylists_;
                    else{
                        std::ifstream file(profileDir(pr.id)/"playlists.dat",std::ios::binary);
                        std::map<std::string,CollectionMeta> meta;
                        if(file)lm_library::read(file,lists,meta);
                    }
                    out+="{\"id\":"+jsonQuoted(pr.id)+",\"name\":"+jsonQuoted(pr.name)+
                         ",\"color\":"+std::to_string(pr.color)+",\"playlists\":"+playlistsJson(lists,true)+
                         profileExtrasJson(pr.id)+"}";
                }
                out+="]}";
            }
            if(out.size()>32'000'000)return false;
            auto dir=self_.getConfigDir();std::filesystem::create_directories(dir);
            auto path=dir/"levimusic-backup.json",tmp=dir/"levimusic-backup.json.tmp";
            std::ofstream file(tmp,std::ios::binary|std::ios::trunc);file<<out;file.flush();
            if(!file)return false;file.close();if(!file)return false;
            std::filesystem::rename(tmp,path);return true;
        }catch(...){return false;}
    }
    // 1.9.9: apply explicit Special Environment backup fields when
    // present; old backups without them restore via settings[] only.
    void importSpecialBackup(JNIEnv* env,jobject root){
        const std::string text=optString(env,root,"specialEnv");
        if(text.rfind("SPENV1",0)==0&&text.size()<=8192){
            const auto settings=lyra_special::parseSettings(text);
            lm_world3d::specialApplySettings(settings);
            deferSettingWrites_=true;
            for(int e=0;e<lyra_special::kCount;++e)for(int f=0;f<lyra_special::kSettingFields;++f)
                persistSetting(specialKeyName(e,f),
                    std::to_string(lyra_special::getField(settings[e],f)));
            deferSettingWrites_=false;
            {std::lock_guard lock(settingsFileMu_);if(settingsWritePending_)writeSettingsLocked();}
        }
        const std::string enabled=optString(env,root,"specialEnvEnabled");
        if(enabled=="true"||enabled=="false"){
            deferSettingWrites_=true; // bulk apply: no toggle toast
            setConfig("specialEnvEnabled",enabled);
            deferSettingWrites_=false;
            {std::lock_guard lock(settingsFileMu_);if(settingsWritePending_)writeSettingsLocked();}
        }
    }
    // Returns added track count, or -1 when the backup is missing/invalid.
    int importBackup(JNIEnv* env){
        try{
            auto input=self_.getConfigDir()/"levimusic-backup.json";
            if(!std::filesystem::is_regular_file(input))return -1;
            auto bytes=std::filesystem::file_size(input);
            if(bytes==0||bytes>32'000'000)return -1;
            std::ifstream file(input,std::ios::binary);
            std::string json(static_cast<size_t>(bytes),'\0');
            if(!file.read(json.data(),static_cast<std::streamsize>(bytes)))return -1;
            if(env->PushLocalFrame(32)<0){clearException(env,"backup frame");return -1;}
            struct Frame{JNIEnv* e;~Frame(){clearException(e,"backup import");e->PopLocalFrame(nullptr);}} frame{env};
            auto root=makeJson(env,json);
            std::string format=root?optString(env,root,"format"):"";
            if(!root||(format!="levimusic-backup-1"&&format!="levimusic-backup-2"))return -1;
            if(optString(env,root,"version")!=(format=="levimusic-backup-2"?"2":"1"))return -1;
            auto cls=env->FindClass("org/json/JSONArray");
            if(!cls||clearException(env,"backup array class"))return -1;
            auto length=env->GetMethodID(cls,"length","()I");
            auto get=env->GetMethodID(cls,"optJSONObject","(I)Lorg/json/JSONObject;");
            if(!length||!get||clearException(env,"backup methods"))return -1;
            if(format=="levimusic-backup-2"){
                // Merge each exported profile into the matching local profile
                // (created when missing and a slot is free). Tokens never travel.
                size_t totalAdded=0;
                auto cls0=env->FindClass("org/json/JSONArray");
                if(!cls0||clearException(env,"backup v2 class"))return -1;
                auto length0=env->GetMethodID(cls0,"length","()I");
                auto get0=env->GetMethodID(cls0,"optJSONObject","(I)Lorg/json/JSONObject;");
                if(!length0||!get0||clearException(env,"backup v2 methods"))return -1;
                auto parseLists=[&](jobject list,std::map<std::string,std::vector<Track>>& merged,size_t& added)->bool{
                    if(!list)return true;
                    int count=env->CallIntMethod(list,length0);
                    if(clearException(env,"backup v2 count")||count<0||count>500)return false;
                    for(int i=0;i<count;++i){
                        auto item=env->CallObjectMethod(list,get0,i);
                        if(clearException(env,"backup v2 playlist")||!item)return false;
                        std::string name=optString(env,item,"name");auto tracks=optArray(env,item,"tracks");
                        if(name.empty()||name.size()>120||!tracks)return false;
                        int n=env->CallIntMethod(tracks,length0);
                        if(clearException(env,"backup v2 tracks")||n<0||n>5000)return false;
                        if(name=="Offline"||name.starts_with("@"))name="Imported - "+name;
                        std::vector<Track> incoming;
                        for(int j=0;j<n;++j){
                            auto song=env->CallObjectMethod(tracks,get0,j);
                            if(clearException(env,"backup v2 song")||!song)return false;
                            Track t;t.id=optString(env,song,"id");t.title=optString(env,song,"title");
                            t.artist=optString(env,song,"artist");t.art=optString(env,song,"art");
                            env->DeleteLocalRef(song);
                            if(!lyra_migration::supportedId(t.id))continue;
                            if(t.title.empty()||t.title.size()>400||t.artist.size()>350||t.art.size()>1000)continue;
                            if(t.art.rfind("https://",0)!=0)t.art.clear();
                            t.addedAt=libraryAddedNow();incoming.push_back(std::move(t));
                        }
                        env->DeleteLocalRef(tracks);env->DeleteLocalRef(item);
                        if(name=="Recently Played"||name=="Most Played"){
                            auto& dest=merged[name];std::set<std::string> seen;
                            for(const auto& t:dest)seen.insert(t.id);
                            for(const auto& t:incoming)if(seen.insert(t.id).second){dest.push_back(t);++added;}
                        }else if(!lyra_migration::merge(merged,name,incoming,added))return false;
                    }
                    return true;
                };
                if(auto profs=optArray(env,root,"profiles")){
                    int count=env->CallIntMethod(profs,length0);
                    if(clearException(env,"backup v2 profiles")||count<0||count>3)return -1;
                    for(int i=0;i<count;++i){
                        auto item=env->CallObjectMethod(profs,get0,i);
                        if(clearException(env,"backup v2 profile")||!item)return -1;
                        std::string pid=optString(env,item,"id"),pname=optString(env,item,"name");
                        auto lists=optArray(env,item,"playlists");
                        if(!lyra_profiles::isValidId(pid)){
                            env->DeleteLocalRef(item);
                            if(lists)env->DeleteLocalRef(lists);
                            continue;
                        }
                        if(!profiles_.find(pid)){
                            if(profiles_.size()>=lyra_profiles::kMaxProfiles){
                                env->DeleteLocalRef(item);
                                if(lists)env->DeleteLocalRef(lists);
                                continue;
                            }
                            if(!lyra_profiles::isValidName(pname))pname="Imported profile";
                            if(profiles_.add(pid,pname,0)!=lyra_profiles::Status::Ok){
                                env->DeleteLocalRef(item);
                                if(lists)env->DeleteLocalRef(lists);
                                continue;
                            }
                            saveProfiles();
                        }
                        if(pid==profiles_.activeId()){
                            auto merged=localPlaylists_;size_t added=0;
                            if(!parseLists(lists,merged,added))return -1;
                            totalAdded+=added;
                            if(merged.size()!=localPlaylists_.size()||added){
                                auto previous=std::move(localPlaylists_);localPlaylists_=std::move(merged);
                                if(!saveLocalPlaylists()){localPlaylists_=std::move(previous);return -1;}
                            }
                        }else{
                            std::map<std::string,std::vector<Track>> merged;
                            std::map<std::string,CollectionMeta> meta;
                            {std::ifstream file(profileDir(pid)/"playlists.dat",std::ios::binary);
                             if(file)lm_library::read(file,merged,meta);}
                            size_t added=0;
                            if(!parseLists(lists,merged,added))return -1;
                            totalAdded+=added;
                            auto dir=profileDir(pid);std::filesystem::create_directories(dir);
                            auto path=dir/"playlists.dat",tmp=dir/"playlists.dat.tmp";
                            std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
                            if(!lm_library::write(out,merged,meta))return -1;
                            out.flush();if(!out)return -1;out.close();if(!out)return -1;
                            std::filesystem::rename(tmp,path);
                            profileCache_.erase(pid); // Beta14: files mutated off-slot
                        }
                        // Beta15: context + Moments extras (no-op for
                        // backups from before they were included).
                        if(!restoreProfileExtras(env,item,pid))return -1;
                        env->DeleteLocalRef(item);
                        if(lists)env->DeleteLocalRef(lists);
                    }
                    env->DeleteLocalRef(profs);
                }
                // Settings applied by the shared path below via a fallthrough:
                // emulate by returning after settings handling is skipped is
                // wrong, so apply settings here identically.
                if(auto settings=optArray(env,root,"settings")){
                    deferSettingWrites_=true;
                    int count=env->CallIntMethod(settings,length0);
                    if(!clearException(env,"backup v2 settings")&&count>=0&&count<=2000){
                        for(int i=0;i<count;++i){
                            auto item=env->CallObjectMethod(settings,get0,i);
                            if(clearException(env,"backup v2 setting")||!item)break;
                            std::string k=optString(env,item,"k"),v=optString(env,item,"v");
                            env->DeleteLocalRef(item);
                            if(k.empty()||k.size()>40||v.size()>350||k=="bridgeKey"||k=="apiKey"||k=="chruServer"||k=="aurelisFallback"||lm_defaults::isGameplayBeatKey(k))continue;
                            if(k.find_first_of("\r\n=")!=std::string::npos)continue;
                            setConfig(k,v);
                        }
                    }
                    env->DeleteLocalRef(settings);
                    deferSettingWrites_=false;
                    {std::lock_guard lock(settingsFileMu_);if(settingsWritePending_)writeSettingsLocked();}
                }
                importSpecialBackup(env,root);
                env->DeleteLocalRef(cls0);
                return int(totalAdded);
            }
            // Playlists first: merge by name + track id, never overwrite.
            auto merged=localPlaylists_;size_t added=0;
            if(auto list=optArray(env,root,"playlists")){
                int count=env->CallIntMethod(list,length);
                if(clearException(env,"backup count")||count<0||count>500)return -1;
                for(int i=0;i<count;++i){
                    auto item=env->CallObjectMethod(list,get,i);
                    if(clearException(env,"backup playlist")||!item)return -1;
                    std::string name=optString(env,item,"name");auto tracks=optArray(env,item,"tracks");
                    if(name.empty()||name.size()>120||!tracks)return -1;
                    int n=env->CallIntMethod(tracks,length);
                    if(clearException(env,"backup tracks")||n<0||n>5000)return -1;
                    if(name=="Offline"||libraryReadOnly(name)||name.starts_with("@"))name="Imported - "+name;
                    if(name.size()>120)return -1;
                    std::vector<Track> incoming;incoming.reserve(static_cast<size_t>(n));
                    for(int j=0;j<n;++j){
                        auto song=env->CallObjectMethod(tracks,get,j);
                        if(clearException(env,"backup song")||!song)return -1;
                        Track t;t.id=optString(env,song,"id");t.title=optString(env,song,"title");
                        t.artist=optString(env,song,"artist");t.art=optString(env,song,"art");
                        env->DeleteLocalRef(song);
                        if(!lyra_migration::supportedId(t.id))continue;
                        if(t.title.empty()||t.title.size()>400||t.artist.size()>350||t.art.size()>1000)continue;
                        if(t.art.rfind("https://",0)!=0)t.art.clear();
                        t.addedAt=libraryAddedNow();incoming.push_back(std::move(t));
                    }
                    env->DeleteLocalRef(tracks);env->DeleteLocalRef(item);
                    if(!lyra_migration::merge(merged,name,incoming,added))return -1;
                }
                env->DeleteLocalRef(list);
            }
            if(merged.size()!=localPlaylists_.size()||added){
                auto previous=std::move(localPlaylists_);localPlaylists_=std::move(merged);
                if(!saveLocalPlaylists()){localPlaylists_=std::move(previous);return -1;}
            }
            // Beta15: context + Moments extras for the active profile
            // (absent in old backups, which restore as before).
            if(!restoreProfileExtras(env,root,profiles_.activeId()))return -1;
            // Settings last, through the normal validated setConfig path.
            if(auto settings=optArray(env,root,"settings")){
                deferSettingWrites_=true;
                int count=env->CallIntMethod(settings,length);
                if(!clearException(env,"backup settings count")&&count>=0&&count<=2000){
                    for(int i=0;i<count;++i){
                        auto item=env->CallObjectMethod(settings,get,i);
                        if(clearException(env,"backup setting")||!item)break;
                        std::string k=optString(env,item,"k"),v=optString(env,item,"v");
                        env->DeleteLocalRef(item);
                        if(k.empty()||k.size()>40||v.size()>350||k=="bridgeKey"||k=="apiKey"||k=="chruServer"||k=="aurelisFallback"||lm_defaults::isGameplayBeatKey(k))continue;
                        if(k.find_first_of("\r\n=")!=std::string::npos)continue;
                        setConfig(k,v);
                    }
                }
                env->DeleteLocalRef(settings);
                deferSettingWrites_=false;
                {std::lock_guard lock(settingsFileMu_);if(settingsWritePending_)writeSettingsLocked();}
            }
            importSpecialBackup(env,root);
            return int(added);
        }catch(...){return -1;}
    }
    // Explicit offline migration: copy a legacy export into the existing config folder.
    // Read-only input; merge by name and track ID, keep original data and reject malformed exports.
    void importLegacyPlaylistBackup(JNIEnv* env){
        auto dir=self_.getConfigDir(), input=dir/"LeviMusic-playlists-backup.json";
        if(!std::filesystem::is_regular_file(input))return;
        auto bytes=std::filesystem::file_size(input);
        if(bytes==0||bytes>16'000'000)return;
        std::ifstream file(input,std::ios::binary);
        std::string json(static_cast<size_t>(bytes),'\0');
        if(!file.read(json.data(),static_cast<std::streamsize>(bytes)))return;
        if(env->PushLocalFrame(32)<0){clearException(env,"Lyra migration frame");return;}
        struct Frame{JNIEnv* e;~Frame(){clearException(e,"Lyra migration");e->PopLocalFrame(nullptr);}} frame{env};
        auto root=makeJson(env,json);
        if(!root||optString(env,root,"format")!="levimusic-playlists-1")return;
        auto list=optArray(env,root,"playlists");
        if(!list)return;
        auto cls=env->FindClass("org/json/JSONArray");
        if(!cls||clearException(env,"migration array class"))return;
        auto length=env->GetMethodID(cls,"length","()I");
        auto get=env->GetMethodID(cls,"optJSONObject","(I)Lorg/json/JSONObject;");
        if(!length||!get||clearException(env,"migration methods"))return;
        int count=env->CallIntMethod(list,length);
        if(clearException(env,"migration count")||count<0||count>500)return;
        auto merged=localPlaylists_;size_t added=0,skipped=0;
        for(int i=0;i<count;++i){
            auto item=env->CallObjectMethod(list,get,i);
            if(clearException(env,"migration playlist")||!item)return;
            std::string name=optString(env,item,"name");auto tracks=optArray(env,item,"tracks");
            if(name.empty()||!lyra_migration::validText(name,120)||!tracks)return;
            int n=env->CallIntMethod(tracks,length);
            if(clearException(env,"migration tracks")||n<0||n>5000)return;
            // Generated collections are not valid editable destinations. Preserve history under a separate name.
            if(name=="Offline"||libraryReadOnly(name)||name.starts_with("@"))name="Imported - "+name;
            if(!lyra_migration::validText(name,120))return;
            std::vector<Track> incoming;incoming.reserve(static_cast<size_t>(n));
            for(int j=0;j<n;++j){
                auto song=env->CallObjectMethod(tracks,get,j);
                if(clearException(env,"migration song")||!song)return;
                Track t;t.id=optString(env,song,"id");t.title=optString(env,song,"title");
                t.artist=optString(env,song,"artist");t.art=optString(env,song,"art");
                env->DeleteLocalRef(song);
                if(!lyra_migration::supportedId(t.id)){++skipped;continue;} // retain unsupported source IDs in original export
                if(t.title.empty()||t.title.size()>400||t.artist.size()>350||t.art.size()>1000)return;
                if(t.art.rfind("https://",0)!=0)t.art.clear();
                t.addedAt=libraryAddedNow();incoming.push_back(std::move(t));
            }
            env->DeleteLocalRef(tracks);env->DeleteLocalRef(item);
            if(!lyra_migration::merge(merged,name,incoming,added))return;
        }
        if(merged.size()!=localPlaylists_.size()||added){
            auto previous=std::move(localPlaylists_);localPlaylists_=std::move(merged);
            if(!saveLocalPlaylists()){localPlaylists_=std::move(previous);return;}
        }
        __android_log_print(ANDROID_LOG_INFO,TAG,"Legacy playlist import: %zu new tracks, %zu unsupported source IDs retained in backup",added,skipped);
        // Archive the original only after successful validation and persistence.
        // This prevents deleting a track from causing it to reappear on the next launch.
        std::error_code ec;auto archive=dir/"LeviMusic-playlists-backup.imported.json";
        for(int i=1;std::filesystem::exists(archive,ec)&&!ec&&i<=100;++i)
            archive=dir/("LeviMusic-playlists-backup.imported-"+std::to_string(i)+".json");
        if(!ec&&!std::filesystem::exists(archive,ec)&&!ec)std::filesystem::rename(input,archive,ec);
        if(ec||std::filesystem::exists(input))__android_log_print(ANDROID_LOG_WARN,TAG,"Migration backup not archived; move the input file after checking the imported library");
    }
    std::vector<Lyric> sharedEmbeddedLyrics(JNIEnv* env,const LyricRequest& req){
        if(env->PushLocalFrame(16)<0){clearException(env,"lyric local frame");return {};}
        jclass cls=nullptr;
        {std::lock_guard lock(lm_embedded::activeLock);if(lm_embedded::activeClass)cls=static_cast<jclass>(env->NewLocalRef(lm_embedded::activeClass));}
        std::vector<Lyric> lines;
        if(cls&&!clearException(env,"shared lyric class")){
            auto fn=env->GetStaticMethodID(cls,"lyrics","(Ljava/lang/String;)Ljava/lang/String;");
            if(fn&&!clearException(env,"shared lyric method")){
                std::string query="{\"id\":"+jsonQuoted(req.track.id)+",\"title\":"+jsonQuoted(req.track.title)+
                    ",\"artist\":"+jsonQuoted(req.track.artist)+",\"album\":"+jsonQuoted(req.track.album)+",\"duration\":"+std::to_string(req.duration)+",\"language\":"+jsonQuoted(req.language)+",\"source\":"+std::to_string(req.preferred)+"}";
                auto j=toJava(env,query);
                auto value=j?static_cast<jstring>(env->CallStaticObjectMethod(cls,fn,j)):nullptr;
                if(!clearException(env,"shared embedded lyrics")&&value){
                    auto body=fromJava(env,value);auto root=makeJson(env,body);
                    if(root){
                        lines=parseLrc(optString(env,root,"syncedLyrics"));
                        auto reading=parseLrc(optString(env,root,"romanizedLyrics"));
                        size_t i=0,k=0;while(i<lines.size()&&k<reading.size()){
                            if(std::abs(lines[i].ms-reading[k].ms)<=15){lines[i].romanized=reading[k].line;++i;++k;}
                            else if(lines[i].ms<reading[k].ms)++i;else ++k;
                        }
                        auto source=optString(env,root,"source");
                        // Beta22 diagnostics: source, sync tier and
                        // required provider attribution (Unison).
                        {std::lock_guard lock(mu_);
                         lyricDiag_=source;
                         auto level=optString(env,root,"syncLevel");
                         if(!level.empty()&&level!="none")lyricDiag_+=" · "+level;
                         auto attribution=optString(env,root,"attribution");
                         if(!attribution.empty())lyricDiag_+=" · "+attribution;}
                        __android_log_print(ANDROID_LOG_INFO,"LeviMusicLyrics","Embedded source: %s, %zu lines",source.c_str(),lines.size());
                    }
                }
            }
        }
        clearException(env,"shared lyric cleanup");env->PopLocalFrame(nullptr);return lines;
    }
    void processLyrics(){
        EnvScope scope(vm_);
        if(!scope)return;
        while(true){
            LyricRequest req;
            {
                std::unique_lock lock(mu_);
                lyricCv_.wait(lock,[this]{return shutdown_||lyricPending_||lyricPrefetchPending_;});
                if(shutdown_)return;
                if(lyricPending_){req=lyricRequest_;lyricPending_=false;}else{req=lyricPrefetchRequest_;lyricPrefetchPending_=false;}
                lyricInFlight_=req;lyricInFlightActive_=true;
            }
            std::vector<Lyric> found;
            if(req.rebuild)found=std::move(req.original);
            else {
#if defined(LEVI_STANDALONE)
                if(req.standalone&&embeddedEnabled_)found=sharedEmbeddedLyrics(scope.env,req);
#endif
                const auto wordCount=[](const std::vector<Lyric>& lyrics){
                    size_t count=0;for(const auto& line:lyrics)count+=line.words.size();return count;
                };
                // A line-timed embedded result must not hide an available QRC,
                // TTML, enhanced-LRC, or local word-timed result.
                if((req.preferred==0&&(found.empty()||(!req.standalone&&wordCount(found)==0)))||(!req.standalone&&req.preferred!=0)){
                    auto alternative=searchLyrics(scope.env,req.track,req.duration,req.key,req.preferred);
                    if(req.preferred!=0||found.empty()||wordCount(alternative)>wordCount(found))
                        found=std::move(alternative);
                }
            }
            auto shown=found;
            const bool requestedRomanization=romanizeLyrics_.load()||lyric3dRomanized_.load();
            if(requestedRomanization){
                // Beta15: embedded lyrics may already carry readings;
                // fill the rest with the local ICU transliterator.
                romanizeLyrics(scope.env,shown);
            }
            {
                std::lock_guard lock(mu_);
                lyricInFlightActive_=false;
                if(shutdown_)return;
                if(req.serial==0){if(!found.empty()){prefetchedLyricId_=req.track.id;prefetchedTitle_=req.track.title;prefetchedArtist_=req.track.artist;prefetchedStandalone_=req.standalone;prefetchedRomanized_=requestedRomanization;prefetchedLyrics_=std::move(found);prefetchedDisplay_=std::move(shown);prefetchedLyricAt_=std::chrono::steady_clock::now();}continue;}
                if(req.serial!=lyricSerial_)continue;
                // A verified current-track lookup can upgrade a provisional line result;
                // do not downgrade an already visible word-timed result on failure.
                const auto coverage=[](const std::vector<Lyric>& lines){size_t n=0,rich=0;for(const auto& line:lines){n+=line.words.size();rich+=!line.words.empty();}return std::pair<size_t,size_t>{rich*1000/std::max<size_t>(1,lines.size()),n};};
                if(req.preferred==0&&!req.rebuild&&!lyricsDisplayBase_.empty()&&(found.empty()||coverage(found)<coverage(lyricsSource_)))continue;
                lyricsSource_=std::move(found);lyricsDisplayBase_=std::move(shown);applyLyricOffsetLocked();
                lyric_.clear();
                for(const auto& item:lyrics_){
                    if(item.ms>elapsed_)break;
                    lyric_=item.line;
                }
                lyricChanged_=std::chrono::steady_clock::now();
            }
        }
    }
    std::filesystem::path offsetPathLocked()const{
        uint64_t hash=14695981039346656037ULL;for(unsigned char c:lyricTrackKey_){hash^=c;hash*=1099511628211ULL;}
        return self_.getConfigDir()/"lyric-offsets"/std::to_string(hash);
    }
    void selectLyricTrackLocked(const Track& track){
        lyricTrackKey_=track.id.empty()?track.title+"|"+track.artist:track.id;
        songLyricOffset_=0;lyricPreferred_=0;lyricsDisplayBase_.clear();lyricsSource_.clear();
        try{std::ifstream f(offsetPathLocked());int v=0;if(f>>v)songLyricOffset_=std::clamp(v,-3000,3000);auto path=offsetPathLocked();path+=".source";std::ifstream source(path);if(source>>v)lyricPreferred_=std::clamp(v,0,9);}catch(...){}
    }
    void applyLyricOffsetLocked(){
        ++lyricPaintRevision_;lyrics_=lyricsDisplayBase_;const int offset=songLyricOffset_.load();
        auto shift=[&](int t){return int(std::clamp<int64_t>(int64_t(t)+offset,0,INT32_MAX));};
        for(auto& line:lyrics_){line.ms=shift(line.ms);if(line.endMs>0)line.endMs=shift(line.endMs);
            for(auto& w:line.words){w.startMs=shift(w.startMs);w.endMs=shift(w.endMs);}}
        lyric_.clear();for(const auto& item:lyrics_){if(item.ms>elapsed_)break;lyric_=item.line;}
        lyricChanged_=std::chrono::steady_clock::now();
    }
    void prefetchNextLyrics(const Track& track,const std::string& key,bool standalone){
        if(!lyricSmartPrefetch_||track.id.empty()||track.title.empty()||localTrack(track))return;
        {std::lock_guard lock(mu_);const auto now=std::chrono::steady_clock::now();if(lyricPrefetchPending_||(lyricPrefetchRequest_.track.id==track.id&&now-prefetchRequestedAt_<std::chrono::seconds(45))||(prefetchedLyricId_==track.id&&prefetchedTitle_==track.title&&prefetchedArtist_==track.artist&&prefetchedStandalone_==standalone&&prefetchedRomanized_==(romanizeLyrics_.load()||lyric3dRomanized_.load())&&now-prefetchedLyricAt_<std::chrono::minutes(5)))return;
            prefetchRequestedAt_=now;
            lyricPrefetchRequest_={track,0,key,0};lyricPrefetchRequest_.standalone=standalone;
#if defined(LEVI_STANDALONE)
            lyricPrefetchRequest_.language=romanizationLanguage_;
#endif
            lyricPrefetchPending_=true;}
        lyricCv_.notify_one();
    }
    void queueLyrics(const Track& track,int duration,const std::string& key,bool standalone=false){
        lm_world3d::setPaletteSeed(track.title+"|"+track.artist+"|"+track.id);
        {
            std::lock_guard lock(mu_);
            playerLyricOffset_=0;selectLyricTrackLocked(track);
            const LyricRequest previousPending=lyricRequest_;
            const bool wasPending=lyricPending_;
            lyricRequest_={track,duration,key,++lyricSerial_};
            lyricRequest_.standalone=standalone;
#if defined(LEVI_STANDALONE)
            lyricRequest_.language=romanizationLanguage_;
#endif
            lyricRequest_.preferred=lyricPreferred_;lastLyricTrack_=lyricRequest_;
            // Beta14 in-flight dedupe: identical lookup already pending or
            // executing -> keep its serial so its result still applies to
            // this (re)selection; no second network request is queued.
            const auto sameLyric=[](const LyricRequest& a,const LyricRequest& b){
                return !a.rebuild&&!b.rebuild&&a.track.id==b.track.id&&
                    a.track.title==b.track.title&&a.track.artist==b.track.artist&&
                    a.duration==b.duration&&a.standalone==b.standalone&&
                    a.preferred==b.preferred;};
            // Join the identical pending/executing request: adopt its
            // serial (prefetch serial 0 never joins) so its result applies
            // to this selection, and queue nothing new.
            uint64_t joinSerial=0;bool joinPending=false;
            if(wasPending&&previousPending.serial!=0&&sameLyric(previousPending,lyricRequest_)){
                joinSerial=previousPending.serial;joinPending=true;}
            else if(lyricInFlightActive_&&lyricInFlight_.serial!=0&&sameLyric(lyricInFlight_,lyricRequest_))
                joinSerial=lyricInFlight_.serial;
            const bool lyricDeduped=joinSerial!=0;
            if(lyricDeduped){++dedupedRequests_;lyricSerial_=joinSerial;
                lyricRequest_.serial=joinSerial;lastLyricTrack_=lyricRequest_;}
            if(lyricSmartPrefetch_&&lyricPreferred_==0&&prefetchedLyricId_==track.id&&prefetchedTitle_==track.title&&prefetchedArtist_==track.artist&&prefetchedStandalone_==standalone&&prefetchedRomanized_==(romanizeLyrics_.load()||lyric3dRomanized_.load())&&duration>0&&!prefetchedLyrics_.empty()&&std::chrono::steady_clock::now()-prefetchedLyricAt_<std::chrono::minutes(5)){
                const int tail=prefetchedLyrics_.back().ms;if(tail>duration*.5f&&tail<=duration+1000){lyricsSource_=prefetchedLyrics_;lyricsDisplayBase_=prefetchedDisplay_;applyLyricOffsetLocked();}
            }
            lyricPrefetchPending_=false;lyricPrefetchRequest_={};
            lyricPending_=!lyricDeduped||joinPending;
        }
        lyricCv_.notify_one();
    }
    static bool canResetSettingsPage(int page){
        if(cameraSettingsPage(page))return lyra_camera::compatible();
        static const auto supported=[](){
            std::array<bool,sizeof(settingsPageNames)/sizeof(settingsPageNames[0])> pages{};
            for(const auto& row:quickSettings)
                if(row.page>=0&&row.page<int(pages.size())&&!lm_defaults::ordinaryResetValue(row.key).empty())pages[size_t(row.page)]=true;
            return pages;
        }();
        return page>=0&&page<int(supported.size())&&supported[size_t(page)];
    }
    bool resetOrdinarySettings(std::string_view selection,int page=-1){
        // Native whitelist; never accept reset values from the WebView.
        // 1.9.9: sp{i}* keys reset to signature defaults here (they are
        // internal keys, not ordinary-reset rows); page 17 reset also
        // resets them. Selection cap raised for the 210 special keys.
        std::vector<std::pair<int,int>> specialReset;
        if(page==17)for(int e=0;e<lyra_special::kCount;++e)
            for(int f=0;f<lyra_special::kSettingFields;++f)specialReset.emplace_back(e,f);
        std::vector<const SettingRow*> selected;
        if(page>=0){
            for(const auto& row:quickSettings)
                if(row.page==page&&!lm_defaults::ordinaryResetValue(row.key).empty())selected.push_back(&row);
        }else{
            if(selection.empty()||selection.size()>8192)return false;
            while(!selection.empty()){
                const auto comma=selection.find(',');
                const auto key=selection.substr(0,comma);
                {int spField=0;const int spEnv=parseSpecialKey(key,spField);
                 if(spEnv>=0)specialReset.emplace_back(spEnv,spField);}
                if(!lm_defaults::ordinaryResetValue(key).empty()){
                    const auto it=std::find_if(quickSettings.begin(),quickSettings.end(),[&](const SettingRow& row){return key==row.key;});
                    if(it!=quickSettings.end()&&std::find(selected.begin(),selected.end(),&*it)==selected.end())selected.push_back(&*it);
                }
                if(comma==selection.npos)break;
                selection.remove_prefix(comma+1);
            }
        }
        if((selected.empty()&&specialReset.empty())||selected.size()>(page>=0?160u:64u)||deferSettingWrites_)return false; // page reset covers all page rows (17 has >64)
        bool ok=true;
        deferSettingWrites_=true;
        try{
            for(const auto& [e,f]:specialReset)
                setConfig(specialKeyName(e,f),
                    std::to_string(lyra_special::getField(lyra_special::defaultSettings(e),f)));
            for(const auto* row:selected){
                const auto v=lm_defaults::ordinaryResetValue(row->key);
                const int n=row->toggle?int(v=="true"):std::stoi(std::string(v));
                if(n<row->low||n>row->high){ok=false;continue;}
                if(quickValue(*row)!=n)setConfig(row->key,v);
            }
            // Beta6: resetting radius/hero returns them to untouched
            // (per-quality default), not to an explicit 100. Runs even
            // when the displayed value already equals 100.
            for(const auto* row:selected){
                if(std::string_view(row->key)=="specialDomainRadius")
                    setConfig("specialDomainRadiusUserSet","0");
                if(std::string_view(row->key)=="specialHeroDistance")
                    setConfig("specialHeroDistanceUserSet","0");
            }
        }catch(...){ok=false;}
        deferSettingWrites_=false;
        {std::lock_guard lock(settingsFileMu_);if(settingsWritePending_)writeSettingsLocked();}
        return ok;
    }
    bool resetCameraPage(int page){
        if(!cameraSettingsPage(page)||!lyra_camera::compatible())return false;
        // Camera defaults never arm or manually trigger the experimental camera.
        // Apply runtime values first, then commit the section in one atomic file replacement.
        std::vector<std::pair<std::string,std::string>> updates;
        for(const auto& row:quickSettings){
            if(row.page!=page)continue;
            const std::string_view key=row.key;
            for(const auto& def:lm_defaults::cameraProfile)if(key==def[0]){
                const int n=row.toggle?int(std::string_view(def[1])=="true"):std::stoi(def[1]);
                if(n<row.low||n>row.high)return false;
                if(lyra_camera::get(key)!=n&&!lyra_camera::set(key,n))return false;
                const int actual=lyra_camera::get(key);
                updates.emplace_back(row.key,row.toggle?(actual?"true":"false"):std::to_string(actual));
                break;
            }
        }
        if(updates.empty())return false;
        std::lock_guard lock(settingsFileMu_);
        bool changed=settingsWritePending_;
        for(const auto& [key,value]:updates){
            const auto it=savedSettings_.find(key);
            if(it==savedSettings_.end()||it->second!=value){savedSettings_[key]=value;changed=true;}
        }
        if(changed)writeSettingsLocked();
        return true;
    }
    void setConfig(std::string_view k,std::string_view v){
        if(lyra_glass::find(k))return; // Modern-only; read directly from persisted snapshot.
        std::string_view cosmeticId,cosmeticField;
        if(lyra_cosmetic::splitStorage(k,cosmeticId,cosmeticField)){
            if(lm_world3d::setCosmetic(std::string(cosmeticId)+"."+std::string(cosmeticField),v)){
                persistSetting(k,v);if(lm_world3d::cosmeticActive())lm_world3d::request(true,true);
            }
            return;
        }
        if(k=="performanceDiagnostics"){lyra_perf::set(v=="true"||v=="1");persistSetting(k,lyra_perf::enabled.load()?"true":"false");return;}
        if(k=="performanceReport"){if(!restoringSettings_&&(v=="true"||v=="1")){try{std::ofstream report(self_.getConfigDir()/"PerformanceReport.txt",std::ios::trunc);report<<"Aurelis Lyra " LEVI_BUILD_VERSION "\n"<<lyra_perf::summary()<<"\n"<<lm_world3d::motionDiagnostics()<<"\n"<<lm_world3d::ambientDiagnostics()<<"\nPressure: "<<lm_world3d::effectivePressure()<<"\n";std::lock_guard lock(mu_);info_=report.good()?"PerformanceReport.txt saved in mod config":"Performance report write failed";}catch(...){}}return;}
        if(k=="native26703Stage")return; // ignore callbacks from obsolete launcher caches
        if(k=="lyricPlacementStyle"){
            const int n=lm_lyrics_scale::placement(lm_lyrics_scale::parse(std::string(v),1));
            setConfig("lyricLayoutMode",std::to_string(n));return;
        }
        if(k=="lyricScaleMode"){const int n=lm_lyrics_scale::parse(std::string(v),0);const int value=std::clamp(n,0,1);lm_world3d::lyricScaleMode=value;persistSetting(k,std::to_string(value));return;}
        if(k=="lyricScaleAll"){const int n=lm_lyrics_scale::parse(std::string(v),135);const int value=lm_lyrics_scale::bounded(n);lm_world3d::lyricScaleAll=value;persistSetting(k,std::to_string(value));return;}
        if(k=="lyricScaleFirst"){const int n=lm_lyrics_scale::parse(std::string(v),135);const int value=lm_lyrics_scale::bounded(n);lm_world3d::lyricScaleFirst=value;persistSetting(k,std::to_string(value));return;}
        if(k=="lyricScaleBack"){const int n=lm_lyrics_scale::parse(std::string(v),150);const int value=lm_lyrics_scale::bounded(n);lm_world3d::lyricScaleBack=value;persistSetting(k,std::to_string(value));return;}
        if(k=="lyricScaleFront"){const int n=lm_lyrics_scale::parse(std::string(v),150);const int value=lm_lyrics_scale::bounded(n);lm_world3d::lyricScaleFront=value;persistSetting(k,std::to_string(value));return;}
        if(k=="lyricDistanceMode"||k=="lyricDistanceAll"||k=="lyricDistanceFirst"||k=="lyricDistanceBack"||k=="lyricDistanceFront"){
            const int fallback=k=="lyricDistanceMode"?0:28;
            const int n=lm_lyrics_distance::parse(std::string(v),fallback);
            const int value=k=="lyricDistanceMode"?std::clamp(n,0,1):lm_lyrics_distance::bounded(n);
            if(k=="lyricDistanceMode")lm_world3d::lyricDistanceMode=value;
            else if(k=="lyricDistanceAll")lm_world3d::lyricDistanceAll=value;
            else if(k=="lyricDistanceFirst")lm_world3d::lyricDistanceFirst=value;
            else if(k=="lyricDistanceBack")lm_world3d::lyricDistanceBack=value;
            else lm_world3d::lyricDistanceFront=value;
            persistSetting(k,std::to_string(value));
            if(!restoringSettings_){ // legacy mirrors stay truthful
                lm_world3d::lyricDistanceTenths=lm_world3d::distanceTenthsFor(0);
                lm_world3d::otherDistanceTenths=lm_world3d::distanceTenthsFor(1);
                persistSetting("lyricDistance",std::to_string(lm_world3d::lyricDistanceTenths.load()));
                persistSetting("otherDistance",std::to_string(lm_world3d::otherDistanceTenths.load()));
            }
            return;
        }
        const int qualityIndex=lyra_quality::index(k);
        if(k=="globalVisualQuality"||qualityIndex>=0){
            if(restoringSettings_){
                if(k=="globalVisualQuality"){globalVisualQuality_=lyra_quality::digit(v,4,3);return;}
            }else{
                const int value=lyra_quality::digit(v,qualityIndex<0?4:lyra_quality::limits[size_t(qualityIndex)],-1);
                if(value<0)return;
                {std::lock_guard lock(settingsFileMu_);
                    if(qualityIndex<0)lyra_quality::select(savedSettings_,value);else lyra_quality::edit(savedSettings_,qualityIndex,value);
                    const auto values=lyra_quality::read(savedSettings_);
                    uiQualityMode_=values[0];lm_world3d::lyricQualityProfile=values[1];lm_world3d::lyricFxQuality=values[2];
                    globalVisualQuality_=lyra_quality::mode(savedSettings_);writeSettingsLocked();
                }
                paint();return;
            }
        }
        if(k=="ambientComposition"){
            if(restoringSettings_)return;
            int id=-1;try{size_t used=0;id=std::stoi(std::string(v),&used);if(used!=v.size())id=-1;}catch(...){} if(id<0||id>14)return;
            {std::lock_guard lock(settingsFileMu_);
                const auto current=lm_world3d::ambientComposition();const int previous=lyra_sky::compositionId(current);
                if(id==previous)return;
                lyra_sky::Composition next{};
                if(id==0){const auto it=savedSettings_.find("ambient_custom_composition");if(it==savedSettings_.end()||!lyra_sky::decodeComposition(it->second,next))return;}
                else {if(!previous||!savedSettings_.contains("ambient_custom_composition"))savedSettings_["ambient_custom_composition"]=lyra_sky::encodeComposition(current);next=lyra_sky::compositions[size_t(id-1)];}
                lm_world3d::applyAmbientComposition(next);
                for(size_t i=0;i<next.size();++i)savedSettings_[std::string(lyra_sky::compositionKeys[i])]=std::to_string(next[i]);
                writeSettingsLocked();
                if(autoThemeAppliedEnv_.load()>0)autoThemeBaselineDirty_=true;
            }
            paint();return;
        }
        if(k=="hudPresetSave"||k=="hudPresetApply"||k=="hudPresetDelete"){
            if(restoringSettings_||(v!="true"&&v!="1"))return;
            const std::string slot="hud_custom_"+std::to_string(hudPresetSlot_.load());
            auto eligible=[](const SettingRow& r){std::string_view key=r.key;return (r.page==15||key=="hudSize"||key=="hudX"||key=="hudY"||key=="hudTheme"||key.starts_with("hudShow")||key=="hudPanelOpacity")&&!key.starts_with("hudPreset")&&key!="hudCapsuleMusic";};
            if(k=="hudPresetDelete"){persistSetting(slot,"");return;}
            if(k=="hudPresetSave"){std::string values="1";for(const auto& row:quickSettings)if(eligible(row))values+=","+std::to_string(quickValue(row));persistSetting(slot,values);return;}
            const std::string values=remembered(slot.c_str(),"");if(!values.starts_with("1,"))return;
            std::vector<std::pair<std::string,int>> parsed;size_t at=2;
            try{for(const auto& row:quickSettings)if(eligible(row)){if(at>=values.size()&&std::string_view(row.key).starts_with("hudCapsule"))continue;const auto end=values.find(',',at);const auto token=values.substr(at,end==std::string::npos?end:end-at);size_t consumed=0;int x=std::stoi(token,&consumed);if(std::string_view(row.key)=="hudKaraokeStyle"&&x==4)x=3; if(consumed!=token.size()||x<row.low||x>row.high)return;parsed.emplace_back(row.key,x);at=end==std::string::npos?values.size():end+1;}if(at!=values.size())return;}catch(...){return;}
            for(const auto& [key,x]:parsed)setConfig(key,std::to_string(x));return;
        }
        // Both historical Capsule IDs (3 and 4) now select the original highlight capsule.
        if(k=="hudKaraokeStyle"){try{const int style=lm_defaults::capsuleStyle(std::stoi(std::string(v)));hudKaraokeStyle_=style;persistSetting(k,std::to_string(style));}catch(...){}return;}
        if(k=="hudPresetSlot"){try{int x=std::clamp(std::stoi(std::string(v)),1,3);hudPresetSlot_=x;persistSetting(k,std::to_string(x));}catch(...){}return;}
        // LeviLauncher HUD Editor reports dragged coordinates as decimal
        // surface pixels, while the regular sliders store 0..100 percent.
        if((k=="hudX"||k=="hudY")&&v.find('.')!=std::string_view::npos){
            try{
                const auto surface=pl::modmenu::getHudSurfaceSize();
                UI current=measure(hudSize_,hudX_,hudY_,panelTop_,compactUi_);
                const float available=k=="hudX"?surface.width-current.mini.w:
                    surface.height-current.mini.h;
                const int percent=available>1.f?std::clamp(int(std::lround(
                    std::stof(std::string(v))*100.f/available)),0,100):0;
                persistSetting(k,std::to_string(percent));
                if(k=="hudX")hudX_=percent;else hudY_=percent;
                paint();return;
            }catch(...){return;}
        }
        if(k=="menuRenderer"){
            if(v!="0"&&v!="1")return;
            const bool modern=v=="1";
            persistSetting(k,v);
            if(modernMenu_.exchange(modern)!=modern){
                {std::lock_guard lock(mu_);open_=false;settingsOpen_=false;typing_=false;webSearchWanted_=false;
                    panelToggled_=std::chrono::steady_clock::now()-std::chrono::seconds(1);}
                pl::input::hideKeyboard();
                if(enabled_)paint();
            }
            return;
        }
        if(k=="lyricSource"){
            try{int source=std::clamp(std::stoi(std::string(v)),0,9);std::lock_guard lock(mu_);
                if(lyricTrackKey_.empty()||lastLyricTrack_.track.title.empty())return;
                lyricPreferred_=source;auto path=offsetPathLocked();path+=".source";std::filesystem::create_directories(path.parent_path());std::ofstream out(path,std::ios::trunc);out<<source;
                lyricRequest_=lastLyricTrack_;lyricRequest_.preferred=source;lyricRequest_.serial=++lyricSerial_;lyricPending_=true;lyricCv_.notify_one();
            }catch(...){}return;
        }
        if(k=="audioQuality"){try{int q=std::clamp(std::stoi(std::string(v)),0,3);audioQuality_=q;persistSetting(k,std::to_string(q));}catch(...){}return;}
        if(k=="eqPreset"){try{int p=std::clamp(std::stoi(std::string(v)),0,4);eqPreset_=p;persistSetting(k,std::to_string(p));
            if(!restoringSettings_){static constexpr int presets[5][10]={{0,0,0,0,0,0,0,0,0,0},{5,4,3,1,0,-1,-1,0,1,1},{-2,-1,0,2,4,4,3,1,0,-1},{3,2,0,-2,-1,1,3,4,3,2},{4,3,1,0,-1,0,1,2,3,3}};
                for(int i=0;i<10;++i){eqBands_[i]=presets[p][i];persistSetting("eqBand"+std::to_string(i),std::to_string(presets[p][i]));}}
            }catch(...){}return;}
        if(k.starts_with("eqBand")){try{int i=std::stoi(std::string(k.substr(6))),db=std::clamp(std::stoi(std::string(v)),-12,12);if(i>=0&&i<10){eqBands_[i]=db;persistSetting(k,std::to_string(db));}}catch(...){}return;}
        if(k=="lyricsOffset"){
            try{int offset=std::clamp(std::stoi(std::string(v)),-3000,3000);
                std::lock_guard lock(mu_);if(lyricTrackKey_.empty())return;songLyricOffset_=offset;
                auto path=offsetPathLocked();std::filesystem::create_directories(path.parent_path());
                std::ofstream f(path,std::ios::trunc);f<<offset;applyLyricOffsetLocked();
            }catch(...){}return;
        }
        if(k=="lyricPresetName"){
            if(!restoringSettings_&&v.size()<=48&&v.find_first_of("\r\n=")==v.npos)persistSetting("custom3d_name"+std::to_string(lyricPresetSlot_.load()),v);
            return;
        }
        if(k=="lyricPresetSlot"){
            try{lyricPresetSlot_=std::clamp(std::stoi(std::string(v)),1,3);persistSetting(k,std::to_string(lyricPresetSlot_.load()));}catch(...){}return;
        }
        if(k=="lyricPresetSave"||k=="lyricPresetApply"||k=="lyricPresetDelete"){
            if(restoringSettings_||(v!="true"&&v!="1"))return;
            const auto slot=std::string("custom3d_")+std::to_string(lyricPresetSlot_.load());
            // A fixed ordered whitelist: no engine, token, HUD or playback settings.
            auto eligible=[](const SettingRow& row){const std::string_view key=row.key;
                return (row.page==1||row.page==2||row.page==8||row.page==9||row.page==10||row.page==12||row.page==13||row.page==14||row.page==16)
                    &&key!="lyricPlacementStyle"&&!key.starts_with("lyricScale")&&!key.starts_with("lyricDistance")&&key!="lyricFlightVerticalDamping"&&key!="lyricFlightTurnDamping"&&key!="lyricFlightDepthDamping"&&key!="lyricElytraBoost"&&key!="worldLyrics3D"&&key!="lyric3dRomanized"&&key!="lyricPreview"&&key!="lyricsPreset"&&!key.starts_with("lyricV2")&&!key.starts_with("lyricV3")&&!key.starts_with("lyricV4")&&!key.starts_with("lyricV5");};
            if(k=="lyricPresetDelete"){persistSetting(slot,"");persistSetting(slot+"_v2","");persistSetting(slot+"_scale","");persistSetting(slot+"_distance","");paint();return;}
            if(k=="lyricPresetSave"){
                std::string values="2";for(const auto& row:quickSettings)if(eligible(row))values+=","+std::to_string(quickValue(row));
                persistSetting(slot,values);
                std::string scalePreset="1";for(const auto* key:lm_lyrics_scale::keys)for(const auto& row:quickSettings)if(std::string_view(row.key)==key)scalePreset+=","+std::to_string(quickValue(row));
                persistSetting(slot+"_scale",scalePreset);
                std::string distancePreset="1";for(const auto* key:lm_lyrics_distance::keys)for(const auto& row:quickSettings)if(std::string_view(row.key)==key)distancePreset+=","+std::to_string(quickValue(row));
                persistSetting(slot+"_distance",distancePreset);
                std::string extended="1";for(const auto& row:quickSettings)if(std::string_view(row.key).starts_with("lyricV2")&&std::string_view(row.key)!="lyricV2Preset")extended+=","+std::to_string(quickValue(row));
                persistSetting(slot+"_v2",extended);paint();return;
            }
            std::string values=remembered(slot.c_str(),"");const bool oldPreset=values.starts_with("1,");if(!oldPreset&&!values.starts_with("2,"))return;
            std::vector<std::pair<std::string,int>> parsed;
            size_t pos=2;
            for(const auto& row:quickSettings)if(eligible(row)){
                if(oldPreset&&(std::string_view(row.key)=="lyricTypography"||std::string_view(row.key)=="lyricOutlineStrength"))continue;
                size_t end=values.find(',',pos);
                try{const auto token=values.substr(pos,end==std::string::npos?end:end-pos);size_t used=0;int n=std::stoi(token,&used);
                    if(used!=token.size()||n<row.low||n>row.high)return;parsed.emplace_back(row.key,n);
                }catch(...){return;}
                pos=end==std::string::npos?values.size():end+1;
            }
            if(pos!=values.size())return;
            const auto extended=remembered((slot+"_v2").c_str(),"");
            if(extended.starts_with("1,")){
                size_t extPos=2;std::vector<std::pair<std::string,int>> extra;bool valid=true;
                for(const auto& row:quickSettings)if(std::string_view(row.key).starts_with("lyricV2")&&std::string_view(row.key)!="lyricV2Preset"){
                    const auto end=extended.find(',',extPos);
                    try{auto token=extended.substr(extPos,end==std::string::npos?end:end-extPos);size_t used=0;int n=std::stoi(token,&used);
                        if(used!=token.size()||n<row.low||n>row.high){valid=false;break;}extra.emplace_back(row.key,n);}
                    catch(...){valid=false;break;}
                    extPos=end==std::string::npos?extended.size():end+1;
                }
                if(valid&&extPos==extended.size())parsed.insert(parsed.end(),extra.begin(),extra.end());
            }
            for(const auto& [key,n]:parsed)setConfig(key,std::to_string(n));
            const auto scalePreset=remembered((slot+"_scale").c_str(),"");
            std::array<int,5> sizes{};bool valid=scalePreset.starts_with("1,");size_t at=2;
            if(valid)for(size_t i=0;i<sizes.size();++i){const auto end=scalePreset.find(',',at);sizes[i]=lm_lyrics_scale::parse(scalePreset.substr(at,end==std::string::npos?end:end-at),-1);if(sizes[i]<(i?25:0)||sizes[i]>(i?lm_lyrics_scale::maximum:1)){valid=false;break;}at=end==std::string::npos?scalePreset.size():end+1;}
            if(!valid||at!=scalePreset.size()){const int first=lm_lyrics_scale::legacy(lm_world3d::lyricGlobalScale.load(),lm_world3d::lyricFontPercent.load());const int third=lm_lyrics_scale::legacy(lm_world3d::lyricGlobalScale.load(),lm_world3d::otherFontPercent.load());sizes={first==third?0:1,first,first,third,third};}
            for(size_t i=0;i<sizes.size();++i)setConfig(lm_lyrics_scale::keys[i],std::to_string(sizes[i]));
            const auto distancePreset=remembered((slot+"_distance").c_str(),"");
            std::array<int,5> dists{};bool distValid=distancePreset.starts_with("1,");size_t dat=2;
            if(distValid)for(size_t i=0;i<dists.size();++i){const auto end=distancePreset.find(',',dat);dists[i]=lm_lyrics_distance::parse(distancePreset.substr(dat,end==std::string::npos?end:end-dat),-1);if(dists[i]<(i?12:0)||dists[i]>(i?lm_lyrics_distance::maximum:1)){distValid=false;break;}dat=end==std::string::npos?distancePreset.size():end+1;}
            if(!distValid||dat!=distancePreset.size()){const int first=lm_world3d::lyricDistanceTenths.load(),third=lm_world3d::otherDistanceTenths.load();dists={first==third?0:1,first,first,third,third};}
            for(size_t i=0;i<dists.size();++i)setConfig(lm_lyrics_distance::keys[i],std::to_string(dists[i]));
            paint();return;
        }
        if(k=="lyricPreview"){
            lm_world3d::lyricPreviewUntil=(v=="true"||v=="1")?lm_world3d::nowMs()+8000:0;
            return;
        }
        if(k=="lyricV2Preset"){
            int preset=0;try{preset=std::clamp(std::stoi(std::string(v)),0,6);}catch(...){return;}
            lm_world3d::lyricV2Preset=preset;persistSetting(k,std::to_string(preset));
            if(restoringSettings_||!preset)return;
            // Keep existing style and preset IDs untouched. Only new fields change.
            static constexpr int values[6][10]={{1,4,2,75,45,55,1,1,0,45},{0,1,1,40,55,60,0,0,1,20},{1,4,3,85,70,85,1,1,1,60},{5,1,1,55,40,50,0,0,1,15},{0,0,0,30,0,30,0,0,0,0},{2,2,1,70,60,50,0,0,1,35}};
            static constexpr const char* keys[10]={"lyricV2Entrance","lyricV2Idle","lyricV2Exit","lyricV2EntranceStrength","lyricV2IdleStrength","lyricV2ExitStrength","lyricV2Echo","lyricV2Glitch","lyricV2Glow","lyricV2Pulse"};
            setConfig("lyricV2Motion","true");
            for(int i=0;i<10;++i)setConfig(keys[i],std::to_string(values[preset-1][i]));
            setConfig("lyricV2Chars",preset==4?"2":"3");setConfig("lyricV2WordSize",preset==5?"0":"45");
            setConfig("lyricV2Rotation",preset==5?"0":"30");setConfig("lyricV2Shake",preset==1||preset==3?"30":"0");
            setConfig("lyricV2Next",preset==2||preset==5?"true":"false");
            // Apply complete, reproducible looks instead of inheriting the previous preset.
            static constexpr int looks[6][12]={
                {6,3,75,1,2,3,1,1,0,350,1100,420}, // Kinetic Edit
                {3,4,45,1,1,3,0,0,1,650,2800,900}, // Dreamscape
                {2,3,90,2,2,6,1,1,1,280,1000,620}, // Neon Impact
                {1,2,40,1,1,7,1,0,0,450,2300,800}, // Japanese Aesthetic
                {7,1,0,3,0,0,0,0,0,500,2200,500}, // Minimal Cinema
                {3,2,55,0,3,4,1,0,1,480,1400,650}  // Rhythm Flow
            };
            static constexpr const char* lookKeys[12]={"lyricLayoutMode","lyricFxColorMode","lyricFxIntensity","lyricTypography","lyricFxColorA","lyricFxColorB","lyricV2Persistent","lyricV2Phrase","lyricFxTrail","lyricV2EntranceMs","lyricV2IdleMs","lyricV2ExitMs"};
            for(int i=0;i<12;++i)setConfig(lookKeys[i],std::to_string(looks[preset-1][i]));
            setConfig("lyricFxGlow",preset==2||preset==3||preset==4?"true":"false");
            setConfig("lyricFxSplit",preset==3?"true":"false");
            setConfig("lyricFxParticles",preset==3?"true":"false");
            setConfig("lyricV2Words",preset==1||preset==6?"2":"1");
            setConfig("lyricV2Lifetime",preset==2?"900":"0");
            setConfig("lyricV2HoldMs","0");setConfig("lyricV2Director","false");
            setConfig("lyricV2PreviousOpacity","100");
            lm_world3d::lyricV2Preset=preset;persistSetting(k,std::to_string(preset));
            return;
        }
        if(k=="lyricIntensityPreset"){
            int preset=5;try{preset=std::clamp(std::stoi(std::string(v)),0,5);}catch(...){return;}
            lm_world3d::lyricIntensityPreset=preset;persistSetting(k,std::to_string(preset));
            if(restoringSettings_||preset==5)return;
            struct Intensity {int style,speed,motion,fx,color;bool glow,split,particles,trail;};
            static constexpr Intensity presets[5]={
                {3,80,25,25,2,true,false,false,false},
                {0,100,60,50,2,false,false,false,false},
                {1,140,100,85,3,false,true,true,false},
                {5,75,40,60,4,true,false,false,true},
                {4,100,10,0,1,false,false,false,false}
            };
            const auto& x=presets[preset];
            setConfig("lyricAnimationStyle",std::to_string(x.style));
            setConfig("lyricAnimationSpeed",std::to_string(x.speed));
            setConfig("lyricMotionStrength",std::to_string(x.motion));
            setConfig("lyricFxIntensity",std::to_string(x.fx));
            setConfig("lyricFxColorMode",std::to_string(x.color));
            setConfig("lyricFxGlow",x.glow?"true":"false");
            setConfig("lyricFxSplit",x.split?"true":"false");
            setConfig("lyricFxParticles",x.particles?"true":"false");
            setConfig("lyricFxTrail",x.trail?"true":"false");
            lm_world3d::lyricIntensityPreset=preset;persistSetting(k,std::to_string(preset));
            return;
        }
        if(k=="lyricsPreset"){
            int preset=5;try{preset=std::clamp(std::stoi(std::string(v)),0,5);}catch(...){return;}
            lyricsPreset_=preset;persistSetting(k,std::to_string(preset));
            if(restoringSettings_||preset==5)return;
            static constexpr int values[5][8]={{22,2,115,0,18,4,140,2},{28,8,125,1,28,8,145,2},{26,4,115,1,36,4,135,1},{20,0,85,0,20,0,95,0},{32,10,135,2,42,12,160,2}};
            static constexpr const char* keys[8]={"lyricDistance","lyricVerticalRange","lyricFontSize","firstPlacement","otherDistance","otherVerticalRange","otherFontSize","otherPlacement"};
            for(int i=0;i<8;++i)setConfig(keys[i],std::to_string(values[preset][i]));
            setConfig("lyricTrailFollow",preset==3?"false":"true");lyricsPreset_=preset;persistSetting(k,std::to_string(preset));return;
        }
        if(k=="cinematicAfk"||k=="cinematicDelay")return; // ignore obsolete saved settings
        if(k=="chruServer"||k=="aurelisFallback")return; // Beta15: hosted API removed, never re-persist
        if(k.starts_with("cine")){
            const SettingRow* spec=nullptr;for(const auto& row:quickSettings)if(k==row.key){spec=&row;break;}if(!spec)return;
            int n=0;try{n=spec->toggle?int(v=="true"||v=="1"):std::clamp(std::stoi(std::string(v)),spec->low,spec->high);}catch(...){return;}
            if(k=="cineEnabled"&&n&&!restoringSettings_&&!lyra_camera::available())return;
            lyra_camera::set(k,n);if(!restoringSettings_&&n&&(k=="cineManual"||k=="cineEnabled"))lyra_camera::requestManual();persistSetting(k,spec->toggle?(lyra_camera::get(k)?"true":"false"):std::to_string(lyra_camera::get(k)));return;
        }
        if(!restoringSettings_&&(k=="lyricAnimationStyle"||k=="lyricAnimationSpeed"||k=="lyricMotionStrength"||
            k=="lyricFxIntensity"||k=="lyricFxColorMode"||k=="lyricFxGlow"||k=="lyricFxSplit"||k=="lyricFxParticles"||k=="lyricFxTrail")){
            lm_world3d::lyricIntensityPreset=5;persistSetting("lyricIntensityPreset","5");
        }
        persistSetting(k,v);
        if(k=="romanizeLyrics"){
            romanizeLyrics_=v=="true"||v=="1";
            {std::lock_guard lock(mu_);++lyricPaintRevision_;webLyricsJson_.reset();webLyricsRevision_=0;}
            lyricsRebuild_=true;
            cv_.notify_all();
        } else if(k=="lyric3dRomanized") {
            lyric3dRomanized_=v=="true"||v=="1";
            lyricsRebuild_=true;
            cv_.notify_all();
        } else if(k=="keybindToast") {
            keybindToast_=v=="true"||v=="1";
        } else if(k=="keybindTestMode") {
            keybindTestMode_=v=="true"||v=="1";
        } else if(k=="discordPresence") {
            discordPresence_=v=="true"||v=="1";cv_.notify_all();
        } else if(k=="discordCover") {
            discordCover_=v=="true"||v=="1";cv_.notify_all();
        } else if(k=="discordProgress") {
            discordProgress_=v=="true"||v=="1";cv_.notify_all();
        } else if(k=="discordActivityType") {
            try{discordActivityType_=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
            cv_.notify_all();
        } else if(k=="worldLyrics3D") {
            worldLyrics3D_=v=="true"||v=="1";
            lm_world3d::request(worldLyrics3D_||immersiveSound_,true);
        } else if(k=="normalization") {
            normalization_=v=="true"||v=="1";
        } else if(k=="ambientReactive") {
            ambientReactive_=v=="true"||v=="1";if(!ambientReactive_)ambientLevel_=0.f;
        } else if(k=="engineWarmup") {
            engineWarmup_=v=="true"||v=="1";
        } else if(k=="asyncPreparation") {
            asyncPreparation_=v=="true"||v=="1";
        } else if(k=="smartPrefetch") {
            smartPrefetch_=v=="true"||v=="1";
        } else if(k=="embeddedMedia3") {
            embeddedMedia3_=v=="true"||v=="1";
        } else if(k=="embeddedEngine") {
            (void)v; embeddedEnabled_=true;
        } else if(k=="engineProfile") {
            try{engineProfile_=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="discoveryMode") {
            try{discoveryMode_=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
            catalogMore_=false;
        } else if(k=="uiQualityMode") {
            try{uiQualityMode_=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="performanceMode") {
            adaptivePerformance_=v=="true"||v=="1";
            lm_world3d::globalAdaptivePerformance=adaptivePerformance_.load();
        } else if(k=="crossfade") {
            crossfade_=v=="true"||v=="1";cv_.notify_all();
        } else if(k=="crossfadeSeconds") {
            try{crossfadeSeconds_=std::clamp(std::stoi(std::string(v)),1,10);}catch(...){}cv_.notify_all();
        } else if(k=="immersiveSound") {
#if defined(LEVI_STANDALONE) && !defined(LEVI_UNIFIED)
            immersiveSound_=false;
            lm_immersive::request(false);
#else
            immersiveSound_=v=="true"||v=="1";
            lm_immersive::request(immersiveSound_||lm_world3d::lyricEnvironment.load());
            lm_world3d::request(worldLyrics3D_||immersiveSound_,true);
#endif
        } else if(k=="immersiveMode") {
            try{immersiveMode_=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){immersiveMode_=0;}
        } else if(k=="compactUi") {
            compactUi_=v=="true"||v=="1";
        } else if(k=="worldTextScript") {
            try{worldTextScript_=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
        } else if(k=="worldFont") {
            try{worldFont_=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
        } else if(k=="lyricAnimationStyle") {
            try{lm_world3d::lyricAnimationStyle=std::clamp(std::stoi(std::string(v)),0,lm_lyrics_animation::maxStyle);}catch(...){}
        } else if(k=="lyricAnimationSpeed") {
            try{lm_world3d::lyricAnimationSpeed=std::clamp(std::stoi(std::string(v)),50,200);}catch(...){}
        } else if(k=="lyricMotionStrength") {
            try{lm_world3d::lyricMotionStrength=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricIdleMotion") {
            lm_world3d::lyricIdleMotion=v=="true"||v=="1";
        } else if(k=="lyricExitAnimation") {
            lm_world3d::lyricExitAnimation=v=="true"||v=="1";
        } else if(k=="lyricSmoothTransition") {
            lm_world3d::lyricSmoothTransition=v=="true"||v=="1";
        } else if(k=="lyricIntro") {
            lm_world3d::lyricIntro=v=="true"||v=="1";
        } else if(k=="lyricIntroArtist") {
            lm_world3d::lyricIntroArtist=v=="true"||v=="1";
        } else if(k=="lyricIntroStyle") {
            try{lm_world3d::lyricIntroStyle=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="lyricIntroSeconds") {
            try{lm_world3d::lyricIntroSeconds=std::clamp(std::stoi(std::string(v)),1,5);}catch(...){}
        } else if(k=="lyricIntroPlacement") {
            try{lm_world3d::lyricIntroPlacement=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
        } else if(k=="lyricInstrumentStyle") {
            try{lm_world3d::lyricInstrumentStyle=std::clamp(std::stoi(std::string(v)),0,8);}catch(...){}
        } else if(k=="lyricEnding") {
            lm_world3d::lyricEnding=v=="true"||v=="1";
        } else if(k=="lyricEndingStyle") {
            try{lm_world3d::lyricEndingStyle=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="lyricTransitionMs") {
            try{lm_world3d::lyricTransitionMs=std::clamp(std::stoi(std::string(v)),250,1200);}catch(...){}
        } else if(k=="lyricTypography") {
            try{lm_world3d::lyricTypography=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="lyricOutlineStrength") {
            try{lm_world3d::lyricOutlineStrength=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV2Words") {
            try{lm_world3d::lyricV2Words=std::clamp(std::stoi(std::string(v)),1,4);}catch(...){}
        } else if(k=="lyricV2Chars") {
            try{lm_world3d::lyricV2Chars=std::clamp(std::stoi(std::string(v)),1,6);}catch(...){}
        } else if(k=="lyricV2Phrase") {
            lm_world3d::lyricV2Phrase=v=="true"||v=="1";
        } else if(k=="lyricV2Next") {
            lm_world3d::lyricV2Next=v=="true"||v=="1";
        } else if(k=="lyricV2PreviewOpacity") {
            try{lm_world3d::lyricV2PreviewOpacity=std::clamp(std::stoi(std::string(v)),10,60);}catch(...){}
        } else if(k=="lyricV2PreviewDistance") {
            try{lm_world3d::lyricV2PreviewDistance=std::clamp(std::stoi(std::string(v)),12,40);}catch(...){}
        } else if(k=="lyricV2PreviousOpacity") {
            try{lm_world3d::lyricV2PreviousOpacity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV2Lifetime") {
            try{lm_world3d::lyricV2Lifetime=std::clamp(std::stoi(std::string(v)),0,1800);}catch(...){}
        } else if(k=="lyricV2Persistent") {
            lm_world3d::lyricV2Persistent=v=="true"||v=="1";
        } else if(k=="lyricV5Cone") {
            lm_world3d::lyricV5Cone=v=="true"||v=="1";
        } else if(k=="lyricV5Vertical") {
            lm_world3d::lyricV5Vertical=v=="true"||v=="1";
        } else if(k=="lyricV5Glide") {
            try{lm_world3d::lyricV5Glide=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="lyricV5Dynamic") {
            lm_world3d::lyricV5Dynamic=v=="true"||v=="1";
        } else if(k=="lyricV5Time") {
            try{lm_world3d::lyricV5Time=std::clamp(std::stoi(std::string(v)),3,12);}catch(...){}
        } else if(k=="lyricV5Max") {
            try{lm_world3d::lyricV5Max=std::clamp(std::stoi(std::string(v)),12,64);}catch(...){}
        } else if(k=="lyricV5Angle") {
            try{lm_world3d::lyricV5Angle=std::clamp(std::stoi(std::string(v)),10,36);}catch(...){}
        } else if(k=="lyricV5Depth") {
            try{lm_world3d::lyricV5Depth=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV5VerticalSpread") {
            try{lm_world3d::lyricV5VerticalSpread=std::clamp(std::stoi(std::string(v)),60,130);}catch(...){}
        } else if(k=="lyricV5Spacing") {
            try{lm_world3d::lyricV5Spacing=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV5Cinematic") {
            try{lm_world3d::lyricV5Cinematic=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV5Height") {
            try{lm_world3d::lyricV5Height=std::clamp(std::stoi(std::string(v)),-15,15);}catch(...){}
        } else if(k=="lyricV5Guardian") {
            lm_world3d::lyricV5Guardian=v=="true"||v=="1";
        } else if(k=="lyricV5Scale") {
            lm_world3d::lyricV5Scale=v=="true"||v=="1";
        } else if(k=="lyricV5Debug") {
            lm_world3d::lyricV5Debug=v=="true"||v=="1";
        } else if(k=="lyricV4Style") {
            try{lm_world3d::lyricV4Style=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="lyricV4Forward") {
            lm_world3d::lyricV4Forward=v=="true"||v=="1";
        } else if(k=="lyricV4TravelTime") {
            try{lm_world3d::lyricV4TravelTime=std::clamp(std::stoi(std::string(v)),1,8);}catch(...){}
        } else if(k=="lyricV4Distance") {
            try{lm_world3d::lyricV4Distance=std::clamp(std::stoi(std::string(v)),6,24);}catch(...){}
        } else if(k=="lyricV4Near") {
            try{lm_world3d::lyricV4Near=std::clamp(std::stoi(std::string(v)),15,50);}catch(...){}
        } else if(k=="lyricV4Spread") {
            try{lm_world3d::lyricV4Spread=std::clamp(std::stoi(std::string(v)),100,300);}catch(...){}
        } else if(k=="lyricV4Stability") {
            try{lm_world3d::lyricV4Stability=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV3Enabled") {
            lm_world3d::lyricV3Enabled=v=="true"||v=="1";
        } else if(k=="lyricV3Mode") {
            try{lm_world3d::lyricV3Mode=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="lyricV3Sensitivity") {
            try{lm_world3d::lyricV3Sensitivity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV3Lag") {
            try{lm_world3d::lyricV3Lag=std::clamp(std::stoi(std::string(v)),1,10);}catch(...){}
        } else if(k=="lyricV3Prediction") {
            lm_world3d::lyricV3Prediction=v=="true"||v=="1";
        } else if(k=="lyricV3Lead") {
            try{lm_world3d::lyricV3Lead=std::clamp(std::stoi(std::string(v)),0,75);}catch(...){}
        } else if(k=="lyricV3Readability") {
            lm_world3d::lyricV3Readability=v=="true"||v=="1";
        } else if(k=="lyricV3Budget") {
            lm_world3d::lyricV3Budget=v=="true"||v=="1";
        } else if(k=="lyricV3Compact") {
            try{lm_world3d::lyricV3Compact=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV2Radius") {
            try{lm_world3d::lyricV2Radius=std::clamp(std::stoi(std::string(v)),8,40);}catch(...){}
        } else if(k=="lyricV2Motion") {
            lm_world3d::lyricV2Motion=v=="true"||v=="1";
        } else if(k=="lyricV2Entrance") {
            try{lm_world3d::lyricV2Entrance=std::clamp(std::stoi(std::string(v)),0,5);}catch(...){}
        } else if(k=="lyricV2Idle") {
            try{lm_world3d::lyricV2Idle=std::clamp(std::stoi(std::string(v)),0,4);}catch(...){}
        } else if(k=="lyricV2Exit") {
            try{lm_world3d::lyricV2Exit=std::clamp(std::stoi(std::string(v)),0,4);}catch(...){}
        } else if(k=="lyricV2EntranceMs") {
            try{lm_world3d::lyricV2EntranceMs=std::clamp(std::stoi(std::string(v)),100,1600);}catch(...){}
        } else if(k=="lyricV2IdleMs") {
            try{lm_world3d::lyricV2IdleMs=std::clamp(std::stoi(std::string(v)),250,5000);}catch(...){}
        } else if(k=="lyricV2ExitMs") {
            try{lm_world3d::lyricV2ExitMs=std::clamp(std::stoi(std::string(v)),150,1800);}catch(...){}
        } else if(k=="lyricV2EntranceStrength") {
            try{lm_world3d::lyricV2EntranceStrength=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV2IdleStrength") {
            try{lm_world3d::lyricV2IdleStrength=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV2ExitStrength") {
            try{lm_world3d::lyricV2ExitStrength=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV2HoldMs") {
            try{lm_world3d::lyricV2HoldMs=std::clamp(std::stoi(std::string(v)),0,1200);}catch(...){}
        } else if(k=="lyricV2WordSize") {
            try{lm_world3d::lyricV2WordSize=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV2Rotation") {
            try{lm_world3d::lyricV2Rotation=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV2Shake") {
            try{lm_world3d::lyricV2Shake=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV2Pulse") {
            try{lm_world3d::lyricV2Pulse=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricV2Echo") {
            lm_world3d::lyricV2Echo=v=="true"||v=="1";
        } else if(k=="lyricV2Glitch") {
            lm_world3d::lyricV2Glitch=v=="true"||v=="1";
        } else if(k=="lyricV2Glow") {
            lm_world3d::lyricV2Glow=v=="true"||v=="1";
        } else if(k=="lyricV2Director") {
            lm_world3d::lyricV2Director=v=="true"||v=="1";
        } else if(k=="lyricAroundPlayer") {
            lm_world3d::lyricAroundPlayer=v=="true"||v=="1";
        } else if(k=="lyricFocusMode") {
            try{lm_world3d::lyricFocusMode=std::clamp(std::stoi(std::string(v)),0,4);}catch(...){}
        } else if(k=="lyricFocusStrength") {
            try{lm_world3d::lyricFocusStrength=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientEnvironment") {
            const bool on=v=="true"||v=="1";if(lm_world3d::ambientEnvironment.exchange(on)!=on){lm_world3d::ambientPlaying=false;++lm_world3d::ambientEpoch;}
            if(on)lm_world3d::request(worldLyrics3D_||immersiveSound_,true);
        } else if(k=="ambientStyle") {
            try{lm_world3d::ambientStyle=std::clamp(std::stoi(std::string(v)),0,10);}catch(...){}
        } else if(k=="ambientIntensity") {
            try{lm_world3d::ambientIntensity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricExpressiveStyle") {
            try{lm_world3d::lyricExpressiveStyle=std::clamp(std::stoi(std::string(v)),0,5);}catch(...){}
        } else if(k=="lyricExpressiveStrength") {
            try{lm_world3d::lyricExpressiveStrength=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricExpressiveReactive") {
            lm_world3d::lyricExpressiveReactive=v=="true"||v=="1";
        } else if(k=="lyricExpressiveWords") {
            lm_world3d::lyricExpressiveWords=v=="true"||v=="1";
        } else if(k=="holoResolution") {
            try{lm_world3d::holoResolution=std::clamp(std::stoi(std::string(v)),0,4);}catch(...){}
        } else if(k=="holoCinematicMode") {
            try{lm_world3d::holoCinematicMode=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="holoEnabled") {
            lm_world3d::holoEnabled=v=="true"||v=="1";
        } else if(k=="holoStyle") {
            try{lm_world3d::holoStyle=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="holoAlways") {
            lm_world3d::holoAlways=v=="true"||v=="1";
        } else if(k=="holoIntro") {
            lm_world3d::holoIntro=v=="true"||v=="1";
        } else if(k=="holoStay") {
            lm_world3d::holoStay=v=="true"||v=="1";
        } else if(k=="holoFacing") {
            lm_world3d::holoFacing=v=="true"||v=="1";
        } else if(k=="holoSize") {
            try{lm_world3d::holoSize=std::clamp(std::stoi(std::string(v)),50,150);}catch(...){}
        } else if(k=="holoDistance") {
            try{lm_world3d::holoDistance=std::clamp(std::stoi(std::string(v)),25,80);}catch(...){}
        } else if(k=="holoHeight") {
            try{lm_world3d::holoHeight=std::clamp(std::stoi(std::string(v)),-10,30);}catch(...){}
        } else if(k=="holoOpacity") {
            try{lm_world3d::holoOpacity=std::clamp(std::stoi(std::string(v)),20,100);}catch(...){}
        } else if(k=="holoGlow") {
            try{lm_world3d::holoGlow=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="holoDuration") {
            try{lm_world3d::holoDuration=std::clamp(std::stoi(std::string(v)),1,20);}catch(...){}
        } else if(k=="holoReactive") {
            lm_world3d::holoReactive=v=="true"||v=="1";
        } else if(k=="ambientGroundMix") {
            try{lm_world3d::ambientGroundMix=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientGround") {
            lm_world3d::ambientGround=v=="true"||v=="1";
        } else if(k=="ambientGroundStyle") {
            try{lm_world3d::ambientGroundStyle=std::clamp(std::stoi(std::string(v)),0,19);}catch(...){}
        } else if(k=="ambientGroundLayers") {
            try{lm_world3d::ambientGroundLayers=std::clamp(std::stoi(std::string(v)),1,4);}catch(...){}
        } else if(k=="ambientGroundGlow") {
            try{lm_world3d::ambientGroundGlow=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientGroundFadeDistance") {
            try{lm_world3d::ambientGroundFadeDistance=std::clamp(std::stoi(std::string(v)),100,400);}catch(...){}
        } else if(k=="ambientGroundPlacement") {
            try{lm_world3d::ambientGroundPlacement=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
        } else if(k=="ambientAdaptiveGround") {
            lm_world3d::ambientAdaptiveGround=v=="true"||v=="1";
        } else if(k=="ambientGroundOffset") {
            try{lm_world3d::ambientGroundOffset=std::clamp(std::stoi(std::string(v)),-40,20);}catch(...){}
        } else if(k=="ambientColorSeconds") {
            try{lm_world3d::ambientColorSeconds=std::clamp(std::stoi(std::string(v)),1,10);}catch(...){}
        } else if(k=="ambientGroundHeight") {
            try{lm_world3d::ambientGroundHeight=std::clamp(std::stoi(std::string(v)),25,200);}catch(...){}
        } else if(k=="ambientGroundThickness") {
            try{lm_world3d::ambientGroundThickness=std::clamp(std::stoi(std::string(v)),25,200);}catch(...){}
        } else if(k=="ambientGroundRotation") {
            try{lm_world3d::ambientGroundRotation=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientGroundBeat") {
            try{lm_world3d::ambientGroundBeat=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientAuroraStabilizer") {
            lm_world3d::ambientAuroraStabilizer=v=="true"||v=="1";
        } else if(k=="ambientAuroraContinuity") {
            lm_world3d::ambientAuroraContinuity=v=="true"||v=="1";
        } else if(k=="ambientMotionStabilizer") {
            lm_world3d::ambientMotionStabilizer=v=="true"||v=="1";
        } else if(k=="ambientLyricsProtection") {
            lm_world3d::ambientLyricsProtection=v=="true"||v=="1";
        } else if(k=="ambientGroundHideWater") {
            lm_world3d::ambientGroundHideWater=v=="true"||v=="1";
        } else if(k=="ambientGroundHideGlide") {
            lm_world3d::ambientGroundHideGlide=v=="true"||v=="1";
        } else if(k=="ambientGroundHideFlight") {
            lm_world3d::ambientGroundHideFlight=v=="true"||v=="1";
        } else if(k=="ambientSmoothQuality") {
            lm_world3d::ambientSmoothQuality=v=="true"||v=="1";
        } else if(k=="ambientFlightAura") {
            lm_world3d::ambientFlightAura=v=="true"||v=="1";
        } else if(k=="ambientMusicalTrails") {
            lm_world3d::ambientMusicalTrails=v=="true"||v=="1";
        } else if(k=="ambientTrailCount") {
            try{lm_world3d::ambientTrailCount=std::clamp(std::stoi(std::string(v)),1,6);}catch(...){}
        } else if(k=="ambientTrailRadius") {
            try{lm_world3d::ambientTrailRadius=std::clamp(std::stoi(std::string(v)),2,24);}catch(...){}
        } else if(k=="ambientTrailLength") {
            try{lm_world3d::ambientTrailLength=std::clamp(std::stoi(std::string(v)),25,200);}catch(...){}
        } else if(k=="ambientTrailSize") {
            try{lm_world3d::ambientTrailSize=std::clamp(std::stoi(std::string(v)),25,200);}catch(...){}
        } else if(k=="ambientTrailSpeed") {
            try{lm_world3d::ambientTrailSpeed=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientTrailIntensity") {
            try{lm_world3d::ambientTrailIntensity=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientTrails") {
            lm_world3d::ambientTrails=v=="true"||v=="1";
        } else if(k=="ambientDensity") {
            try{lm_world3d::ambientDensity=std::clamp(std::stoi(std::string(v)),10,100);}catch(...){}
        } else if(k=="ambientRadius") {
            try{lm_world3d::ambientRadius=std::clamp(std::stoi(std::string(v)),25,100);}catch(...){}
        } else if(k=="ambientAuroraMode") {
            try{lm_world3d::ambientAuroraMode=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
        } else if(k=="ambientRealAuroraIntensity") {
            try{lm_world3d::ambientRealAuroraIntensity=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientRealAuroraThickness") {
            try{lm_world3d::ambientRealAuroraThickness=std::clamp(std::stoi(std::string(v)),10,300);}catch(...){}
        } else if(k=="ambientRealAuroraLength") {
            try{lm_world3d::ambientRealAuroraLength=std::clamp(std::stoi(std::string(v)),50,200);}catch(...){}
        } else if(k=="ambientRealAuroraWidth") {
            try{lm_world3d::ambientRealAuroraWidth=std::clamp(std::stoi(std::string(v)),25,150);}catch(...){}
        } else if(k=="ambientRealAuroraSpeed") {
            try{lm_world3d::ambientRealAuroraSpeed=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientRealAuroraWave") {
            try{lm_world3d::ambientRealAuroraWave=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientRealAuroraRays") {
            try{lm_world3d::ambientRealAuroraRays=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientRealAuroraLayers") {
            try{lm_world3d::ambientRealAuroraLayers=std::clamp(std::stoi(std::string(v)),1,3);}catch(...){}
        } else if(k=="ambientRealAuroraGlow") {
            try{lm_world3d::ambientRealAuroraGlow=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientRealAuroraOpacity") {
            try{lm_world3d::ambientRealAuroraOpacity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientRealAuroraColor") {
            try{lm_world3d::ambientRealAuroraColor=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="ambientRealAuroraMusic") {
            try{lm_world3d::ambientRealAuroraMusic=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientRealAuroraVolume") {
            lm_world3d::ambientRealAuroraVolume=int(v=="true"||v=="1");
        } else if(k=="ambientEnvironmentStable") {
            lm_world3d::ambientEnvironmentStable=int(v=="true"||v=="1");
        } else if(k=="ambientDeepSpaceMode") {
            try{lm_world3d::ambientDeepSpaceMode=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
        } else if(k=="ambientMeteorMode") {
            try{lm_world3d::ambientMeteorMode=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
        } else if(k=="ambientAstronomyMode") {
            try{lm_world3d::ambientAstronomyMode=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
        } else if(k=="ambientAstronomyTime") {
            try{lm_world3d::ambientAstronomyTime=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="ambientAstronomyLatitude") {
            try{lm_world3d::ambientAstronomyLatitude=std::clamp(std::stoi(std::string(v)),-90,90);}catch(...){}
        } else if(k=="ambientAstronomyLongitude") {
            try{lm_world3d::ambientAstronomyLongitude=std::clamp(std::stoi(std::string(v)),-180,180);}catch(...){}
        } else if(k=="ambientAstronomyMilkyWay") {
            lm_world3d::ambientAstronomyMilkyWay=int(v=="true"||v=="1");
        } else if(k=="ambientAstronomyNames") {
            lm_world3d::ambientAstronomyNames=int(v=="true"||v=="1");
        } else if(k=="ambientAstronomyLines") {
            lm_world3d::ambientAstronomyLines=int(v=="true"||v=="1");
        } else if(k=="ambientAstronomyLineThickness") {
            try{lm_world3d::ambientAstronomyLineThickness=std::clamp(std::stoi(std::string(v)),25,300);}catch(...){}
        } else if(k=="ambientAstronomyLineOpacity") {
            try{lm_world3d::ambientAstronomyLineOpacity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientAstronomyBrightness") {
            try{lm_world3d::ambientAstronomyBrightness=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientRealAuroraSeed") {
            try{lm_world3d::ambientRealAuroraSeed=std::clamp(std::stoi(std::string(v)),0,9999);}catch(...){}
        } else if(k=="ambientRealAuroraDistance") {
            try{lm_world3d::ambientRealAuroraDistance=std::clamp(std::stoi(std::string(v)),128,768);}catch(...){}
        } else if(k=="ambientRealAuroraAltitude") {
            try{lm_world3d::ambientRealAuroraAltitude=std::clamp(std::stoi(std::string(v)),40,400);}catch(...){}
        } else if(k=="ambientRealAuroraHeight") {
            try{lm_world3d::ambientRealAuroraHeight=std::clamp(std::stoi(std::string(v)),20,200);}catch(...){}
        } else if(k=="ambientRealAuroraDensity") {
            try{lm_world3d::ambientRealAuroraDensity=std::clamp(std::stoi(std::string(v)),10,100);}catch(...){}
        } else if(k=="ambientAuroraRadius") {
            try{lm_world3d::ambientAuroraRadius=std::clamp(std::stoi(std::string(v)),25,400);}catch(...){}
        } else if(k=="ambientSpread") {
            try{lm_world3d::ambientSpread=std::clamp(std::stoi(std::string(v)),25,100);}catch(...){}
        } else if(k=="ambientSize") {
            try{lm_world3d::ambientSize=std::clamp(std::stoi(std::string(v)),50,200);}catch(...){}
        } else if(k=="ambientGroundRadius") {
            try{lm_world3d::ambientGroundRadius=std::clamp(std::stoi(std::string(v)),10,60);}catch(...){}
        } else if(k=="resonanceEnabled") {
            lyra_music_signal::resonanceEnabled=v=="true"||v=="1";
        } else if(k=="resonanceMode") {
            try{lyra_music_signal::resonanceMode=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="resonanceSensitivity") {
            try{lyra_music_signal::resonanceSensitivity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="resonanceIntensity") {
            try{lyra_music_signal::resonanceIntensity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="resonanceSmoothing") {
            try{lyra_music_signal::resonanceSmoothing=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="resonanceBalance") {
            lyra_music_signal::resonanceBalance=v=="true"||v=="1";
        } else if(k=="ambientReactivity") {
            lm_world3d::ambientReactivity=v=="true"||v=="1";
        } else if(k=="ambientMusicMode") {
            try{lm_world3d::ambientMusicMode=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="ambientAtmosphereDirector") {
            lm_world3d::ambientAtmosphereDirector=v=="true"||v=="1";
        } else if(k=="ambientAtmosphereStrength") {
            try{lm_world3d::ambientAtmosphereStrength=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientBeatWaves") {
            lm_world3d::ambientBeatWaves=v=="true"||v=="1";
        } else if(k=="ambientMusicStrength") {
            try{lm_world3d::ambientMusicStrength=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientMusicSensitivity") {
            try{lm_world3d::ambientMusicSensitivity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientMusicSmoothing") {
            try{lm_world3d::ambientMusicSmoothing=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientMusicAurora") {
            try{lm_world3d::ambientMusicEffect[0]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientMusicNebula") {
            try{lm_world3d::ambientMusicEffect[1]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientMusicMeteor") {
            try{lm_world3d::ambientMusicEffect[2]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientMusicConstellation") {
            try{lm_world3d::ambientMusicEffect[3]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientMusicHalo") {
            try{lm_world3d::ambientMusicEffect[4]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientMusicStream") {
            try{lm_world3d::ambientMusicEffect[5]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientMusicGround") {
            try{lm_world3d::ambientMusicEffect[6]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientGlow") {
            lm_world3d::ambientGlow=v=="true"||v=="1";
        } else if(k=="ambientStars") {
            lm_world3d::ambientStars=v=="true"||v=="1";
        } else if(k=="ambientPetals") {
            lm_world3d::ambientPetals=v=="true"||v=="1";
        } else if(k=="ambientFireflies") {
            lm_world3d::ambientFireflies=v=="true"||v=="1";
        } else if(k=="ambientAurora") {
            lm_world3d::ambientAurora=v=="true"||v=="1";
        } else if(k=="ambientDust") {
            lm_world3d::ambientDust=v=="true"||v=="1";
        } else if(k=="ambientAuroraColor") {
            try{lm_world3d::ambientEffectColor[0]=std::clamp(std::stoi(std::string(v)),0,7);}catch(...){}
        } else if(k=="ambientNebulaColor") {
            try{lm_world3d::ambientEffectColor[1]=std::clamp(std::stoi(std::string(v)),0,7);}catch(...){}
        } else if(k=="ambientMeteorColor") {
            try{lm_world3d::ambientEffectColor[2]=std::clamp(std::stoi(std::string(v)),0,7);}catch(...){}
        } else if(k=="ambientConstellationColor") {
            try{lm_world3d::ambientEffectColor[3]=std::clamp(std::stoi(std::string(v)),0,7);}catch(...){}
        } else if(k=="ambientHaloColor") {
            try{lm_world3d::ambientEffectColor[4]=std::clamp(std::stoi(std::string(v)),0,7);}catch(...){}
        } else if(k=="ambientStreamColor") {
            try{lm_world3d::ambientEffectColor[5]=std::clamp(std::stoi(std::string(v)),0,7);}catch(...){}
        } else if(k=="ambientGroundColor") {
            try{lm_world3d::ambientEffectColor[6]=std::clamp(std::stoi(std::string(v)),0,7);}catch(...){}
        } else if(k=="ambientColorMode") {
            try{lm_world3d::ambientColorMode=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="ambientVibrancy") {
            try{lm_world3d::ambientVibrancy=std::clamp(std::stoi(std::string(v)),50,150);}catch(...){}
        } else if(k=="ambientSaturation") {
            try{lm_world3d::ambientSaturation=std::clamp(std::stoi(std::string(v)),25,150);}catch(...){}
        } else if(k=="ambientBrightness") {
            try{lm_world3d::ambientBrightness=std::clamp(std::stoi(std::string(v)),40,150);}catch(...){}
        } else if(k=="ambientAuroraEnabled") {
            lm_world3d::ambientAuroraEnabled=v=="true"||v=="1";
        } else if(k=="ambientAuroraHeight") {
            try{lm_world3d::ambientAuroraHeight=std::clamp(std::stoi(std::string(v)),25,400);}catch(...){}
        } else if(k=="ambientAuroraSpeed") {
            try{lm_world3d::ambientAuroraSpeed=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientAuroraBrightness") {
            try{lm_world3d::ambientAuroraBrightness=std::clamp(std::stoi(std::string(v)),25,150);}catch(...){}
        } else if(k=="ambientAuroraLayers") {
            try{lm_world3d::ambientAuroraLayers=std::clamp(std::stoi(std::string(v)),1,3);}catch(...){}
        } else if(k=="ambientNebula") {
            lm_world3d::ambientNebula=v=="true"||v=="1";
        } else if(k=="ambientMeteor") {
            lm_world3d::ambientMeteor=v=="true"||v=="1";
        } else if(k=="ambientConstellation") {
            lm_world3d::ambientConstellation=v=="true"||v=="1";
        } else if(k=="ambientHaloMode") {
            try{lm_world3d::ambientHaloMode=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
        } else if(k=="ambientHaloLayers") {
            try{lm_world3d::ambientHaloLayers=std::clamp(std::stoi(std::string(v)),1,4);}catch(...){}
        } else if(k=="ambientHaloWidth") {
            try{lm_world3d::ambientHaloWidth=std::clamp(std::stoi(std::string(v)),25,250);}catch(...){}
        } else if(k=="ambientStreamMode") {
            try{lm_world3d::ambientStreamMode=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
        } else if(k=="ambientStreamLayers") {
            try{lm_world3d::ambientStreamLayers=std::clamp(std::stoi(std::string(v)),1,4);}catch(...){}
        } else if(k=="ambientStreamWidth") {
            try{lm_world3d::ambientStreamWidth=std::clamp(std::stoi(std::string(v)),25,250);}catch(...){}
        } else if(k=="ambientHalo") {
            lm_world3d::ambientHalo=v=="true"||v=="1";
        } else if(k=="ambientStream") {
            lm_world3d::ambientStream=v=="true"||v=="1";
        } else if(k=="ambientSkyAltitude") {
            lm_world3d::ambientSkyAltitude=v=="true"||v=="1";
        } else if(k=="ambientSkyEnvironment") {
            lm_world3d::ambientSkyEnvironment=v=="true"||v=="1";
        } else if(k=="ambientLivingWind") {
            try{lm_world3d::ambientLivingWind=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="ambientAutoTheme") {
            ambientAutoTheme_=v=="true"||v=="1";persistSetting(k,ambientAutoTheme_.load()?"true":"false");
        } else if(k=="accentHue") {
            try{accentHue_=std::clamp(std::stoi(std::string(v)),-1,359);persistSetting(k,std::to_string(accentHue_.load()));}catch(...){}
        } else if(k=="cosmeticPresetSlot") {
            try{cosmeticPresetSlot_=std::clamp(std::stoi(std::string(v)),1,3);persistSetting(k,std::to_string(cosmeticPresetSlot_.load()));}catch(...){}
        } else if(k=="hudCardShape") {
            try{hudCardShape_=std::clamp(std::stoi(std::string(v)),0,2);persistSetting(k,std::to_string(hudCardShape_.load()));}catch(...){}
        } else if(k=="cosmeticPresetSave"||k=="cosmeticPresetApply"||k=="cosmeticPresetDelete") {
            if(v=="true"||v=="1"){
                const std::string slot="cosmetic_custom_"+std::to_string(cosmeticPresetSlot_.load());
                if(k=="cosmeticPresetDelete")persistSetting(slot,"");
                else if(k=="cosmeticPresetSave"){
                    auto savedInt=[&](const char* key,int fallback){std::lock_guard lock(settingsFileMu_);const auto it=savedSettings_.find(key);if(it==savedSettings_.end())return fallback;try{return std::stoi(it->second);}catch(...){return fallback;}};
                    const std::string values="1,"+std::to_string(lyra_sky::compositionId(lm_world3d::ambientComposition()))
                        +","+std::to_string(std::clamp(savedInt("modernStyle",0),0,2))
                        +","+std::to_string(accentHue_.load())
                        +","+std::to_string(lm_world3d::ambientIntensity.load())
                        +","+std::to_string(lm_world3d::ambientFireflyIntensity.load())
                        +","+std::to_string(lm_world3d::ambientPetalIntensity.load())
                        +","+std::to_string(lm_world3d::ambientStardustIntensity.load())
                        +","+std::to_string(lm_world3d::ambientSpiritIntensity.load());
                    persistSetting(slot,values);
                }else{
                    const std::string values=remembered(slot.c_str(),"");
                    std::vector<int> f;size_t at=0;bool ok=values.starts_with("1,");
                    if(ok){at=2;while(at<=values.size()&&f.size()<8){const auto end=values.find(',',at);try{size_t used=0;const std::string tok=values.substr(at,end==std::string::npos?end:end-at);const int x=std::stoi(tok,&used);if(used!=tok.size()){ok=false;break;}f.push_back(x);}catch(...){ok=false;break;}if(end==std::string::npos)break;at=end+1;}}
                    if(ok&&f.size()==8&&f[0]>=0&&f[0]<=14&&f[1]>=0&&f[1]<=2&&f[2]>=-1&&f[2]<=359){
                        if(f[0]>0)setConfig("ambientComposition",std::to_string(f[0]));
                        setConfig("modernStyle",std::to_string(f[1]));
                        setConfig("accentHue",std::to_string(f[2]));
                        setConfig("ambientIntensity",std::to_string(std::clamp(f[3],0,100)));
                        setConfig("ambientFireflyIntensity",std::to_string(std::clamp(f[4],0,150)));
                        setConfig("ambientPetalIntensity",std::to_string(std::clamp(f[5],0,150)));
                        setConfig("ambientStardustIntensity",std::to_string(std::clamp(f[6],0,150)));
                        setConfig("ambientSpiritIntensity",std::to_string(std::clamp(f[7],0,150)));
                    }
                }
            }
        } else if(k=="ambientCaveTheme") {
            try{ambientCaveTheme_=std::clamp(std::stoi(std::string(v)),0,14);persistSetting(k,std::to_string(ambientCaveTheme_.load()));}catch(...){}
        } else if(k=="ambientWaterTheme") {
            try{ambientWaterTheme_=std::clamp(std::stoi(std::string(v)),0,14);persistSetting(k,std::to_string(ambientWaterTheme_.load()));}catch(...){}
        } else if(k=="ambientCaveEnv") {
            try{ambientCaveEnv_=std::clamp(std::stoi(std::string(v)),0,3);persistSetting(k,std::to_string(ambientCaveEnv_.load()));}catch(...){}
        } else if(k=="ambientWaterEnv") {
            try{ambientWaterEnv_=std::clamp(std::stoi(std::string(v)),0,1);persistSetting(k,std::to_string(ambientWaterEnv_.load()));}catch(...){}
        } else if(k=="ambientNightEnv") {
            try{ambientNightEnv_=std::clamp(std::stoi(std::string(v)),0,1);persistSetting(k,std::to_string(ambientNightEnv_.load()));}catch(...){}
        } else if(k=="specialEnvEnabled") {
            const bool on=v=="true"||v=="1";
            const bool changed=specialEnvEnabled_.exchange(on)!=on;
            lm_world3d::specialSetMaster(on);
            persistSetting(k,on?"true":"false");
            // Record that the 1.9.10 default-off migration has run
            // and this value is the user's explicit choice, so it
            // is never overridden on a later load. Also covers
            // backup import / page reset (both route through here).
            persistSetting(lm_defaults::kSpecialEnvDefaultMarker,"1");
            if(on)lm_world3d::request(worldLyrics3D_||immersiveSound_,true);
            // Beta7 global-toggle toast via the same update-toast
            // popup (state.specialEnv.toast* / Classic info line).
            // Only on a real change, and never while restoring on
            // load or during bulk writes (backup import / page
            // reset set deferSettingWrites_), so no load spam.
            if(changed&&!restoringSettings_&&!deferSettingWrites_){
                std::lock_guard lock(mu_);
                specialToastTitle_=on?"Special Environment on":
                                      "Special Environment off";
                specialToastSub_=on?"31 song scenes - Incursion runs at Ultra":
                                    "Song scenes paused - your environment stays";
                ++specialToastSeq_;info_=specialToastTitle_;
            }
        } else if(k=="specialEnvPreviewVerse") {
            lm_world3d::specialSetPreviewVerse(v=="1"||v=="true");
        } else if(k=="specialEnvPreview") {
            // Transient studio preview: 0=stop, 1..31=index+1. Never persisted.
            try{size_t used=0;const int n=std::stoi(std::string(v),&used);
                if(used==v.size()&&n>=0&&n<=lyra_special::kCount){
                    lm_world3d::specialSetPreview(n-1);
                    if(n>0)lm_world3d::request(worldLyrics3D_||immersiveSound_,true);
                }}catch(...){}
        } else if(lm_world3d::specialIsGlobalKey(k)) {
            const std::string canon=lm_world3d::specialSetGlobalSetting(k,v);
            if(!canon.empty()){
                persistSetting(k,canon);
                // Beta6: persist the user-set marker with the value so
                // an explicit choice (incl. 100) survives restart.
                if(k=="specialDomainRadius")
                    persistSetting("specialDomainRadiusUserSet","1");
                else if(k=="specialHeroDistance")
                    persistSetting("specialHeroDistanceUserSet","1");
            }
        } else if(int spField=0,spEnv=parseSpecialKey(k,spField);spEnv>=0) {
            try{const int value=std::stoi(std::string(v));
                persistSetting(k,std::to_string(lm_world3d::specialSetSetting(spEnv,spField,value)));
            }catch(...){}
        } else if(int envField=0,envIndex=lyra_newenv::parseKey(k,envField);envIndex>=0) {
            try{
                const int value=lyra_newenv::toggles[size_t(envField)]?(v=="true"||v=="1"?1:0):std::stoi(std::string(v));
                if(lyra_newenv::setValue(envIndex,envField,value))
                    persistSetting(k,lyra_newenv::toggles[size_t(envField)]?(value?"true":"false"):std::to_string(lyra_newenv::get(envIndex,envField)));
            }catch(...){}
        } else if(k=="ambientLivingBeat") {
            ambientLivingBeat_=v=="true"||v=="1";persistSetting(k,ambientLivingBeat_.load()?"true":"false");
            if(!ambientLivingBeat_)lm_world3d::ambientLivingBeatGain=1.f;
        } else if(k=="ambientLivingAdaptive") {
            lm_world3d::ambientLivingAdaptive=v=="true"||v=="1";
        } else if(k=="ambientFireflyIntensity") {
            try{lm_world3d::ambientFireflyIntensity=std::clamp(std::stoi(std::string(v)),0,150);}catch(...){}
        } else if(k=="ambientPetalIntensity") {
            try{lm_world3d::ambientPetalIntensity=std::clamp(std::stoi(std::string(v)),0,150);}catch(...){}
        } else if(k=="ambientStardustIntensity") {
            try{lm_world3d::ambientStardustIntensity=std::clamp(std::stoi(std::string(v)),0,150);}catch(...){}
        } else if(k=="ambientSpiritIntensity") {
            try{lm_world3d::ambientSpiritIntensity=std::clamp(std::stoi(std::string(v)),0,150);}catch(...){}
        } else if(k=="ambientSpiritLights") {
            lm_world3d::ambientSpiritLights=v=="true"||v=="1";
        } else if(k=="ambientParticleSpeed") {
            try{lm_world3d::ambientParticleSpeed=std::clamp(std::stoi(std::string(v)),25,200);}catch(...){}
        } else if(k=="ambientParticleLifetime") {
            try{lm_world3d::ambientParticleLifetime=std::clamp(std::stoi(std::string(v)),50,200);}catch(...){}
        } else if(k=="ambientNebulaSpeed") {
            try{lm_world3d::ambientEffectSpeed[0]=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientNebulaDensity") {
            try{lm_world3d::ambientEffectDensity[0]=std::clamp(std::stoi(std::string(v)),10,100);}catch(...){}
        } else if(k=="ambientNebulaMix") {
            try{lm_world3d::ambientEffectMix[0]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){} 
        } else if(k=="ambientMeteorSpeed") {
            try{lm_world3d::ambientEffectSpeed[1]=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientMeteorDensity") {
            try{lm_world3d::ambientEffectDensity[1]=std::clamp(std::stoi(std::string(v)),10,100);}catch(...){}
        } else if(k=="ambientMeteorMix") {
            try{lm_world3d::ambientEffectMix[1]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){} 
        } else if(k=="ambientConstellationSpeed") {
            try{lm_world3d::ambientEffectSpeed[2]=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientConstellationDensity") {
            try{lm_world3d::ambientEffectDensity[2]=std::clamp(std::stoi(std::string(v)),10,100);}catch(...){}
        } else if(k=="ambientConstellationMix") {
            try{lm_world3d::ambientEffectMix[2]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){} 
        } else if(k=="ambientHaloSpeed") {
            try{lm_world3d::ambientEffectSpeed[3]=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientHaloDensity") {
            try{lm_world3d::ambientEffectDensity[3]=std::clamp(std::stoi(std::string(v)),10,100);}catch(...){}
        } else if(k=="ambientHaloMix") {
            try{lm_world3d::ambientEffectMix[3]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){} 
        } else if(k=="ambientStreamSpeed") {
            try{lm_world3d::ambientEffectSpeed[4]=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="ambientStreamDensity") {
            try{lm_world3d::ambientEffectDensity[4]=std::clamp(std::stoi(std::string(v)),10,100);}catch(...){}
        } else if(k=="ambientStreamMix") {
            try{lm_world3d::ambientEffectMix[4]=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){} 
        } else if(k=="ambientCelestialIntensity") {
            try{lm_world3d::ambientCelestialIntensity=std::clamp(std::stoi(std::string(v)),10,100);}catch(...){}
        } else if(k=="ambientAuroraAltitude") {
            try{lm_world3d::ambientAuroraAltitude=std::clamp(std::stoi(std::string(v)),-20,160);}catch(...){}
        } else if(k=="ambientNebulaDepth") {
            try{lm_world3d::ambientNebulaDepth=std::clamp(std::stoi(std::string(v)),50,300);}catch(...){}
        } else if(k=="ambientNebulaHeight") {
            try{lm_world3d::ambientNebulaHeight=std::clamp(std::stoi(std::string(v)),-20,160);}catch(...){}
        } else if(k=="ambientNebulaRadius") {
            try{lm_world3d::ambientNebulaRadius=std::clamp(std::stoi(std::string(v)),8,220);}catch(...){}
        } else if(k=="ambientNebulaSize") {
            try{lm_world3d::ambientNebulaSize=std::clamp(std::stoi(std::string(v)),25,400);}catch(...){}
        } else if(k=="ambientMeteorHeight") {
            try{lm_world3d::ambientMeteorHeight=std::clamp(std::stoi(std::string(v)),-20,160);}catch(...){}
        } else if(k=="ambientMeteorRadius") {
            try{lm_world3d::ambientMeteorRadius=std::clamp(std::stoi(std::string(v)),8,220);}catch(...){}
        } else if(k=="ambientMeteorSize") {
            try{lm_world3d::ambientMeteorSize=std::clamp(std::stoi(std::string(v)),25,400);}catch(...){}
        } else if(k=="ambientConstellationHeight") {
            try{lm_world3d::ambientConstellationHeight=std::clamp(std::stoi(std::string(v)),-20,160);}catch(...){}
        } else if(k=="ambientConstellationRadius") {
            try{lm_world3d::ambientConstellationRadius=std::clamp(std::stoi(std::string(v)),8,220);}catch(...){}
        } else if(k=="ambientConstellationSize") {
            try{lm_world3d::ambientConstellationSize=std::clamp(std::stoi(std::string(v)),25,400);}catch(...){}
        } else if(k=="ambientHaloHeight") {
            try{lm_world3d::ambientHaloHeight=std::clamp(std::stoi(std::string(v)),-20,160);}catch(...){}
        } else if(k=="ambientHaloRadius") {
            try{lm_world3d::ambientHaloRadius=std::clamp(std::stoi(std::string(v)),8,220);}catch(...){}
        } else if(k=="ambientHaloSize") {
            try{lm_world3d::ambientHaloSize=std::clamp(std::stoi(std::string(v)),25,400);}catch(...){}
        } else if(k=="ambientStreamHeight") {
            try{lm_world3d::ambientStreamHeight=std::clamp(std::stoi(std::string(v)),-20,160);}catch(...){}
        } else if(k=="ambientStreamRadius") {
            try{lm_world3d::ambientStreamRadius=std::clamp(std::stoi(std::string(v)),8,220);}catch(...){}
        } else if(k=="ambientStreamSize") {
            try{lm_world3d::ambientStreamSize=std::clamp(std::stoi(std::string(v)),25,400);}catch(...){}
        } else if(k=="lyricEnvironment") {
            lm_world3d::lyricEnvironment=v=="true"||v=="1";
            lm_immersive::request(immersiveSound_||lm_world3d::lyricEnvironment.load());
        } else if(k=="lyricLayoutMode") {
            try{lm_world3d::lyricLayoutMode=std::clamp(std::stoi(std::string(v)),0,10);}catch(...){}
        } else if(k=="lyricTrackingMode") {
            try{lm_world3d::lyricTrackingMode=std::clamp(std::stoi(std::string(v)),0,4);}catch(...){}
        } else if(k=="lyricSpacing") {
            try{lm_world3d::lyricSpacing=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricTrackingSmoothness") {
            try{lm_world3d::lyricTrackingSmoothness=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricSkyDarkness") {
            try{lm_world3d::lyricSkyDarkness=std::clamp(std::stoi(std::string(v)),0,40);}catch(...){}
        } else if(k=="lyricHoppingNote") {
            lm_world3d::lyricHoppingNote=v=="true"||v=="1";
        } else if(k=="lyricAntiOverlap") {
            lm_world3d::lyricAntiOverlap=v=="true"||v=="1";
        } else if(k=="lyricSmartDepth") {
            lm_world3d::lyricSmartDepth=v=="true"||v=="1";
        } else if(k=="lyricFxColorMode") {
            try{lm_world3d::lyricFxColorMode=std::clamp(std::stoi(std::string(v)),0,6);}catch(...){}
        } else if(k=="lyricFxDirection") {
            try{lm_world3d::lyricFxDirection=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="lyricFxSpeed") {
            try{lm_world3d::lyricFxSpeed=std::clamp(std::stoi(std::string(v)),50,200);}catch(...){}
        } else if(k=="lyricFxColorA") {
            try{lm_world3d::lyricFxColorA=std::clamp(std::stoi(std::string(v)),0,8);}catch(...){}
        } else if(k=="lyricFxColorB") {
            try{lm_world3d::lyricFxColorB=std::clamp(std::stoi(std::string(v)),0,8);}catch(...){}
        } else if(k=="lyricFxSmoothColor") {
            lm_world3d::lyricFxSmoothColor=v=="true"||v=="1";
        } else if(k=="lyricFxGlow") {
            lm_world3d::lyricFxGlow=v=="true"||v=="1";
        } else if(k=="lyricFxSplit") {
            lm_world3d::lyricFxSplit=v=="true"||v=="1";
        } else if(k=="lyricFxParticles") {
            lm_world3d::lyricFxParticles=v=="true"||v=="1";
        } else if(k=="lyricFxTrail") {
            lm_world3d::lyricFxTrail=v=="true"||v=="1";
        } else if(k=="lyricFxIntensity") {
            try{lm_world3d::lyricFxIntensity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricFxQuality") {
            try{lm_world3d::lyricFxQuality=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="lyricPalette") {
            try{lm_world3d::lyricPalette=std::clamp(std::stoi(std::string(v)),0,9);}catch(...){}
        } else if(k=="lyricDistance") {
            try{lm_world3d::lyricDistanceTenths=std::clamp(std::stoi(std::string(v)),12,120);
                if(!restoringSettings_){lm_world3d::lyricDistanceFirst=lm_world3d::lyricDistanceTenths.load();
                    if(lm_world3d::lyricDistanceMode.load()==0)lm_world3d::lyricDistanceAll=lm_world3d::lyricDistanceTenths.load();
                    persistSetting("lyricDistanceFirst",std::to_string(lm_world3d::lyricDistanceFirst.load()));
                    persistSetting("lyricDistanceAll",std::to_string(lm_world3d::lyricDistanceAll.load()));}
            }catch(...){}
        } else if(k=="lyricHeight") {
            try{lm_world3d::lyricHeightTenths=std::clamp(std::stoi(std::string(v)),0,30);}catch(...){}
        } else if(k=="lyricVerticalRange") {
            try{lm_world3d::lyricVerticalRangeTenths=std::clamp(std::stoi(std::string(v)),0,15);}catch(...){}
        } else if(k=="lyricGlobalScale") {
            try{lm_world3d::lyricGlobalScale=std::clamp(std::stoi(std::string(v)),50,200);}catch(...){}
        } else if(k=="lyricFontSize") {
            try{lm_world3d::lyricFontPercent=std::clamp(std::stoi(std::string(v)),60,200);}catch(...){}
        } else if(k=="lyricTrailFollow") {
            lm_world3d::lyricTrailFollow=v=="true"||v=="1";
        } else if(k=="audioProfile") {
            try{lm_world3d::audioProfile=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="audioBassSensitivity") {
            try{lm_world3d::audioBassSensitivity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="audioMidSensitivity") {
            try{lm_world3d::audioMidSensitivity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="audioTrebleSensitivity") {
            try{lm_world3d::audioTrebleSensitivity=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="audioBeatStrength") {
            try{lm_world3d::audioBeatStrength=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="audioPulse") {
            lm_world3d::audioPulse=v=="true"||v=="1";
        } else if(k=="audioBounce") {
            lm_world3d::audioBounce=v=="true"||v=="1";
        } else if(k=="audioGlow") {
            lm_world3d::audioGlow=v=="true"||v=="1";
        } else if(k=="audioSplit") {
            lm_world3d::audioSplit=v=="true"||v=="1";
        } else if(k=="audioParticles") {
            lm_world3d::audioParticles=v=="true"||v=="1";
        } else if(k=="audioTrail") {
            lm_world3d::audioTrail=v=="true"||v=="1";
        } else if(k=="audioWave") {
            lm_world3d::audioWave=v=="true"||v=="1";
        } else if(k=="lyricBeats") {
#if defined(LEVI_STANDALONE) && !defined(LEVI_UNIFIED)
            lm_world3d::experimentalBeats=false;
#else
            lm_world3d::experimentalBeats=v=="true"||v=="1";
            cv_.notify_all();
#endif
        } else if(k=="lyricScatterFov") {
            try{lm_world3d::lyricScatterFov=std::clamp(std::stoi(std::string(v)),0,140);}catch(...){}
        } else if(k=="firstPlacement") {
            try{lm_world3d::firstPlacement=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="otherDistance") {
            try{lm_world3d::otherDistanceTenths=std::clamp(std::stoi(std::string(v)),12,120);
                if(!restoringSettings_){lm_world3d::lyricDistanceBack=lm_world3d::otherDistanceTenths.load();
                    lm_world3d::lyricDistanceFront=lm_world3d::otherDistanceTenths.load();
                    if(lm_world3d::lyricDistanceMode.load()==0)lm_world3d::lyricDistanceAll=lm_world3d::otherDistanceTenths.load();
                    persistSetting("lyricDistanceBack",std::to_string(lm_world3d::lyricDistanceBack.load()));
                    persistSetting("lyricDistanceFront",std::to_string(lm_world3d::lyricDistanceFront.load()));
                    persistSetting("lyricDistanceAll",std::to_string(lm_world3d::lyricDistanceAll.load()));}
            }catch(...){}
        } else if(k=="otherHeight") {
            try{lm_world3d::otherHeightTenths=std::clamp(std::stoi(std::string(v)),0,40);}catch(...){}
        } else if(k=="otherVerticalRange") {
            try{lm_world3d::otherVerticalRangeTenths=std::clamp(std::stoi(std::string(v)),0,15);}catch(...){}
        } else if(k=="otherFontSize") {
            try{lm_world3d::otherFontPercent=std::clamp(std::stoi(std::string(v)),60,200);}catch(...){}
        } else if(k=="otherArcSpread") {
            try{lm_world3d::otherArcSpread=std::clamp(std::stoi(std::string(v)),60,360);}catch(...){}
        } else if(k=="otherPlacement") {
            try{lm_world3d::otherPlacement=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="embeddedBrowser") {
            browserEnabled_=v=="true"||v=="1";
        } else if(k=="floatingLyrics") {
            floatingLyrics_=v=="true"||v=="1";
        } else if(k=="useBridge") {
            (void)v; // legacy configuration cannot enable Bridge
        } else if(k=="lyricBelow") {
            lyricsBelow_=v=="true"||v=="1";
            if(remembered("hudLyricPosition","").empty())hudLyricPosition_=lyricsBelow_?2:0;
        } else if(k=="hudLyrics") {
            hudLyrics_=v=="true"||v=="1";
        } else if(k=="hudLyricFree") {
            hudLyricFree_=v=="true"||v=="1";
        } else if(k=="hudLyricX") {
            try{hudLyricX_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudLyricY") {
            try{hudLyricY_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudLyricSize") {
            try{hudLyricSize_=std::clamp(std::stoi(std::string(v)),60,200);}catch(...){}
        } else if(k=="hudLyricOpacity") {
            try{hudLyricOpacity_=std::clamp(std::stoi(std::string(v)),10,100);}catch(...){}
        } else if(k=="hudLyricAlign") {
            try{hudLyricAlign_=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="hudLyricColor") {
            try{hudLyricColor_=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="hudLyricBackdrop") {
            try{hudLyricBackdrop_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudLyricOutline") {
            try{hudLyricOutline_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudShowCover") {
            hudShowCover_=v=="true"||v=="1";
        } else if(k=="hudShowArtist") {
            hudShowArtist_=v=="true"||v=="1";
        } else if(k=="hudShowProgress") {
            hudShowProgress_=v=="true"||v=="1";
        } else if(k=="lyricFlightStabilizer") {
            try{lm_world3d::lyricFlightStabilizer=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudLyricRomanized") {
            hudLyricRomanized_=v=="true"||v=="1";
        } else if(k=="hudLyricReadingSize") {
            try{hudLyricReadingSize_=std::clamp(std::stoi(std::string(v)),40,100);}catch(...){}
        } else if(k=="hudLyricTransition") {
            try{hudLyricTransition_=std::clamp(std::stoi(std::string(v)),0,1000);}catch(...){}
        } else if(k=="hudLyricSlide") {
            try{hudLyricSlide_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudLyricMaxChars") {
            try{hudLyricMaxChars_=std::clamp(std::stoi(std::string(v)),20,100);}catch(...){}
        } else if(k=="hudLyricCorner") {
            try{hudLyricCorner_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudShowEqualizer") {
            hudShowEqualizer_=v=="true"||v=="1";
        } else if(k=="hudPanelOpacity") {
            try{hudPanelOpacity_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricFlightPreset") {
            try{lm_world3d::lyricFlightPreset=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="hudLyricReadingGap") {
            try{hudLyricReadingGap_=std::clamp(std::stoi(std::string(v)),60,200);}catch(...){}
        } else if(k=="hudLyricMotion") {
            try{hudLyricMotion_=std::clamp(std::stoi(std::string(v)),0,4);}catch(...){}
        } else if(k=="lyricFlightVerticalDamping") {
            try{lm_world3d::lyricFlightVerticalDamping=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricFlightTurnDamping") {
            try{lm_world3d::lyricFlightTurnDamping=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricFlightDepthDamping") {
            try{lm_world3d::lyricFlightDepthDamping=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricElytraBoost") {
            try{lm_world3d::lyricElytraBoost=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudCapsuleWordHeight") {
            try{hudCapsuleWordHeight_=std::clamp(std::stoi(std::string(v)),80,150);}catch(...){}
        } else if(k=="hudCapsuleWordOpacity") {
            try{hudCapsuleWordOpacity_=std::clamp(std::stoi(std::string(v)),30,100);}catch(...){}
        } else if(k=="hudCapsuleWordColor") {
            try{hudCapsuleWordColor_=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="lyricFlightAnimStrength") {
            try{lm_world3d::lyricFlightAnimStrength=std::clamp(std::stoi(std::string(v)),30,100);}catch(...){}
        } else if(k=="lyricFlightFxStrength") {
            try{lm_world3d::lyricFlightFxStrength=std::clamp(std::stoi(std::string(v)),20,100);}catch(...){}
        } else if(k=="lyricContinuityMs") {
            try{lm_world3d::lyricContinuityMs=std::clamp(std::stoi(std::string(v)),100,800);}catch(...){}
        } else if(k=="lyricDirectorMode") {
            try{lm_world3d::lyricDirectorMode=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="hudCapsuleWeight") {
            try{hudCapsuleWeight_=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="lyricSpatialVariation") {
            try{lm_world3d::lyricSpatialVariation=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricSpatialWordScale") {
            try{lm_world3d::lyricSpatialWordScale=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricSpatialRotation") {
            try{lm_world3d::lyricSpatialRotation=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricSpatialDepth") {
            try{lm_world3d::lyricSpatialDepth=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricSpatialSpread") {
            try{lm_world3d::lyricSpatialSpread=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricSmartLifetime") {
            lm_world3d::lyricSmartLifetime=v=="true"||v=="1";
        } else if(k=="lyricSmartPrefetch") {
            lyricSmartPrefetch_=v=="true"||v=="1";
        } else if(k=="lyricUniversalStabilizer") {
            lm_world3d::lyricUniversalStabilizer=v=="true"||v=="1";
        } else if(k=="lyricAdaptiveDamping") {
            lm_world3d::lyricAdaptiveDamping=v=="true"||v=="1";
        } else if(k=="lyricVocalExpression") {
            lm_world3d::lyricVocalExpression=v=="true"||v=="1";
        } else if(k=="lyricExpressionStrength") {
            try{lm_world3d::lyricExpressionStrength=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricReactiveGlow") {
            try{lm_world3d::lyricReactiveGlow=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricReactiveStardust") {
            try{lm_world3d::lyricReactiveStardust=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricReactiveTrail") {
            try{lm_world3d::lyricReactiveTrail=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricAdaptiveQuality") {
            lm_world3d::lyricAdaptiveQuality=v=="true"||v=="1";
        } else if(k=="lyricQualityProfile") {
            try{lm_world3d::lyricQualityProfile=std::clamp(std::stoi(std::string(v)),0,4);}catch(...){}
        } else if(k=="lyricFrequencyWave") {
            try{lm_world3d::lyricFrequencyWave=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricThirdStabilization") {
            try{lm_world3d::lyricThirdStabilization=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="lyricScreenFraming") {
            try{lm_world3d::lyricScreenFraming=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudCapsuleLength") {
            try{hudCapsuleLength_=std::clamp(std::stoi(std::string(v)),30,150);}catch(...){}
        } else if(k=="hudCapsuleHeight") {
            try{hudCapsuleHeight_=std::clamp(std::stoi(std::string(v)),80,150);}catch(...){}
        } else if(k=="hudCapsuleOverflow") {
            try{hudCapsuleOverflow_=std::clamp(std::stoi(std::string(v)),0,2);}catch(...){}
        } else if(k=="hudCapsuleMusic") {
            try{hudCapsuleMusic_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudCapsuleIntensity") {
            try{hudCapsuleIntensity_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudLyricWidth") {
            try{hudLyricWidth_=std::clamp(std::stoi(std::string(v)),30,100);}catch(...){}
        } else if(k=="hudLyricPadding") {
            try{hudLyricPadding_=std::clamp(std::stoi(std::string(v)),0,200);}catch(...){}
        } else if(k=="hudLyricWrap") {
            try{hudLyricWrap_=std::clamp(std::stoi(std::string(v)),0,1);}catch(...){}
        } else if(k=="hudLyricExitMs") {
            try{hudLyricExitMs_=std::clamp(std::stoi(std::string(v)),0,1500);}catch(...){}
        } else if(k=="hudLyricEmphasis") {
            try{hudLyricEmphasis_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudFullKaraoke") {
            hudFullKaraoke_=v=="true"||v=="1";
        } else if(k=="hudInactiveOpacity") {
            try{hudInactiveOpacity_=std::clamp(std::stoi(std::string(v)),10,90);}catch(...){}
        } else if(k=="hudHighlightMs") {
            try{hudHighlightMs_=std::clamp(std::stoi(std::string(v)),0,500);}catch(...){}
        } else if(k=="settingsAdvancedMode") {
            settingsAdvancedMode_=v=="true"||v=="1";
        } else if(k=="uiLanguage") {
            try{uiLanguage_=std::clamp(std::stoi(std::string(v)),0,12);}catch(...){}
        } else if(k=="hudContextLyrics") {
            hudContextLyrics_=v=="true"||v=="1";
        } else if(k=="hudLyricPosition") {
            try{hudLyricPosition_=std::clamp(std::stoi(std::string(v)),0,3);}catch(...){}
        } else if(k=="hudSize") {
            try{hudSize_=std::clamp(std::stoi(std::string(v)),55,125);}catch(...){}
        } else if(k=="hudX") {
            try{hudX_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudY") {
            try{hudY_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
        } else if(k=="hudTheme") {
            try{hudTheme_=std::clamp(std::stoi(std::string(v)),0,7);}catch(...){}
        } else if(k=="panelTop") {
            try{panelTop_=std::clamp(std::stoi(std::string(v)),12,32);}catch(...){}
        } else if(k=="animation") {
            animation_ = v=="1"||v=="true";
        } else if(lyra_keys::index(k)>=0) {
            const int v2=lyra_keys::parse(v);if(v2>=0){std::lock_guard lock(mu_);keybinds_[size_t(lyra_keys::index(k))]=v2;}
        } else {
            std::lock_guard lock(mu_);
#if defined(LEVI_STANDALONE)
            if(k=="romanizeLanguage"){
                if(v=="auto"||v=="ja"||v=="ko"||v=="zh")
                    romanizationLanguage_=std::string(v);
                lyricsRebuild_=true;
            } else
#endif
            if(k=="bridgeKey"){ (void)v; }
            else if(k=="apiKey")apiKey_=std::string(v).substr(0,200);
            else if(k=="hud")hud_=v=="1"||v=="true";
            else if(k=="lyrics")lyricsOn_=v=="1"||v=="true";
            else if(k=="volume"){
                try{volume_=std::clamp(std::stoi(std::string(v)),0,100);}catch(...){}
                jobs_.push_back({Action::SetVolume,{}});cv_.notify_one();
            }
        }
        paint();
    }
    bool assignKey(int i,int code,bool replace){
        if(i<0||i>=int(keybinds_.size())||!lyra_keys::valid(code))return false;
        int other=-1;{std::lock_guard lock(mu_);other=lyra_keys::conflict(keybinds_,i,code);if(other>=0&&!replace)return false;if(other>=0)keybinds_[size_t(other)]=0;keybinds_[size_t(i)]=code;}
        {std::lock_guard lock(settingsFileMu_);if(other>=0)savedSettings_[lyra_keys::actions[size_t(other)].key]="0";savedSettings_[lyra_keys::actions[size_t(i)].key]=std::to_string(code);writeSettingsLocked();}
        paint();return true;
    }
    void resetKeys(bool clear){
        const auto next=clear?lyra_keys::Bindings{}:lyra_keys::defaults();
        {std::lock_guard lock(mu_);keybinds_=next;bindingAction_=-1;bindingPending_=0;}
        {std::lock_guard lock(settingsFileMu_);for(size_t i=0;i<next.size();++i)savedSettings_[lyra_keys::actions[i].key]=std::to_string(next[i]);writeSettingsLocked();}
        paint();
    }
    // Beta10: parent/other parts publish Context Mix + Moments state for
    // Classic parity and diagnostics. mixes/moments are {id,label} pairs;
    // activeContext is the active mix id or label; recap may be empty
    // (Classic then derives it from listening stats).
    void beta10ClassicState(std::vector<std::pair<std::string,std::string>> mixes,
                            std::string activeContext,
                            std::vector<std::pair<std::string,std::string>> moments,
                            std::string recap){
        std::lock_guard lock(mu_);classicContextMixes_=std::move(mixes);
        classicActiveContext_=std::move(activeContext);
        classicMoments_=std::move(moments);classicRecapText_=std::move(recap);}
    void addJob(Action action,std::string arg={}){
        std::lock_guard lock(mu_);
        if(shutdown_||jobs_.size()>=30)return;
        if(action==Action::Search){queueSearchLocked(classicQuery(std::move(arg)));return;}
        if(action==Action::SaveCollection){queueCollectionSaveLocked(arg);return;}
        if(catalogEntity(arg)){if(action==Action::Select)queueSearchLocked("@browse:"+arg.substr(7));return;}
        jobs_.push_back({action,std::move(arg)});cv_.notify_one();
    }
    void seekTo(int positionMs){
        std::lock_guard lock(mu_);
        if(shutdown_||total_<=0||jobs_.size()>=30)return;
        const int target=std::clamp(positionMs,0,total_);
        elapsed_=target;
        lm_world3d::notifySeek();
        bridgePositionStamp_=playerPositionStamp_=std::chrono::steady_clock::now();
        if(jobs_.size()<30){jobs_.push_back({Action::Seek,{},target});cv_.notify_one();}
    }
    void update(std::string title,std::string artist,std::string message){
        {
            std::lock_guard lock(mu_);
            title_=std::move(title);artist_=std::move(artist);info_=std::move(message);
        }
        paint();
    }
    void loadTrackCovers(JNIEnv* env,std::vector<Track>& songs){
        size_t loaded=0,attempted=0;const size_t budget=modernMenu_&&webVisible_?0:8;
        const auto now=std::chrono::steady_clock::now();
        for(auto& song:songs){
            if(song.art.rfind("https://",0)!=0||song.art.size()>2048)continue;
            if(auto it=coverImages_.find(song.art);it!=coverImages_.end()){
                ++coverCacheHits_;song.imageId=it->second;
                // LRU touch: move to back (most recently used).
                auto lru=std::find(coverLru_.begin(),coverLru_.end(),song.art);
                if(lru!=coverLru_.end()){coverLru_.erase(lru);coverLru_.push_back(song.art);}
                continue;
            }
            ++coverCacheMisses_;
            // Reuse all available artwork even after the per-call download budget is exhausted.
            // Beta14: 120-entry LRU; evicting the coldest entry frees a slot
            // for a fresh cover, bounded by 240 registrations per session
            // (launcher textures cannot be unregistered). Failed fetches
            // are negatively cached for 60s instead of retrying per call.
            if(coverCount_>=240||loaded>=budget||attempted>=budget)continue;
            if(auto fail=coverFailures_.find(song.art);
               fail!=coverFailures_.end()&&now-fail->second<std::chrono::seconds(60))continue;
            ++attempted;
            const std::string id="levimusic.row."+std::to_string(coverCount_+1);
            if(registerCover(env,song.art,id)){
                ++coverCount_;coverImages_[song.art]=id;coverLru_.push_back(song.art);
                song.imageId=id;++loaded;
                while(coverImages_.size()>120&&!coverLru_.empty()){
                    coverImages_.erase(coverLru_.front());coverLru_.pop_front();}
            }else{
                coverFailures_[song.art]=now;
                if(coverFailures_.size()>240){
                    std::erase_if(coverFailures_,[&](const auto& e){
                        return now-e.second>=std::chrono::seconds(60);});
                    while(coverFailures_.size()>240)coverFailures_.erase(coverFailures_.begin());
                }
            }
        }
    }
    bool visibleSettingRow(const SettingRow& row)const{
        const std::string_view extKey=row.key;
        if(extKey.starts_with("cine"))return lyra_camera::compatible();
        if(extKey.starts_with("extensionRepoPick"))return extKey.back()-'0'<extensionRepoCount_.load();
        if(extKey.starts_with("extension"))return true;
        if(!showSettingRow(row))return false;
        const std::string_view k=row.key;
        if(k.starts_with("holo")&&k!="holoEnabled"&&!lm_world3d::holoEnabled.load())return false;
        if(k=="holoResolution"&&globalVisualQuality_.load()!=3)return false;
        if(k.starts_with("lyricExpressive")&&k!="lyricExpressiveStyle"&&!lm_world3d::lyricExpressiveStyle.load())return false;
        if(row.page==17||row.page==18||row.page==19){if(k.starts_with("ambient")&&k!="ambientEnvironment"&&k!="ambientStyle"&&k!="ambientComposition"&&!lm_world3d::ambientEnvironment.load())return false;
            if((k=="ambientStars"||k=="ambientPetals"||k=="ambientFireflies"||k=="ambientAurora"||k=="ambientDust"||k=="ambientSpiritLights")&&lm_world3d::ambientStyle.load()!=8)return false;
            if(k.starts_with("ambientTrail")&&k!="ambientTrails"&&!lm_world3d::ambientMusicalTrails.load())return false;
            if(k.starts_with("ambientAstronomy")&&k!="ambientAstronomyMode"&&lm_world3d::ambientAstronomyMode.load()==1)return false;
            if((k=="ambientAuroraMode"||k.starts_with("ambientRealAurora")||k=="ambientAuroraRadius"||k=="ambientAuroraAltitude"||k=="ambientAuroraHeight"||k=="ambientAuroraSpeed"||k=="ambientAuroraBrightness"||k=="ambientAuroraLayers"||k=="ambientAuroraStabilizer"||k=="ambientAuroraContinuity"||k=="ambientAuroraColor"||k=="ambientMusicAurora")&&!lm_world3d::ambientAuroraEnabled.load())return false;
            if(k.starts_with("ambientRealAurora")&&lm_world3d::ambientAuroraMode.load()==1)return false;
            if((k=="ambientAuroraRadius"||k=="ambientAuroraAltitude"||k=="ambientAuroraHeight"||k=="ambientAuroraSpeed"||k=="ambientAuroraBrightness"||k=="ambientAuroraLayers"||k=="ambientAuroraStabilizer"||k=="ambientAuroraContinuity"||k=="ambientAuroraColor"||k=="ambientMusicAurora")&&lm_world3d::ambientAuroraMode.load()==0)return false;
            if(k.starts_with("ambientGround")&&k!="ambientGround"&&!lm_world3d::ambientGround.load())return false;
            if((k=="ambientGroundLayers"||k=="ambientGroundGlow"||k=="ambientGroundPlacement"||k=="ambientGroundFadeDistance")&&lm_world3d::ambientGroundStyle.load()<16)return false;
            if(k=="ambientGroundFadeDistance"&&!lm_world3d::ambientGroundPlacement.load())return false;}
        if(row.page==16){const int track=lm_world3d::lyricTrackingMode.load();if(track==3)return false;if(track!=2&&(k=="lyricV4Style"||k=="lyricV5Cone"||k=="lyricV5Angle"||k=="lyricV5Depth"||k=="lyricV5VerticalSpread"||k=="lyricV5Spacing"||k=="lyricV5Cinematic"||k=="lyricV5Guardian"||k=="lyricV5Scale"||k=="lyricV5Height"||k=="lyricV5Dynamic"||k=="lyricV5Time"||k=="lyricV5Max"||k=="lyricV4Distance"||k=="lyricV4TravelTime"))return false;}
        if((k=="hudInactiveOpacity"||k=="hudHighlightMs"||k=="hudKaraokeStyle")&&!hudFullKaraoke_)return false;
        if(k=="hudHighlightMs"&&hudKaraokeStyle_!=1&&hudKaraokeStyle_<3)return false;
        if(k.starts_with("hudCapsule")&&!(hudFullKaraoke_&&hudKaraokeStyle_>=3))return false;
        if(k.starts_with("hudCapsuleWord")&&hudKaraokeStyle_!=3)return false;
        if(hudFullKaraoke_&&hudKaraokeStyle_>=3&&
           (k=="hudLyricWidth"||k=="hudLyricWrap"||k=="hudContextLyrics"||k=="hudLyricAlign"||
            k=="hudLyricMotion"||k=="hudLyricSlide"||k=="hudLyricExitMs"||k=="hudLyricEmphasis"||
            k=="hudLyricMaxChars"||k=="hudLyricBackdrop"||k=="hudLyricCorner"||k=="hudLyricReadingGap"))return false;
        if((k=="hudLyricX"||k=="hudLyricY"||k=="hudLyricAlign")&&!hudLyricFree_)return false;
        if(k=="hudLyricPosition"&&hudLyricFree_)return false;
        if((k=="hudLyricReadingGap"||k=="hudLyricReadingSize")&&!hudLyricRomanized_)return false;
        if(settingsAdvancedMode_)return true;
        static constexpr std::string_view basic[]={"lyricExpressiveStyle","lyricExpressiveStrength","lyricExpressiveReactive","lyricExpressiveWords","holoResolution","holoCinematicMode","holoEnabled","holoStyle","holoAlways","holoIntro","holoStay","holoFacing","holoSize","holoDistance","holoHeight","holoOpacity","holoGlow","holoDuration","holoReactive","ambientLivingWind","ambientLivingAdaptive","ambientFireflyIntensity","ambientPetalIntensity","ambientStardustIntensity","ambientSpiritIntensity","ambientSpiritLights","ambientHalo","ambientStream","ambientHaloMode","ambientStreamMode","resonanceEnabled","resonanceMode","lyricPlacementStyle","lyricScaleMode","lyricScaleAll","lyricScaleFirst","lyricScaleBack","lyricScaleFront","lyricDistanceMode","lyricDistanceAll","lyricDistanceFirst","lyricDistanceBack","lyricDistanceFront","lyricSpacing","ambientAuroraMode","ambientEnvironment","specialEnvEnabled","ambientStyle","ambientComposition","settingsAdvancedMode","audioQuality","crossfade","crossfadeSeconds","normalization","eqPreset","immersiveSound","immersiveMode","lyricSource","lyricSmartPrefetch","lyricsOffset","romanizeLyrics","lyric3dRomanized","discordPresence","discordCover","discordProgress","discordActivityType","worldLyrics3D","worldFont","lyricLayoutMode","lyricTrackingMode","lyricGlobalScale","lyricDistance","otherDistance","lyricAnimationStyle","lyricV3Enabled","lyricFlightPreset","lyricFlightStabilizer","lyricV5Debug","lyricFxColorMode","lyricFxGlow","lyricFxIntensity","lyricQualityProfile","lyricIntensityPreset","hud","hudTheme","hudSize","hudX","hudY","hudLyrics","hudLyricFree","hudLyricPosition","hudLyricX","hudLyricY","hudLyricAlign","hudLyricSize","hudLyricOpacity","hudLyricColor","hudLyricBackdrop","hudLyricMotion","hudLyricWrap","hudLyricWidth","hudCapsuleLength","hudCapsuleHeight","hudCapsuleOverflow","hudCapsuleIntensity","hudCapsuleWeight","hudCapsuleWordHeight","hudCapsuleWordOpacity","hudCapsuleWordColor","lyricFlightAnimStrength","lyricFlightFxStrength","lyricContinuityMs","lyricUniversalStabilizer","lyricAdaptiveDamping","lyricVocalExpression","lyricDirectorMode","hudLyricTransition","hudHighlightMs","hudLyricRomanized","hudFullKaraoke","hudKaraokeStyle","hudContextLyrics","hudPresetSlot","hudPresetSave","hudPresetApply","hudPresetDelete","menuRenderer","performanceMode","uiQualityMode","engineProfile","discoveryMode","lyricIntro","lyricEnding","lyricInstrumentStyle","lyricBeats"};
        return std::find(std::begin(basic),std::end(basic),k)!=std::end(basic);
    }
    int quickValue(const SettingRow& row){
        const std::string_view extensionKey=row.key;
        if(extensionKey.starts_with("extensionToggle"))return remembered(("extensionEnabled"+std::string(1,extensionKey.back())).c_str(),"false")=="true";
        if(extensionKey.starts_with("extensionStream"))return remembered(("extensionStreamEnabled"+std::string(1,extensionKey.back())).c_str(),"false")=="true";
        if(extensionKey.starts_with("extensionPriority"))return extensionPriority(extensionKey.back()-'0');
        if(extensionKey.starts_with("extension"))return 0;
        const std::string_view k=row.key;
        if(k=="hud"){std::lock_guard lock(mu_);return hud_;}
        if(k=="worldLyrics3D")return worldLyrics3D_;
        if(k=="lyricExpressiveStyle")return lm_world3d::lyricExpressiveStyle.load();
        if(k=="lyricExpressiveStrength")return lm_world3d::lyricExpressiveStrength.load();
        if(k=="lyricExpressiveReactive")return lm_world3d::lyricExpressiveReactive.load();
        if(k=="lyricExpressiveWords")return lm_world3d::lyricExpressiveWords.load();
        if(k=="holoResolution")return lm_world3d::holoResolution.load();
        if(k=="holoCinematicMode")return lm_world3d::holoCinematicMode.load();
        if(k=="holoEnabled")return lm_world3d::holoEnabled.load();
        if(k=="holoStyle")return lm_world3d::holoStyle.load();
        if(k=="holoAlways")return lm_world3d::holoAlways.load();
        if(k=="holoIntro")return lm_world3d::holoIntro.load();
        if(k=="holoStay")return lm_world3d::holoStay.load();
        if(k=="holoFacing")return lm_world3d::holoFacing.load();
        if(k=="holoSize")return lm_world3d::holoSize.load();
        if(k=="holoDistance")return lm_world3d::holoDistance.load();
        if(k=="holoHeight")return lm_world3d::holoHeight.load();
        if(k=="holoOpacity")return lm_world3d::holoOpacity.load();
        if(k=="holoGlow")return lm_world3d::holoGlow.load();
        if(k=="holoDuration")return lm_world3d::holoDuration.load();
        if(k=="holoReactive")return lm_world3d::holoReactive.load();

        if(k=="lyricTrailFollow")return lm_world3d::lyricTrailFollow;
        if(k=="audioProfile")return lm_world3d::audioProfile;
        if(k=="audioBassSensitivity")return lm_world3d::audioBassSensitivity;
        if(k=="audioMidSensitivity")return lm_world3d::audioMidSensitivity;
        if(k=="audioTrebleSensitivity")return lm_world3d::audioTrebleSensitivity;
        if(k=="audioBeatStrength")return lm_world3d::audioBeatStrength;
        if(k=="audioPulse")return lm_world3d::audioPulse;
        if(k=="audioBounce")return lm_world3d::audioBounce;
        if(k=="audioGlow")return lm_world3d::audioGlow;
        if(k=="audioSplit")return lm_world3d::audioSplit;
        if(k=="audioParticles")return lm_world3d::audioParticles;
        if(k=="audioTrail")return lm_world3d::audioTrail;
        if(k=="audioWave")return lm_world3d::audioWave;
        if(k=="lyricBeats")return lm_world3d::experimentalBeats;
        if(k=="menuRenderer")return modernMenu_?1:0;
        if(k=="normalization")return normalization_;
        if(k=="ambientReactive")return ambientReactive_;
        if(k=="lyricsPreset")return lyricsPreset_;
        if(k=="lyricsOffset")return songLyricOffset_;
        if(k=="lyricSource")return lyricPreferred_;
        if(k=="audioQuality")return audioQuality_;
        if(k=="eqPreset")return eqPreset_;
        if(k.starts_with("eqBand")){try{int n=std::stoi(std::string(k.substr(6)));if(n>=0&&n<10)return eqBands_[n];}catch(...){}return 0;}
        if(k=="engineWarmup")return engineWarmup_;
        if(k=="asyncPreparation")return asyncPreparation_;
        if(k=="smartPrefetch")return smartPrefetch_;
        if(k=="embeddedMedia3")return embeddedMedia3_;
        if(k=="embeddedEngine")return embeddedEnabled_;
        if(k=="engineProfile")return engineProfile_;
        if(k=="discoveryMode")return discoveryMode_;
        if(k=="performanceMode")return adaptivePerformance_;
        if(k=="performanceDiagnostics")return lyra_perf::enabled.load();
        if(k=="performanceReport")return 0;
        if(k=="globalVisualQuality")return globalVisualQuality_;
        if(k=="uiQualityMode")return uiQualityMode_;
        if(k=="crossfade")return crossfade_;
        if(k=="crossfadeSeconds")return crossfadeSeconds_;
        if(k=="immersiveSound")return immersiveSound_;
        if(k=="immersiveMode")return immersiveMode_;
        if(k=="compactUi")return compactUi_;
        if(k=="romanizeLyrics")return romanizeLyrics_;
        if(k=="lyric3dRomanized")return lyric3dRomanized_;
        if(k=="keybindToast")return keybindToast_;
        if(k=="keybindTestMode")return keybindTestMode_;
        if(k=="discordPresence")return discordPresence_;
        if(k=="discordCover")return discordCover_;
        if(k=="discordProgress")return discordProgress_;
        if(k=="discordActivityType")return discordActivityType_;
        if(k=="animation")return animation_;
        if(k=="hudLyrics")return hudLyrics_;
        if(k=="hudLyricFree")return hudLyricFree_;
        if(k=="hudLyricX")return hudLyricX_;
        if(k=="hudLyricY")return hudLyricY_;
        if(k=="hudLyricSize")return hudLyricSize_;
        if(k=="hudLyricOpacity")return hudLyricOpacity_;
        if(k=="hudLyricAlign")return hudLyricAlign_;
        if(k=="hudLyricColor")return hudLyricColor_;
        if(k=="hudLyricBackdrop")return hudLyricBackdrop_;
        if(k=="hudLyricOutline")return hudLyricOutline_;
        if(k=="hudShowCover")return hudShowCover_;
        if(k=="hudShowArtist")return hudShowArtist_;
        if(k=="hudShowProgress")return hudShowProgress_;
        if(k=="lyricFlightStabilizer")return lm_world3d::lyricFlightStabilizer.load();
        if(k=="hudLyricRomanized")return hudLyricRomanized_;
        if(k=="hudLyricReadingSize")return hudLyricReadingSize_;
        if(k=="hudLyricTransition")return hudLyricTransition_;
        if(k=="hudLyricSlide")return hudLyricSlide_;
        if(k=="hudLyricMaxChars")return hudLyricMaxChars_;
        if(k=="hudLyricCorner")return hudLyricCorner_;
        if(k=="hudShowEqualizer")return hudShowEqualizer_;
        if(k=="hudPanelOpacity")return hudPanelOpacity_;
        if(k=="lyricFlightPreset")return lm_world3d::lyricFlightPreset.load();
        if(k=="hudLyricReadingGap")return hudLyricReadingGap_;
        if(k=="hudLyricMotion")return hudLyricMotion_;
        if(k=="lyricFlightVerticalDamping")return lm_world3d::lyricFlightVerticalDamping.load();
        if(k=="lyricFlightTurnDamping")return lm_world3d::lyricFlightTurnDamping.load();
        if(k=="lyricFlightDepthDamping")return lm_world3d::lyricFlightDepthDamping.load();
        if(k=="lyricElytraBoost")return lm_world3d::lyricElytraBoost.load();
        if(k=="hudCapsuleWordHeight")return hudCapsuleWordHeight_;
        if(k=="hudCapsuleWordOpacity")return hudCapsuleWordOpacity_;
        if(k=="hudCapsuleWordColor")return hudCapsuleWordColor_;
        if(k=="lyricFlightAnimStrength")return lm_world3d::lyricFlightAnimStrength;
        if(k=="lyricFlightFxStrength")return lm_world3d::lyricFlightFxStrength;
        if(k=="lyricContinuityMs")return lm_world3d::lyricContinuityMs;
        if(k=="lyricDirectorMode")return lm_world3d::lyricDirectorMode;
        if(k=="hudCapsuleWeight")return hudCapsuleWeight_;
        if(k=="lyricSpatialVariation")return lm_world3d::lyricSpatialVariation;
        if(k=="lyricSpatialWordScale")return lm_world3d::lyricSpatialWordScale;
        if(k=="lyricSpatialRotation")return lm_world3d::lyricSpatialRotation;
        if(k=="lyricSpatialDepth")return lm_world3d::lyricSpatialDepth;
        if(k=="lyricSpatialSpread")return lm_world3d::lyricSpatialSpread;
        if(k=="lyricSmartLifetime")return lm_world3d::lyricSmartLifetime;
        if(k=="lyricSmartPrefetch")return lyricSmartPrefetch_;
        if(k=="lyricUniversalStabilizer")return lm_world3d::lyricUniversalStabilizer;
        if(k=="lyricAdaptiveDamping")return lm_world3d::lyricAdaptiveDamping;
        if(k=="lyricVocalExpression")return lm_world3d::lyricVocalExpression;
        if(k=="lyricExpressionStrength")return lm_world3d::lyricExpressionStrength;
        if(k=="lyricReactiveGlow")return lm_world3d::lyricReactiveGlow;
        if(k=="lyricReactiveStardust")return lm_world3d::lyricReactiveStardust;
        if(k=="lyricReactiveTrail")return lm_world3d::lyricReactiveTrail;
        if(k=="lyricAdaptiveQuality")return lm_world3d::lyricAdaptiveQuality;
        if(k=="lyricQualityProfile")return lm_world3d::lyricQualityProfile;
        if(k=="lyricFrequencyWave")return lm_world3d::lyricFrequencyWave;
        if(k=="lyricThirdStabilization")return lm_world3d::lyricThirdStabilization;
        if(k=="lyricScreenFraming")return lm_world3d::lyricScreenFraming;
        if(k=="hudCapsuleLength")return hudCapsuleLength_;
        if(k=="hudCapsuleHeight")return hudCapsuleHeight_;
        if(k=="hudCapsuleOverflow")return hudCapsuleOverflow_;
        if(k=="hudCapsuleIntensity")return hudCapsuleIntensity_;
        if(k=="hudCapsuleMusic")return hudCapsuleMusic_;
        if(k=="hudLyricWidth")return hudLyricWidth_;
        if(k=="hudLyricPadding")return hudLyricPadding_;
        if(k=="hudLyricWrap")return hudLyricWrap_;
        if(k=="hudLyricExitMs")return hudLyricExitMs_;
        if(k=="hudLyricEmphasis")return hudLyricEmphasis_;
        if(k=="hudFullKaraoke")return hudFullKaraoke_;
        if(k=="hudInactiveOpacity")return hudInactiveOpacity_;
        if(k=="hudHighlightMs")return hudHighlightMs_;
        if(k=="hudKaraokeStyle")return hudKaraokeStyle_;
        if(k=="settingsAdvancedMode")return settingsAdvancedMode_;
        if(k=="uiLanguage")return uiLanguage_;
        if(k=="hudContextLyrics")return hudContextLyrics_;
        if(k=="hudPresetSlot")return hudPresetSlot_;
        if(k=="hudPresetSave"||k=="hudPresetApply"||k=="hudPresetDelete")return 0;
        if(k=="hudLyricPosition")return hudLyricPosition_;
        if(k=="lyricDistance")return lm_world3d::lyricDistanceTenths;
        if(k=="lyricHeight")return lm_world3d::lyricHeightTenths;
        if(k=="lyricVerticalRange")return lm_world3d::lyricVerticalRangeTenths;
        if(k=="lyricPlacementStyle")return lm_lyrics_scale::placement(lm_world3d::lyricLayoutMode.load());
        if(k=="lyricScaleMode")return lm_world3d::lyricScaleMode;
        if(k=="lyricScaleAll")return lm_world3d::lyricScaleAll;
        if(k=="lyricScaleFirst")return lm_world3d::lyricScaleFirst;
        if(k=="lyricScaleBack")return lm_world3d::lyricScaleBack;
        if(k=="lyricScaleFront")return lm_world3d::lyricScaleFront;
        if(k=="lyricDistanceMode")return lm_world3d::lyricDistanceMode;
        if(k=="lyricDistanceAll")return lm_world3d::lyricDistanceAll;
        if(k=="lyricDistanceFirst")return lm_world3d::lyricDistanceFirst;
        if(k=="lyricDistanceBack")return lm_world3d::lyricDistanceBack;
        if(k=="lyricDistanceFront")return lm_world3d::lyricDistanceFront;
        if(k=="lyricGlobalScale")return lm_world3d::lyricGlobalScale;
        if(k=="lyricFontSize")return lm_world3d::lyricFontPercent;
        if(k=="lyricScatterFov")return lm_world3d::lyricScatterFov;
        if(k=="firstPlacement")return lm_world3d::firstPlacement;
        if(k=="otherDistance")return lm_world3d::otherDistanceTenths;
        if(k=="otherHeight")return lm_world3d::otherHeightTenths;
        if(k=="otherVerticalRange")return lm_world3d::otherVerticalRangeTenths;
        if(k=="otherFontSize")return lm_world3d::otherFontPercent;
        if(k=="otherArcSpread")return lm_world3d::otherArcSpread;
        if(k=="otherPlacement")return lm_world3d::otherPlacement;
        if(k=="worldFont")return worldFont_;
        if(k=="lyricAnimationStyle")return lm_world3d::lyricAnimationStyle;
        if(k=="lyricAnimationSpeed")return lm_world3d::lyricAnimationSpeed;
        if(k=="lyricMotionStrength")return lm_world3d::lyricMotionStrength;
        if(k=="lyricIdleMotion")return lm_world3d::lyricIdleMotion;
        if(k=="lyricExitAnimation")return lm_world3d::lyricExitAnimation;
        if(k=="lyricSmoothTransition")return lm_world3d::lyricSmoothTransition;
        if(k=="lyricPresetSlot")return lyricPresetSlot_;
        if(k=="lyricPresetSave"||k=="lyricPresetApply"||k=="lyricPresetDelete")return 0;
        if(k=="lyricIntensityPreset")return lm_world3d::lyricIntensityPreset;
        if(k=="lyricIntro")return lm_world3d::lyricIntro;
        if(k=="lyricIntroArtist")return lm_world3d::lyricIntroArtist;
        if(k=="lyricIntroStyle")return lm_world3d::lyricIntroStyle;
        if(k=="lyricIntroSeconds")return lm_world3d::lyricIntroSeconds;
        if(k=="lyricIntroPlacement")return lm_world3d::lyricIntroPlacement;
        if(k=="lyricInstrumentStyle")return lm_world3d::lyricInstrumentStyle;
        if(k=="lyricEnding")return lm_world3d::lyricEnding;
        if(k=="lyricEndingStyle")return lm_world3d::lyricEndingStyle;
        if(k=="lyricTransitionMs")return lm_world3d::lyricTransitionMs;
        if(k=="lyricPreview")return lm_world3d::lyricPreviewUntil.load()>lm_world3d::nowMs();
        if(k=="lyricTypography")return lm_world3d::lyricTypography;
        if(k=="lyricOutlineStrength")return lm_world3d::lyricOutlineStrength;
        if(k=="lyricV2Words")return lm_world3d::lyricV2Words;
        if(k=="lyricV2Chars")return lm_world3d::lyricV2Chars;
        if(k=="lyricV2Phrase")return lm_world3d::lyricV2Phrase;
        if(k=="lyricV2Next")return lm_world3d::lyricV2Next;
        if(k=="lyricV2PreviewOpacity")return lm_world3d::lyricV2PreviewOpacity;
        if(k=="lyricV2PreviewDistance")return lm_world3d::lyricV2PreviewDistance;
        if(k=="lyricV2PreviousOpacity")return lm_world3d::lyricV2PreviousOpacity;
        if(k=="lyricV2Lifetime")return lm_world3d::lyricV2Lifetime;
        if(k=="lyricV2Persistent")return lm_world3d::lyricV2Persistent;
        if(k=="lyricV5Cone")return lm_world3d::lyricV5Cone;
        if(k=="lyricV5Vertical")return lm_world3d::lyricV5Vertical;
        if(k=="lyricV5Glide")return lm_world3d::lyricV5Glide;
        if(k=="lyricV5Dynamic")return lm_world3d::lyricV5Dynamic;
        if(k=="lyricV5Time")return lm_world3d::lyricV5Time;
        if(k=="lyricV5Max")return lm_world3d::lyricV5Max;
        if(k=="lyricV5Angle")return lm_world3d::lyricV5Angle;
        if(k=="lyricV5Depth")return lm_world3d::lyricV5Depth;
        if(k=="lyricV5Height")return lm_world3d::lyricV5Height;
        if(k=="lyricV5VerticalSpread")return lm_world3d::lyricV5VerticalSpread;
        if(k=="lyricV5Spacing")return lm_world3d::lyricV5Spacing;
        if(k=="lyricV5Cinematic")return lm_world3d::lyricV5Cinematic;
        if(k=="lyricV5Guardian")return lm_world3d::lyricV5Guardian;
        if(k=="lyricV5Scale")return lm_world3d::lyricV5Scale;
        if(k=="lyricV5Debug")return lm_world3d::lyricV5Debug;
        if(k=="lyricV4Style")return lm_world3d::lyricV4Style;
        if(k=="lyricV4Forward")return lm_world3d::lyricV4Forward;
        if(k=="lyricV4TravelTime")return lm_world3d::lyricV4TravelTime;
        if(k=="lyricV4Distance")return lm_world3d::lyricV4Distance;
        if(k=="lyricV4Near")return lm_world3d::lyricV4Near;
        if(k=="lyricV4Spread")return lm_world3d::lyricV4Spread;
        if(k=="lyricV4Stability")return lm_world3d::lyricV4Stability;
        if(k=="lyricV3Enabled")return lm_world3d::lyricV3Enabled;
        if(k=="lyricV3Mode")return lm_world3d::lyricV3Mode;
        if(k=="lyricV3Sensitivity")return lm_world3d::lyricV3Sensitivity;
        if(k=="lyricV3Lag")return lm_world3d::lyricV3Lag;
        if(k=="lyricV3Prediction")return lm_world3d::lyricV3Prediction;
        if(k=="lyricV3Lead")return lm_world3d::lyricV3Lead;
        if(k=="lyricV3Readability")return lm_world3d::lyricV3Readability;
        if(k=="lyricV3Budget")return lm_world3d::lyricV3Budget;
        if(k=="lyricV3Compact")return lm_world3d::lyricV3Compact;
        if(k=="lyricV2Radius")return lm_world3d::lyricV2Radius;
        if(k=="lyricV2Motion")return lm_world3d::lyricV2Motion;
        if(k=="lyricV2Entrance")return lm_world3d::lyricV2Entrance;
        if(k=="lyricV2Idle")return lm_world3d::lyricV2Idle;
        if(k=="lyricV2Exit")return lm_world3d::lyricV2Exit;
        if(k=="lyricV2EntranceMs")return lm_world3d::lyricV2EntranceMs;
        if(k=="lyricV2IdleMs")return lm_world3d::lyricV2IdleMs;
        if(k=="lyricV2ExitMs")return lm_world3d::lyricV2ExitMs;
        if(k=="lyricV2EntranceStrength")return lm_world3d::lyricV2EntranceStrength;
        if(k=="lyricV2IdleStrength")return lm_world3d::lyricV2IdleStrength;
        if(k=="lyricV2ExitStrength")return lm_world3d::lyricV2ExitStrength;
        if(k=="lyricV2HoldMs")return lm_world3d::lyricV2HoldMs;
        if(k=="lyricV2WordSize")return lm_world3d::lyricV2WordSize;
        if(k=="lyricV2Rotation")return lm_world3d::lyricV2Rotation;
        if(k=="lyricV2Shake")return lm_world3d::lyricV2Shake;
        if(k=="lyricV2Pulse")return lm_world3d::lyricV2Pulse;
        if(k=="lyricV2Echo")return lm_world3d::lyricV2Echo;
        if(k=="lyricV2Glitch")return lm_world3d::lyricV2Glitch;
        if(k=="lyricV2Glow")return lm_world3d::lyricV2Glow;
        if(k=="lyricV2Director")return lm_world3d::lyricV2Director;
        if(k=="lyricV2Preset")return lm_world3d::lyricV2Preset;
        if(k=="lyricAroundPlayer")return lm_world3d::lyricAroundPlayer;
        if(k=="lyricFocusMode")return lm_world3d::lyricFocusMode;
        if(k=="lyricFocusStrength")return lm_world3d::lyricFocusStrength;
        if(k.starts_with("cine"))return lyra_camera::get(k);
        if(k=="ambientEnvironment")return lm_world3d::ambientEnvironment;
        if(k=="ambientStyle")return lm_world3d::ambientStyle;
        if(k=="ambientIntensity")return lm_world3d::ambientIntensity;
        if(k=="ambientGround")return lm_world3d::ambientGround;
        if(k=="ambientGroundLayers")return lm_world3d::ambientGroundLayers;
        if(k=="ambientGroundGlow")return lm_world3d::ambientGroundGlow;
        if(k=="ambientGroundFadeDistance")return lm_world3d::ambientGroundFadeDistance;
        if(k=="ambientGroundPlacement")return lm_world3d::ambientGroundPlacement;
        if(k=="ambientGroundStyle")return lm_world3d::ambientGroundStyle;
        if(k=="ambientComposition")return lyra_sky::compositionId(lm_world3d::ambientComposition());
        if(k=="ambientGroundMix")return lm_world3d::ambientGroundMix;
        if(k=="ambientAdaptiveGround")return lm_world3d::ambientAdaptiveGround;
        if(k=="ambientGroundOffset")return lm_world3d::ambientGroundOffset;
        if(k=="ambientColorSeconds")return lm_world3d::ambientColorSeconds;
        if(k=="ambientGroundHeight")return lm_world3d::ambientGroundHeight;
        if(k=="ambientGroundThickness")return lm_world3d::ambientGroundThickness;
        if(k=="ambientGroundRotation")return lm_world3d::ambientGroundRotation;
        if(k=="ambientGroundBeat")return lm_world3d::ambientGroundBeat;
        if(k=="ambientAuroraStabilizer")return lm_world3d::ambientAuroraStabilizer;
        if(k=="ambientAuroraContinuity")return lm_world3d::ambientAuroraContinuity;
        if(k=="ambientMotionStabilizer")return lm_world3d::ambientMotionStabilizer;
        if(k=="ambientLyricsProtection")return lm_world3d::ambientLyricsProtection;
        if(k=="ambientGroundHideWater")return lm_world3d::ambientGroundHideWater;
        if(k=="ambientGroundHideGlide")return lm_world3d::ambientGroundHideGlide;
        if(k=="ambientGroundHideFlight")return lm_world3d::ambientGroundHideFlight;
        if(k=="ambientSmoothQuality")return lm_world3d::ambientSmoothQuality;
        if(k=="ambientFlightAura")return lm_world3d::ambientFlightAura;
        if(k=="ambientMusicalTrails")return lm_world3d::ambientMusicalTrails.load();
        if(k=="ambientTrailCount")return lm_world3d::ambientTrailCount.load();
        if(k=="ambientTrailRadius")return lm_world3d::ambientTrailRadius.load();
        if(k=="ambientTrailLength")return lm_world3d::ambientTrailLength.load();
        if(k=="ambientTrailSize")return lm_world3d::ambientTrailSize.load();
        if(k=="ambientTrailSpeed")return lm_world3d::ambientTrailSpeed.load();
        if(k=="ambientTrailIntensity")return lm_world3d::ambientTrailIntensity.load();
        if(k=="ambientTrails")return lm_world3d::ambientTrails;
        if(k=="ambientDensity")return lm_world3d::ambientDensity;
        if(k=="ambientRadius")return lm_world3d::ambientRadius;
        if(k=="ambientAuroraMode")return lm_world3d::ambientAuroraMode;
        if(k=="ambientRealAuroraIntensity")return lm_world3d::ambientRealAuroraIntensity;
        if(k=="ambientRealAuroraThickness")return lm_world3d::ambientRealAuroraThickness;
        if(k=="ambientRealAuroraLength")return lm_world3d::ambientRealAuroraLength;
        if(k=="ambientRealAuroraWidth")return lm_world3d::ambientRealAuroraWidth;
        if(k=="ambientRealAuroraSpeed")return lm_world3d::ambientRealAuroraSpeed;
        if(k=="ambientRealAuroraWave")return lm_world3d::ambientRealAuroraWave;
        if(k=="ambientRealAuroraRays")return lm_world3d::ambientRealAuroraRays;
        if(k=="ambientRealAuroraLayers")return lm_world3d::ambientRealAuroraLayers;
        if(k=="ambientRealAuroraGlow")return lm_world3d::ambientRealAuroraGlow;
        if(k=="ambientRealAuroraOpacity")return lm_world3d::ambientRealAuroraOpacity;
        if(k=="ambientRealAuroraColor")return lm_world3d::ambientRealAuroraColor;
        if(k=="ambientRealAuroraMusic")return lm_world3d::ambientRealAuroraMusic;
        if(k=="ambientRealAuroraVolume")return lm_world3d::ambientRealAuroraVolume;
        if(k=="ambientEnvironmentStable")return lm_world3d::ambientEnvironmentStable;
        if(k=="ambientDeepSpaceMode")return lm_world3d::ambientDeepSpaceMode;
        if(k=="ambientMeteorMode")return lm_world3d::ambientMeteorMode;
        if(k=="ambientAstronomyMode")return lm_world3d::ambientAstronomyMode;
        if(k=="ambientAstronomyTime")return lm_world3d::ambientAstronomyTime;
        if(k=="ambientAstronomyLatitude")return lm_world3d::ambientAstronomyLatitude;
        if(k=="ambientAstronomyLongitude")return lm_world3d::ambientAstronomyLongitude;
        if(k=="ambientAstronomyMilkyWay")return lm_world3d::ambientAstronomyMilkyWay;
        if(k=="ambientAstronomyNames")return lm_world3d::ambientAstronomyNames;
        if(k=="ambientAstronomyLines")return lm_world3d::ambientAstronomyLines;
        if(k=="ambientAstronomyLineThickness")return lm_world3d::ambientAstronomyLineThickness;
        if(k=="ambientAstronomyLineOpacity")return lm_world3d::ambientAstronomyLineOpacity;
        if(k=="ambientAstronomyBrightness")return lm_world3d::ambientAstronomyBrightness;
        if(k=="ambientRealAuroraSeed")return lm_world3d::ambientRealAuroraSeed;
        if(k=="ambientRealAuroraDistance")return lm_world3d::ambientRealAuroraDistance;
        if(k=="ambientRealAuroraAltitude")return lm_world3d::ambientRealAuroraAltitude;
        if(k=="ambientRealAuroraHeight")return lm_world3d::ambientRealAuroraHeight;
        if(k=="ambientRealAuroraDensity")return lm_world3d::ambientRealAuroraDensity;
        if(k=="ambientAuroraRadius")return lm_world3d::ambientAuroraRadius;
        if(k=="ambientSpread")return lm_world3d::ambientSpread;
        if(k=="ambientSize")return lm_world3d::ambientSize;
        if(k=="ambientGroundRadius")return lm_world3d::ambientGroundRadius;
        if(k=="resonanceEnabled")return lyra_music_signal::resonanceEnabled.load();
        if(k=="resonanceMode")return lyra_music_signal::resonanceMode.load();
        if(k=="resonanceSensitivity")return lyra_music_signal::resonanceSensitivity.load();
        if(k=="resonanceIntensity")return lyra_music_signal::resonanceIntensity.load();
        if(k=="resonanceSmoothing")return lyra_music_signal::resonanceSmoothing.load();
        if(k=="resonanceBalance")return lyra_music_signal::resonanceBalance.load();
        if(k=="ambientReactivity")return lm_world3d::ambientReactivity;
        if(k=="ambientMusicMode")return lm_world3d::ambientMusicMode.load();
        if(k=="ambientAtmosphereDirector")return lm_world3d::ambientAtmosphereDirector.load();
        if(k=="ambientAtmosphereStrength")return lm_world3d::ambientAtmosphereStrength.load();
        if(k=="ambientBeatWaves")return lm_world3d::ambientBeatWaves.load();
        if(k=="ambientMusicStrength")return lm_world3d::ambientMusicStrength.load();
        if(k=="ambientMusicSensitivity")return lm_world3d::ambientMusicSensitivity.load();
        if(k=="ambientMusicSmoothing")return lm_world3d::ambientMusicSmoothing.load();
        if(k=="ambientMusicAurora")return lm_world3d::ambientMusicEffect[0].load();
        if(k=="ambientMusicNebula")return lm_world3d::ambientMusicEffect[1].load();
        if(k=="ambientMusicMeteor")return lm_world3d::ambientMusicEffect[2].load();
        if(k=="ambientMusicConstellation")return lm_world3d::ambientMusicEffect[3].load();
        if(k=="ambientMusicHalo")return lm_world3d::ambientMusicEffect[4].load();
        if(k=="ambientMusicStream")return lm_world3d::ambientMusicEffect[5].load();
        if(k=="ambientMusicGround")return lm_world3d::ambientMusicEffect[6].load();
        if(k=="ambientGlow")return lm_world3d::ambientGlow;
        if(k=="ambientStars")return lm_world3d::ambientStars;
        if(k=="ambientPetals")return lm_world3d::ambientPetals;
        if(k=="ambientFireflies")return lm_world3d::ambientFireflies;
        if(k=="ambientAurora")return lm_world3d::ambientAurora;
        if(k=="ambientDust")return lm_world3d::ambientDust;
        if(k=="ambientAuroraColor")return lm_world3d::ambientEffectColor[0].load();
        if(k=="ambientNebulaColor")return lm_world3d::ambientEffectColor[1].load();
        if(k=="ambientMeteorColor")return lm_world3d::ambientEffectColor[2].load();
        if(k=="ambientConstellationColor")return lm_world3d::ambientEffectColor[3].load();
        if(k=="ambientHaloColor")return lm_world3d::ambientEffectColor[4].load();
        if(k=="ambientStreamColor")return lm_world3d::ambientEffectColor[5].load();
        if(k=="ambientGroundColor")return lm_world3d::ambientEffectColor[6].load();
        if(k=="ambientColorMode")return lm_world3d::ambientColorMode;
        if(k=="ambientVibrancy")return lm_world3d::ambientVibrancy;
        if(k=="ambientSaturation")return lm_world3d::ambientSaturation;
        if(k=="ambientBrightness")return lm_world3d::ambientBrightness;
        if(k=="ambientAuroraEnabled")return lm_world3d::ambientAuroraEnabled;
        if(k=="ambientAuroraHeight")return lm_world3d::ambientAuroraHeight;
        if(k=="ambientAuroraSpeed")return lm_world3d::ambientAuroraSpeed;
        if(k=="ambientAuroraBrightness")return lm_world3d::ambientAuroraBrightness;
        if(k=="ambientAuroraLayers")return lm_world3d::ambientAuroraLayers;
        if(k=="ambientNebula")return lm_world3d::ambientNebula;
        if(k=="ambientMeteor")return lm_world3d::ambientMeteor;
        if(k=="ambientConstellation")return lm_world3d::ambientConstellation;
        if(k=="ambientHaloMode")return lm_world3d::ambientHaloMode.load();
        if(k=="ambientHaloLayers")return lm_world3d::ambientHaloLayers.load();
        if(k=="ambientHaloWidth")return lm_world3d::ambientHaloWidth.load();
        if(k=="ambientStreamMode")return lm_world3d::ambientStreamMode.load();
        if(k=="ambientStreamLayers")return lm_world3d::ambientStreamLayers.load();
        if(k=="ambientStreamWidth")return lm_world3d::ambientStreamWidth.load();
        if(k=="ambientHalo")return lm_world3d::ambientHalo;
        if(k=="ambientStream")return lm_world3d::ambientStream;
        if(k=="ambientSkyAltitude")return lm_world3d::ambientSkyAltitude;
        if(k=="ambientSkyEnvironment")return lm_world3d::ambientSkyEnvironment;
        if(k=="ambientLivingWind")return lm_world3d::ambientLivingWind.load();
        if(k=="specialEnvEnabled")return specialEnvEnabled_.load();
        if(k=="specialAnchorMode")return lm_world3d::specialAnchorMode.load();
        if(k=="specialFollowDistance")return lm_world3d::specialFollowDistance.load();
        if(k=="specialFestivity")return lm_world3d::specialFestivity.load();
        if(k=="specialGlowLuxury")return lm_world3d::specialGlowLuxury.load();
        if(k=="specialIntro")return lm_world3d::specialIntro.load();
        if(k=="specialChorusMoment")return lm_world3d::specialChorusMoment.load();
        if(k=="specialFloorReflection")return lm_world3d::specialFloorReflection.load();
        if(k=="specialCoverColor")return lm_world3d::specialCoverColor.load();
        if(k=="specialAnimSpeed")return lm_world3d::specialAnimSpeed.load();
        if(k=="specialDomain")return lm_world3d::specialDomain.load();
        // Beta6: untouched sliders display the per-quality default for
        // the nominal scene tier (globalVisualQuality presets/Custom
        // resolve through lyricQualityProfile/lyricFxQuality; the
        // render diagnostics report the adaptive tier actually used).
        if(k=="specialDomainRadius"||k=="specialHeroDistance"){
            const bool radius=k=="specialDomainRadius";
            const int stored=radius?lm_world3d::specialDomainRadius.load()
                                   :lm_world3d::specialHeroDistance.load();
            const int userSet=radius
                ?lm_world3d::specialDomainRadiusUserSet.load()
                :lm_world3d::specialHeroDistanceUserSet.load();
            if(userSet)return stored;
            const int tier=lm_lyrics_fx::qualityTier(
                lm_world3d::lyricQualityProfile.load(),
                lm_world3d::lyricFxQuality.load());
            return lyra_special::qualityDefaultPct(tier);
        }
        if(k=="specialPerimeterWave")return lm_world3d::specialPerimeterWave.load();
        if(k=="specialFootsteps")return lm_world3d::specialFootsteps.load();
        if(k=="specialEnvPreview"){const auto snap=lm_world3d::specialSnapshot();return snap.preview?snap.index+1:0;}
        {int spField=0;const int spEnv=parseSpecialKey(k,spField);if(spEnv>=0)return lm_world3d::specialGetSetting(spEnv,spField);}
        if(k=="ambientAutoTheme")return ambientAutoTheme_.load();
        if(k=="ambientCaveTheme")return ambientCaveTheme_.load();
        if(k=="ambientWaterTheme")return ambientWaterTheme_.load();
        if(k=="accentHue")return accentHue_.load();
        if(k=="cosmeticPresetSlot")return cosmeticPresetSlot_.load();
        if(k=="hudCardShape")return hudCardShape_.load();
        if(k=="ambientLivingBeat")return ambientLivingBeat_.load();
        if(k=="ambientCaveEnv")return ambientCaveEnv_.load();
        if(k=="ambientWaterEnv")return ambientWaterEnv_.load();
        if(k=="ambientNightEnv")return ambientNightEnv_.load();
        {int envField=0;const int envIndex=lyra_newenv::parseKey(k,envField);if(envIndex>=0)return lyra_newenv::get(envIndex,envField);}
        if(k=="ambientLivingAdaptive")return lm_world3d::ambientLivingAdaptive.load();
        if(k=="ambientFireflyIntensity")return lm_world3d::ambientFireflyIntensity.load();
        if(k=="ambientPetalIntensity")return lm_world3d::ambientPetalIntensity.load();
        if(k=="ambientStardustIntensity")return lm_world3d::ambientStardustIntensity.load();
        if(k=="ambientSpiritIntensity")return lm_world3d::ambientSpiritIntensity.load();
        if(k=="ambientSpiritLights")return lm_world3d::ambientSpiritLights.load();
        if(k=="ambientParticleSpeed")return lm_world3d::ambientParticleSpeed;
        if(k=="ambientParticleLifetime")return lm_world3d::ambientParticleLifetime;
        if(k=="ambientNebulaMix")return lm_world3d::ambientEffectMix[0];
        if(k=="ambientNebulaSpeed")return lm_world3d::ambientEffectSpeed[0];
        if(k=="ambientNebulaDensity")return lm_world3d::ambientEffectDensity[0];
        if(k=="ambientMeteorMix")return lm_world3d::ambientEffectMix[1];
        if(k=="ambientMeteorSpeed")return lm_world3d::ambientEffectSpeed[1];
        if(k=="ambientMeteorDensity")return lm_world3d::ambientEffectDensity[1];
        if(k=="ambientConstellationMix")return lm_world3d::ambientEffectMix[2];
        if(k=="ambientConstellationSpeed")return lm_world3d::ambientEffectSpeed[2];
        if(k=="ambientConstellationDensity")return lm_world3d::ambientEffectDensity[2];
        if(k=="ambientHaloMix")return lm_world3d::ambientEffectMix[3];
        if(k=="ambientHaloSpeed")return lm_world3d::ambientEffectSpeed[3];
        if(k=="ambientHaloDensity")return lm_world3d::ambientEffectDensity[3];
        if(k=="ambientStreamMix")return lm_world3d::ambientEffectMix[4];
        if(k=="ambientStreamSpeed")return lm_world3d::ambientEffectSpeed[4];
        if(k=="ambientStreamDensity")return lm_world3d::ambientEffectDensity[4];
        if(k=="ambientCelestialIntensity")return lm_world3d::ambientCelestialIntensity;
        if(k=="ambientAuroraAltitude")return lm_world3d::ambientAuroraAltitude;
        if(k=="ambientNebulaDepth")return lm_world3d::ambientNebulaDepth;
        if(k=="ambientNebulaHeight")return lm_world3d::ambientNebulaHeight;
        if(k=="ambientNebulaRadius")return lm_world3d::ambientNebulaRadius;
        if(k=="ambientNebulaSize")return lm_world3d::ambientNebulaSize;
        if(k=="ambientMeteorHeight")return lm_world3d::ambientMeteorHeight;
        if(k=="ambientMeteorRadius")return lm_world3d::ambientMeteorRadius;
        if(k=="ambientMeteorSize")return lm_world3d::ambientMeteorSize;
        if(k=="ambientConstellationHeight")return lm_world3d::ambientConstellationHeight;
        if(k=="ambientConstellationRadius")return lm_world3d::ambientConstellationRadius;
        if(k=="ambientConstellationSize")return lm_world3d::ambientConstellationSize;
        if(k=="ambientHaloHeight")return lm_world3d::ambientHaloHeight;
        if(k=="ambientHaloRadius")return lm_world3d::ambientHaloRadius;
        if(k=="ambientHaloSize")return lm_world3d::ambientHaloSize;
        if(k=="ambientStreamHeight")return lm_world3d::ambientStreamHeight;
        if(k=="ambientStreamRadius")return lm_world3d::ambientStreamRadius;
        if(k=="ambientStreamSize")return lm_world3d::ambientStreamSize;
        if(k=="lyricEnvironment")return lm_world3d::lyricEnvironment;
        if(k=="lyricLayoutMode")return lm_world3d::lyricLayoutMode;
        if(k=="lyricTrackingMode")return lm_world3d::lyricTrackingMode;
        if(k=="lyricSpacing")return lm_world3d::lyricSpacing;
        if(k=="lyricTrackingSmoothness")return lm_world3d::lyricTrackingSmoothness;
        if(k=="lyricSkyDarkness")return lm_world3d::lyricSkyDarkness;
        if(k=="lyricHoppingNote")return lm_world3d::lyricHoppingNote;
        if(k=="lyricAntiOverlap")return lm_world3d::lyricAntiOverlap;
        if(k=="lyricSmartDepth")return lm_world3d::lyricSmartDepth;
        if(k=="lyricFxColorMode")return lm_world3d::lyricFxColorMode;
        if(k=="lyricFxDirection")return lm_world3d::lyricFxDirection;
        if(k=="lyricFxSpeed")return lm_world3d::lyricFxSpeed;
        if(k=="lyricFxColorA")return lm_world3d::lyricFxColorA;
        if(k=="lyricFxColorB")return lm_world3d::lyricFxColorB;
        if(k=="lyricFxSmoothColor")return lm_world3d::lyricFxSmoothColor;
        if(k=="lyricFxGlow")return lm_world3d::lyricFxGlow;
        if(k=="lyricFxSplit")return lm_world3d::lyricFxSplit;
        if(k=="lyricFxParticles")return lm_world3d::lyricFxParticles;
        if(k=="lyricFxTrail")return lm_world3d::lyricFxTrail;
        if(k=="lyricFxIntensity")return lm_world3d::lyricFxIntensity;
        if(k=="lyricFxQuality")return lm_world3d::lyricFxQuality;
        if(k=="lyricPalette")return lm_world3d::lyricPalette;
        if(k=="worldTextScript")return worldTextScript_;
        if(k=="hudSize")return hudSize_;
        if(k=="hudX")return hudX_;
        if(k=="hudY")return hudY_;
        if(k=="hudTheme")return hudTheme_;
        return row.low;
    }
    bool touch(const pl::input::TouchEvent& e){
        const bool cinematicTap=enabled_&&(e.action==0||e.action==5)&&lyra_camera::hideHud();
        if(enabled_&&(e.action==0||e.action==5))lyra_camera::activity();
        if(cinematicTap)return false; // do not activate a hidden music HUD
        if(!enabled_||webVisible_||webStopping_)return false;
        // The primary music panel is always the proven preloader renderer.
        // Gameface/OreUI probing remains diagnostic and can never steal HUD taps.
        constexpr bool native=false;
        UI l=measure(hudSize_,hudX_,hudY_,panelTop_,compactUi_);
        reserveHudLyricSpace(l,hudLyrics_&&!hudLyricFree_,hudLyricPosition_);
        if(!l.ok())return false;
        bool opened,hud,settingsOpen,lyricsEnabled;int settingsPage;
        {std::lock_guard lock(mu_);opened=open_;hud=hud_;
            settingsOpen=settingsOpen_;settingsPage=settingsPage_;lyricsEnabled=lyricsOn_;}
        if(modernMenu_&&opened)return false;
        // Native Ore UI owns all full-panel input, but the original HUD stays
        // as its launcher. A short HUD tap changes the shared open state; the
        // next Gameface publish morphs the new panel open. No legacy panel is
        // allowed to capture touches while the native panel is visible.
        if(native){
            if(opened)return false;
            if(e.action==0||e.action==5){
                if(hud&&l.mini.contains(e.x,e.y)){
                    std::lock_guard lock(mu_);hudGesturePointers_.insert(e.pointerId);
                    pointerStartX_[e.pointerId]=e.x;pointerStartY_[e.pointerId]=e.y;
                    pointerDragged_.erase(e.pointerId);
                }
                return false;
            }
            bool tracked=false;
            {std::lock_guard lock(mu_);tracked=hudGesturePointers_.contains(e.pointerId);}
            if(!tracked)return false;
            if(e.action==2){
                std::lock_guard lock(mu_);
                const float sx=pointerStartX_.contains(e.pointerId)?pointerStartX_[e.pointerId]:e.x;
                const float sy=pointerStartY_.contains(e.pointerId)?pointerStartY_[e.pointerId]:e.y;
                if(std::hypot(e.x-sx,e.y-sy)>7.f*l.s)pointerDragged_.insert(e.pointerId);
                return false;
            }
            if(e.action==3){
                std::lock_guard lock(mu_);hudGesturePointers_.erase(e.pointerId);
                pointerStartX_.erase(e.pointerId);pointerStartY_.erase(e.pointerId);
                pointerDragged_.erase(e.pointerId);return false;
            }
            if(e.action==1||e.action==6){
                bool moved=false;
                {std::lock_guard lock(mu_);hudGesturePointers_.erase(e.pointerId);
                    moved=pointerDragged_.erase(e.pointerId)>0;
                    pointerStartX_.erase(e.pointerId);pointerStartY_.erase(e.pointerId);
                    if(!moved&&hud&&l.mini.contains(e.x,e.y)){
                        open_=true;settingsOpen_=false;typing_=false;
                        panelToggled_=std::chrono::steady_clock::now();
                    }}
                if(!moved&&hud&&l.mini.contains(e.x,e.y)){
                    __android_log_print(ANDROID_LOG_INFO,"LeviMusicOreUI","Legacy HUD requested native music menu");
                    lm_oreui::probe::requestOpen();
                    paint();return true;
                }
                return false;
            }
            return false;
        }
        const Rect hiddenLyricTarget=hudLyricFree_?Rect{std::clamp(l.w*hudLyricX_.load()*.01f-110*l.s,0.f,std::max(0.f,l.w-220*l.s)),std::clamp(l.h*hudLyricY_.load()*.01f-24*l.s,0.f,std::max(0.f,l.h-48*l.s)),220*l.s,48*l.s}:hudLyricTouchArea(l,hudLyricPosition_);
        const bool hiddenHudTarget=!hud&&lyricsEnabled&&hudLyrics_;
        // Android actions: DOWN=0, UP=1, MOVE=2, CANCEL=3,
        // POINTER_DOWN=5 and POINTER_UP=6. Only pointers that started on our
        // UI are consumed. A joystick pointer that predates opening the menu
        // must still reach Minecraft on UP/CANCEL so movement cannot stick.
        if(e.action==0||e.action==5){
            // A closed compact HUD is a gesture target, not an eagerly
            // captured button. Passing DOWN/MOVE through lets LeviLauncher's
            // Customize Controls overlay own a drag; a short release still
            // opens the music menu during normal play.
            if(!opened&&hud&&l.mini.contains(e.x,e.y)){
                std::lock_guard lock(mu_);hudGesturePointers_.insert(e.pointerId);
                pointerStartX_[e.pointerId]=e.x;pointerStartY_[e.pointerId]=e.y;
                pointerDragged_.erase(e.pointerId);return false;
            }
            const bool capture=opened||
                (hiddenHudTarget&&hiddenLyricTarget.contains(e.x,e.y));
            if(capture){std::lock_guard lock(mu_);menuPointers_.insert(e.pointerId);
                pointerStartY_[e.pointerId]=e.y;
                const bool playerLyrics=false; // Lyrics scrolling now belongs to its dedicated tab.
                if(playerLyrics)lyricPointers_.insert(e.pointerId);
                pointerStartPage_[e.pointerId]=settingsOpen_?settingsScroll_:
                    playerLyrics?playerLyricOffset_:page_;
                pointerDragged_.erase(e.pointerId);}
            return capture;
        }
        bool hudGesture=false;
        {std::lock_guard lock(mu_);hudGesture=hudGesturePointers_.contains(e.pointerId);}
        if(hudGesture){
            if(e.action==2){
                std::lock_guard lock(mu_);
                const float sx=pointerStartX_.contains(e.pointerId)?pointerStartX_[e.pointerId]:e.x;
                const float sy=pointerStartY_.contains(e.pointerId)?pointerStartY_[e.pointerId]:e.y;
                if(std::hypot(e.x-sx,e.y-sy)>7.f*l.s)pointerDragged_.insert(e.pointerId);
                return false;
            }
            if(e.action==3){
                std::lock_guard lock(mu_);hudGesturePointers_.erase(e.pointerId);
                pointerStartX_.erase(e.pointerId);pointerStartY_.erase(e.pointerId);
                pointerDragged_.erase(e.pointerId);return false;
            }
            if(e.action==1||e.action==6){
                bool moved=false;
                {std::lock_guard lock(mu_);hudGesturePointers_.erase(e.pointerId);
                    moved=pointerDragged_.erase(e.pointerId)>0;
                    pointerStartX_.erase(e.pointerId);pointerStartY_.erase(e.pointerId);}
                if(moved)return false;
                if(hud&&l.mini.contains(e.x,e.y)){
                    {std::lock_guard lock(mu_);open_=true;
                        panelToggled_=std::chrono::steady_clock::now();}
                    paint();return true;
                }
                return false;
            }
            return false;
        }
        bool captured=false;
        {std::lock_guard lock(mu_);captured=menuPointers_.contains(e.pointerId);}
        if(!captured)return false;
        if(e.action==2){
            bool changed=false;
            bool lyricDrag=false;
            {std::lock_guard lock(mu_);lyricDrag=lyricPointers_.contains(e.pointerId);}
            if(opened&&lyricDrag){
                std::lock_guard lock(mu_);
                const float start=pointerStartY_.contains(e.pointerId)?pointerStartY_[e.pointerId]:e.y;
                const int origin=pointerStartPage_.contains(e.pointerId)?pointerStartPage_[e.pointerId]:0;
                const float delta=start-e.y;
                if(std::abs(delta)>8*l.m)pointerDragged_.insert(e.pointerId);
                int active=-1;
                for(size_t i=0;i<lyrics_.size();++i){
                    if(lyrics_[i].ms>elapsed_)break;
                    active=int(i);
                }
                const int low=active<0?0:-active;
                const int high=active<0?std::max(0,int(lyrics_.size())-1):
                    std::max(0,int(lyrics_.size())-1-active);
                const int next=std::clamp(origin+int(std::round(delta/std::max(18.f,30*l.m))),low,high);
                changed=next!=playerLyricOffset_;playerLyricOffset_=next;
            }else if(opened){
                std::lock_guard lock(mu_);
                const float start=pointerStartY_.contains(e.pointerId)?pointerStartY_[e.pointerId]:e.y;
                const int origin=pointerStartPage_.contains(e.pointerId)?pointerStartPage_[e.pointerId]:page_;
                const float delta=start-e.y;
                if(std::abs(delta)>8*l.s)pointerDragged_.insert(e.pointerId);
                size_t count=0;
                if(settingsOpen_){
                    if(settingsPage_==5)count=keybindClassicCount;
                    else count=static_cast<size_t>(std::count_if(
                        quickSettings.begin(),quickSettings.end(),[&](const SettingRow& row){
                            return row.page==settingsPage_&&visibleSettingRow(row);
                        }));
                }else count=rightTab_==0?results_.size():rightTab_==1?queueTracks_.size():
                    rightTab_==2?lyrics_.size():
                    (libraryMode_==1?classicLibraryLocked().size():results_.size());
                const int visible=settingsOpen_?7:int(l.rows.size());
                const int next=lm_hud_layout::listPage(origin+int(std::round(delta/std::max(18.f,34*l.s))),count,size_t(visible));
                if(settingsOpen_){changed=next!=settingsScroll_;settingsScroll_=next;classicSettingScroll_[size_t(settingsPage_)]=next;}
                else {changed=next!=page_;page_=next;
                    if(changed&&rightTab_==2)lyricsAutoScroll_=false;
                    // Do not replay row-entry animations on every scroll step.
                    if(rightTab_==0&&catalogMore_&&!catalogBusy_&&!catalogQuery_.empty()&&page_+visible+3>=int(count)&&jobs_.size()<30){queueSearchLocked(catalogQuery_,true);}}
            }
            if(changed)paint();return true;
        }
        if(e.action==3){std::lock_guard lock(mu_);menuPointers_.erase(e.pointerId);
            lyricPointers_.erase(e.pointerId);
            pointerStartY_.erase(e.pointerId);pointerStartPage_.erase(e.pointerId);
            pointerDragged_.erase(e.pointerId);return true;}
        if(e.action!=1&&e.action!=6)return true;
        bool dragged=false,lyricPointer=false;
        {std::lock_guard lock(mu_);menuPointers_.erase(e.pointerId);
            lyricPointer=lyricPointers_.erase(e.pointerId)>0;
            dragged=pointerDragged_.erase(e.pointerId)>0;
            pointerStartY_.erase(e.pointerId);pointerStartPage_.erase(e.pointerId);}
        if(dragged)return true;
        if(lyricPointer){{std::lock_guard lock(mu_);playerLyricOffset_=0;}paint();return true;}
        if(!opened){
            if(hud&&l.mini.contains(e.x,e.y)){
                {std::lock_guard lock(mu_);open_=true;panelToggled_=std::chrono::steady_clock::now();}
                paint();return true;
            }
            if(hiddenHudTarget&&hiddenLyricTarget.contains(e.x,e.y)){
                const auto now=std::chrono::steady_clock::now();
                const float gap=std::chrono::duration<float>(now-lastHiddenHudTap_).count();
                lastHiddenHudTap_=now;
                // The invisible target needs a deliberate double tap so a
                // single combat/mining touch near the lyrics never opens UI.
                if(gap>=.08f&&gap<=.48f){
                    {std::lock_guard lock(mu_);open_=true;panelToggled_=now;}
                    lastHiddenHudTap_={};paint();
                }
                return true;
            }
            return false;
        }
        if(settingsOpen){
            if(l.close.contains(e.x,e.y)||!l.outer.contains(e.x,e.y)){
                {std::lock_guard lock(mu_);settingsOpen_=false;cameraResetPage_=-1;bindingAction_=-1;classicExtensionEdit_=-1;typing_=false;}
                pl::input::hideKeyboard();
            }else if(canResetSettingsPage(settingsPage)&&settingsResetCamera(l).contains(e.x,e.y)){
                bool confirmed=false;const auto now=std::chrono::steady_clock::now();
                {std::lock_guard lock(mu_);confirmed=cameraResetPage_==settingsPage&&now<cameraResetUntil_;
                    cameraResetPage_=confirmed?-1:settingsPage;cameraResetUntil_=now+std::chrono::seconds(4);}
                if(confirmed){if(cameraSettingsPage(settingsPage))resetCameraPage(settingsPage);else resetOrdinarySettings({},settingsPage); }
            }else if(settingsAdvanced(l).contains(e.x,e.y)){
                {std::lock_guard lock(mu_);settingsOpen_=false;open_=false;
                    panelToggled_=std::chrono::steady_clock::now();}
                pl::modmenu::requestOpenMenu();
            }else{
                bool category=false;
                for(int row=0;row<settingsVisibleRows(settingsPage);++row)if(settingsCategoryRow(l,row,settingsPage).contains(e.x,e.y)){
                    const int page=settingsSidebarPage(settingsPage,row);if(page<0)continue;
                    {std::lock_guard lock(mu_);classicSettingScroll_[size_t(settingsPage_)]=settingsScroll_;settingsPage_=page;cameraResetPage_=-1;settingsScroll_=classicSettingScroll_[size_t(page)];
                    classicExtensionEdit_=-1;typing_=false;bindingAction_=-1;bindingPending_=0;contentChanged_=std::chrono::steady_clock::now();}
                    pl::input::hideKeyboard();
                    category=true;break;
                }
                if(!category){
                    if(settingsPage==5){
                        // Beta11 layout: header/last-key, toast toggle,
                        // test-mode toggle, 48 binds, Clear, Reset.
                        for(int visible=0;visible<7;++visible){
                            if(!settingsContentRow(l,visible).contains(e.x,e.y))continue;
                            const int r=settingsScroll_+visible;
                            const Rect row=settingsContentRow(l,visible);
                            const int bind=r-keybindClassicHeaderRows;
                            if(r==1)setConfig("keybindToast",keybindToast_?"false":"true");
                            else if(r==2)setConfig("keybindTestMode",keybindTestMode_?"false":"true");
                            else if(bind==int(keybinds_.size())||bind==int(keybinds_.size()+1)){
                                bool confirmed=false;const auto now=std::chrono::steady_clock::now();{std::lock_guard lock(mu_);confirmed=bindingAction_==bind&&now<cameraResetUntil_;bindingAction_=confirmed?-1:bind;cameraResetUntil_=now+std::chrono::seconds(4);}if(confirmed)resetKeys(bind==int(keybinds_.size()));}
                            else if(bind>=0&&bind<int(keybinds_.size())){
                                if(e.x>row.x+row.w-35*l.s){assignKey(bind,0,false);}
                                else if(e.x>row.x+row.w-70*l.s){assignKey(bind,lyra_keys::actions[size_t(bind)].initial,false);}
                                else {std::lock_guard lock(mu_);
                                    // Tap the armed row again to cancel
                                    // capture (Esc itself is bindable).
                                    if(bindingAction_==bind){bindingAction_=-1;bindingPending_=0;}
                                    else{bindingAction_=bind;bindingPending_=0;
                                         bindingSince_=std::chrono::steady_clock::now();}}
                            }
                            break;
                        }
                    }else{
                        const int wanted=settingsScroll_;
                        int categoryIndex=0;
                        for(const auto& row:quickSettings){
                            if(row.page!=settingsPage||!visibleSettingRow(row))continue;
                            if(categoryIndex<wanted){++categoryIndex;continue;}
                            const int visible=categoryIndex-wanted;
                            if(visible>=7)break;
                            const Rect area=settingsContentRow(l,visible);
                            ++categoryIndex;
                            if(!area.contains(e.x,e.y))continue;
                            const std::string_view key=row.key;
                            if(key.starts_with("extensionRepo")){
                                if(key=="extensionRepoEdit"){
                                    std::string url;{std::lock_guard lock(extensionRepoMu_);url=extensionRepoUrl_;}
                                    {std::lock_guard lock(mu_);classicExtensionEdit_=lyra_extensions::slots;query_=url;typing_=true;info_="Enter HTTPS repository URL";}
                                    pl::input::showKeyboard();
                                }else if(key=="extensionRepoTarget")extensionRepoTarget_=(extensionRepoTarget_.load()+1)%lyra_extensions::slots;
                                else if(key.starts_with("extensionRepoPick")){
                                    bool ok=installRepositoryEntry(size_t(key.back()-'0'),extensionRepoTarget_.load());
                                    std::lock_guard lock(mu_);info_=ok?"Extension installed disabled; enable explicitly":"Install failed";
                                }
                                break;
                            }
                            if(key.starts_with("extension")){
                                const std::string slot(1,key.back());
                                if(key.starts_with("extensionEdit")){
                                    const auto url=remembered(("extensionUrl"+slot).c_str(),"");
                                    {std::lock_guard lock(mu_);classicExtensionEdit_=slot[0]-'0';query_=url;typing_=true;info_="Enter HTTPS URL; press Enter to save disabled";}
                                    pl::input::showKeyboard();
                                }else if(key.starts_with("extensionToggle")){
                                    const bool on=quickValue(row)!=0;
                                    if(!extensionCommand("extensionEnable",slot,on?"false":"true")){std::lock_guard lock(mu_);info_="Set URL first or disable another source (max 3 active)";}
                                }else if(key.starts_with("extensionStream")){
                                    const bool on=quickValue(row)!=0;
                                    const bool ok=extensionCommand("extensionStream",slot,on?"false":"true");
                                    std::lock_guard lock(mu_);info_=ok?(on?"External audio disabled":"External audio allowed for this source"):"Enable catalog source first";
                                }else if(key.starts_with("extensionProbe")){
                                    if(!extensionCommand("extensionProbe",slot,"")){std::lock_guard lock(mu_);info_="Set source URL or wait for current check";}
                                }else if(key.starts_with("extensionPriority"))extensionCommand("extensionPriority",slot,std::to_string(quickValue(row)%lyra_extensions::slots+1));
                                else if(key.starts_with("extensionDelete"))extensionCommand("extensionRemove",slot,"");
                                break;
                            }
                            const int old=quickValue(row);int value=old;
                            if(std::string_view(row.key)=="menuRenderer")value=1-old;
                            else if(row.toggle)value=1-old;
                            else if(e.x>area.x+area.w-36*l.s)value=old+1;
                            else if(e.x>area.x+area.w-76*l.s)value=old-1;
                            else if(e.x>area.x+area.w*.52f)
                                value=row.low+int(std::round((row.high-row.low)*
                                    std::clamp((e.x-(area.x+area.w*.52f))/
                                               (area.w*.48f-80*l.s),0.f,1.f)));
                            value=std::clamp(value,row.low,row.high);
                            if(value!=old)setConfig(row.key,std::to_string(value));
                            break;
                        }
                    }
                }
            }
            paint();return true;
        }
        if(l.close.contains(e.x,e.y)||!l.outer.contains(e.x,e.y)){
            {std::lock_guard lock(mu_);open_=false;typing_=false;panelToggled_=std::chrono::steady_clock::now();}
            pl::input::hideKeyboard();
        }else if(l.settings.contains(e.x,e.y)){
            {std::lock_guard lock(mu_);settingsOpen_=true;cameraResetPage_=-1;
                typing_=false;contentChanged_=std::chrono::steady_clock::now();}
            pl::input::hideKeyboard();
        }else if(l.pair.contains(e.x,e.y)){addJob(Action::Radio);
        }else if(l.tabSearch.contains(e.x,e.y)){
            {std::lock_guard lock(mu_);
                rightTab_=0;libraryMode_=0;results_=searchCache_;page_=0;selected_=-1;typing_=false;
                contentChanged_=std::chrono::steady_clock::now();
            }
            pl::input::hideKeyboard();
        }else if(l.tabQueue.contains(e.x,e.y)){
            {std::lock_guard lock(mu_);
                rightTab_=1;libraryMode_=3;page_=0;selected_=-1;typing_=false;
                contentChanged_=std::chrono::steady_clock::now();
            }
            pl::input::hideKeyboard();
            if(useBridge_)addJob(Action::QueueRefresh);
        }else if(l.tabLyrics.contains(e.x,e.y)){
            {std::lock_guard lock(mu_);
                rightTab_=2;page_=0;selected_=-1;typing_=false;
                lyricsAutoScroll_=true;
                contentChanged_=std::chrono::steady_clock::now();
                int active=0;
                active=int(std::upper_bound(lyrics_.begin(),lyrics_.end(),elapsed_,[](int t,const Lyric& l){return t<l.ms;})-lyrics_.begin())-1;
                page_=lm_hud_layout::followPage(active,lyrics_.size(),l.rows.size());
            }
            pl::input::hideKeyboard();
        }else if(l.tabPlaylist.contains(e.x,e.y)){
            {std::lock_guard lock(mu_);
                rightTab_=3;libraryMode_=1;page_=0;selected_=-1;typing_=false;localFolder_.clear();query_.clear();librarySearchTyping_=false;resetClassicBulkLocked();
                contentChanged_=std::chrono::steady_clock::now();
            }
            pl::input::hideKeyboard();
            addJob(Action::PlaylistList);
        }else if(l.prev.contains(e.x,e.y))addJob(Action::Previous);
        else if(l.play.contains(e.x,e.y))addJob(Action::PlayPause);
        else if(l.next.contains(e.x,e.y))addJob(Action::Next);
        else if(l.repeat.contains(e.x,e.y))addJob(Action::RepeatCycle);
        else if(l.shuffle.contains(e.x,e.y))addJob(Action::ShuffleToggle);
        else if(l.seek.contains(e.x,e.y)){
            int duration;
            {std::lock_guard lock(mu_);duration=total_;}
            if(duration>0){
                float ratio=std::clamp((e.x-l.seek.x)/l.seek.w,0.f,1.f);
                seekTo(static_cast<int>(duration*ratio));
            }
        }else{
            int tab,mode;bool lyricsAuto,bulk=false;
            {std::lock_guard lock(mu_);tab=rightTab_;mode=libraryMode_;lyricsAuto=lyricsAutoScroll_;
                if(classicBulkScope_!=bulkScopeLocked())resetClassicBulkLocked();bulk=classicBulk_;}
            bool bulkZone=tab==0||(tab==3&&mode==2);
            bool bulkHandled=false;
            if(bulkZone){
                std::lock_guard lock(mu_);
                bool removable=tab==3&&!libraryReadOnly(activePlaylist_)&&activePlaylist_!="Offline";
                int count=bulk?(removable?5:4):1;
                for(int i=0;i<count;++i)if(classicBulkButton(l,i,count).contains(e.x,e.y)){
                    bulkHandled=true;
                    if(!bulk){classicBulk_=true;classicBulkScope_=bulkScopeLocked();classicBulkIds_.clear();}
                    else if(i==0){if(classicBulkIds_.size()==results_.size())classicBulkIds_.clear();else{classicBulkIds_.clear();for(const auto& t:results_)if(!t.id.empty()&&!catalogEntity(t.id))classicBulkIds_.insert(t.id);}}
                    else if(i==count-1)resetClassicBulkLocked();
                    else if(!classicBulkIds_.empty()&&jobs_.size()<30){
                        const std::string op=i==1?"download":i==2?"favorite":"remove";std::string input=op;
                        for(const auto& t:results_)if(classicBulkIds_.contains(t.id)){input+='\n';input+=t.id;}
                        if(input.size()>op.size()){jobs_.push_back({Action::BatchManage,std::move(input),-1,activePlaylist_});cv_.notify_one();}
                        resetClassicBulkLocked();
                    }
                    break;
                }
            }
            if(bulkHandled){}
            else if(tab==1&&e.y>l.right.y+48*l.s&&e.y<l.right.y+73*l.s&&e.x>l.right.x+l.right.w-95*l.s){addJob(Action::QueueEdit,"clear\n");}
            else if(tab==0&&Rect{l.right.x+10*l.s,l.right.y+74*l.s,95*l.s,25*l.s}.contains(e.x,e.y)){
                classicSearchCategory_=(classicSearchCategory_.load()+1)%5;
                std::string q;{std::lock_guard lock(mu_);q=query_;if(q.empty()&&catalogQuery_.starts_with("@cat:")){auto colon=catalogQuery_.find(':',5);if(colon!=std::string::npos)q=catalogQuery_.substr(colon+1);}else if(q.empty()&&!catalogQuery_.starts_with("@"))q=catalogQuery_;}
                if(!q.empty())addJob(Action::Search,q);
            }else if(tab==0&&Rect{l.right.x+109*l.s,l.right.y+74*l.s,l.right.w-119*l.s,25*l.s}.contains(e.x,e.y)){
                std::string q,action;{std::lock_guard lock(mu_);if(catalogQuery_.starts_with("@browse:"))action=e.x>l.right.x+l.right.w*.75f?"shuffle":"all";else if(hintQuery_==query_)q=hintFirst_;if(!q.empty()){query_=q;typing_=false;}}
                if(!action.empty())addJob(Action::PlayCollection,action);else if(!q.empty()){pl::input::hideKeyboard();addJob(Action::Search,q);}
            }else if(tab==0 && l.searchBox.contains(e.x,e.y)){
                {std::lock_guard lock(mu_);if(!typing_)query_.clear();typing_=true;resetClassicBulkLocked();}
                pl::input::showKeyboard();
            }else if(tab==0 && l.searchGo.contains(e.x,e.y)){
                std::string q;
                {std::lock_guard lock(mu_);q=query_;typing_=false;page_=0;}
                pl::input::hideKeyboard();
                addJob(Action::Search,q);
            }else if(tab==3 && l.searchBox.contains(e.x,e.y)){
                {std::lock_guard lock(mu_);if(!librarySearchTyping_)query_.clear();librarySearchTyping_=true;typing_=true;renameTarget_.clear();resetClassicBulkLocked();}
                pl::input::showKeyboard();
            }else if(tab==3 && l.searchGo.contains(e.x,e.y)){
                std::string q;{std::lock_guard lock(mu_);if(librarySearchTyping_)q=query_;typing_=false;}
                pl::input::hideKeyboard();if(!q.empty())addJob(Action::PlaylistOpen,std::string(LibrarySearchPrefix)+q);
            }else if(tab==3 && mode==2 && l.savedCreate.contains(e.x,e.y)){
                std::string name;{std::lock_guard lock(mu_);name=activePlaylist_;librarySortMode_=(librarySortMode_.load()+1)%4;page_=0;selected_=-1;}
                if(!name.empty())addJob(Action::PlaylistOpen,name);
            }else if(tab==3 && mode==2 && l.savedInput.contains(e.x,e.y)){
                {std::lock_guard lock(mu_);libraryMode_=1;page_=0;selected_=-1;typing_=false;query_.clear();librarySearchTyping_=false;resetClassicBulkLocked();}
                pl::input::hideKeyboard();
            }else if(tab==3 && mode==1 && l.savedInput.contains(e.x,e.y)){
                {std::lock_guard lock(mu_);if(!localFolder_.empty()&&localFolder_!="@playlists")return true;query_.clear();typing_=true;librarySearchTyping_=false;}
                pl::input::showKeyboard();
            }else if(tab==3 && mode==1 && l.savedCreate.contains(e.x,e.y)){
                std::string name;
                {std::lock_guard lock(mu_);if((!localFolder_.empty()&&localFolder_!="@playlists"&&renameTarget_.empty())||librarySearchTyping_)return true;name=query_;typing_=false;}
                pl::input::hideKeyboard();
                std::string old;
                {std::lock_guard lock(mu_);old=renameTarget_;renameTarget_.clear();}
                addJob(old.empty()?Action::PlaylistCreate:Action::PlaylistRename,
                    old.empty()?name:old+"\n"+name);
            }else if(tab==2 && !lyricsAuto && l.lyricsFollow.contains(e.x,e.y)){
                std::lock_guard lock(mu_);
                lyricsAutoScroll_=true;
                int active=0;
                active=int(std::upper_bound(lyrics_.begin(),lyrics_.end(),elapsed_,[](int t,const Lyric& l){return t<l.ms;})-lyrics_.begin())-1;
                page_=compactUi_?std::max(0,active-2):std::max(0,active-2);
                contentChanged_=std::chrono::steady_clock::now();
            }else{
                int selected=-1;
                std::string id,name;
                bool plus=false,minus=false,playlistAdd=false,playlistRemove=false,offlineSave=false,queueUp=false,queueDown=false,saveCollection=false,collectionMenuHandled=false;std::string removeCollectionName;
                int lyricTarget=-1;
                bool renamePlaylist=false,deletePlaylist=false,refreshPlaylist=false;
                {
                    std::lock_guard lock(mu_);
                    auto visible=classicLibraryLocked();
                    for(size_t i=0;i<l.rows.size();i++){
                        int index=page_+static_cast<int>(i);
                        const bool inRange=tab==0?index<static_cast<int>(results_.size()):
                            tab==1?index<static_cast<int>(queueTracks_.size()):
                            tab==2?index<static_cast<int>(lyrics_.size()):
                            mode==1?index<static_cast<int>(visible.size()):
                                    index<static_cast<int>(results_.size());
                        if(!inRange || !l.rows[i].contains(e.x,e.y))continue;
                        if(tab!=2)selected_=index;
                        selected=index;
                        plus=tab==0 && e.x>l.rows[i].x+l.rows[i].w-42*l.s;
                        playlistAdd=tab==0 && !plus &&
                            e.x>l.rows[i].x+l.rows[i].w-83*l.s;
                        const bool saveOffline=tab==0 && !plus && !playlistAdd &&
                            e.x>l.rows[i].x+l.rows[i].w-124*l.s;
                        minus=tab==1 && index>0 && e.x>l.rows[i].x+l.rows[i].w-42*l.s;
                        queueDown=tab==1&&index>0&&!minus&&e.x>l.rows[i].x+l.rows[i].w-83*l.s;
                        queueUp=tab==1&&index>0&&!minus&&!queueDown&&e.x>l.rows[i].x+l.rows[i].w-124*l.s;
                        playlistRemove=tab==3 && mode==2 && !libraryReadOnly(activePlaylist_) &&
                            e.x>l.rows[i].x+l.rows[i].w-42*l.s;
                        if(tab==0){id=results_[static_cast<size_t>(index)].id;
                            if(saveOffline)offlineSave=true;if(catalogEntity(id)){
                                if(plus&&saveableCatalogEntity(id)){
                                    collectionMenuHandled=true;
                                    if(classicCollectionMenu_==id){removeCollectionName=savedCollectionName("@browse:"+id.substr(7));saveCollection=removeCollectionName.empty();classicCollectionMenu_.clear();}
                                    else classicCollectionMenu_=id;
                                }else classicCollectionMenu_.clear();
                                plus=false;playlistAdd=false;offlineSave=false;
                            }else classicCollectionMenu_.clear();}
                        else if(tab==1)id=queueTracks_[static_cast<size_t>(index)].id;
                        else if(tab==2)lyricTarget=lyrics_[static_cast<size_t>(index)].ms;
                        else if(mode==1)name=visible[static_cast<size_t>(index)];
                        if(tab==3&&mode==1&&name!="Offline"&&!libraryReadOnly(name)&&!name.starts_with(LocalFolderPrefix)&&name!="@back"&&!name.starts_with("Profile: ")&&!name.starts_with("Switch profile: ")&&!name.starts_with("Context Mix")&&!name.starts_with("Sync import: ")&&!name.starts_with("Weekly recap")&&!name.starts_with("Stream: ")&&!name.starts_with("Moment: ")){
                            deletePlaylist=e.x>l.rows[i].x+l.rows[i].w-35*l.s;
                            renamePlaylist=!deletePlaylist&&e.x>l.rows[i].x+l.rows[i].w-70*l.s;
                            refreshPlaylist=!deletePlaylist&&!renamePlaylist&&e.x>l.rows[i].x+l.rows[i].w-105*l.s&&hasCollectionMetadata(name);
                        }
                        else if(mode==2)id=results_[static_cast<size_t>(index)].id;
                        break;
                    }
                }
                if(selected>=0){
                    if(bulkZone&&bulk&&!id.empty()&&!catalogEntity(id)){std::lock_guard lock(mu_);if(classicBulk_&&classicBulkScope_==bulkScopeLocked()){if(classicBulkIds_.contains(id))classicBulkIds_.erase(id);else classicBulkIds_.insert(id);}}
                    else if(tab==0&&collectionMenuHandled){if(saveCollection)addJob(Action::SaveCollection,id);else if(!removeCollectionName.empty())addJob(Action::PlaylistDelete,removeCollectionName);}
                    else if(tab==0)addJob(plus?Action::QueueAdd:
                                      playlistAdd?Action::PlaylistAdd:
                                      offlineSave?Action::OfflineSave:Action::Select,id);
                    else if(tab==1){if(queueUp||queueDown)addJob(Action::QueueEdit,std::string(queueUp?"up\n":"down\n")+id);else addJob(minus?Action::QueueRemove:Action::QueuePlay,id);}
                    else if(lyricTarget>=0){
                        if(lyricTarget<=24*60*60*1000){
                            {std::lock_guard lock(mu_);lyricsAutoScroll_=true;}
                            seekTo(lyricTarget);
                        }
                    }
                    else if(mode==1){
                        if(name=="@back"||name.starts_with(LocalFolderPrefix)){
                            std::lock_guard lock(mu_);
                            if(name=="@back"){
                                auto cut=localFolder_.rfind('/');
                                localFolder_=localFolder_=="Local Storage"?"@device":cut==std::string::npos?"":localFolder_.substr(0,cut);
                                while(!localFolder_.empty()&&localFolder_.back()==' ')localFolder_.pop_back();
                            }else localFolder_=name.substr(LocalFolderPrefix.size());
                            page_=0;selected_=-1;query_.clear();typing_=false;librarySearchTyping_=false;
                        }else if(refreshPlaylist){
                            std::lock_guard lock(mu_);queueCollectionRefreshLocked(name);
                        }else if(renamePlaylist){
                            {std::lock_guard lock(mu_);renameTarget_=name;query_=name;typing_=true;librarySearchTyping_=false;}
                            pl::input::showKeyboard();
                        }else if(deletePlaylist){
                            bool confirmed=false;
                            {std::lock_guard lock(mu_);
                                confirmed=pendingDelete_==name;pendingDelete_=confirmed?"":name;}
                            if(confirmed)addJob(Action::PlaylistDelete,name);
                            else update("Tap X again to delete",name,"Playlist removal requires confirmation");
                        }else if(name.starts_with("Profile: ")||name.starts_with("Switch profile: ")){
                            auto open=name.rfind('[');auto close=name.rfind(']');
                            if(open!=std::string::npos&&close>open)
                                addJob(Action::Profile,"profileSwitch\n"+name.substr(open+1,close-open-1));
                        }else if(name.starts_with("Context Mix")){
                            auto open=name.rfind('[');auto close=name.rfind(']');
                            if(open!=std::string::npos&&close>open)
                                addJob(Action::Library,"contextMix\n"+name.substr(open+1,close-open-1)+"\nplay");
                        }else if(name.starts_with("Sync import: ")){
                            addJob(Action::Library,"importSync\n\n"+name.substr(13));
                        }else if(name.starts_with("Stream: ")){
                            std::string status,path;{std::lock_guard lock(mu_);
                                status=streamStatus_;path=streamPath_;}
                            update("Stream status",status.empty()?"Idle":status,
                                   "Path: "+path+" - retries "+
                                   std::to_string(streamRetries_.load()));
                        }else if(name.starts_with("Weekly recap")){
                            std::string recap;{std::lock_guard lock(mu_);
                                recap=classicRecapText_.empty()?listeningStats_:classicRecapText_;}
                            update("Weekly recap",recap.empty()?"No listening history yet":recap,"Classic parity");
                        }else if(name=="Moment: Capture"){
                            addJob(Action::Library,"momentCapture\n\n");
                        }else if(name.starts_with("Moment: ")){
                            auto open=name.rfind('[');auto close=name.rfind(']');
                            if(open!=std::string::npos&&close>open)
                                addJob(Action::Library,"momentPlay\n\n"+name.substr(open+1,close-open-1));
                        }else addJob(Action::PlaylistOpen,name);
                    }
                    else if(mode==2)addJob(playlistRemove?Action::PlaylistRemove:Action::PlaylistPlay,id);
                }
            }
        }
        paint();
        return true;
    }
    bool input(const pl::input::TextInputEvent& e){
        if(!enabled_)return false;
        bool editing=false,submit=false;std::string query;
        {
            std::lock_guard lock(mu_);
            editing=open_&&typing_;
            if(editing){
                for(char ch:e.text){
                    if(ch=='\n'||ch=='\r'){submit=true;break;}
                    if(query_.size()<2048)query_+=ch;
                }
                if(submit)typing_=false;
                query=query_;
            }
        }
        if(editing){if(submit){
            pl::input::hideKeyboard();
            if(finishClassicExtension(query)){paint();return true;}
            int mode;bool librarySearch;std::string old;
            {std::lock_guard lock(mu_);mode=libraryMode_;librarySearch=rightTab_==3&&librarySearchTyping_;old=renameTarget_;renameTarget_.clear();}
            if(librarySearch){if(!query.empty())addJob(Action::PlaylistOpen,std::string(LibrarySearchPrefix)+query);}
            else addJob(mode==1?(old.empty()?Action::PlaylistCreate:Action::PlaylistRename):Action::Search,
                old.empty()?query:old+"\n"+query);
        }paint();}
        return editing;
    }
    // ---- Beta11 KEYBIND dispatch ----
    // One native path for every real physical key: launcher key events
    // (source "physical") and physical keys forwarded by the Modern
    // WebView (source "webui", keybindInvoke). Menu open or closed,
    // Modern or Classic, the same binding match, media fallback, typing
    // gate, test mode, toast and last-key diagnostic apply. Returns true
    // when the key was consumed; unbound/gated keys return false so the
    // game or the WebView text field still receives them.
    void clearHeldKeysLocked(){
        heldModifiers_.clear();pressedKeys_.clear();
        pressedAt_.clear();modifierAt_.clear();loneModifier_=0;
    }
    void expireHeldKeysLocked(std::chrono::steady_clock::time_point now){
        const auto ms=[](std::chrono::steady_clock::time_point t){
            return std::chrono::duration_cast<std::chrono::milliseconds>(
                t.time_since_epoch()).count();};
        // Stuck modifier/pressed recovery: a key held (or whose key-up was
        // lost) for ~10s stops affecting chords and repeat suppression.
        std::erase_if(pressedAt_,[&](const auto& kv){
            if(!lyra_keys::expired(ms(now),ms(kv.second),lyra_keys::heldTtlMs))return false;
            pressedKeys_.erase(kv.first);return true;});
        std::erase_if(modifierAt_,[&](const auto& kv){
            if(!lyra_keys::expired(ms(now),ms(kv.second),lyra_keys::heldTtlMs))return false;
            heldModifiers_.erase(kv.first);
            if(loneModifier_==kv.first)loneModifier_=0;return true;});
        // Capture timeout (~8s): an armed Classic capture disarms itself.
        if(bindingAction_>=0&&bindingAction_<int(keybinds_.size())&&
           lyra_keys::expired(ms(now),ms(bindingSince_),lyra_keys::captureTtlMs)){
            bindingAction_=-1;bindingPending_=0;}
    }
    void recordLastKeyLocked(int code,const std::string& action,
                             const std::string& source){
        keyLastCode_=code;keyLastName_=keyName(code);
        keyLastAction_=action;keyLastSource_=source;
        const std::time_t t=std::time(nullptr);std::tm tm{};
        localtime_r(&t,&tm);char buf[16];
        std::snprintf(buf,sizeof(buf),"%02d:%02d:%02d",
                      tm.tm_hour,tm.tm_min,tm.tm_sec);
        keyLastTime_=buf;
    }
    void keybindToastShow(const std::string& title,const std::string& sub){
        // Same update-toast popup surface as Special Environment
        // (state.specialEnv.toast* in Modern, info line in Classic).
        {std::lock_guard lock(mu_);
         specialToastTitle_=title;specialToastSub_=sub;
         ++specialToastSeq_;info_=title;}
        paint();
    }
    bool dispatchKey(int code,const char* source){
        if(code<=0||!enabled_)return false;
        const auto now=std::chrono::steady_clock::now();
        int action=-1;bool textFocused=false,duplicate=false;
        {std::lock_guard lock(mu_);
         expireHeldKeysLocked(now);
         // One physical press can be delivered by both the launcher and
         // the focused WebView; the second copy (other source, same code,
         // <150ms) is consumed without firing again.
         duplicate=code==lastDispatchCode_&&
             ((source!=lastDispatchSource_&&
               now-lastDispatchAt_<std::chrono::milliseconds(150))||
              // WebView keydown auto-repeat has no key-up pair here;
              // suppress same-code repeats inside 300ms.
              (source==lastDispatchSource_&&lastDispatchSource_=="webui"&&
               now-lastDispatchAt_<std::chrono::milliseconds(300)));
         action=lyra_keys::resolve(keybinds_,code);
         textFocused=(open_&&typing_&&!modernMenu_)||
                     (webVisible_&&webTyping_);}
        if(duplicate)return true;
        const auto gate=lyra_keys::gate(action,code,textFocused);
        if(gate!=lyra_keys::Gate::Fire){
            {std::lock_guard lock(mu_);recordLastKeyLocked(code,"",source);}
            // Classic text editing consumes the key (text arrives via the
            // text-input event); Modern must pass it to the WebView field.
            return gate==lyra_keys::Gate::Text&&!webVisible_;
        }
        const std::string label=lyra_keys::actions[size_t(action)].label;
        {std::lock_guard lock(mu_);
         recordLastKeyLocked(code,label,source);
         lastDispatchCode_=code;lastDispatchSource_=source;
         lastDispatchAt_=now;}
        if(lyra_keys::testModeBlocks(action,keybindTestMode_)){
            keybindToastShow("Keybind test: "+label,
                             keyName(code)+" - not executed");
            return true;
        }
        const bool executed=invokeKey(action);
        if(executed&&keybindToast_)
            keybindToastShow(label,keyName(code));
        return true; // bound keys never leak to the game/WebView
    }
    bool key(const pl::input::KeyEvent& e){
        if(!enabled_)return false;
        if(e.isKeyDown)lyra_camera::activity();
        const auto now=std::chrono::steady_clock::now();
        int bind=-1,code=e.keyCode;
        {
            std::lock_guard lock(mu_);
            expireHeldKeysLocked(now);
            bind=bindingAction_;if(bind>=int(keybinds_.size()))bind=-1;
            const int m=lyra_keys::modifier(e.keyCode);
            if(m){
                if(e.isKeyDown){if(heldModifiers_.empty())loneModifier_=e.keyCode;
                    heldModifiers_.insert(e.keyCode);modifierAt_[e.keyCode]=now;
                    return bind>=0;}
                heldModifiers_.erase(e.keyCode);modifierAt_.erase(e.keyCode);
                const bool lone=loneModifier_==e.keyCode;loneModifier_=0;
                if(!lone)return bind>=0;
                // A lone modifier is dispatched on key-up rather than
                // consuming chord prefixes.
            }else{
                if(!e.isKeyDown){const bool was=pressedKeys_.erase(e.keyCode)>0;
                    pressedAt_.erase(e.keyCode);return was||bind>=0;}
                loneModifier_=0;for(int held:heldModifiers_)code|=lyra_keys::modifier(held);
            }
        }
        if(bind>=0){
            // Classic capture parity with Modern: a single press assigns,
            // Esc (111) is bindable like any key, a conflicting code asks
            // for one confirming press of the same key (replace), tapping
            // the armed row again or the ~8s timeout cancels.
            bool assign=false,conflict=false;
            {std::lock_guard lock(mu_);
             // Lone modifiers arrive on key-up; tracking them as pressed
             // would block the next capture of the same modifier.
             if(!lyra_keys::modifier(e.keyCode)){
                 if(!pressedKeys_.insert(e.keyCode).second)return true;
                 pressedAt_[e.keyCode]=now;}
             recordLastKeyLocked(code,"","physical");
             conflict=lyra_keys::conflict(keybinds_,bind,code)>=0;
             if(!conflict||bindingPending_==code){
                 bindingAction_=-1;bindingPending_=0;assign=true;
             }else bindingPending_=code;}
            if(assign)assignKey(bind,code,conflict);else paint();
            return true;
        }
        // Beta11: no menu-open dead zone. Native dispatch is authoritative
        // with the Modern menu open too; keys it does not consume return
        // false so WebView text fields and navigation still receive them.
        bool editing=false,submit=false;std::string query;
        {
            std::lock_guard lock(mu_);
            editing=open_&&typing_&&!modernMenu_;
            if(editing&&e.isKeyDown){
                // Backspace/enter editing wins unless bound to an action
                // (a bound non-printable fires through dispatch below).
                const int bound=lyra_keys::resolve(keybinds_,code);
                if(bound<0&&e.keyCode==67&&!query_.empty()){
                    query_.pop_back();
                    while(!query_.empty() &&
                          (static_cast<unsigned char>(query_.back())&0xC0u)==0x80u)
                        query_.pop_back();
                }else if(bound<0&&e.keyCode==66){submit=true;typing_=false;}
                query=query_;
            }
        }
        if(editing&&submit){
            pl::input::hideKeyboard();
            if(finishClassicExtension(query)){paint();return true;}
            int mode;bool librarySearch;std::string old;
            {std::lock_guard lock(mu_);mode=libraryMode_;
             librarySearch=rightTab_==3&&librarySearchTyping_;
             old=renameTarget_;renameTarget_.clear();}
            if(librarySearch){if(!query.empty())addJob(Action::PlaylistOpen,std::string(LibrarySearchPrefix)+query);}
            else addJob(mode==1?(old.empty()?Action::PlaylistCreate:Action::PlaylistRename):Action::Search,
                old.empty()?query:old+"\n"+query);
            paint();return true;
        }
        if(e.isKeyDown){
            std::lock_guard lock(mu_);
            if(!pressedKeys_.insert(e.keyCode).second){
                // Key repeat: only bound keys stay consumed.
                return lyra_keys::resolve(keybinds_,code)>=0;}
            pressedAt_[e.keyCode]=now;
        }
        const bool consumed=dispatchKey(code,"physical");
        if(editing&&!consumed){paint();return true;} // Classic text key
        return consumed;
    }
    bool invokeKey(int action){
        constexpr bool native=false;
        if(action==0){
            bool opened;
            {std::lock_guard lock(mu_);open_=!open_;opened=open_;settingsOpen_=false;
                // Beta11: opening Classic no longer forces typing (that
                // swallowed every letter bind); typing starts when the
                // search box is tapped or the Search bind is used.
                rightTab_=0;libraryMode_=0;page_=0;typing_=false;webTyping_=false;
                webSearchWanted_=opened&&modernMenu_;clearHeldKeysLocked();
                if(opened)query_.clear();panelToggled_=std::chrono::steady_clock::now();}
            if(opened&&native)lm_oreui::probe::requestOpen();
            pl::input::hideKeyboard();
            paint();return true;
        }
        if(action==1){
            {std::lock_guard lock(mu_);open_=true;settingsOpen_=false;rightTab_=0;
                libraryMode_=0;page_=0;typing_=!modernMenu_;webSearchWanted_.store(modernMenu_.load());query_.clear();
                clearHeldKeysLocked();
                panelToggled_=std::chrono::steady_clock::now();}
            if(!modernMenu_)pl::input::showKeyboard();
            paint();return true;
        }
        if(action==2){addJob(Action::Next);return true;}
        if(action==3){addJob(Action::Previous);return true;}
        if(action==4){addJob(Action::PlayPause);return true;}
        if(action==5){addJob(Action::Stop);return true;}
        if(action==6){addJob(Action::RepeatCycle);return true;}
        if(action==7){addJob(Action::ShuffleToggle);return true;}
        if(action==8||action==9){
            {std::lock_guard lock(mu_);volume_=std::clamp(volume_+(action==8?5:-5),0,100);}
            addJob(Action::SetVolume);paint();return true;
        }
        if(action==10){setConfig("lyrics",lyricsOn_?"false":"true");return true;}
        if(action==11){setConfig("hud",hud_?"false":"true");return true;}
        if(action==12){int v;{std::lock_guard lock(mu_);if(volume_>0){mutedVolume_=volume_;v=0;}else v=mutedVolume_;}setConfig("volume",std::to_string(v));return true;}
        if(action==13||action==14){int v;{std::lock_guard lock(mu_);v=elapsed_+(action==13?10000:-10000);}seekTo(v);return true;}
        if(action>=15&&action<=17){ {std::lock_guard lock(mu_);if(modernMenu_)webKeyNavigation_=action;open_=true;typing_=false;webTyping_=false;settingsOpen_=action==15;rightTab_=action==16?1:action==17?3:0;libraryMode_=action==17?1:0;page_=0;webSearchWanted_=false;clearHeldKeysLocked();}pl::input::hideKeyboard();paint();return true;}
        if(action==19){{std::lock_guard lock(mu_);open_=false;typing_=false;webTyping_=false;settingsOpen_=false;webSearchWanted_=false;clearHeldKeysLocked();}pl::input::hideKeyboard();paint();return true;}
        const char* setting=nullptr;
        switch(action){
          case 18:setting="hudTheme";break;
          case 20:setting="worldLyrics3D";break;case 21:setting="hudLyrics";break;case 22:setting="romanizeLyrics";break;case 23:setting="lyricFxGlow";break;case 24:setting="lyricExpressiveWords";break;case 25:setting="lyricFxTrail";break;case 26:setting="lyricAnimationStyle";break;
          case 27:setting="ambientEnvironment";break;case 28:setting="ambientGround";break;case 29:setting="holoEnabled";break;case 30:setting="ambientAurora";break;case 31:setting="ambientNebula";break;case 32:setting="ambientMeteor";break;case 33:setting="ambientHalo";break;case 34:setting="ambientStream";break;case 35:setting="ambientSpiritLights";break;case 36:setting="resonanceEnabled";break;
          case 37:setting="cineEnabled";break;case 38:setting="cineManual";break;case 39:setting="cineBars";break;case 40:setting="cineLyrics";break;case 41:setting="cineRoll";break;case 42:setting="cineAudioAware";break;case 43:setting="cineTrackTransition";break;
          case 44:setting="immersiveSound";break;case 45:setting="crossfade";break;case 46:setting="normalization";break;case 47:setting="eqPreset";break;
        }
        if(!setting)return false;
        if(std::string_view(setting).starts_with("cine")&&!lyra_camera::compatible())return false;
        for(const auto& row:quickSettings)if(std::string_view(row.key)==setting){int old=quickValue(row);setConfig(setting,row.toggle?(old?"false":"true"):std::to_string(old>=row.high?row.low:old+1));return true;}
        return false;
    }
    // Measure proportional glyph advances at a fixed reference size. Cache
    // per string; no bitmap/image registration or JNI call per render frame.
    float hudWidth(const std::string& value,float size){
        if(value.empty())return 0.f;
        auto it=hudTextMetrics_.find(value);if(it!=hudTextMetrics_.end())return it->second*size;
        float em=lm_hud_layout::fallbackWidth(value);
        EnvScope scope(vm_);auto* env=scope.env;
        if(env&&env->PushLocalFrame(12)==0){
            jclass pc=env->FindClass("android/graphics/Paint");
            if(pc){auto ctor=env->GetMethodID(pc,"<init>","(I)V");auto sz=env->GetMethodID(pc,"setTextSize","(F)V");auto measure=env->GetMethodID(pc,"measureText","(Ljava/lang/String;)F");
                if(ctor&&sz&&measure&&!env->ExceptionCheck()){auto paint=env->NewObject(pc,ctor,3);auto str=toJava(env,value);
                    if(paint&&str&&!env->ExceptionCheck()){env->CallVoidMethod(paint,sz,48.f);const float w=env->CallFloatMethod(paint,measure,str);if(!env->ExceptionCheck()&&std::isfinite(w)&&w>0.f)em=w/48.f;}}
            }
            if(env->ExceptionCheck())env->ExceptionClear();
            env->PopLocalFrame(nullptr);
        }
        if(hudTextMetrics_.size()>=768)hudTextMetrics_.erase(hudTextMetrics_.begin(),std::next(hudTextMetrics_.begin(),128));
        hudTextMetrics_.emplace(value,em);return em*size;
    }
    float hudPlaybackAlpha_=0.f;
    int64_t hudPlaybackStamp_=0;
    // Beta12 HUD Ultra state (paint thread only, serialized by paintMu_).
    float hudUltraAge_=1.f;bool hudUltraShown_=false,hudUltraExiting_=false;
    lyra_ultra::Envelope hudUltraBeat_{};
    std::string hudUltraTrack_;float hudUltraFlipAge_=1.f;
    struct FadeCue {std::vector<Lyric> lines;std::string title,artist,track;int elapsed=0,total=0;size_t winBegin=0,winEnd=0;};
    FadeCue fadeCue_;
    std::string palettePendingKey_;int64_t palettePendingSince_=0;
    void flushSettingsIfDue(){
        const int64_t at=settingsFlushAtMs_.load();
        if(!at)return;
        const int64_t nowMs=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        if(nowMs<at)return;
        std::lock_guard lock(settingsFileMu_);
        if(!settingsWritePending_){settingsFlushAtMs_=0;return;}
        // Beta11: a failed write keeps the pending flag AND
        // schedules a retry (1 s, doubling to an 8 s cap) instead
        // of clearing the deadline and losing the coalesced burst
        // until the next unrelated setting change.
        if(writeSettingsLocked()){
            settingsFlushRetryMs_=1000;
        }else{
            settingsFlushAtMs_=nowMs+settingsFlushRetryMs_;
            settingsFlushRetryMs_=std::min<int64_t>(
                settingsFlushRetryMs_*2,8000);
        }
    }
    void paint(){
        flushSettingsIfDue();
        lyra_perf::Scope timing(lyra_perf::Hud);
        std::lock_guard paintLock(paintMu_);
        if(!enabled_)return;
        UI l=measure(hudSize_,hudX_,hudY_,panelTop_,compactUi_);
        reserveHudLyricSpace(l,hudLyrics_&&!hudLyricFree_,hudLyricPosition_);
        if(!l.ok())return;
        pl::modmenu::HudEditorElement hudElement;
        hudElement.elementId="compact-player";hudElement.displayName="Aurelis Lyra HUD";
        hudElement.positionKeyX="hudX";hudElement.positionKeyY="hudY";
        hudElement.snapGroup="levimusic";hudElement.x=l.mini.x;hudElement.y=l.mini.y;
        hudElement.width=l.mini.w;hudElement.height=l.mini.h;
        hudElement.gridSize=8.f*l.s;hudElement.snapThreshold=12.f*l.s;
        hudElement.gridGap=6.f*l.s;hudElement.snapFlags=pl::modmenu::HudSnapGrid|
            pl::modmenu::HudSnapElements|pl::modmenu::HudSnapScreenCenter;
        pl::modmenu::submitHudEditorElements(MODULE,
            std::span<const pl::modmenu::HudEditorElement>(&hudElement,1));
        std::string title,artist,info,query,lyric,coverImage,coverUrl,worldTrack,ambientPaletteKey;
        std::vector<Track> tracks,queueTracks;
        std::vector<std::string> playlistNames;
        std::string localFolder,discoveryHeading,discoveryHint,discoveryError,collectionMenu;int extensionEditing=-1;bool browseOpen=false;bool librarySearchTyping=false,classicBulk=false;std::set<std::string> classicSelected;
        std::string activePlaylist;
        const std::vector<Lyric> emptyLyrics;
        const std::vector<Lyric>* timedSnapshot=&emptyLyrics;
        float lyricAge=100.f;
        int current,page,elapsed,total,volume,libraryMode,rightTab,settingsPage,settingsScroll,
            repeatMode,bindingAction,bindingPending;
        bool open,showHud,hudEnabled,playing,typing,settingsOpen,shuffle,bridgePlaylist,playlistQueue,
            lyricsAutoScroll;
        lyra_keys::Bindings keybinds{};
        std::string keyLastText="Last key: none yet";
        float panelAge=1.f,contentAge=1.f;
        {
            std::lock_guard lock(mu_);
            title=title_;artist=artist_;info=offlineBusy_?offlineStatus_:info_;query=query_;lyric=lyricsOn_?lyric_:"";
            coverImage=coverImageId_;coverUrl=coverUrl_;worldTrack=lyricTrackKey_;ambientPaletteKey=ambientPaletteKey_;
            if(open_&&!modernMenu_&&!webVisible_){if(rightTab_==0||(rightTab_==3&&libraryMode_==2))tracks=results_;if(rightTab_==1)queueTracks=queueTracks_;if(rightTab_==3&&libraryMode_==1)playlistNames=classicLibraryLocked();localFolder=localFolder_;librarySearchTyping=librarySearchTyping_;}
            collectionMenu=classicCollectionMenu_;extensionEditing=classicExtensionEdit_;discoveryHeading=catalogTitle_;discoveryError=catalogError_;browseOpen=catalogQuery_.starts_with("@browse:");if(hintQuery_==query_)discoveryHint=hintFirst_;
            activePlaylist=activePlaylist_;libraryMode=libraryMode_;rightTab=std::clamp(rightTab_,0,3);classicBulk=classicBulk_&&classicBulkScope_==bulkScopeLocked()&&(rightTab==0||(rightTab==3&&libraryMode==2));if(classicBulk)classicSelected=classicBulkIds_;
            settingsPage=settingsPage_;settingsScroll=settingsScroll_;settingsOpen=settingsOpen_;
            if(worldLyrics3D_||lm_world3d::holoEnabled.load()||lyra_camera::get("cineEnabled")||lm_world3d::ambientEnvironment.load()||(lyricsOn_&&hudLyrics_)||(open_&&!modernMenu_&&!webVisible_)){
                if(paintedLyricRevision_!=lyricPaintRevision_){paintLyricsCache_=lyrics_;paintedLyricRevision_=lyricPaintRevision_;}
                timedSnapshot=&paintLyricsCache_;
            }else if(!paintLyricsCache_.empty()){std::vector<Lyric>().swap(paintLyricsCache_);paintedLyricRevision_=0;}
            const auto& timedLyrics=*timedSnapshot;
            if(!modernMenu_&&!webVisible_&&rightTab==2&&lyricsAutoScroll_&&!timedLyrics.empty()){
                int active=0;
                const auto next=std::upper_bound(timedLyrics.begin(),timedLyrics.end(),elapsed_,[](int time,const Lyric& line){return time<line.ms;});
                active=std::max(0,int(next-timedLyrics.begin())-1);
                page_=lm_hud_layout::followPage(active,timedLyrics.size(),l.rows.size());
            }
            panelAge=std::chrono::duration<float>(std::chrono::steady_clock::now()-panelToggled_).count();
            contentAge=std::chrono::duration<float>(std::chrono::steady_clock::now()-contentChanged_).count();
            lyricAge=std::chrono::duration<float>(std::chrono::steady_clock::now()-lyricChanged_).count();
            if(open_&&!modernMenu_&&!webVisible_&&!settingsOpen_){
                const size_t count=rightTab==0?tracks.size():rightTab==1?queueTracks.size():rightTab==2?timedLyrics.size():libraryMode==1?playlistNames.size():tracks.size();
                page_=lm_hud_layout::listPage(page_,count,l.rows.size());
            }
            current=selected_;page=page_;lyricsAutoScroll=lyricsAutoScroll_;
            elapsed=elapsed_;total=total_;volume=volume_;
            lyra_camera::setPlayback(playing_,open_||settingsOpen_||webVisible_||typing_);
            open=open_;hudEnabled=hud_;showHud=hud_&&!lyra_camera::hideHud();playing=playing_;typing=typing_;
            repeatMode=repeatMode_;shuffle=shuffle_;bridgePlaylist=bridgePlaylistQueue_;
            playlistQueue=standalonePlaylistQueue_;
            expireHeldKeysLocked(std::chrono::steady_clock::now());
            keybinds=keybinds_;bindingAction=bindingAction_;bindingPending=bindingPending_;
            if(keyLastCode_>0)keyLastText="Last key: "+keyLastName_+" ("+
                std::to_string(keyLastCode_)+") "+
                (keyLastAction_.empty()?"no action":keyLastAction_)+
                " "+keyLastTime_+" "+keyLastSource_;
            if(useBridge_ && playing_) {
                auto age=std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now()-bridgePositionStamp_).count();
                elapsed=static_cast<int>(std::min<int64_t>(total>0?total:INT32_MAX,
                    static_cast<int64_t>(elapsed)+std::clamp<int64_t>(age,0,1300)));
            }else if(!useBridge_&&playing_){
                const auto age=std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now()-playerPositionStamp_).count();
                elapsed=static_cast<int>(std::min<int64_t>(total>0?total:INT32_MAX,
                    static_cast<int64_t>(elapsed)+std::clamp<int64_t>(age,0,30000)));
            }
        }
        const auto& timedLyrics=*timedSnapshot;
        std::vector<pl::modmenu::DrawCommand> out;
        out.reserve(256);
        const bool native=modernMenu_.load()||webVisible_.load()||webStopping_.load();
        // Native mode replaces only the large music menu. The proven legacy
        // compact HUD remains visible and is the launcher for the Ore UI.
        if((native&&open)||webStopping_)showHud=false;
        const bool legacyOpen=open&&!native;
        const bool moving=animation_ && playing;
        float panelProgress=std::clamp(panelAge/.24f,0.f,1.f);
        panelProgress=panelProgress*panelProgress*(3.f-2.f*panelProgress);
        const float panelFade=animation_?(legacyOpen?panelProgress:1.f-panelProgress):1.f;
        const bool panelVisible=legacyOpen||(!native&&animation_&&panelAge<.24f);
        const float u=panelVisible?l.m:l.s;
        const bool compact=compactUi_.load();
        const float tick=std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch()).count();
        const int64_t visualNow=lm_world3d::nowMs();
        lm_world3d::globalVisualQuality=globalVisualQuality_.load();
        const auto visualMusic=lyra_music_signal::shared.read();
        const float visualDt=hudPlaybackStamp_?std::clamp(float(visualNow-hudPlaybackStamp_)*.001f,0.f,.2f):0.f;
        hudPlaybackStamp_=visualNow;hudPlaybackAlpha_=lyra_ambient::visibility(hudPlaybackAlpha_,playing,visualDt);
        const float hudVisibility=lyra_ambient::fade(hudPlaybackAlpha_);lm_world3d::playbackVisualAlpha=hudVisibility;
        // Keep the last visible lyric neighborhood during stop/track buffering.
        // It is used only by the lyric overlays, never the library or player menu.
        if(playing){
            {   // Beta10 exact-output: copy the retained window only when
                // the window itself (or track) changes, not every frame.
                const size_t next=size_t(std::upper_bound(timedLyrics.begin(),timedLyrics.end(),elapsed,[](int value,const Lyric& line){return value<line.ms;})-timedLyrics.begin());
                const auto window=lyra_ambient::fadeCueWindow(timedLyrics.size(),next);
                if(fadeCue_.track!=worldTrack||fadeCue_.lines.empty()||
                   fadeCue_.winBegin!=window[0]||fadeCue_.winEnd!=window[1]){
                    fadeCue_.lines.assign(timedLyrics.begin()+window[0],timedLyrics.begin()+window[1]);
                    fadeCue_.winBegin=window[0];fadeCue_.winEnd=window[1];
                }
            }
            fadeCue_.title=title;fadeCue_.artist=artist;fadeCue_.track=worldTrack;fadeCue_.elapsed=elapsed;fadeCue_.total=total;
        }else if(hudPlaybackAlpha_<=0.f)fadeCue_={};
        const bool retainCue=!playing&&hudVisibility>.001f&&timedLyrics.empty()&&(!fadeCue_.lines.empty()||!fadeCue_.title.empty());
        const auto& visualLyrics=retainCue?fadeCue_.lines:timedLyrics;
        const auto& visualTitle=retainCue?fadeCue_.title:title;
        const auto& visualArtist=retainCue?fadeCue_.artist:artist;
        const int visualElapsed=retainCue?fadeCue_.elapsed:elapsed,visualTotal=retainCue?fadeCue_.total:total;
        std::string visualTrack=retainCue?fadeCue_.track:worldTrack;
        const std::string paletteKey=ambientPaletteKey.empty()?coverUrl:ambientPaletteKey;
        auto ambientPalette=lm_oreui::paletteFor(paletteKey);
        if(palettePendingKey_!=paletteKey){palettePendingKey_=paletteKey;palettePendingSince_=visualNow;}
        lm_oreui::Palette readyPalette;
        const bool paletteReady=lm_oreui::knownWorldPalette(paletteKey,readyPalette);
        // A pending or unavailable cover cannot flash a neutral color for a frame.
        // After a bounded wait, genuinely unavailable art eases to neutral.
        if(paletteReady||paletteKey.empty()||visualNow-palettePendingSince_>=8000){
            const auto& targetPalette=paletteReady?readyPalette:lm_oreui::Palette{"#808080","#808080","#808080"};
            lyra_ambient::Palette target{};for(size_t i=0;i<3;++i)target[i]=lm_lyrics_fx::fromArgb(paletteColor(targetPalette[i]));lm_world3d::publishAmbientPalette(target);
        }
        // 1.9.9 Special Environment feed + toast drain (same update-toast
        // popup in Modern UI via state.specialEnv.toast*; Classic info line).
        lm_world3d::specialOnSong(title,artist,playing,elapsed,total);
        for(const auto& event:lm_world3d::specialTakeToasts()){
            if(event.index<0||event.index>=lyra_special::kCount)continue;
            const auto& entry=lyra_special::kCatalog[size_t(event.index)];
            std::lock_guard lock(mu_);
            if(event.type==lyra_special::ToastEvent::Type::Activated&&!event.preview){
                // Returning from preview to the same song scene: no re-toast.
                if(!(specialToastSongShown_&&specialToastIndex_==event.index)){
                    specialToastTitle_="Special Environment: "+std::string(entry.environment);
                    specialToastSub_=std::string(entry.title)+" - "+std::string(entry.artist);
                    ++specialToastSeq_;info_=specialToastTitle_;
                }
                specialToastSongShown_=true;specialToastIndex_=event.index;
            }else if(event.type==lyra_special::ToastEvent::Type::Restored&&
                     specialToastSongShown_&&specialToastIndex_==event.index){
                specialToastTitle_="Special Environment ended";
                specialToastSub_=std::string(entry.environment)+" restored your environment";
                ++specialToastSeq_;specialToastSongShown_=false;specialToastIndex_=-1;
                info_=specialToastSub_;
            }
        }
        if(lm_world3d::ambientEnvironment.load()||lm_world3d::holoEnabled.load()){
            int vocal=-1;
            if(!timedLyrics.empty()){
                vocal=0;const auto it=std::upper_bound(timedLyrics.begin(),timedLyrics.end(),elapsed,[](int v,const Lyric& line){return v<line.ms;});
                if(it!=timedLyrics.begin()){const auto& line=*(it-1);const int next=it!=timedLyrics.end()?it->ms:std::max(line.ms+5000,total);const int end=line.endMs>line.ms?std::min(line.endMs,next):std::min(next,line.ms+6000);if(elapsed<end&&!line.line.empty())vocal=1;}
            }
            if(lm_world3d::holoEnabled.load()){
                const int q=globalVisualQuality_.load();
                const int tier=lyra_world_music::resolutionTier(q,lm_lyrics_fx::qualityTier(lm_world3d::lyricQualityProfile.load(),lm_world3d::lyricFxQuality.load()),lm_world3d::holoResolution.load(),0);
                static thread_local lyra_world_music::Detail textDetail;
                static thread_local int64_t textStamp=0;
                const float textDt=textStamp?std::clamp(float(visualNow-textStamp)*.001f,0.f,.2f):.016f;
                textStamp=visualNow;
                const int textTier=textDetail.update(std::max(0,tier-lm_world3d::effectivePressure()),textDt);
                struct HoloTextCache {
                    std::string title,artist;
                    std::array<lm_world3d::HoloTextPtr,4> titleMesh{},artistMesh{};
                    std::array<bool,4> ready{};
                };
                static thread_local HoloTextCache cache;
                if(cache.title!=title||cache.artist!=artist){cache={};cache.title=title;cache.artist=artist;}
                const size_t level=size_t(textTier);
                if(!cache.ready[level]){
                    {
                        EnvScope scope(vm_);
                        if(scope){
                            cache.titleMesh[level]=shapeHoloText(scope.env,title,textTier);
                            cache.artistMesh[level]=shapeHoloText(scope.env,artist,textTier);
                            cache.ready[level]=true;
                        }
                    }
                }
                lm_world3d::publishHolo(worldTrack,title,artist,paletteKey,elapsed,total,playing,vocal==1,tier,cache.titleMesh[level],cache.artistMesh[level]);
            }
            lm_world3d::ambientVocal=playing?vocal:-1;lm_world3d::ambientSongPosition=elapsed;lm_world3d::ambientSongDuration=total;
            if(playing&&!worldTrack.empty())lm_world3d::ambientTrackKey=lyra_atmosphere::trackKey(worldTrack);
        }
        if(lyra_camera::trackTransitionVisible()&&playing&&!worldTrack.empty()){
            lyra_camera::TrackCard card{worldTrack,title,artist,coverImage,hudWidth(title,1.f),hudWidth(artist,1.f)};
            for(size_t i=0;i<3;++i)card.palette[i]=paletteColor(ambientPalette[i]);
            lyra_camera::updateTrackCard(std::move(card));
        }
        if(lyra_camera::get("cineEnabled")){
            lyra_camera::setVisualBudget(globalVisualQuality_.load(),lm_world3d::effectivePressure());
            lyra_cine_smart::Cue cue;lyra_camera::LetterCue letter;
            cue.elapsed=elapsed;cue.trackDuration=total;cue.timed=!timedLyrics.empty();cue.hudLyrics=playing&&lyricsOn_&&hudLyrics_;
            cue.audioValid=playing&&lm_world3d::audioSpectrumReady.load()&&visualMusic.fresh(uint64_t(visualNow));
            cue.energy=cue.audioValid?visualMusic.energy:0.f;
            cue.onset=cue.audioValid?visualMusic.onset:0.f;
            cue.futureEnergy=cue.audioValid?visualMusic.futureEnergy:-1.f;
            const auto next=std::upper_bound(timedLyrics.begin(),timedLyrics.end(),elapsed,[](int value,const Lyric& line){return value<line.ms;});
            if(next!=timedLyrics.end())cue.next=next->ms;
            if(next!=timedLyrics.begin()){
                const auto& item=*(next-1);
                const int stop=cue.next>item.ms?cue.next:std::max(item.ms+4000,total);
                cue.end=item.endMs>item.ms?std::min(stop,item.endMs):stop;
                if(!item.words.empty()&&item.words.back().endMs>item.ms)cue.end=std::min(cue.end,item.words.back().endMs+250);
                cue.vocal=elapsed<cue.end&&!item.line.empty();cue.words=int(item.words.size());cue.duration=std::max(1,cue.end-item.ms);
                const auto phrase=lyra_cine_smart::wordPhrase(item.words,elapsed,cue.end);cue.phraseEnd=phrase.end;cue.localDensity=phrase.density;
                if(playing&&cue.vocal&&hudEnabled&&lyricsOn_&&hudLyrics_&&lyra_camera::get("cineEnabled")&&lyra_camera::get("cineBars")&&lyra_camera::get("cineLetterLyrics")){
                    letter.line=item.line;letter.reading=romanizeLyrics_&&hudLyricRomanized_?item.romanized:"";
                    letter.timed=!item.words.empty();
                    if(letter.timed&&lyra_camera::get("cineLetterKaraoke"))letter.sung=lm_timing::revealedText(item.line,item.words,elapsed);
                    letter.width=hudWidth(letter.line,1.f);letter.readingWidth=hudWidth(letter.reading,1.f);letter.sungWidth=hudWidth(letter.sung,1.f);
                    const float bar=l.h*lyra_camera::get("cineBarSize")*.01f;
                    const float em=l.w*.90f/std::max(1.f,bar*.70f*lyra_camera::get("cineLetterSize")*.01f);
                    cue.hudTextLoad=std::clamp(std::max(letter.width,letter.readingWidth*.75f)/std::max(1.f,em)-.65f,0.f,1.f);
                    if(bar>=24.f&&letter.width>em*1.55f){
                        struct LetterWrapCache{std::string text;float width=0;std::vector<lm_hud_layout::Row> rows;};
                        static thread_local LetterWrapCache cached;
                        const float wrapWidth=std::max(em,letter.width*.54f);
                        if(cached.text!=item.line||std::abs(cached.width-wrapWidth)>.1f){cached.text=item.line;cached.width=wrapWidth;cached.rows=lm_hud_layout::wrap(item.line,wrapWidth,2,[&](const std::string& value){return hudWidth(value,1.f);});}
                        const auto& rows=cached.rows;
                        if(rows.size()==2){
                            const auto sungSize=letter.sung.size();
                            auto prefix=[&](const auto& row){return row.text.substr(0,lm_hud_layout::safePrefix(row.text,sungSize>row.offset?sungSize-row.offset:0));};
                            cue.hudTextLoad=1.f;
                            letter.line=rows[0].text;letter.line2=rows[1].text;letter.sung=prefix(rows[0]);letter.sung2=prefix(rows[1]);
                            letter.width=hudWidth(letter.line,1.f);letter.width2=hudWidth(letter.line2,1.f);
                            letter.sungWidth=hudWidth(letter.sung,1.f);letter.sungWidth2=hudWidth(letter.sung2,1.f);
                        }
                    }
                    letter.alpha=std::clamp(float(elapsed-item.ms)/180.f,0.f,1.f)*std::clamp(float(cue.end-elapsed)/180.f,0.f,1.f)*hudVisibility;
                }
            }
            cue.hologramStage=int(lyra_cine_v2::hologramIntent(lm_world3d::holoEnabled.load(),lm_world3d::holoIntro.load(),playing,cue.vocal,elapsed,total,lm_world3d::holoDuration.load(),lm_world3d::holoCinematicMode.load()));
            lyra_camera::setCue(cue,std::move(letter));
        }
        const int season=lm_world3d::activeSeason();
        struct SeasonUi{lyra_cine_lyrics::SeasonFade fade;int requested=0;float introAge=0.f;bool announced=false;};
        static thread_local SeasonUi eventUi;
        if(eventUi.requested!=season){eventUi.requested=season;eventUi.introAge=0.f;eventUi.announced=false;}
        eventUi.fade.update(season,visualDt);
        const float seasonBlend=lyra_ambient::fade(eventUi.fade.mix);
        const uint32_t ambientPrimary=mixColor(paletteColor(ambientPalette[0]),eventUi.fade.kind==1?0xFF176748U:0xFF866022U,seasonBlend);
        const uint32_t ambientSecondary=mixColor(paletteColor(ambientPalette[1]),eventUi.fade.kind==1?0xFFA73544U:0xFF344A91U,seasonBlend);
        const uint32_t ambientAccent=mixColor(paletteColor(ambientPalette[2]),eventUi.fade.kind==1?0xFFDFFFEAU:0xFFFFD780U,seasonBlend);
        lm_world3d::lyricCoverColors[0]=ambientPrimary;lm_world3d::lyricCoverColors[1]=ambientSecondary;lm_world3d::lyricCoverColors[2]=ambientAccent;
        const uint32_t ambientDeep=mixColor(ambientPrimary,0xFF080A0FU,.72f);
        const uint32_t ambientPanel=mixColor(ambientSecondary,0xFF11141AU,.66f,239);
        const uint32_t ambientCard=mixColor(ambientPrimary,0xFF171A20U,.72f,224);
        const uint32_t ambientSoft=mixColor(ambientAccent,0xFFFFFFFFU,.17f);
        const float contentRaw=animation_?std::clamp(contentAge/.34f,0.f,1.f):1.f;
        const float contentMotion=contentRaw*contentRaw*(3.f-2.f*contentRaw);
        // Client-only native 3D scene: independent from Behavior Packs or servers.
        if(worldLyrics3D_){
            std::string worldLine,worldReading;
            const std::vector<lm_timing::WordCue>* wordCues=nullptr;
            int worldIndex=-1;
            int cueStart=std::max(0,visualElapsed-500),cueEnd=visualElapsed+3000;
            // Lyrics snapshots are timestamp ordered; select the last cue at or
            // before playback position, including equal-timestamp groups.
            const auto activeWorld=std::upper_bound(visualLyrics.begin(),visualLyrics.end(),visualElapsed,
                [](int value,const Lyric& item){return value<item.ms;});
            if(activeWorld!=visualLyrics.begin()){
                const auto i=size_t(activeWorld-visualLyrics.begin()-1);
                const auto& item=visualLyrics[i];
                worldIndex=int(i);
                worldLine=item.line;
                // Beta5: 3D romanization has its own opt-in (default
                // off); HUD romanization must not enable it here.
                if(lyric3dRomanized_.load())
                    worldReading=!item.romanizedWorld.empty()?item.romanizedWorld:item.romanized;
                wordCues=&item.words;
                cueStart=item.ms;
                cueEnd=i+1<visualLyrics.size()?visualLyrics[i+1].ms:
                    (visualTotal>item.ms?visualTotal:item.ms+3500);
                int lastStart=-1,lastEnd=-1;
                for(const auto& word:item.words)if(word.endMs>lastEnd){lastStart=word.startMs;lastEnd=word.endMs;}
                // LRC line-only timing is not evidence of an instrumental break.
                // An explicit final end is used only with an upcoming cue.
                const int explicitEnd=i+1<visualLyrics.size()?item.endMs:0;
                cueEnd=lm_lyrics_experience::vocalEnd(item.ms,cueEnd,explicitEnd,lastStart,lastEnd);
            }
            // During a real instrumental gap, replace the expired vocal line
            // with a gentle musical interlude instead of leaving stale words.
            int interludeStart=-1,interludeEnd=-1;
            if(worldIndex>=0){
                interludeEnd=worldIndex+1<int(visualLyrics.size())?
                    visualLyrics[size_t(worldIndex+1)].ms:(visualTotal>0?visualTotal:cueEnd);
                interludeStart=std::min(interludeEnd,cueEnd);
            }else if(!visualLyrics.empty()){
                interludeStart=0;interludeEnd=visualLyrics.front().ms;
            }
            bool instrumental=interludeStart>=0&&interludeEnd-interludeStart>900&&
               visualElapsed>=interludeStart&&visualElapsed<interludeEnd;
            int experienceStage=0,experienceStyle=0;
            int worldPosition=visualElapsed;bool worldPlaying=playing;
            if(instrumental){
                experienceStage=2;
                experienceStyle=lm_lyrics_experience::instrumentStyle(lm_world3d::lyricInstrumentStyle.load(),lm_world3d::lyricIntensityPreset.load());
                worldLine=std::string(lm_lyrics_experience::instrumentText(experienceStyle));
                wordCues=nullptr;cueStart=interludeStart;cueEnd=std::max(interludeStart+1,interludeEnd);
            }
            const int introEnd=visualLyrics.empty()?0:lm_lyrics_experience::introEnd(visualLyrics.front().ms,lm_world3d::lyricIntroSeconds.load());
            if(lm_world3d::lyricIntro.load()&&!visualTrack.empty()&&visualElapsed>=0&&visualElapsed<introEnd){
                experienceStage=1;experienceStyle=lm_world3d::lyricIntroStyle.load();
                worldLine=visualTitle;if(lm_world3d::lyricIntroArtist.load()&&!visualArtist.empty())worldLine+=" · "+visualArtist;
                wordCues=nullptr;cueStart=0;cueEnd=introEnd;instrumental=false;
            }
            if(lm_world3d::lyricEnding.load()&&!visualTrack.empty()&&visualTotal>0&&visualElapsed>=visualTotal-1400&&worldIndex>=0&&
               (instrumental||visualElapsed>=cueEnd)){
                experienceStage=3;experienceStyle=lm_world3d::lyricEndingStyle.load();
                worldLine="♪";wordCues=nullptr;cueStart=std::max(0,visualTotal-1400);cueEnd=visualTotal;instrumental=false;
            }
            const int64_t previewLeft=lm_world3d::lyricPreviewUntil.load()-lm_world3d::nowMs();
            if(playing&&previewLeft>0)lm_world3d::lyricPreviewUntil=0;
            if(!playing&&previewLeft>0&&previewLeft<=8000){
                experienceStage=4;experienceStyle=0;visualTrack="__levimusic_visual_preview";
                worldPosition=int(8000-previewLeft);worldPlaying=true;
                cueStart=(worldPosition/4000)*4000;cueEnd=cueStart+4000;
                worldLine=cueStart==0?"Beyond the stars":"Into the quiet night";
                wordCues=nullptr;instrumental=false;
            }
            const int font=worldFont_.load();
            const bool rasterTrackChanged=rasterCacheTrack_!=visualTrack;
            if(rasterTrackChanged){rasterCache_.clear();rasterCachePixels_=0;rasterCacheTrack_=visualTrack;lastRaster_.reset();lastRasterText_.clear();lastRasterWords_.clear();}
            if(worldLine.empty()){rasterCache_.clear();rasterCachePixels_=0;lastRaster_.reset();lastRasterWords_.clear();lastRasterText_.clear();}
            const int rasterPressure=lm_world3d::effectivePressure();
            const bool ultraRaster=lyra_ultra::enabled(globalVisualQuality_.load());
            const int wantedHd=font==0?0:ultraRaster?lyra_ultra::rasterTier(rasterPressure)
                :lyra_cine_type::rasterTier(lm_world3d::lyricQualityProfile.load(),rasterPressure,lyra_camera::get("cineEnabled")&&lyra_camera::get("cineLyrics"));
            static thread_local lyra_cine_type::RasterQualityLatch rasterQuality;
            const int hdTier=rasterQuality.update(wantedHd,cueStart,worldLine.empty()||wantedHd==0||rasterTrackChanged);
            const size_t cacheLimit=rasterPressure>=2?48000:rasterPressure==1?72000:100000;
            const size_t cacheEntries=rasterPressure>=2?2:rasterPressure==1?3:5;
            while(!rasterCache_.empty()&&(rasterCachePixels_>cacheLimit||rasterCache_.size()>cacheEntries)){rasterCachePixels_-=rasterCache_.front().pixels;rasterCache_.pop_front();}
            const int characters=lm_world3d::lyricV2Chars.load(),groupWords=lm_world3d::lyricV2Words.load();
            const bool phrase=lm_world3d::lyricV2Phrase.load();
            const bool compact=font!=0&&rasterPressure>=2;
            const auto style=lm_world3d::compositionStyle(font,characters,groupWords,phrase)|(uint32_t(hdTier)<<20)|(compact?1U<<22:0U);
            auto cachedRaster=[&](const std::string& line,const std::vector<lm_timing::WordCue>* cues)
                ->std::shared_ptr<const std::vector<lm_world3d::GlyphMesh>>{
                if(line.empty())return {};
                const auto same=[&](const RasterCacheEntry& e){
                    return e.text==line&&e.style==style&&e.words.size()==(cues?cues->size():0)&&
                        (!cues||std::equal(e.words.begin(),e.words.end(),cues->begin(),[](const auto& a,const auto& b){
                            return a.startMs==b.startMs&&a.endMs==b.endMs&&a.text==b.text;}));
                };
                if(lastRasterText_==line&&lastRasterStyle_==style&&lastRasterWords_.size()==(cues?cues->size():0)&&(!cues||std::equal(lastRasterWords_.begin(),lastRasterWords_.end(),cues->begin(),[](const auto& a,const auto& b){return a.startMs==b.startMs&&a.endMs==b.endMs&&a.text==b.text;}))){if(auto cached=lastRaster_.lock())return cached;}
                auto hit=std::find_if(rasterCache_.begin(),rasterCache_.end(),same);
                if(hit!=rasterCache_.end()){
                    auto entry=std::move(*hit);rasterCache_.erase(hit);rasterCache_.push_back(std::move(entry));
                    lastRaster_=rasterCache_.back().meshes;lastRasterText_=line;lastRasterStyle_=style;lastRasterWords_=cues?*cues:std::vector<lm_timing::WordCue>{};
                    return rasterCache_.back().meshes;
                }
                std::vector<lm_world3d::GlyphMesh> generated;
                EnvScope scope(vm_);
                if(!scope)return {};
                const auto timed=cues?std::span<const lm_timing::WordCue>(*cues):std::span<const lm_timing::WordCue>{};
                if(!rasterizeWorldText(scope.env,line,font,timed,generated,characters,groupWords,phrase,compact,hdTier)){
                    // HD is optional: keep shaped Unicode text with one bounded baseline retry.
                    if(hdTier==0||!rasterizeWorldText(scope.env,line,font,timed,generated,characters,groupWords,phrase,compact,0))return {};
                }
                size_t pixels=0;for(auto& m:generated){m.pixels.shrink_to_fit();m.outline.shrink_to_fit();pixels+=m.pixels.capacity()+m.outline.capacity();}
                auto result=std::make_shared<const std::vector<lm_world3d::GlyphMesh>>(std::move(generated));
                lastRaster_=result;lastRasterText_=line;lastRasterStyle_=style;lastRasterWords_=cues?*cues:std::vector<lm_timing::WordCue>{};
                if(pixels<=cacheLimit){
                    while(!rasterCache_.empty()&&(rasterCache_.size()>=cacheEntries||rasterCachePixels_+pixels>cacheLimit)){
                        rasterCachePixels_-=rasterCache_.front().pixels;rasterCache_.pop_front();
                    }
                    rasterCache_.push_back({line,style,cues?*cues:std::vector<lm_timing::WordCue>{},result,pixels});
                    rasterCachePixels_+=pixels;
                }
                return result;
            };
            auto current=cachedRaster(worldLine,wordCues);
            if(!current&&std::any_of(worldLine.begin(),worldLine.end(),[](unsigned char ch){return ch>=128;}))worldLine.clear();
            std::shared_ptr<const std::vector<lm_world3d::GlyphMesh>> upcoming;
            int nextStart=0;
            if(lyricsOn_&&lm_world3d::lyricV2Next.load()&&experienceStage==0&&worldIndex>=0&&worldIndex+1<int(visualLyrics.size())&&cacheEntries>2&&!lyra_camera::view().valid){
                const auto& next=visualLyrics[size_t(worldIndex+1)];
                if(next.ms>visualElapsed&&next.ms-visualElapsed<=2600){nextStart=next.ms;upcoming=cachedRaster(next.line,&next.words);}
            }
            lm_world3d::publish((lyricsOn_||experienceStage==4)?worldLine:std::string{},
                                 cueStart,cueEnd,worldPosition,worldPlaying,
                                 wordCues?std::span<const lm_timing::WordCue>(*wordCues):std::span<const lm_timing::WordCue>{},
                                 current?std::span<const lm_world3d::GlyphMesh>(*current):std::span<const lm_world3d::GlyphMesh>{},
                                 style,experienceStage==0?std::string_view(worldReading):std::string_view{},visualTrack,instrumental,experienceStage,experienceStyle,std::move(upcoming),nextStart,current);
        }
        else {
            if(lm_world3d::installed)lm_world3d::publish("");
            if(!rasterCache_.empty()||!lastRasterText_.empty()){rasterCache_.clear();rasterCachePixels_=0;rasterCacheTrack_.clear();lastRaster_.reset();lastRasterText_.clear();lastRasterWords_.clear();}
        }
        // The selected Modern menu owns the full surface even before HTML readiness.
        // Keep world lyrics independent; avoid constructing hidden Classic commands.
        if((native&&open)||webStopping_){pl::modmenu::submitDrawCommands(MODULE,std::span<const pl::modmenu::DrawCommand>{});return;}
        // Keep 3D lyrics and the old compact HUD running in native mode. Only
        // the old full menu is suppressed through legacyOpen/panelVisible.
        auto box=[&](Rect r,uint32_t color,float radius=9.f){
            pl::modmenu::DrawCommand c;
            c.type=pl::modmenu::DrawCommandType::RectFilled;
            c.x=r.x;c.y=r.y;c.w=r.w;c.h=r.h;c.x3=radius*u;c.color=color;out.push_back(std::move(c));
        };
        // Beta12 Classic i18n stage 1: translate Classic menu labels
        // through the generated native table (Latin-script languages;
        // non-Latin falls back to English). Resolved per paint from
        // uiLanguage_, so a language change applies immediately
        // without reopening. Auto reads the Android system locale.
        // HUD/Cinematic text is untouched: panelVisible is false
        // there. User content (profile/username, track, playlist,
        // lyric, query strings) is never translated.
        int classicLang=1;
        if(panelVisible){
            classicLang=uiLanguage_.load();
            if(classicLang==0){
                char locale[PROP_VALUE_MAX]={};
                __system_property_get("persist.sys.locale",locale);
                classicLang=lm_classic_i18n::resolveAuto(locale);
            }
        }
        const bool classicI18n=panelVisible&&
            lm_classic_i18n::columnFor(classicLang)>=0;
        std::set<std::string> classicUserStrings;
        if(classicI18n){
            for(const auto* v:{&title,&artist,&info,&query,&lyric,
                    &activePlaylist,&localFolder,&discoveryHeading})
                if(!v->empty())classicUserStrings.insert(*v);
            for(const auto& pr:profiles_.profiles())
                if(!pr.name.empty())classicUserStrings.insert(pr.name);
            size_t budget=1200;
            for(const auto& name:playlistNames){
                if(!budget--)break;
                classicUserStrings.insert(name);
            }
            for(const auto* list:{&tracks,&queueTracks})
                for(const auto& t:*list){
                    if(budget<2)break;
                    budget-=2;
                    classicUserStrings.insert(t.title);
                    classicUserStrings.insert(t.artist);
                }
            for(const auto& line:timedLyrics){
                if(!budget--)break;
                classicUserStrings.insert(line.line);
                if(!line.romanized.empty())classicUserStrings.insert(line.romanized);
            }
        }
        auto text=[&](float x,float y,std::string v,float size,uint32_t color,size_t max=60){
            if(classicI18n&&!classicUserStrings.count(v))
                v=lm_classic_i18n::label(classicLang,v);
            pl::modmenu::DrawCommand c;c.type=pl::modmenu::DrawCommandType::Text;
            c.x=x;c.y=y;c.size=size;c.color=color;c.text=shorten(v,max);
            out.push_back(std::move(c));
        };
        auto disc=[&](float x,float y,float radius,uint32_t color){
            pl::modmenu::DrawCommand c;c.type=pl::modmenu::DrawCommandType::CircleFilled;
            c.x=x;c.y=y;c.size=radius;c.color=color;out.push_back(std::move(c));
        };
        auto icon=[&](std::string name,float x,float y,float side){
            pl::modmenu::DrawCommand c;
            c.type=pl::modmenu::DrawCommandType::Image;
            c.x=x;c.y=y;c.w=side;c.h=side;
            c.color=0xFFFFFFFFU;
            c.imageId="levimusic.icon."+name;
            out.push_back(std::move(c));
        };
        auto outlineText=[&](float x,float y,std::string value,float size,float alpha,uint32_t overrideColor=0U,bool unlimited=false){
            uint32_t textAlpha=static_cast<uint32_t>(std::round(255.f*std::clamp(alpha,0.f,1.f)));
            uint32_t border=(textAlpha<<24)|0x00000000U;
            constexpr uint32_t lyricColors[]={0xFFFFFFU,0x9CEEFFU,0xFFDC91U,0xFFAFD7U};
            uint32_t white=(textAlpha<<24)|(overrideColor?overrideColor:lyricColors[hudLyricColor_.load()]);
            const float d=std::max(.5f,size*.11f)*hudLyricOutline_.load()*.01f;
            const int limit=hudLyricMaxChars_.load();
            const std::string visible=unlimited?std::move(value):lm_hud_layout::truncate(value,size_t(limit));
            if(d>.01f)for(int dy=-1;dy<=1;dy++){
                for(int dx=-1;dx<=1;dx++){
                    if(dx==0&&dy==0)continue;
                    text(x+dx*d,y+dy*d,visible,size,border,visible.size());
                }
            }
            text(x,y,visible,size,white,visible.size());
        };
        auto equalizer=[&](float x,float y,float width,float height){
            for(int i=0;i<4;i++){
                float wave=moving?(.25f+.75f*std::abs(std::sin(tick*3.4f+i*1.31f))):.35f;
                float bh=height*wave;
                box({x+i*width*.25f,y+height-bh,std::max(2.f,width*.13f),bh},C_MINT,1.8f);
            }
        };
        const float miniScale=std::clamp(hudSize_.load(),55,125)/100.f;
        if(legacyOpen&&settingsOpen){
            box({0,0,l.w,l.h},0xB0080B11U,0.f);
            box({l.outer.x,l.outer.y+4*u,l.outer.w,l.outer.h},0x99000000U,18.f);
            box(l.outer,withAlpha(ambientDeep,248),22.f);
            box({l.outer.x+3*u,l.outer.y+3*u,l.outer.w*.48f,l.outer.h-6*u},
                withAlpha(ambientPrimary,34),19.f);
            box({l.outer.x+l.outer.w*.52f,l.outer.y+3*u,l.outer.w*.48f-3*u,l.outer.h-6*u},
                withAlpha(ambientSecondary,30),19.f);
            box({l.outer.x+21*u,l.outer.y+17*u,3*u,25*u},ambientSoft,2.f);
            text(l.outer.x+34*u,l.outer.y+35*u,"AURELIS / SETTINGS",18*u,C_TEXT,32);
            text(l.outer.x+34*u,l.outer.y+52*u,settingsPage==16?lm_world3d::motionDiagnostics():(settingsPage>=17&&settingsPage<=19)?lm_world3d::ambientDiagnostics():extensionEditing>=0?"HTTPS URL: "+query+"_":settingsPage==6?"Catalog sources: opt-in search and optional audio fallback":"Changes are saved automatically",8.6f*u,C_DIM,90);
            box(l.close,withAlpha(ambientCard,240),10.f);
            icon("x",l.close.x+6*u,l.close.y+6*u,18*u);
            
            const Rect sidebar=settingsSidebar(l);
            const Rect content=settingsContent(l);
            box(sidebar,ambientPanel,14.f);
            box(content,ambientPanel,14.f);
            text(sidebar.x+10*u,sidebar.y-9*u,"CATEGORY",8.8f*u,C_DIM,12);
            text(content.x+10*u,content.y-9*u,settingsPageNames[settingsPage],8.8f*u,C_MINT,22);
            if(cameraSettingsPage(settingsPage))text(content.x+content.w*.44f,content.y-9*u,lyra_camera::status(),8.2f*u,C_DIM,32);
            for(int n=0;n<settingsVisibleRows(settingsPage);++n){
                const int target=settingsSidebarPage(settingsPage,n);if(target<0)continue;
                Rect tab=settingsCategoryRow(l,n,settingsPage);const bool active=n<settingsTopVisible()?settingsGroupFor(settingsPage)==settingsTopGroupAt(n):target==settingsPage;
                box(tab,active?withAlpha(ambientAccent,180):withAlpha(ambientCard,205),9.f);
                if(active)box({tab.x,tab.y+tab.h*.15f,3*u,tab.h*.7f},ambientSoft,2.f);
                text(tab.x+11*u,tab.y+tab.h*.61f,n<settingsTopVisible()?settingsTopNames[settingsTopGroupAt(n)]:settingsPageNames[target],std::min(9.2f*u,tab.h*.68f),
                     active?C_TEXT:C_DIM,20);
            }
            int categoryCount=settingsPage==5?keybindClassicCount:0;
            if(settingsPage!=5)categoryCount=static_cast<int>(std::count_if(
                quickSettings.begin(),quickSettings.end(),[&](const SettingRow& item){
                    return item.page==settingsPage&&visibleSettingRow(item);
                }));
            if(settingsPage==5){
                for(int visible=0;visible<7;++visible){
                    const int r=settingsScroll+visible;
                    if(r>=categoryCount)break;
                    const Rect row=settingsContentRow(l,visible);
                    const int bind=r-keybindClassicHeaderRows;
                    box(row,withAlpha(ambientCard,r%2?196:218),10.f);
                    if(r==0){
                        // Physical-keyboard hint + last real key seen.
                        text(row.x+13*u,row.y+row.h*.42f,
                             "Physical keyboard: tap a row, press a key (Esc works)",
                             9.6f*u,C_TEXT,58);
                        text(row.x+13*u,row.y+row.h*.82f,keyLastText,
                             8.8f*u,C_DIM,72);
                        continue;
                    }
                    if(r==1||r==2){
                        const bool on=r==1?keybindToast_.load():keybindTestMode_.load();
                        text(row.x+13*u,row.y+row.h*.60f,
                             r==1?"Keybind action toast"
                                 :"Keybind test mode (report only)",
                             10.7f*u,C_TEXT,40);
                        const Rect pill{row.x+row.w-70*u,row.y+6*u,57*u,row.h-12*u};
                        box(pill,on?withAlpha(ambientAccent,225):withAlpha(ambientCard,245),11.f);
                        disc(pill.x+(on?pill.w-13*u:13*u),pill.y+pill.h*.5f,7*u,C_TEXT);
                        continue;
                    }
                    if(bind>=int(keybinds.size())){text(row.x+13*u,row.y+row.h*.60f,bindingAction==bind?"Tap again to confirm":bind==int(keybinds.size())?"Clear All Bindings":"Reset All Bindings",10.7f*u,C_TEXT,31);continue;}
                    text(row.x+13*u,row.y+row.h*.60f,lyra_keys::actions[size_t(bind)].label,10.7f*u,C_TEXT,31);
                    const bool waiting=bindingAction==bind;
                    const std::string shown=waiting?(bindingPending?"Press "+keyName(bindingPending)+" again to replace":"PRESS A KEY"):keyName(keybinds[static_cast<size_t>(bind)]);
                    box({row.x+row.w-209*u,row.y+6*u,132*u,row.h-12*u},
                        waiting?withAlpha(ambientAccent,210):withAlpha(ambientCard,245),8.f);
                    text(row.x+row.w-198*u,row.y+row.h*.60f,shown,10.1f*u,C_TEXT,30);
                    text(row.x+row.w-66*u,row.y+row.h*.60f,"Reset",8.0f*u,C_DIM,5);
                    text(row.x+row.w-28*u,row.y+row.h*.60f,"X",10.f*u,C_TEXT,2);
                }
            }else{
                int categoryIndex=0;
                for(const auto& item:quickSettings){
                    if(item.page!=settingsPage||!visibleSettingRow(item))continue;
                    if(categoryIndex<settingsScroll){++categoryIndex;continue;}
                    const int visible=categoryIndex-settingsScroll;
                    if(visible>=7)break;
                    const Rect row=settingsContentRow(l,visible);
                    box(row,withAlpha(ambientCard,categoryIndex%2?196:218),10.f);
                    const std::string_view extensionKey=item.key;
                    std::string rowLabel=item.label;
                    if(extensionKey.starts_with("extensionRepoPick")){
                        std::lock_guard lock(extensionRepoMu_);const size_t index=size_t(extensionKey.back()-'0');
                        if(index<extensionRepoEntries_.size())rowLabel=extensionRepoEntries_[index].title;
                    }
                    text(row.x+14*u,row.y+row.h*.60f,rowLabel,10.9f*u,C_TEXT,45);
                    if(extensionKey=="discordPresence")
                        // Beta10: echo/reason must not truncate away.
                        text(row.x+14*u,row.y+row.h*.88f,discord_.detail(),7.f*u,C_DIM,90);
                    const int value=quickValue(item);
                    if(extensionKey.starts_with("extensionProbe")){
                        const std::string slot(1,extensionKey.back()),url=remembered(("extensionUrl"+slot).c_str(),"");
                        const auto status=extensionHealth(url);
                        text(row.x+14*u,row.y+row.h*.88f,status,7.f*u,C_DIM,45);
                        box({row.x+row.w-87*u,row.y+6*u,74*u,row.h-12*u},withAlpha(ambientAccent,180),8.f);
                        text(row.x+row.w-80*u,row.y+row.h*.60f,"CHECK",9.f*u,C_TEXT,10);
                    }else if(extensionKey.starts_with("extensionPriority")){
                        box({row.x+row.w-87*u,row.y+6*u,74*u,row.h-12*u},withAlpha(ambientAccent,180),8.f);
                        text(row.x+row.w-80*u,row.y+row.h*.60f,"ORDER "+std::to_string(value),9.f*u,C_TEXT,10);
                    }else if(extensionKey.starts_with("extensionRepo")){
                        std::string label=extensionKey=="extensionRepoTarget"?"SLOT "+std::to_string(extensionRepoTarget_.load()+1):extensionKey=="extensionRepoEdit"?(extensionRepoBusy_?"LOADING":"BROWSE"):"INSTALL";
                        box({row.x+row.w-87*u,row.y+6*u,74*u,row.h-12*u},withAlpha(ambientAccent,180),8.f);
                        text(row.x+row.w-80*u,row.y+row.h*.60f,label,9.f*u,C_TEXT,10);
                    }else if(extensionKey.starts_with("extensionEdit")||extensionKey.starts_with("extensionDelete")){
                        const std::string slot(1,extensionKey.back());
                        const auto url=remembered(("extensionUrl"+slot).c_str(),"");
                        std::string label=extensionKey.starts_with("extensionDelete")?"REMOVE":url.empty()?"ADD":"EDIT";
                        if(extensionKey.starts_with("extensionEdit")){
                            const auto shown=extensionEditing==slot[0]-'0'?query:url;
                            if(!shown.empty())text(row.x+14*u,row.y+row.h*.88f,shown,7.f*u,C_DIM,45);
                        }
                        box({row.x+row.w-87*u,row.y+6*u,74*u,row.h-12*u},withAlpha(ambientAccent,180),8.f);
                        text(row.x+row.w-80*u,row.y+row.h*.60f,label,10.f*u,C_TEXT,10);
                    }else if(std::string_view(item.key)=="menuRenderer"){
                        const Rect pill{row.x+row.w-120*u,row.y+6*u,107*u,row.h-12*u};
                        box(pill,withAlpha(ambientAccent,180),11.f);
                        text(pill.x+9*u,pill.y+pill.h*.62f,value?"MODERN":"CLASSIC",10.f*u,C_TEXT,10);
                    }else if(item.toggle){
                        const Rect pill{row.x+row.w-70*u,row.y+6*u,57*u,row.h-12*u};
                        box(pill,value?withAlpha(ambientAccent,225):withAlpha(ambientCard,245),11.f);
                        disc(pill.x+(value?pill.w-13*u:13*u),pill.y+pill.h*.5f,7*u,C_TEXT);
                    }else{
                        const float left=row.x+row.w*.52f;
                        const float barWidth=row.w*.48f-80*u;
                        box({left,row.y+row.h*.57f,barWidth,3*u},0xFF48515AU,2.f);
                        box({left,row.y+row.h*.57f,
                            barWidth*float(value-item.low)/float(std::max(1,item.high-item.low)),3*u},
                            0xFF9EDCE7U,2.f);
                        icon("chevron-left",row.x+row.w-76*u,row.y+8*u,16*u);
                        icon("chevron-right",row.x+row.w-35*u,row.y+8*u,16*u);
                        const std::string_view settingKey=item.key;
                        std::string displayValue=std::to_string(value);
                        if(settingKey=="lyricAnimationStyle")displayValue=std::array<const char*,9>{"Classic","Edit","Karaoke","Cinematic","Typewriter","Wave","Impact","Elastic","Drift"}[size_t(std::clamp(value,0,8))];
                        else if(settingKey=="cineMoodStyle")displayValue=std::array<const char*,6>{"Adaptive","Calm","Dynamic","Dreamy","Epic","Minimal"}[size_t(std::clamp(value,0,5))];
                        else if(settingKey=="lyricV2Entrance")displayValue=std::array<const char*,6>{"Fade","Impact","Elastic","Slide","Rise","Typewriter"}[size_t(std::clamp(value,0,5))];
                         else if(settingKey=="lyricV2Idle")displayValue=std::array<const char*,5>{"Static","Floating","Wave","Breath","Pulse"}[size_t(std::clamp(value,0,4))];
                         else if(settingKey=="lyricV2Exit")displayValue=std::array<const char*,5>{"Fade","Drift","Shrink","Dissolve","Scatter"}[size_t(std::clamp(value,0,4))];
                         else if(settingKey=="lyricV5Glide")displayValue=std::array<const char*,3>{"Auto","Standing","Low"}[size_t(std::clamp(value,0,2))];
                         else if(settingKey=="lyricV4Style")displayValue=std::array<const char*,4>{"Approach","Forward Follow","Flight Corridor","Cinematic Approach"}[size_t(std::clamp(value,0,3))];
                         else if(settingKey=="lyricV3Mode")displayValue=std::array<const char*,4>{"Auto","Sprint Only","High-Speed Only","Always"}[size_t(std::clamp(value,0,3))];
                         else if(settingKey=="lyricV2Preset")displayValue=std::array<const char*,7>{"Custom","Kinetic Edit","Dreamscape","Neon Impact","Japanese Aesthetic","Minimal Cinema","Rhythm Flow"}[size_t(std::clamp(value,0,6))];
                         else if(settingKey=="lyricIntensityPreset")displayValue=std::array<const char*,6>{"Chill","Normal","Hype","Dreamy","Minimal","Custom"}[size_t(std::clamp(value,0,5))];
                        else if(settingKey=="audioProfile")displayValue=std::array<const char*,4>{"Soft","Balanced","Intense","Auto Director"}[size_t(std::clamp(value,0,3))];
                        else if(settingKey=="lyricIntroStyle")displayValue=std::array<const char*,3>{"Cinematic","Minimal","Typewriter"}[size_t(std::clamp(value,0,2))];
                        else if(settingKey=="lyricIntroPlacement")displayValue=std::array<const char*,2>{"Center","Follow layout"}[size_t(std::clamp(value,0,1))];
                        else if(settingKey=="lyricInstrumentStyle")displayValue=std::array<const char*,9>{"Auto","Orbit","Floating","Waveform","Pulse","Stardust","Minimal","Spectrum ring","PCM waveform"}[size_t(std::clamp(value,0,8))];
                        else if(settingKey=="lyricEndingStyle")displayValue=std::array<const char*,4>{"Fade","Float","Shrink","Stardust"}[size_t(std::clamp(value,0,3))];
                        else if(settingKey=="lyricTypography")displayValue=std::array<const char*,4>{"Original","Soft Shadow","Neon Outline","Clean"}[size_t(std::clamp(value,0,3))];
                        else if(settingKey=="lyricFocusMode")displayValue=std::array<const char*,5>{"Default","Active Word","Spotlight","Progressive","Minimal"}[size_t(std::clamp(value,0,4))];
                        else if(settingKey=="hudCapsuleWeight")displayValue=std::array<const char*,3>{"Normal","Medium","Bold"}[size_t(std::clamp(value,0,2))];
                        else if(settingKey=="hudCapsuleWordColor")displayValue=std::array<const char*,4>{"Aqua","Gold","Rose","White"}[size_t(std::clamp(value,0,3))];
                        else if(settingKey=="lyricDirectorMode")displayValue=std::array<const char*,4>{"Auto","Chill","Balanced","Energetic"}[size_t(std::clamp(value,0,3))];
                        else if(settingKey=="hudCapsuleOverflow")displayValue=std::array<const char*,3>{"Smart Split","Smooth Scroll","Auto"}[size_t(std::clamp(value,0,2))];
                        else if(settingKey=="hudKaraokeStyle")displayValue=std::array<const char*,4>{"Instant","Smooth Fade","Progressive","Capsule Highlight"}[size_t(std::clamp(value,0,3))];
                        else if(settingKey=="discordActivityType")displayValue=value==1?"Listening":"Playing";
                        else if(settingKey=="uiLanguage")displayValue=std::array<const char*,13>{"Auto","English","Indonesian","Spanish","Portuguese (BR)","Japanese","Korean","Russian","German","French","Turkish","Chinese (S)","Hindi"}[size_t(std::clamp(value,0,12))];
                        else if(settingKey=="lyricScaleMode"||settingKey=="lyricDistanceMode")displayValue=value==1?"Per Camera":"Universal";
                        else if(settingKey=="lyricPlacementStyle"||settingKey=="lyricLayoutMode")displayValue=std::array<const char*,11>{"Legacy","Scatter","Orbit","Arc","Vertical Stack","Ground","Cinematic","Front View","Spatial Flow","Sky Horizon","Line"}[size_t(std::clamp(value,0,10))];
                        else if(settingKey=="lyricTrackingMode")displayValue=std::array<const char*,5>{"Legacy","Player","Camera","Anchored","Elastic"}[size_t(std::clamp(value,0,4))];
                        else if(settingKey=="lyricsPreset")displayValue=std::array<const char*,6>{"Default","Dreamy","Orbit","Minimal","Dynamic","Custom"}[size_t(std::clamp(value,0,5))];
                        else if(settingKey=="lyricFxColorMode")displayValue=std::array<const char*,7>{"Palette","Solid","Gradient","Rainbow","Album","Custom","Aurora"}[size_t(std::clamp(value,0,6))];
                        else if(settingKey=="lyricFxDirection")displayValue=std::array<const char*,3>{"Horizontal","Vertical","Diagonal"}[size_t(std::clamp(value,0,2))];
                        else if(settingKey=="ambientComposition"||settingKey=="ambientCaveTheme"||settingKey=="ambientWaterTheme")displayValue=std::array<const char*,15>{"Custom","Aurora Dream","Cosmic Dream","Silent Night","Celestial Symphony","Ethereal Garden","Elysian Night","Astral Symphony","Neon Resonance","Silent Horizon","Grand Symphony","Sakura Drift","Deep Ocean","Volcanic Ember","Golden Hour"}[size_t(std::clamp(value,0,14))];
                        else if(settingKey=="ambientStyle")displayValue=std::array<const char*,11>{"Auto","Celestial","Dreamscape","Fireflies","Aurora","Resonance","Stardust","Aurelis","Custom","Spirit Lights","Ethereal Garden"}[size_t(std::clamp(value,0,10))];
                         else if(settingKey.starts_with("ambient")&&settingKey.ends_with("Color"))displayValue=std::array<const char*,8>{"Ambient","Astral","Red","Amber","Green","Cyan","Blue","Violet"}[size_t(std::clamp(value,0,7))];
                         else if(settingKey=="lyricExpressiveStyle")displayValue=std::array<const char*,6>{"Existing","Flow","Resonance","Bloom","Drift","Impact"}[size_t(std::clamp(value,0,5))];
                         else if(settingKey=="holoResolution")displayValue=std::array<const char*,5>{"Adaptive","Low","Medium","High","Ultra"}[size_t(std::clamp(value,0,4))];
                         else if(settingKey=="holoCinematicMode")displayValue=std::array<const char*,3>{"Adaptive","Intro Only","Hidden"}[size_t(std::clamp(value,0,2))];
                         else if(settingKey=="holoStyle")displayValue=std::array<const char*,4>{"Minimal","Album","Spectrum","Cinematic"}[size_t(std::clamp(value,0,3))];
                         else if(settingKey=="ambientGroundPlacement")displayValue=value?"World Anchored":"Player Relative";
                         else if(settingKey=="ambientGroundStyle")displayValue=std::array<const char*,20>{"Pulse","Spectrum","Aurora","Rune","Bloom","Ripple","Orbit","3D Spectrum Ring","Celestial Pillars","Resonance Dome","Aurelis Vortex","3D Aurora Wave","Astral Bloom","Twin Spectrum","Energy Field","Pulse Wavefront","Resonance Ring","Pulse Wave","Holographic Field","Harmonic Waves"}[size_t(std::clamp(value,0,19))];
                         else if(settingKey=="globalVisualQuality")displayValue=std::array<const char*,5>{"Low","Medium","High","Custom","Ultra"}[size_t(std::clamp(value,0,4))];
                        else if(settingKey=="uiQualityMode")displayValue=std::array<const char*,4>{"Auto","Full","Lite","Minimal"}[size_t(std::clamp(value,0,3))];
                        else if(settingKey=="lyricQualityProfile")displayValue=std::array<const char*,5>{"Adaptive","Efficiency","Balanced","Quality","Ultra"}[size_t(std::clamp(value,0,4))];
                        else if(settingKey=="lyricFxQuality")displayValue=std::array<const char*,4>{"Low","Balanced","High","Ultra"}[size_t(std::clamp(value,0,3))];
                        else if(settingKey=="lyricFxColorA"||settingKey=="lyricFxColorB")displayValue=std::array<const char*,9>{"White","Sakura","Violet","Sky","Mint","Gold","Coral","Pearl","Lime"}[size_t(std::clamp(value,0,8))];
                        text(left,row.y+row.h*.36f,displayValue,9.8f*u,C_DIM,12);
                    }
                    ++categoryIndex;
                }
            }
            if(categoryCount>7)
                text(content.x+content.w-104*u,content.y+content.h-5*u,
                    "SCROLL "+std::to_string(settingsScroll+1)+" / "+
                    std::to_string(categoryCount),8.7f*u,C_DIM,22);
            if(canResetSettingsPage(settingsPage)){
                bool confirming=false;{std::lock_guard lock(mu_);confirming=cameraResetPage_==settingsPage&&std::chrono::steady_clock::now()<cameraResetUntil_;}
                const Rect reset=settingsResetCamera(l);box(reset,withAlpha(confirming?ambientAccent:ambientCard,238),9.f);
                text(reset.x+10*u,reset.y+20*u,confirming?"TAP TO CONFIRM":"RESET PREFERENCES",9.5f*u,C_TEXT,23);
            }
            const Rect advanced=settingsAdvanced(l);
            box(advanced,withAlpha(ambientCard,238),9.f);
            icon("settings-2",advanced.x+10*u,advanced.y+6*u,17*u);
            text(advanced.x+34*u,advanced.y+20*u,"ADVANCED",9.5f*u,C_TEXT,12);
            pl::modmenu::submitDrawCommands(MODULE,out);
            return;
        }
        if(!panelVisible) {
            if(season&&eventUi.fade.kind==season&&!native&&showHud&&!eventUi.announced&&!lyra_camera::letterboxLyrics()){
                eventUi.introAge+=visualDt;
                const float a=std::min({1.f,eventUi.introAge/.45f,(4.f-eventUi.introAge)/.65f});
                if(a>0.f){const std::string greeting=season==1?"Merry Christmas":"Happy New Year 2027";const float fs=std::min(13.f*l.s,l.w*.8f/std::max(.1f,hudWidth(greeting,1.f)));const float w=hudWidth(greeting,fs)+20.f*l.s;
                    box({(l.w-w)*.5f,8.f*l.s,w,fs*1.9f},withAlpha(ambientDeep,int(a*220.f)),10.f);
                    text((l.w-hudWidth(greeting,fs))*.5f,8.f*l.s+fs*1.25f,greeting,fs,withAlpha(ambientSoft,int(a*255.f)),greeting.size());}
                if(eventUi.introAge>=4.f)eventUi.announced=true;
            }
            // Beta12 HUD Ultra: spring enter/exit, accent glow, progress
            // shimmer, enveloped beat pulse on the cover, track-change
            // cover flip + title slide. Below Ultra every value collapses
            // to the previous static geometry/colours. Beta13: glow is
            // scaled per theme (lm_hud::glowStrength) at every quality --
            // Minimal is exactly 0, Glass/Neon/Sunset carry the glow,
            // Classic/Vinyl/Lyrics/Bar stay subdued.
            const bool ultraHud=lyra_ultra::enabled(globalVisualQuality_.load());
            const float hudGlow=lm_hud::glowStrength(hudTheme_.load());
            if(ultraHud&&animation_){
                if(showHud&&!hudUltraShown_){hudUltraAge_=0.f;hudUltraExiting_=false;}
                if(!showHud&&hudUltraShown_&&!hudEnabled){hudUltraAge_=0.f;hudUltraExiting_=true;}
                hudUltraAge_=std::min(1.f,hudUltraAge_+visualDt);
                if(hudUltraExiting_&&hudUltraAge_>=.28f)hudUltraExiting_=false;
                const std::string flipKey=visualTrack.empty()?title:visualTrack;
                if(!flipKey.empty()&&flipKey!=hudUltraTrack_){
                    if(!hudUltraTrack_.empty())hudUltraFlipAge_=0.f;
                    hudUltraTrack_=flipKey;
                }
                hudUltraFlipAge_=std::min(1.f,hudUltraFlipAge_+visualDt);
                const bool beatFresh=playing&&lm_world3d::audioSpectrumReady.load()&&visualMusic.fresh(uint64_t(visualNow));
                hudUltraBeat_.step(beatFresh?std::clamp(.65f*visualMusic.bass+.35f*visualMusic.onset,0.f,1.f):0.f,visualDt);
            }else{hudUltraExiting_=false;hudUltraAge_=1.f;hudUltraFlipAge_=1.f;hudUltraBeat_.value=0.f;}
            hudUltraShown_=showHud;
            const float hudSpring=ultraHud?lyra_ultra::spring(hudUltraExiting_?1.f-hudUltraAge_/.28f:hudUltraAge_/.42f):1.f;
            const float hudFade=std::clamp(hudSpring,0.f,1.f);
            const float hudBeat=ultraHud?hudUltraBeat_.value:0.f;
            const float hudFlip=ultraHud?lyra_ultra::flipScale(hudUltraFlipAge_/.45f):1.f;
            const float hudTitleSlide=ultraHud?lyra_ultra::slideOffset(hudUltraFlipAge_/.45f,18.f*u*miniScale):0.f;
            if(showHud||hudUltraExiting_){
                const int theme=hudTheme_.load();
                const bool minimal=theme==1,glass=theme==2,vinyl=theme==3;
                const bool lyricHud=theme==4,barHud=theme==5,neonHud=theme==6,sunsetHud=theme==7;
                Rect hudRect=l.mini;
                if(barHud){hudRect.y+=10*u*miniScale;hudRect.h-=20*u*miniScale;}
                hudRect.y+=(1.f-hudSpring)*16.f*u*miniScale;
                const float cardRadius=hudCardShape_.load()==1?hudRect.h*.5f:hudCardShape_.load()==2?3.f:(barHud?9.f:15*miniScale);
                const float panelOpacity=hudPanelOpacity_.load()*.01f*hudFade;
                auto hudColor=[&](uint32_t color){return (color&0xFFFFFFU)|(uint32_t(float(color>>24)*panelOpacity)<<24);};
                if(ultraHud&&hudGlow>0.f)for(int layer=2;layer>=0;--layer){ // accent glow, widest first
                    const float grow=float(layer+1)*3.2f*u*miniScale;
                    box({hudRect.x-grow,hudRect.y-grow,hudRect.w+2.f*grow,hudRect.h+2.f*grow},
                        withAlpha(ambientAccent,int(hudFade*hudGlow*(layer==0?30.f:layer==1?17.f:9.f)*(.75f+.45f*hudBeat))),cardRadius+grow);
                }
                if(!minimal)box({hudRect.x+2*u,hudRect.y+4*u,hudRect.w,hudRect.h},
                    hudColor(theme==2?0x48000000U:0x70000000U),cardRadius);
                if(!minimal)box(hudRect,hudColor(glass?0xB5283038U:vinyl?0xF1151518U:
                    lyricHud?0xF1231D2DU:barHud?0xEA171A20U:neonHud?0xF10B1026U:sunsetHud?0xF12A1608U:0xF11D2026U),
                    cardRadius);
                if(neonHud||sunsetHud)box({hudRect.x,hudRect.y,hudRect.w,1.6f*u},neonHud?0xFF7DF9FFU:0xFFFFB347U,2.f);
                if(glass)box({hudRect.x,hudRect.y,hudRect.w,1.2f*u},0xAAE4F9FFU,2.f);
                else if(!minimal)box({hudRect.x,hudRect.y,hudRect.w,1.1f*u},0x66FFFFFFU,2.f);
                const float sz=17*u*miniScale;
                if(hudShowCover_&&!coverImage.empty()&&!vinyl&&!lyricHud) {
                    const float side=34*u*miniScale*(1.f+.07f*hudBeat);
                    const float cx=hudRect.x+8*u*miniScale+17*u*miniScale,cy=hudRect.y+hudRect.h/2;
                    if(ultraHud&&hudGlow>0.f&&hudBeat>.01f)disc(cx,cy,side*.72f,withAlpha(ambientAccent,int(hudFade*hudGlow*hudBeat*95.f)));
                    pl::modmenu::DrawCommand c;
                    c.type=pl::modmenu::DrawCommandType::Image;c.imageId=coverImage;
                    c.x=cx-side*hudFlip/2;c.y=cy-side/2;
                    c.w=side*hudFlip;c.h=side;c.color=withAlpha(glass?0xE8FFFFFFU:0xFFFFFFFFU,uint8_t((glass?232.f:255.f)*hudFade));
                    out.push_back(std::move(c));
                } else if(hudShowCover_) {
                    const float dx=hudRect.x+(vinyl?27:24)*u*miniScale;
                    if(ultraHud&&hudGlow>0.f&&hudBeat>.01f)disc(dx,hudRect.y+hudRect.h*.50f,(vinyl?23.f:20.f)*u*miniScale,withAlpha(ambientAccent,int(hudFade*hudGlow*hudBeat*80.f)));
                    disc(dx,hudRect.y+hudRect.h*.50f,(vinyl?20*u*miniScale:sz)*(1.f+.06f*hudBeat),
                         vinyl?0xFF08090BU:0xFF37393DU);
                    if(vinyl)disc(dx,hudRect.y+hudRect.h*.50f,5*u*miniScale*(1.f+.35f*hudBeat),0xFF9EDCE7U);
                    else icon("disc-3",hudRect.x+13*u*miniScale,
                              hudRect.y+(hudRect.h-23*u*miniScale)/2,23*u*miniScale);
                }
                float x=hudRect.x+(hudShowCover_?(vinyl?55:48):10)*u*miniScale;
                float fs=std::max(10.f,12.5f*u*miniScale);
                const uint32_t titleInk=withAlpha(C_TEXT,uint8_t(255.f*hudFade));
                const uint32_t dimInk=withAlpha(C_DIM,uint8_t(255.f*hudFade));
                if(lyricHud){
                    text(x+hudTitleSlide,hudRect.y+hudRect.h*.30f,animation_?marqueeTitle(title,27,tick):title,
                         fs*.72f,dimInk,90);
                    text(x+hudTitleSlide*.6f,hudRect.y+hudRect.h*.69f,lyric.empty()?"Waiting for lyrics...":lyric,
                         fs*.94f,titleInk,80);
                }else{
                    text(x+hudTitleSlide,hudRect.y+hudRect.h*(barHud?.62f:.40f),
                         animation_?marqueeTitle(title,25,tick):title,barHud?fs*.88f:fs,titleInk,125);
                    if(!barHud&&hudShowArtist_)text(x+(ultraHud?lyra_ultra::slideOffset((hudUltraFlipAge_-.08f)/.45f,14.f*u*miniScale):0.f),hudRect.y+hudRect.h*.72f,artist,fs*.77f,dimInk,37);
                }
                if(hudShowEqualizer_&&!minimal&&!lyricHud)equalizer(hudRect.x+hudRect.w-19*u*miniScale,
                    hudRect.y+hudRect.h*.24f,13*u*miniScale,hudRect.h*.47f);
                if(total>0&&hudShowProgress_){
                    float ratio=std::clamp(float(elapsed)/total,0.f,1.f);
                    const float barX=hudRect.x+10*u*miniScale,barW=hudRect.w-20*u*miniScale;
                    const float barY=hudRect.y+hudRect.h-5*u*miniScale,barH=1.8f*u*miniScale;
                    box({barX,barY,barW,barH},0xFF2A4056U,1.f);
                    box({barX,barY,barW*ratio,barH},C_MINT,1.f);
                    if(ultraHud&&hudGlow>0.f&&ratio>0.f){ // shimmer flowing along the fill + glowing head
                        const float center=lyra_ultra::shimmerCenter(tick);
                        for(int seg=0;seg<8;++seg){
                            const float segX=barX+barW*ratio*float(seg)/8.f,segW=barW*ratio/8.f;
                            const float a=lyra_ultra::shimmerAlpha((float(seg)+.5f)/8.f,center);
                            if(a>.02f)box({segX,barY,segW,barH},withAlpha(ambientSoft,int(hudFade*hudGlow*a*190.f)),1.f);
                        }
                        disc(barX+barW*ratio,barY+barH/2,3.2f*u*miniScale*(1.f+.5f*hudBeat),
                             withAlpha(ambientAccent,int(hudFade*hudGlow*(120.f+110.f*hudBeat))));
                    }
                }
            }
            // No background: white text + black multi-pass outline.
            // LRC lines remain until the NEXT timestamp, never a fixed 5-second cutoff.
            // Keep synchronized lyrics above the compact HUD even when world text is active.
            // Capsule has a dedicated, fixed-size viewport; it must never inherit
            // the generic HUD width, wrapping, contextual lyrics or line fade.
            if(!lyra_camera::letterboxLyrics() && hudVisibility>.001f && lyricsOn_ && hudLyrics_ && hudFullKaraoke_ && hudKaraokeStyle_>=3){
                const bool independent=hudLyricFree_.load();
                const bool reserveReading=romanizeLyrics_&&hudLyricRomanized_;
                const float intensity=hudCapsuleIntensity_.load()*.01f;
                const float width=lm_hud_layout::capsuleWidth(l.w,hudCapsuleLength_.load(),hudLyricSize_.load());
                const float padding=std::min(width*.045f,std::max(2.f,7.f*u*hudLyricPadding_.load()*.01f*hudLyricSize_.load()*.01f));
                const float size=std::min(16.f*u*hudLyricSize_.load()*.01f,width*.12f);
                const float readSize=size*hudLyricReadingSize_.load()*.01f;
                const float height=std::max(size*1.65f+(reserveReading?readSize*1.30f:0.f), (size*1.85f+2.f*padding+(reserveReading?readSize*1.3f:0.f))*hudCapsuleHeight_.load()*.01f);
                const float alpha=hudLyricOpacity_.load()*.01f*hudVisibility;
                const float anchor=independent?l.w*hudLyricX_.load()*.01f:l.w*.5f;
                const float left=lm_hud_layout::alignedLeft(anchor,width,1,l.w,3.f*u);
                const float rawY=independent?l.h*hudLyricY_.load()*.01f:
                    (hudLyricPosition_.load()>=2?l.mini.y+l.mini.h+18.f*u:l.mini.y-height-3.f*u);
                const float y=std::clamp(rawY,4.f*u,std::max(4.f*u,l.h-height-4.f*u));
                struct CapsulePalette {uint32_t soft=0,secondary=0;int64_t tick=0;};
                static CapsulePalette colors;
                const int64_t now=lm_world3d::nowMs();
                const float colorBlend=colors.tick==0?1.f:1.f-std::exp(-float(std::clamp<int64_t>(now-colors.tick,0,250))/230.f);
                colors.soft=mixColor(colors.soft,ambientSoft,colorBlend);
                colors.secondary=mixColor(colors.secondary,ambientSecondary,colorBlend);
                colors.tick=now;
                box({left,y,width,height},withAlpha(mixColor(0xFF16191FU,ambientPrimary,.38f*seasonBlend),int(alpha*235.f)),height*.5f);
                const float inset=std::min(1.5f*u,height*.05f);
                // Only inner color responds; layout and text geometry remain unchanged.
                static float musicGlow=0.f;static int64_t musicAt=0;
                const float glowDt=musicAt?std::clamp(float(now-musicAt)*.001f,0.f,.2f):0.f;
                musicAt=now;
                const bool pcm=playing&&lm_world3d::audioSpectrumReady.load()&&visualMusic.fresh(uint64_t(now));
                const float wantedGlow=pcm?lyra_music::unit(.65f*visualMusic.bass+.35f*visualMusic.energy)*hudCapsuleMusic_.load()*.01f:0.f;
                musicGlow=lyra_music::approach(musicGlow,wantedGlow,glowDt,.16f);
                box({left+inset,y+inset,width-2.f*inset,height-2.f*inset},withAlpha(colors.secondary,int(alpha*(7.f+24.f*musicGlow))),height*.5f-inset);
                const bool accessories=width>220.f*u;
                const float side=accessories&&(hudShowProgress_||hudShowEqualizer_)?std::min(width*.22f,std::max(40.f*u,hudWidth("00:00:00",9.f*u)+padding)):0.f;
                const float contentLeft=left+side+padding,contentWidth=std::max(1.f,width-2.f*(side+padding));
                if(accessories&&hudShowProgress_)text(left+padding,y+height*.56f,clockText(std::max(0,visualElapsed)),9.f*u,withAlpha(colors.soft,int(alpha*220.f)),16);
                if(accessories&&hudShowEqualizer_){
                    const bool fresh=playing&&lm_world3d::audioSpectrumReady.load()&&visualMusic.fresh(uint64_t(lm_world3d::nowMs()));
                    const float bands[3]={visualMusic.bass,visualMusic.mid,visualMusic.treble};
                    for(int b=0;b<3;++b){
                        const float energy=fresh&&std::isfinite(bands[b])?std::clamp(bands[b],0.f,1.f):0.f;
                        const float bh=(2.f+10.f*energy)*u;
                        box({left+width-padding-15.f*u+float(b)*5.f*u,y+height*.5f-bh*.5f,2.5f*u,bh},withAlpha(colors.soft,int(alpha*220.f)),2.f);
                    }
                }
                const auto it=std::upper_bound(visualLyrics.begin(),visualLyrics.end(),visualElapsed,
                    [](int time,const Lyric& line){return time<line.ms;});
                const Lyric* item=it==visualLyrics.begin()?nullptr:&*std::prev(it);
                const int nextCue=item?(it==visualLyrics.end()?(visualTotal>item->ms?visualTotal:INT32_MAX):it->ms):0;
                const int lastWordEnd=item&&!item->words.empty()?item->words.back().endMs:0;
                const int end=item&&nextCue!=INT32_MAX?lm_hud_layout::capsuleEnd(item->ms,nextCue,item->endMs,lastWordEnd,lm_timing::utf8Length(item->line)):
                    (item?(lastWordEnd>item->ms?lm_hud_layout::capsuleEnd(item->ms,INT32_MAX,item->endMs,lastWordEnd,0):item->endMs>item->ms?item->endMs:INT32_MAX):0);
                if(item&&(visualElapsed>=end||item->line.empty()))item=nullptr;
                const std::string fallback=visualLyrics.empty()?(visualTitle.empty()?"Aurelis Lyra":visualTitle):"♪";
                auto capsuleInk=[&](float x,float y0,const std::string& value,float fs,float a,uint32_t color,bool flat){
                    if(!flat)outlineText(x,y0,value,fs,a,color,true);
                    else text(x,y0,value,fs,withAlpha(color,int(a*255.f)),value.size());
                    const int weight=hudCapsuleWeight_.load();if(weight>0){const uint32_t ink=color?color:std::array<uint32_t,4>{0xFFFFFFU,0x9CEEFFU,0xFFDC91U,0xFFAFD7U}[hudLyricColor_.load()];const float dx=fs*(weight==2?.038f:.021f);text(x+dx,y0,value,fs,withAlpha(ink,int(a*255.f)),value.size());}
                };
                if(!item){
                    const float fs=std::min(size,contentWidth/std::max(.01f,hudWidth(fallback,1.f)));
                    const float pulse=playing&&animation_&&!visualLyrics.empty()?.82f+.12f*std::sin(float(visualElapsed%2400)*.002618f):.85f;
                    capsuleInk(contentLeft+(contentWidth-hudWidth(fallback,fs))*.5f,lm_hud_layout::capsuleTextLayout(y,height,fs,0,false).mainY,fallback,fs,alpha*pulse,0U,false);
                }else{
                    const float progress=end==INT32_MAX?0.f:std::clamp(float(visualElapsed-item->ms)/float(std::max(1,end-item->ms)),0.f,1.f);
                    const bool timed=!item->words.empty();
                    const size_t shown=lm_timing::revealedCount(item->words,visualElapsed);
                    const auto revealed=lm_timing::revealedText(item->line,item->words,visualElapsed);
                    const auto prior=shown?lm_timing::revealedText(item->line,item->words,item->words[shown-1].startMs-1):std::string{};
                    const bool hasReading=reserveReading&&!item->romanized.empty();
                    const auto textLayout=lm_hud_layout::capsuleTextLayout(y,height,size,readSize,hasReading);
                    // Cache plans by active line and viewport. Paint is serialized by paintMu_.
                    struct CachedCapsule {std::string text,track;int lineMs=-1;size_t words=0;int overflow=-1;float width=0.f;lm_hud_layout::CapsulePlan plan;lm_hud_layout::ScrollMetrics metrics;};
                    static CachedCapsule mainCache,readingCache;
                    auto drawPart=[&](const std::string& value,const std::string& sung,const std::string& old,float fs,float baseline,float opacity,CachedCapsule& cache,bool reading){
                        if(value.empty()||fs<=0.f)return;
                        auto metric=[&](const std::string& v){return hudWidth(v,1.f);};
                        const float viewport=std::max(1.f,contentWidth/fs-.25f);
                        if(cache.text!=value||cache.track!=visualTrack||cache.lineMs!=item->ms||cache.words!=item->words.size()||cache.overflow!=hudCapsuleOverflow_||std::abs(cache.width-viewport)>.01f){
                            cache.text=value;cache.track=visualTrack;cache.lineMs=item->ms;cache.words=item->words.size();cache.width=viewport;cache.overflow=hudCapsuleOverflow_;
                            const auto boundaries=lm_timing::alignedTokenEnds(value,item->words);
                            cache.plan=lm_hud_layout::capsulePlan(value,viewport,metric,boundaries);
                            if(hudCapsuleOverflow_==1&&metric(value)>viewport)cache.plan={{{value,0}},true};
                            cache.metrics=cache.plan.scroll?lm_hud_layout::scrollMetrics(value,metric):lm_hud_layout::ScrollMetrics{};
                        }
                        const auto& plan=cache.plan;
                        const size_t part=lm_hud_layout::capsulePart(plan,sung.size(),progress,timed);
                        lm_hud_layout::Row row=plan.parts[part];
                        float x=contentLeft;
                        if(plan.scroll){
                            const float totalWidth=cache.metrics.widths.empty()?metric(value):cache.metrics.widths.back();
                            float target=std::max(0.f,totalWidth-viewport)*progress;
                            if(timed){
                                auto targetFor=[&](size_t n){return lm_hud_layout::scrollTarget(lm_hud_layout::prefixWidth(cache.metrics,n),totalWidth,viewport);};
                                const float blend=shown?lm_world3d::smoothstep(float(visualElapsed-item->words[shown-1].startMs)/std::max(1.f,float(hudHighlightMs_.load()))):1.f;
                                target=targetFor(old.size())+(targetFor(sung.size())-targetFor(old.size()))*blend;
                            }
                            auto window=lm_hud_layout::cachedScrollWindow(value,viewport,target,cache.metrics,metric);
                            row=std::move(window.row);x+=window.x*fs;
                        }else x+=(contentWidth-hudWidth(row.text,fs))*.5f;
                        if(row.text.empty())return;
                        const float fade=lm_world3d::smoothstep(float(visualElapsed-item->ms)/lyra_expressive::timingWindow(hudLyricTransition_.load(),item->ms,end));
                        float partEntry=1.f;
                        if(part>0&&timed&&shown&&old.size()<=row.offset)
                            partEntry=lm_world3d::smoothstep(float(visualElapsed-item->words[shown-1].startMs)/120.f);
                        else if(part>0&&!timed&&end!=INT32_MAX){
                            const float split=lm_hud_layout::capsuleSplitProgress(plan);
                            partEntry=lm_world3d::smoothstep((progress-split)*float(end-item->ms)/120.f);
                        }
                        const float lineOpacity=opacity*(1.f-.7f*intensity*(1.f-fade));
                        if(intensity>0.f&&!plan.scroll){const float slack=std::max(0.f,contentLeft+contentWidth-x-hudWidth(row.text,fs));x+=std::min(slack,fs*.4f*intensity)*(1.f-fade);}
                        if(ultraHud&&!plan.scroll){const float slack=std::max(0.f,contentLeft+contentWidth-x-hudWidth(row.text,fs));x+=std::min(slack,lyra_ultra::slideOffset(fade,fs*.55f));}
                        if(!plan.scroll&&part>0&&partEntry<1.f){
                            const auto& outgoing=plan.parts[part-1];
                            const float ow=hudWidth(outgoing.text,fs);
                            const float slack=std::max(0.f,(contentWidth-ow)*.5f);
                            const float ox=contentLeft+slack-std::min(fs*.35f,slack)*partEntry;
                            const float slide=std::min(fs*.35f,std::max(0.f,contentLeft+contentWidth-x-hudWidth(row.text,fs)));
                            capsuleInk(ox,baseline,outgoing.text,fs,lineOpacity*(1.f-partEntry),0U,false);
                            x+=slide*(1.f-partEntry);
                        }
                        opacity=lineOpacity*partEntry;
                        if(!timed){capsuleInk(x,baseline,row.text,fs,opacity,0U,false);return;}
                        const size_t sungEnd=lm_hud_layout::safePrefix(row.text,sung.size()>row.offset?sung.size()-row.offset:0);
                        const size_t priorEnd=lm_hud_layout::safePrefix(row.text,old.size()>row.offset?old.size()-row.offset:0);
                        const bool activeWord=shown&&visualElapsed<item->words[shown-1].endMs;
                        const auto activeRange=activeWord?lm_hud_layout::activeRange(row.text,row.offset,old.size(),sung.size()):lm_hud_layout::WordRange{};
                        constexpr uint32_t highlightColors[]={0xB8E6FFU,0xFFDC91U,0xFFAFD7U,0xFFFFFFU};
                        const uint32_t wordColor=highlightColors[hudCapsuleWordColor_.load()];
                        float pillLeft=0.f,pillRight=0.f;
                        if(!reading&&activeWord){
                            const auto range=lm_hud_layout::activeRange(row.text,row.offset,old.size(),sung.size());
                            if(range.end>range.begin){
                                const float wx=x+hudWidth(row.text.substr(0,range.begin),fs),ww=hudWidth(row.text.substr(range.begin,range.end-range.begin),fs);
                                const float wordPad=fs*.20f,wordWidth=std::max(ww,fs*.65f);float bx=std::max(contentLeft,wx-(wordWidth-ww)*.5f-wordPad),right=std::min(contentLeft+contentWidth,wx+ww+(wordWidth-ww)*.5f+wordPad);
                                if(shown>1&&!plan.scroll&&animation_){
                                    const auto earlier=lm_timing::revealedText(value,item->words,item->words[shown-2].startMs-1);
                                    const auto prev=lm_hud_layout::activeRange(row.text,row.offset,earlier.size(),old.size());
                                    if(prev.end>prev.begin){
                                        const float px=x+hudWidth(row.text.substr(0,prev.begin),fs)-wordPad;
                                        const float pw=hudWidth(row.text.substr(prev.begin,prev.end-prev.begin),fs)+2.f*wordPad;
                                        const auto pill=lm_hud_layout::interpolatePill(px,pw,bx,right-bx,
                                            lm_hud_layout::crossfade(float(visualElapsed-item->words[shown-1].startMs),lyra_expressive::timingWindow(hudHighlightMs_.load(),item->words[shown-1].startMs,item->words[shown-1].endMs,.55f)),contentLeft,contentLeft+contentWidth);
                                        bx=pill.x;right=bx+pill.width;
                                    }
                                }
                                if(right>bx){
                                    {const float age=float(visualElapsed-item->words[shown-1].startMs);const float bounce=animation_?std::sin(std::clamp(age/180.f,0.f,1.f)*3.14159265f)*intensity:0.f;
                                        const float pillBottom=hasReading?std::min(y+height-inset,textLayout.mainBottom+fs*.17f):y+height-inset;
                                        const auto rect=lm_hud_layout::glyphPill(textLayout.mainTop,textLayout.mainBottom,fs,y+inset,pillBottom,hudCapsuleWordHeight_,bounce);
                                        box({bx,rect.y,right-bx,rect.height},withAlpha(wordColor,int(opacity*255.f*hudCapsuleWordOpacity_.load()*.01f)),rect.height*.5f);
                                        pillLeft=bx;pillRight=right;
                                    }
                                }
                            }
                        }
                        {
                            // Paint each state once, avoiding translucent overdraw and character fills.
                            const size_t past=activeWord?priorEnd:sungEnd;
                            const size_t activeEnd=activeWord?sungEnd:past;
                            auto run=[&](size_t begin,size_t finish,uint32_t color,float a,bool ink){if(finish<=begin)return;const float px=x+hudWidth(row.text.substr(0,begin),fs);const auto value=row.text.substr(begin,finish-begin);capsuleInk(px,baseline,value,fs,a,color,ink);};
                            auto covered=[&](size_t begin,size_t finish){return !reading&&finish>begin&&lm_hud_layout::pillCovers(pillLeft,pillRight,x+hudWidth(row.text.substr(0,begin),fs),hudWidth(row.text.substr(begin,finish-begin),fs));};
                            size_t previousStart=past;
                            if(activeWord&&shown>1&&!reading){const auto before=lm_timing::revealedText(value,item->words,item->words[shown-2].startMs-1);previousStart=lm_hud_layout::safePrefix(row.text,before.size()>row.offset?before.size()-row.offset:0);previousStart=std::min(previousStart,past);}
                            run(0,previousStart,0U,opacity,false);
                            const bool previousInk=covered(previousStart,past);run(previousStart,past,previousInk?0x183649U:0U,opacity,previousInk);
                            const bool activeInk=covered(activeRange.begin,activeRange.end);
                            run(past,activeEnd,activeInk?0x183649U:wordColor,opacity,activeInk);
                            run(activeEnd,row.text.size(),0x9098A8U,opacity*std::max(.35f,hudInactiveOpacity_.load()*.01f),false);
                            if(ultraHud&&hudGlow>0.f&&activeWord&&!reading&&activeRange.end>activeRange.begin){
                                const auto& cue=item->words[shown-1];
                                const float glow=hudGlow*lyra_ultra::wordGlow(float(visualElapsed-cue.startMs)/float(std::max(1,cue.endMs-cue.startMs)));
                                const float gx=x+hudWidth(row.text.substr(0,activeRange.begin),fs);
                                const std::string word=row.text.substr(activeRange.begin,activeRange.end-activeRange.begin);
                                const float d=std::max(.6f,fs*.045f);
                                text(gx-d,baseline,word,fs,withAlpha(ambientAccent,int(opacity*glow*120.f)),word.size());
                                text(gx+d,baseline,word,fs,withAlpha(ambientAccent,int(opacity*glow*120.f)),word.size());
                                text(gx,baseline-d,word,fs,withAlpha(ambientAccent,int(opacity*glow*90.f)),word.size());
                            }
                        }
                    };
                    const bool reading=hasReading;
                    const float baseline=textLayout.mainY;
                    drawPart(item->line,revealed,prior,size,baseline,alpha,mainCache,false);
                    if(reading){
                        const auto sung=lm_timing::revealedText(item->romanized,item->words,visualElapsed);
                        const auto old=shown?lm_timing::revealedText(item->romanized,item->words,item->words[shown-1].startMs-1):std::string{};
                        drawPart(item->romanized,sung,old,readSize,textLayout.readingY,alpha*.88f,readingCache,true);
                    }
                }
            }
            if(!lyra_camera::letterboxLyrics() && hudVisibility>.001f && lyricsOn_ && hudLyrics_ && !(hudFullKaraoke_&&hudKaraokeStyle_>=3) && !visualLyrics.empty() && visualElapsed>=0) {
                const auto activeIt=std::upper_bound(visualLyrics.begin(),visualLyrics.end(),visualElapsed,
                    [](int time,const Lyric& line){return time<line.ms;});
                const int active=int(activeIt-visualLyrics.begin())-1;
                if(active>=0) {
                    auto drawLyric=[&](int index,float alpha){
                        const Lyric& item=visualLyrics[static_cast<size_t>(index)];
                        if(item.line.empty()||alpha<=0.f)return;
                        const bool independent=hudLyricFree_.load(),readingEnabled=romanizeLyrics_&&hudLyricRomanized_&&!item.romanized.empty();
                        const int pos=hudLyricPosition_.load(),motion=hudLyricMotion_.load();
                        const int karaokeStyle=hudKaraokeStyle_.load();
                        const bool capsule=hudFullKaraoke_&&karaokeStyle==3;
                        const int alignment=capsule?1:independent?hudLyricAlign_.load():((pos&1)?2:0);
                        const float phase=lm_world3d::smoothstep(std::clamp(alpha,0.f,1.f));
                        const float emphasis=hudLyricEmphasis_.load()*.01f;
                        const float sizeFactor=hudLyricSize_.load()*.01f;
                        const float motionScale=capsule?1.f:motion==2?.85f+.15f*phase:motion==3?.95f+.05f*phase:motion==4?.93f+.07f*phase:1.f;
                        const float nominalSize=14.4f*u*sizeFactor;
                        float size=nominalSize*motionScale;
                        const float padding=std::max(2.f,7.f*u*hudLyricPadding_.load()*.01f);
                        const float capsuleWidth=std::max(30.f,l.w*hudLyricWidth_.load()*.01f-2.f*padding);
                        const float timeSize=9.f*u;
                        const std::string capsuleTime=capsule&&hudShowProgress_?clockText(visualElapsed):std::string{};
                        const float timeRoom=capsuleTime.empty()?0.f:hudWidth(capsuleTime,timeSize)+padding;
                        const float eqRoom=capsule&&hudShowEqualizer_?22.f*u+padding:0.f;
                        const bool accessories=capsuleWidth>timeRoom+eqRoom+80.f*u;
                        const float leading=accessories?timeRoom:0.f,trailing=accessories?eqRoom:0.f;
                        const float maxWidth=std::max(30.f,capsuleWidth-leading-trailing);
                        const std::string full=lm_hud_layout::truncate(item.line,size_t(hudLyricMaxChars_.load()));
                        const std::string reading=readingEnabled?lm_hud_layout::truncate(item.romanized,size_t(hudLyricMaxChars_.load())):std::string{};
                        auto measure=[&](const std::string& s){return hudWidth(s,1.f);};
                        const bool scrolling=capsule&&!readingEnabled&&!item.words.empty()&&
                            lm_lyrics_glyphs::independentRun(full)&&measure(full)*nominalSize>maxWidth&&
                            std::all_of(item.words.begin(),item.words.end(),[&](const auto& word){return measure(word.text)*nominalSize<maxWidth*.86f;});
                        auto rows=lm_hud_layout::wrap(full,maxWidth/nominalSize,hudLyricWrap_.load()?2:1,measure);
                        float scrollX=0.f;
                        if(scrolling){
                            size=nominalSize;
                            const size_t n=lm_timing::revealedCount(item.words,visualElapsed);
                            auto targetAt=[&](size_t count){
                                if(!count)return 0.f;
                                const auto& word=item.words[count-1];
                                const auto before=lm_timing::revealedText(item.line,item.words,word.startMs-1);
                                const auto after=lm_timing::revealedText(item.line,item.words,word.startMs);
                                const float center=(measure(full.substr(0,lm_hud_layout::safePrefix(full,before.size())))+
                                    measure(full.substr(0,lm_hud_layout::safePrefix(full,after.size()))))*.5f;
                                return lm_hud_layout::scrollTarget(center,measure(full),maxWidth/size);
                            };
                            const float blend=n?lm_world3d::smoothstep(float(visualElapsed-item.words[n-1].startMs)/150.f):1.f;
                            const float previous=targetAt(n?n-1:0),target=targetAt(n);
                            auto window=lm_hud_layout::scrollWindow(full,maxWidth/size,previous+(target-previous)*blend,measure);
                            rows={std::move(window.row)};scrollX=window.x*size;
                        }
                        const float readRatio=hudLyricReadingSize_.load()*.01f;
                        float widthEm=0.f;for(const auto& row:rows)widthEm=std::max(widthEm,measure(row.text));
                        widthEm=std::max(widthEm,measure(reading)*readRatio);
                        if(!scrolling)size=std::min(size,maxWidth/std::max(.01f,widthEm));
                        const float readSize=size*readRatio,step=size*1.24f;
                        const float gap=size*hudLyricReadingGap_.load()*.0104f;
                        const float blockWidth=capsule?capsuleWidth:widthEm*size;
                        const float height=size*1.45f+step*float(rows.size()-1)+(readingEnabled?gap:0.f);
                        float anchor=independent?l.w*hudLyricX_.load()*.01f:capsule?l.w*.5f:(alignment==2?l.mini.x+l.mini.w-3*u:l.mini.x+3*u);
                        float y=independent?l.h*hudLyricY_.load()*.01f:(pos>=2?l.mini.y+l.mini.h+18*u:l.mini.y-height-3*u);
                        if(!capsule&&!independent&&floatingLyrics_&&!worldLyrics3D_){const uint32_t seed=uint32_t(item.ms)*2654435761U;anchor=l.w*(.18f+float(seed%1000)*.00047f);y=l.h*(.32f+float((seed>>7)%1000)*.00040f);}
                        if(motion==1||motion==3||motion==4)y+=(index==active?1.f:-1.f)*(1.f-phase)*hudLyricSlide_.load()*.10f*u;
                        y=std::clamp(y,4*u,std::max(4*u,l.h-height-4*u));
                        const float left=lm_hud_layout::alignedLeft(anchor,blockWidth,alignment,l.w,padding+3*u);
                        alpha*=hudLyricOpacity_.load()*.01f*hudVisibility;
                        if(capsule)box({left-padding,y-padding*.5f,blockWidth+2.f*padding,height+padding},withAlpha(ambientDeep,int(std::clamp(alpha,0.f,1.f)*220.f)),std::min((height+padding)*.5f,16.f*u));
                        else if(hudLyricBackdrop_>0)box({left-padding,y-padding*.5f,blockWidth+2.f*padding,height+padding},uint32_t(std::clamp(alpha,0.f,1.f)*hudLyricBackdrop_.load()*2.55f)<<24,hudLyricCorner_.load()*.14f);
                        const float contentLeft=left+leading,contentWidth=blockWidth-leading-trailing;
                        if(capsule&&leading>0.f)
                            text(left,y+height*.55f,capsuleTime,timeSize,withAlpha(ambientSoft,int(alpha*220.f)),16);
                        if(capsule&&trailing>0.f){
                            const bool fresh=playing&&lm_world3d::audioSpectrumReady.load()&&visualMusic.fresh(uint64_t(lm_world3d::nowMs()));
                            const float bands[3]={visualMusic.bass,visualMusic.mid,visualMusic.treble};
                            for(int b=0;b<3;++b){
                                const float energy=fresh&&std::isfinite(bands[b])?std::clamp(bands[b],0.f,1.f):0.f;
                                const float barHeight=(2.f+10.f*energy)*u;
                                box({left+blockWidth-trailing+padding*.5f+float(b)*5.f*u,y+height*.5f-barHeight*.5f,2.5f*u,barHeight},withAlpha(ambientSoft,int(alpha*220.f)),2.f);
                            }
                        }
                        const std::string revealed=lm_timing::revealedText(item.line,item.words,visualElapsed);
                        // Beta10: per-letter weighted sweep inside the active
                        // word (Progressive/Smooth HUD + reading), flowing
                        // like singing instead of jumping word to word.
                        // Beta11: continuous per-letter alpha span
                        // (frontier letters fade in; Capsule below
                        // is unchanged and never reads this).
                        const lm_timing::SweepSpan sweepSpan=
                            lm_timing::sweepSpan(item.line,item.words,visualElapsed);
                        const size_t shown=lm_timing::revealedCount(item.words,visualElapsed);
                        const float wordBlend=shown&&karaokeStyle==1?lm_world3d::smoothstep(float(visualElapsed-item.words[shown-1].startMs)/lyra_expressive::timingWindow(hudHighlightMs_.load(),item.words[shown-1].startMs,item.words[shown-1].endMs,.55f)):1.f;
                        const std::string prior=shown?lm_timing::revealedText(item.line,item.words,item.words[shown-1].startMs-1):std::string{};
                        // Stable full-line layout: timed prefix is drawn on top
                        // of the same dimmed line, without re-centering each word.
                        for(size_t ri=0;ri<rows.size();++ri){
                            const auto& row=rows[ri];const float rw=hudWidth(row.text,size);
                            const float ultraSlide=ultraHud&&index==active?lyra_ultra::slideOffset(phase,size*.8f):0.f;
                            const float x=(scrolling?contentLeft+scrollX:contentLeft+(contentWidth-rw)*.5f*float(alignment))+ultraSlide;
                            const float yy=y+size+float(ri)*step;
                            if(item.words.empty()){outlineText(x,yy,row.text,size,alpha);continue;}
                            auto prefixFor=[&](const std::string& source){return row.text.substr(0,lm_hud_layout::safePrefix(row.text,source.size()>row.offset?source.size()-row.offset:0));};
                            const auto prefix=prefixFor(revealed),old=prefixFor(prior);
                            const std::string sweepFull=prefixFor(
                                item.line.substr(0,sweepSpan.fullBytes));
                            // Draw completed sweep letters at full
                            // alpha plus each frontier letter at its
                            // own continuous alpha (row-clamped).
                            auto drawSweep=[&](float mul,size_t fromByte){
                                if(sweepFull.size()>fromByte)
                                    outlineText(x+hudWidth(sweepFull.substr(0,fromByte),size),yy,
                                        sweepFull.substr(fromByte),size,alpha*mul);
                                for(const auto& part:sweepSpan.partials){
                                    if(part.end<=row.offset)continue;
                                    const size_t b=part.begin>row.offset?part.begin-row.offset:0;
                                    const size_t e=std::min(row.text.size(),part.end-row.offset);
                                    if(e<=b||e<=fromByte)continue;
                                    const size_t bb=std::max(b,fromByte);
                                    outlineText(x+hudWidth(row.text.substr(0,bb),size),yy,
                                        row.text.substr(bb,e-bb),size,alpha*mul*part.alpha);
                                }
                            };
                            if(hudFullKaraoke_){
                                const float inactive=hudInactiveOpacity_.load()*.01f;
                                if(!capsule)outlineText(x,yy,row.text,size,alpha*inactive);
                                if(capsule){
                                    // Draw a moving pill behind the text, not over adjacent glyphs.
                                    if(shown&&visualElapsed<item.words[shown-1].endMs){
                                        const auto range=lm_hud_layout::activeRange(row.text,row.offset,prior.size(),revealed.size());
                                        if(range.end>range.begin){
                                            const std::string word=row.text.substr(range.begin,range.end-range.begin);
                                            const float wx=x+hudWidth(row.text.substr(0,range.begin),size),ww=hudWidth(word,size);
                                            const float pad=std::min({padding*.28f,size*.18f,std::max(0.f,wx-contentLeft+padding*.25f),std::max(0.f,contentLeft+contentWidth+padding*.25f-wx-ww)});
                                            const float appear=lm_world3d::smoothstep(float(visualElapsed-item.words[shown-1].startMs)/90.f);
                                            float bx=wx-pad,bw=ww+2.f*pad;
                                            if(shown>1&&!scrolling){
                                                const auto beforePrevious=lm_timing::revealedText(item.line,item.words,item.words[shown-2].startMs-1);
                                                const auto previousRange=lm_hud_layout::activeRange(row.text,row.offset,beforePrevious.size(),prior.size());
                                                if(previousRange.end>previousRange.begin){
                                                    const float px=x+hudWidth(row.text.substr(0,previousRange.begin),size)-pad;
                                                    const float pw=hudWidth(row.text.substr(previousRange.begin,previousRange.end-previousRange.begin),size)+2.f*pad;
                                                    const auto rect=lm_hud_layout::interpolatePill(px,pw,bx,bw,appear,contentLeft-pad,contentLeft+contentWidth+pad);
                                                    bx=rect.x;bw=rect.width;
                                                }
                                            }
                                            box({bx,yy-size*1.05f,bw,size*1.27f},withAlpha(ambientSecondary,int(std::clamp(alpha,0.f,1.f)*(150.f+85.f*appear))),size*.62f);
                                        }
                                    }
                                    // Repaint the full dim line and sung prefix above the pill.
                                    outlineText(x,yy,row.text,size,alpha*inactive);
                                    if(!prefix.empty())outlineText(x,yy,prefix,size,alpha);
                                }else if(karaokeStyle==2&&shown){
                                    // Progressive: weighted per-letter
                                    // sweep, continuous frontier alpha.
                                    drawSweep(1.f,0);
                                }else if(karaokeStyle==1&&shown){
                                    // Smooth Fade: prior words full, active
                                    // word letters sweep in continuously
                                    // under the fade blend.
                                    if(!old.empty())outlineText(x,yy,old,size,alpha);
                                    drawSweep(wordBlend,old.size());
                                }else{
                                    if(!old.empty()&&wordBlend<1.f)outlineText(x,yy,old,size,alpha);
                                    if(!prefix.empty())outlineText(x,yy,prefix,size,alpha*wordBlend);
                                }
                            }else if(motion==4){
                                outlineText(x,yy,row.text,size,alpha*(1.f-.55f*emphasis));
                                if(!prefix.empty())outlineText(x,yy,prefix,size,alpha*wordBlend);
                                if(!old.empty()&&wordBlend<1.f)outlineText(x,yy,old,size,alpha*(1.f-wordBlend));
                            }else{
                                if(!old.empty()&&wordBlend<1.f)outlineText(x,yy,old,size,alpha*(1.f-wordBlend));
                                if(!prefix.empty())outlineText(x,yy,prefix,size,alpha*wordBlend);
                            }
                            if(ultraHud&&hudGlow>0.f&&shown&&!prefix.empty()){
                                const auto& cue=item.words[shown-1];
                                const float glow=hudGlow*lyra_ultra::wordGlow(float(visualElapsed-cue.startMs)/float(std::max(1,cue.endMs-cue.startMs)));
                                const float d=std::max(.6f,size*.045f);
                                text(x-d,yy,prefix,size,withAlpha(ambientAccent,int(alpha*glow*110.f)),prefix.size());
                                text(x+d,yy,prefix,size,withAlpha(ambientAccent,int(alpha*glow*110.f)),prefix.size());
                            }
                        }
                        if(readingEnabled){const float rw=hudWidth(reading,readSize),rx=contentLeft+(contentWidth-rw)*.5f*float(alignment),ry=y+size+float(rows.size()-1)*step+gap;
                            if(hudFullKaraoke_&&!item.words.empty()){outlineText(rx,ry,reading,readSize,alpha*.78f*hudInactiveOpacity_.load()*.01f);
                                const lm_timing::SweepSpan readSpan=lm_timing::sweepSpan(item.romanized,item.words,visualElapsed);
                                const size_t n=lm_hud_layout::safePrefix(reading,readSpan.fullBytes);
                                if(n)outlineText(rx,ry,reading.substr(0,n),readSize,alpha*.78f*wordBlend);
                                for(const auto& part:readSpan.partials){const size_t b=std::min(reading.size(),part.begin),e=std::min(reading.size(),part.end);if(e>b)outlineText(rx+hudWidth(reading.substr(0,b),readSize),ry,reading.substr(b,e-b),readSize,alpha*.78f*wordBlend*part.alpha);}}
                            else outlineText(rx,ry,reading,readSize,alpha*.78f);
                        }
                        if(hudContextLyrics_&&index==active){
                            auto context=[&](int at,float yy){if(at<0||at>=int(visualLyrics.size())||yy<12*u||yy>l.h-5*u)return;const auto v=lm_hud_layout::truncate(visualLyrics[size_t(at)].line,70);const float fs=std::min(size*.68f,maxWidth/std::max(.01f,hudWidth(v,1.f)));const float xx=lm_hud_layout::alignedLeft(anchor,hudWidth(v,fs),alignment,l.w,padding+3*u);outlineText(xx,yy,v,fs,alpha*.32f);};
                            context(index-1,y-5*u);context(index+1,y+height+size*.65f);
                        }
                    };
                    const Lyric& item=visualLyrics[static_cast<size_t>(active)];
                    int end=active+1<static_cast<int>(visualLyrics.size())
                           ?visualLyrics[static_cast<size_t>(active+1)].ms
                           :(visualTotal>item.ms?visualTotal:INT32_MAX);
                    if(item.endMs>item.ms)end=std::min(end,item.endMs);
                    const float transition=lyra_expressive::timingWindow(hudLyricTransition_.load(),item.ms,end);
                    const float exitDuration=std::max(1.f,float(hudLyricExitMs_.load()));
                    if(!(hudFullKaraoke_&&hudKaraokeStyle_>=3)&&!hudContextLyrics_&&active>0 && visualElapsed-item.ms<exitDuration && visualElapsed>=item.ms)
                        drawLyric(active-1,1.f-lm_world3d::smoothstep((visualElapsed-item.ms)/exitDuration));
                    if(end==INT32_MAX || visualElapsed<end+exitDuration) {
                        float fadeIn=lm_world3d::smoothstep((visualElapsed-item.ms)/transition);
                        float fadeOut=end==INT32_MAX?1.f:1.f-
                            lm_world3d::smoothstep((visualElapsed-end)/exitDuration);
                        drawLyric(active,std::clamp(fadeIn*fadeOut,0.f,1.f));
                    }
                }
            }
            pl::modmenu::submitDrawCommands(MODULE,out);
            return;
        }

        // Ambient Morph: three cover-derived colors, strictly clipped by using
        // only rectangles contained inside the panel (no giant circles outside).
        box({0,0,l.w,l.h},0xA606080DU,0.f);
        const size_t panelTransformStart=out.size();
        box({l.outer.x,l.outer.y+8*u,l.outer.w,l.outer.h},0x8A000000U,24.f);
        box({l.outer.x-1.2f*u,l.outer.y-1.2f*u,l.outer.w+2.4f*u,l.outer.h+2.4f*u},
            withAlpha(ambientAccent,66),24.f);
        box(l.outer,withAlpha(ambientDeep,247),23.f);
        for(int i=0;i<7;++i){
            const float inset=(3.f+i*9.f)*u;
            const float height=l.outer.h-2*inset;
            if(height<=0)break;
            box({l.outer.x+inset,l.outer.y+inset,l.outer.w*(.56f-i*.045f),height},
                withAlpha(ambientPrimary,static_cast<uint8_t>(25-i*2)),20.f);
            const float width=l.outer.w*(.54f-i*.042f);
            box({l.outer.x+l.outer.w-width-inset,l.outer.y+inset,width,height},
                withAlpha(ambientSecondary,static_cast<uint8_t>(23-i*2)),20.f);
        }
        for(int i=0;i<5;++i){
            const float h=l.outer.h*(.30f-i*.045f);
            box({l.outer.x+(12+i*12)*u,l.outer.y+l.outer.h-h-(5+i*5)*u,
                 l.outer.w-(24+i*24)*u,h},
                withAlpha(ambientAccent,static_cast<uint8_t>(19-i*3)),18.f);
        }
        box({l.outer.x+3*u,l.outer.y+3*u,l.outer.w-6*u,1.2f*u},
            withAlpha(ambientSoft,118),2.f);
        box({l.outer.x+14*u,l.outer.y+12*u,31*u,31*u},withAlpha(ambientCard,246),10.f);
        icon("lyra-brand",l.outer.x+20*u,l.outer.y+18*u,19*u);
        text(l.outer.x+57*u,l.outer.y+31*u,"AURELIS LYRA",15.5f*u,C_TEXT);
        text(l.outer.x+57*u,l.outer.y+47*u,
             "v" LEVI_BUILD_VERSION "  •  By. Rea De Aurelis",9.2f*u,
             withAlpha(ambientSoft,230));
        box(l.pair,withAlpha(ambientCard,238),10.f);text(l.pair.x+7*u,l.pair.y+20*u,"RADIO",9.5f*u,C_TEXT,6);
        box(l.settings,withAlpha(ambientCard,238),10.f);
        icon("settings-2",l.settings.x+6*u,l.settings.y+6*u,18*u);
        box(l.close,withAlpha(ambientCard,238),10.f);
        icon("x",l.close.x+6*u,l.close.y+6*u,18*u);
        box(l.left,ambientPanel,16.f);
        box(l.right,ambientPanel,16.f);
        box({l.left.x+1*u,l.left.y+1*u,l.left.w-2*u,1*u},withAlpha(ambientSoft,54),2.f);
        box({l.right.x+1*u,l.right.y+1*u,l.right.w-2*u,1*u},withAlpha(ambientSoft,54),2.f);

        // Full 1:1 cover. Metadata sits on a progressively darkened lower edge,
        // visually matching a blurred caption area without requiring a blur shader.
        const float artSide=std::max(80.f*u,std::min(l.left.w-18*u,
            l.seek.y-l.left.y-16*u));
        const float artX=l.left.x+(l.left.w-artSide)*.5f;
        const float artY=l.left.y+8*u;
        box({artX-3*u,artY+5*u,artSide+6*u,artSide+3*u},0x72000000U,18.f);
        if(!coverImage.empty()) {
            pl::modmenu::DrawCommand c;
            c.type=pl::modmenu::DrawCommandType::Image;c.imageId=coverImage;
            c.x=artX;c.y=artY;c.w=artSide;c.h=artSide;
            c.color=0xFFFFFFFFU;
            out.push_back(std::move(c));
        } else {
            box({artX,artY,artSide,artSide},withAlpha(ambientCard,255),17.f);
            icon("disc-3",artX+artSide*.35f,artY+artSide*.35f,artSide*.30f);
        }
        for(int i=0;i<9;++i){
            const float start=.52f+float(i)*.052f;
            const float y=artY+artSide*start;
            const float h=artY+artSide-y;
            box({artX,y,artSide,h},withAlpha(ambientDeep,
                static_cast<uint8_t>(18+i*18)),i==8?16.f:2.f);
        }
        const float ix=artX+16*u;
        const float artBottom=artY+artSide;
        text(ix,artBottom-88*u,"NOW PLAYING",9.6f*u,ambientSoft,35);
        const size_t titleChars=static_cast<size_t>(
            std::clamp((artSide-32*u)/(7.3f*u),11.f,42.f));
        text(ix,artBottom-63*u,animation_?marqueeTitle(title,titleChars,tick):title,
             14.8f*u,C_TEXT,static_cast<size_t>(titleChars*4));
        text(ix,artBottom-41*u,artist,11.2f*u,withAlpha(C_DIM,242),43);
        text(ix,artBottom-20*u,info,8.7f*u,withAlpha(C_DIM,220),
             static_cast<size_t>(std::max(12.f,artSide/(7.2f*u))));
        const float prog=total>0?std::clamp(float(elapsed)/total,0.f,1.f):0.f;
        const float lineY=l.seek.y+l.seek.h*.5f;
        box({l.seek.x,lineY-1.35f*u,l.seek.w,2.7f*u},withAlpha(ambientSoft,58),2.f);
        if(total>0)box({l.seek.x,lineY-1.35f*u,std::max(.5f,l.seek.w*prog),2.7f*u},ambientSoft,2.f);
        if(total>0)disc(l.seek.x+l.seek.w*prog,lineY,4*u,ambientSoft);
        text(l.seek.x,l.seek.y+l.seek.h+9*u,clockText(elapsed),10*u,C_DIM);
        text(l.seek.x+l.seek.w-42*u,l.seek.y+l.seek.h+9*u,clockText(total),10*u,C_DIM);
        // One central Play/Pause button. Redundant Stop removed.
        box(l.prev,withAlpha(ambientCard,244),12.f);
        icon("skip-back",l.prev.x+12*u,l.prev.y+12*u,22*u);
        const float playPulse=playing&&animation_?1.f+.045f*std::sin(tick*3.2f):1.f;
        const Rect pulsePlay{l.play.x+l.play.w*(1.f-playPulse)*.5f,
            l.play.y+l.play.h*(1.f-playPulse)*.5f,l.play.w*playPulse,l.play.h*playPulse};
        box(pulsePlay,withAlpha(ambientAccent,245),15.f);
        box({pulsePlay.x+2*u,pulsePlay.y+2*u,pulsePlay.w-4*u,pulsePlay.h-4*u},
            mixColor(ambientAccent,0xFFFFFFFFU,.18f),14.f);
        icon(playing?"pause":"play",l.play.x+(l.play.w-23*u)*.5f,l.play.y+10*u,23*u);
        box(l.next,withAlpha(ambientCard,244),12.f);
        icon("skip-forward",l.next.x+12*u,l.next.y+12*u,22*u);
        box(l.repeat,repeatMode?withAlpha(ambientAccent,212):withAlpha(ambientCard,235),10.f);
        icon("repeat-2",l.repeat.x+8*u,l.repeat.y+8*u,18*u);
        if(repeatMode==2)text(l.repeat.x+24*u,l.repeat.y+12*u,"1",7.5f*u,C_TEXT,2);
        const bool canShuffle=bridgePlaylist||playlistQueue;
        box(l.shuffle,shuffle?withAlpha(ambientAccent,212):
            (canShuffle?withAlpha(ambientCard,235):0x9A20242AU),10.f);
        icon("shuffle",l.shuffle.x+8*u,l.shuffle.y+8*u,18*u);
        icon("volume-2",l.left.x+16*u,l.left.y+l.left.h-14*u,12*u);
        text(l.left.x+34*u,l.left.y+l.left.h-4*u,
             #if defined(LEVI_STANDALONE)
             ("AURELIS • "+std::to_string(volume)+"%"),
#else
             ("AUDIUS • "+std::to_string(volume)+"%"),
#endif
             9.7f*u,C_DIM);


        for(int tab=0;tab<4;tab++){
            Rect r=tab==0?l.tabSearch:tab==1?l.tabQueue:tab==2?l.tabLyrics:l.tabPlaylist;
            const bool active=rightTab==tab;
            box(r,active?withAlpha(ambientAccent,205):withAlpha(ambientCard,205),10.f);
            const char* tabIcon=tab==0?"search":tab==1?"list-music":tab==2?"mic-vocal":"library";
            icon(tabIcon,r.x+10*u,r.y+6*u,15*u);
            const std::string label=tab==0?"SEARCH":tab==1?"QUEUE":tab==2?"LYRICS":"LIBRARY";
            const float alignX=r.x+30*u;
            text(alignX,r.y+18*u,label,8.9f*u,active?C_TEXT:C_DIM,12);
            if(active)box({r.x+9*u,r.y+r.h-2.5f*u,r.w-18*u,1.5f*u},ambientSoft,2.f);
        }
        const auto drawPage=[&](size_t count,const std::string& prefix){
            const std::string state="SCROLL "+std::to_string(std::min<size_t>(count,count?size_t(page+1):0))+" / "+std::to_string(count);
            text(l.right.x+14*u,l.right.y+l.right.h-14*u,prefix+"  "+state,10*u,C_DIM,41);
        };
        const auto drawSongs=[&](const std::vector<Track>& songs,bool isRadio,
                                 bool addControl,bool isSaved){
            for(size_t i=0;i<l.rows.size();++i){
                size_t n=static_cast<size_t>(page)+i;
                if(n>=songs.size())break;
                Rect row=l.rows[i];
                const bool chosen=isRadio?n==0:classicBulk?classicSelected.contains(songs[n].id):static_cast<int>(n)==current;
                const float rowRaw=animation_?std::clamp(contentMotion*1.42f-float(i)*.055f,0.f,1.f):1.f;
                const float rowIn=rowRaw*rowRaw*(3.f-2.f*rowRaw);
                row.y+=(1.f-rowIn)*9*u;
                const uint8_t rowAlpha=static_cast<uint8_t>(std::round(205.f*rowIn));
                box(row,chosen?withAlpha(ambientAccent,static_cast<uint8_t>(150.f*rowIn)):
                    withAlpha(ambientCard,rowAlpha),10.f);
                const std::string prefix=isRadio?(n==0?"NOW  ":"NEXT "+std::to_string(n)+"  "):
                    (std::to_string(n+1)+".  ");
                const float suffixWidth=addControl||(isRadio&&n>0)?125*u:isSaved?45*u:12*u;
                const size_t maxChars=static_cast<size_t>(
                    std::max(13.f,(row.w-16*u-suffixWidth)/(7.1f*u)));
                float labelX=row.x+10*u;
                if(!songs[n].imageId.empty()){
                    pl::modmenu::DrawCommand art;
                    art.type=pl::modmenu::DrawCommandType::Image;art.imageId=songs[n].imageId;
                    art.x=row.x+7*u;art.y=row.y+4*u;art.w=30*u;art.h=30*u;
                    art.color=withAlpha(0xFFFFFFFFU,static_cast<uint8_t>(255.f*rowIn));
                    out.push_back(std::move(art));labelX=row.x+44*u;
                }else{disc(row.x+22*u,row.y+row.h*.5f,11*u,0xFF3B4048U);labelX=row.x+40*u;}
                text(labelX,row.y+std::min(row.h-5*u,15*u),
                     prefix+songs[n].title,10.9f*u,withAlpha(C_TEXT,static_cast<uint8_t>(255.f*rowIn)),maxChars);
                text(labelX,row.y+std::min(row.h-3*u,30*u),
                     (songs[n].artist.empty()||libraryLower(songs[n].artist)=="unknown artist"||libraryLower(songs[n].artist)=="<unknown>")?(songs[n].id.starts_with("offline:")?"Offline":songs[n].id.starts_with("local_")?"Local Storage":songs[n].id.starts_with("spotify:")?"Spotify":"YouTube"):songs[n].artist,8.8f*u,
                     withAlpha(C_DIM,static_cast<uint8_t>(255.f*rowIn)),maxChars);
                if(catalogEntity(songs[n].id)){
                    if(saveableCatalogEntity(songs[n].id)){
                        if(collectionMenu==songs[n].id){
                            const bool saved=!savedCollectionName("@browse:"+songs[n].id.substr(7)).empty();
                            box({row.x+row.w-44*u,row.y+3*u,41*u,row.h-6*u},withAlpha(ambientAccent,210),6.f);
                            text(row.x+row.w-40*u,row.y+17*u,saved?"REMOVE":"SAVE",7.5f*u,C_TEXT,7);
                        }else for(int k=0;k<3;++k)disc(row.x+row.w-(25-k*6)*u,row.y+row.h*.5f,1.6f*u,C_TEXT);
                    }else icon("chevron-right",row.x+row.w-27*u,row.y+5*u,18*u);
                }else if(classicBulk&&!isRadio){
                    icon(chosen?"check":"plus",row.x+row.w-28*u,row.y+5*u,18*u);
                }else if(isRadio && n>0){
                    icon("chevron-up",row.x+row.w-110*u,row.y+5*u,18*u);
                    icon("chevron-down",row.x+row.w-70*u,row.y+5*u,18*u);
                    icon("x",row.x+row.w-28*u,row.y+5*u,18*u);
                }else if(isSaved&&!libraryReadOnly(activePlaylist)){
                    icon("trash-2",row.x+row.w-28*u,row.y+5*u,18*u);
                }else if(addControl){
                    icon("download",row.x+row.w-119*u,row.y+5*u,18*u);
                    icon("list-plus",row.x+row.w-74*u,row.y+5*u,18*u);
                    icon("plus",row.x+row.w-27*u,row.y+5*u,18*u);
                }else if(chosen){
                    icon(playing?"audio-lines":"play",row.x+row.w-27*u,row.y+5*u,17*u);
                }
            }
            if(!isRadio)drawPage(songs.size(),isSaved?"SAVED":"RESULTS");
        };
        auto drawBulk=[&](bool saved){
            bool removable=saved&&!libraryReadOnly(activePlaylist)&&activePlaylist!="Offline";
            int n=classicBulk?(removable?5:4):1;
            const char* labels[5]={"All","Download","Favorite","Remove","Done"};
            for(int i=0;i<n;++i){const auto b=classicBulkButton(l,i,n);box(b,withAlpha(ambientCard,230),6.f);const char* label=!classicBulk?"Select":i==n-1?"Done":labels[i];text(b.x+4*u,b.y+13*u,label,9*u,C_TEXT,10);}
        };
        if(rightTab==0){
            box(l.searchBox,withAlpha(ambientCard,210),10.f);
            text(l.searchBox.x+10*u,l.searchBox.y+22*u,
                 query.empty()?"Search title, song URL, or public playlist URL...":
                    ((typing?"_ ":"")+query),
                 11.9f*u,typing?C_TEXT:C_DIM,63);
            box(l.searchGo,withAlpha(ambientAccent,220),10.f);
            icon("search",l.searchGo.x+13*u,l.searchGo.y+7*u,20*u);
            Rect cat{l.right.x+10*u,l.right.y+74*u,95*u,25*u};box(cat,withAlpha(ambientCard,230),7.f);text(cat.x+6*u,cat.y+17*u,std::string(DiscoveryLabels[classicSearchCategory_.load()])+" >",9*u,C_TEXT,14);
            if(browseOpen||!discoveryHint.empty()){Rect hint{l.right.x+109*u,l.right.y+74*u,l.right.w-119*u,25*u};box(hint,withAlpha(ambientCard,230),7.f);if(browseOpen){text(hint.x+6*u,hint.y+17*u,"PLAY ALL",9*u,C_TEXT,12);text(l.right.x+l.right.w*.76f,hint.y+17*u,"SHUFFLE",8*u,C_TEXT,8);}else text(hint.x+6*u,hint.y+17*u,discoveryHint,9*u,C_TEXT,32);}
            if(!classicBulk)text(l.right.x+15*u,l.right.y+115*u,discoveryHeading.empty()?"SEARCH RESULTS":discoveryHeading,10*u,C_DIM,24);
            drawBulk(false);
            if(tracks.empty()){
                text(l.right.x+18*u,l.right.y+169*u,
                     catalogBusy_?"Searching...":discoveryError.empty()?"Search for a song to start your radio.":discoveryError,12*u,C_DIM,57);
            }else drawSongs(tracks,false,true,false);
        }else if(rightTab==1){
            text(l.right.x+15*u,l.right.y+64*u,
                 "UP NEXT • REORDER WITH ARROWS",10.6f*u,C_DIM,43);
            text(l.right.x+l.right.w-88*u,l.right.y+64*u,"CLEAR QUEUE",10*u,C_TEXT,16);
            if(queueTracks.empty()){
                text(l.right.x+18*u,l.right.y+164*u,
                     "Select a song from Search to create Up Next.",
                     11.8f*u,C_DIM,60);
            }else{
                drawSongs(queueTracks,true,false,false);
                const size_t shown=std::min<size_t>(queueTracks.size(),queueTracks.empty()?0:
                    size_t(page+1));
                text(l.right.x+15*u,l.right.y+l.right.h-15*u,
                     "UP NEXT "+std::to_string(shown)+" / "+
                     std::to_string(queueTracks.size())+
                     "  •  Tap to play  •  X removes",10*u,C_DIM,67);
            }
        }else if(rightTab==2){
            text(l.right.x+15*u,l.right.y+64*u,
                 "SYNCHRONIZED LYRICS  •  TAP A LINE TO SEEK",10.2f*u,C_DIM,61);
            if(!lyricsAutoScroll){
                box(l.lyricsFollow,withAlpha(ambientAccent,225),10.f);
                icon("locate-fixed",l.lyricsFollow.x+8*u,l.lyricsFollow.y+5*u,19*u);
            }
            int active=-1;
            for(size_t i=0;i<timedLyrics.size();++i){
                if(timedLyrics[i].ms>elapsed)break;
                active=static_cast<int>(i);
            }
            const float lyricMorph=lm_world3d::smoothstep(lyricAge/.34f);
            if(timedLyrics.empty()){
                icon("mic-vocal",l.right.x+l.right.w*.5f-15*u,
                     l.right.y+l.right.h*.42f-15*u,30*u);
                const std::string waiting=playing?"Waiting for synchronized lyrics...":"Play a song to open Lyrics";
                const float width=lyricTextWidth(waiting,11.5f*u);
                text(std::max(l.right.x+16*u,l.right.x+(l.right.w-width)*.5f),
                     l.right.y+l.right.h*.55f,waiting,11.5f*u,C_DIM,58);
            }else{
                for(size_t i=0;i<l.rows.size();++i){
                    const size_t n=static_cast<size_t>(page)+i;
                    if(n>=timedLyrics.size())break;
                    Rect row=l.rows[i];
                    const float raw=animation_?std::clamp(contentMotion*1.45f-float(i)*.055f,0.f,1.f):1.f;
                    const float in=raw*raw*(3.f-2.f*raw);
                    row.y+=(1.f-in)*9*u;
                    const bool live=static_cast<int>(n)==active;
                    box(row,live?withAlpha(ambientAccent,static_cast<uint8_t>((142.f+33.f*lyricMorph)*in)):
                        withAlpha(ambientCard,static_cast<uint8_t>(195.f*in)),11.f);
                    text(row.x+10*u,row.y+18*u,clockText(timedLyrics[n].ms),8.5f*u,
                         withAlpha(C_DIM,static_cast<uint8_t>(230.f*in)),8);
                    const float lyricX=row.x+58*u;
                    const size_t maxChars=static_cast<size_t>(std::max(14.f,(row.w-78*u)/(6.3f*u)));
                    if(live&&!timedLyrics[n].words.empty()){
                        text(lyricX,row.y+16*u,timedLyrics[n].line,10.7f*u,
                             withAlpha(C_DIM,static_cast<uint8_t>(220.f*in)),maxChars);
                        const std::string revealed=lm_timing::revealedText(
                            timedLyrics[n].line,timedLyrics[n].words,elapsed);
                        if(!revealed.empty())text(lyricX,row.y+16*u,revealed,10.7f*u,
                            withAlpha(C_TEXT,static_cast<uint8_t>(255.f*in)),maxChars);
                    }else text(lyricX,row.y+16*u,timedLyrics[n].line,live?10.7f*u:9.7f*u,
                        withAlpha(live?C_TEXT:C_DIM,static_cast<uint8_t>((live?255.f:220.f)*in)),maxChars);
                    if(romanizeLyrics_&&!timedLyrics[n].romanized.empty()&&row.h>29*u)
                        text(lyricX,row.y+31*u,timedLyrics[n].romanized,7.8f*u,
                             withAlpha(C_DIM,static_cast<uint8_t>(205.f*in)),maxChars);
                    if(live)icon(playing?"audio-lines":"play",
                        row.x+row.w-27*u,row.y+6*u,17*u);
                }
                drawPage(timedLyrics.size(),"LYRICS");
            }
        }else if(rightTab==3){
            box(l.searchBox,withAlpha(ambientCard,210),10.f);
            text(l.searchBox.x+10*u,l.searchBox.y+22*u,librarySearchTyping&&!query.empty()?query:"Search library...",11.2f*u,C_DIM,55);
            box(l.searchGo,withAlpha(ambientAccent,220),10.f);
            icon("search",l.searchGo.x+13*u,l.searchGo.y+7*u,20*u);
            if(libraryMode==1){
                if(localFolder.empty()||localFolder=="@playlists"){
                box(l.savedInput,withAlpha(ambientCard,210),10.f);
                text(l.savedInput.x+9*u,l.savedInput.y+21*u,
                     typing&&!librarySearchTyping?("_ "+query):(query.empty()||librarySearchTyping?"Create or import playlist / album...":query),
                     11.2f*u,typing?C_TEXT:C_DIM,47);
                box(l.savedCreate,withAlpha(ambientAccent,220),10.f);
                icon("plus",l.savedCreate.x+14*u,l.savedCreate.y+6*u,18*u);
                }else text(l.savedInput.x+9*u,l.savedInput.y+21*u,libraryLabel("@folder:"+localFolder,""),12*u,C_TEXT,48);
                for(size_t i=0;i<l.rows.size();i++){
                    size_t index=static_cast<size_t>(page)+i;
                    if(index>=playlistNames.size())break;
                    Rect row=l.rows[i];
                    const float raw=animation_?std::clamp(contentMotion*1.42f-float(i)*.055f,0.f,1.f):1.f;
                    const float in=raw*raw*(3.f-2.f*raw);
                    row.y+=(1.f-in)*9*u;
                    box(row,withAlpha(ambientCard,static_cast<uint8_t>(205.f*in)),10.f);
                    text(row.x+11*u,row.y+std::min(19*u,row.h-3*u),
                         libraryLabel(playlistNames[index],localFolder),11.8f*u,
                         withAlpha(C_TEXT,static_cast<uint8_t>(255.f*in)),58);
                    if(playlistNames[index].starts_with(LocalFolderPrefix)||playlistNames[index]=="@back")icon("chevron-right",row.x+row.w-29*u,row.y+5*u,17*u);
                    else if(playlistNames[index]!="Offline"&&!libraryReadOnly(playlistNames[index])&&!playlistNames[index].starts_with("Profile: ")&&!playlistNames[index].starts_with("Switch profile: ")&&!playlistNames[index].starts_with("Context Mix")&&!playlistNames[index].starts_with("Sync import: ")&&!playlistNames[index].starts_with("Weekly recap")&&!playlistNames[index].starts_with("Stream: ")&&!playlistNames[index].starts_with("Moment: ")){
                        if(hasCollectionMetadata(playlistNames[index]))text(row.x+row.w-103*u,row.y+18*u,"SYNC",8.f*u,C_MINT,5);
                        icon("pencil",row.x+row.w-68*u,row.y+5*u,17*u);icon("trash-2",row.x+row.w-29*u,row.y+5*u,17*u);}
                }
                drawPage(playlistNames.size(),"PLAYLISTS");
            }else if(libraryMode==2){
                box(l.savedInput,withAlpha(ambientCard,210),10.f);
                text(l.savedInput.x+9*u,l.savedInput.y+21*u,"Back to library",11.2f*u,C_DIM,45);
                box(l.savedCreate,withAlpha(ambientAccent,220),10.f);
                const char* sortLabels[]={"ORDER","TITLE","ARTIST","ADDED"};
                text(l.savedCreate.x+5*u,l.savedCreate.y+19*u,sortLabels[librarySortMode_.load()],8.3f*u,C_TEXT,8);
                if(!classicBulk)text(l.right.x+16*u,l.right.y+115*u,
                     activePlaylist.starts_with(LibrarySearchPrefix)?"Search results":activePlaylist.empty()?"SAVED PLAYLIST":libraryLabel(activePlaylist,localFolder),
                     11.5f*u,C_TEXT,24);
                drawBulk(true);drawSongs(tracks,false,false,true);
            }
        }
        if(animation_ && (panelFade<1.f||(legacyOpen&&panelAge<.46f))){
            const float spring=legacyOpen?springEnter(std::clamp(panelAge/.42f,0.f,1.f)):
                std::clamp(panelFade,0.f,1.f);
            const float scale=legacyOpen?.90f+.10f*spring:.965f+.035f*spring;
            const float cx=l.outer.x+l.outer.w*.5f;
            const float cy=l.outer.y+l.outer.h*.5f;
            for(size_t i=0;i<out.size();i++){
                auto& c=out[i];
                if(i>=panelTransformStart){
                    c.x=cx+(c.x-cx)*scale;
                    c.y=cy+(c.y-cy)*scale+(1.f-panelFade)*10*u;
                    c.w*=scale;c.h*=scale;c.size*=scale;c.x3*=scale;
                }
                uint32_t alpha=static_cast<uint32_t>(std::round(((c.color>>24)&255U)*panelFade));
                c.color=(c.color&0x00FFFFFFU)|(alpha<<24);
            }
        }
        pl::modmenu::submitDrawCommands(MODULE,out);
    }
    void process(){
        EnvScope scope(vm_);
        if(!scope){update("Aurelis Lyra","Android","Java VM unavailable");return;}
        JNIEnv* env=scope.env;
        lm_embedded::Engine embedded(env,enabled_);
        HybridPlayer player(embedded);
        // Beta15 stream-reliability worker state (see StreamPolicy.hpp).
        lyra_stream::UrlCache streamUrlCache;
        auto steadyMs=[](){return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();};
        int pendingAttempt=0;uint64_t streamGen=0,pendingGen=0;
        std::chrono::steady_clock::time_point pendingSince{},streamStartAt{},pausedSince{};
        bool firstSoundPending=false,pausedStampValid=false;
        auto localPlaylist=[&](const std::string& url){
            ImportedPlaylist result;
            if(embeddedEnabled_){
                embedded.call("configureDiscovery",std::to_string(discoveryMode_.load()));
                // Primary: embedded InnerTube/extractors. A YouTube
                // playlist URL is also tried as an explicit VL browse
                // id, which is the embedded catalog's playlist route.
                std::vector<std::string> attempts{canonicalSpotifyShare(url)};
                if(const auto list=youtubePlaylistId(url);!list.empty())
                    attempts.push_back("@browse:VL"+list);
                for(const auto& attempt:attempts){
                    auto json=embedded.call("search",attempt);
                    result.tracks=parseCatalogSearch(env,json,5000);
                    if(result.tracks.empty())continue;
                    auto root=makeJson(env,json);
                    if(root){result.name=optString(env,root,"name");
                        result.partial=optString(env,root,"partial")=="true";
                        env->DeleteLocalRef(root);}
                    if(result.name.empty())result.name="Imported Playlist";
                    return result;
                }
            }
            // Best local attempt without the hosted API: scrape the
            // public playlist page (first page only, marked partial).
            if(enabled_&&youtubeUrl(url))return importYoutubePlaylist(env,url);
            return result;
        };
        auto localUrls=[&](const std::string& id,bool forceFresh=false){
            std::vector<std::string> urls;if(!embeddedEnabled_)return urls;
            // Short URL cache: seek/resume/retry reuse a fresh-enough
            // resolve instead of paying for a new one. A re-resolve
            // retry passes forceFresh because the cached URLs are
            // exactly what just failed.
            if(!forceFresh){urls=streamUrlCache.get(id,steadyMs());
                if(!urls.empty())return urls;}
            auto body=embedded.call("resolve",id);if(body.empty())return urls;
            if(env->PushLocalFrame(16)<0){clearException(env,"stream frame");return urls;}
            auto root=makeJson(env,body);auto array=root?optArray(env,root,"urls"):nullptr;
            if(array){auto cls=env->GetObjectClass(array);auto get=cls?env->GetMethodID(cls,"optString","(I)Ljava/lang/String;"):nullptr;
                auto len=cls?env->GetMethodID(cls,"length","()I"):nullptr;
                int count=len?env->CallIntMethod(array,len):0;
                if(!clearException(env,"stream count")&&get)for(int i=0;i<std::min(count,3);++i){
                    auto j=static_cast<jstring>(env->CallObjectMethod(array,get,i));
                    if(clearException(env,"stream item")||!j)continue;auto url=fromJava(env,j);env->DeleteLocalRef(j);
                    if(url.rfind("https://",0)==0&&url.size()<=16000)urls.push_back(std::move(url));}}
            env->PopLocalFrame(nullptr);
            if(!urls.empty())streamUrlCache.put(id,urls,steadyMs());
            return urls;
        };
        struct Recovery {Track song;std::vector<Track> queue,order;std::string playlist;int position=0,duration=0,repeat=1;bool playlistMode=false,shuffle=false;};
        Recovery saved;Track playingTrack,pendingTrack;bool recoveryPending=false,recoveryChecked=false;
        int pendingResume=0;std::string pendingKey,relatedTrack,prefetchedTrack;
        bool warmingAttempted=false,autoNextQueued=false;const auto warmAt=std::chrono::steady_clock::now()+std::chrono::seconds(2);
        int resumePosition=0,reconnectAttempts=0,lastGoodPosition=0,lastGoodDuration=0;
        std::string reconnectId;
        auto recoveryPath=self_.getConfigDir()/"playback-recovery.dat";
        auto validTrack=[](const Track& t){
            return !t.id.empty()&&!catalogEntity(t.id)&&t.id.size()<=350&&t.title.size()<=400&&t.artist.size()<=350&&t.art.size()<=1000;
        };
        auto readTrack=[&](std::istream& f,Track& t){
            return bool(f>>std::quoted(t.id)>>std::quoted(t.title)>>std::quoted(t.artist)>>std::quoted(t.art))&&validTrack(t);
        };
        auto readList=[&](std::istream& f,std::vector<Track>& list){
            size_t n=0;if(!(f>>n)||n>5000)return false;
            for(size_t i=0;i<n;++i){Track t;if(!readTrack(f,t))return false;list.push_back(std::move(t));}return true;
        };
        auto loadRecovery=[&](){
            try{
                if(!std::filesystem::is_regular_file(recoveryPath)||std::filesystem::file_size(recoveryPath)>32'000'000)return;
                std::ifstream f(recoveryPath);std::string magic;Recovery x;
                if(!(f>>magic>>x.position>>x.duration>>x.repeat>>x.playlistMode>>x.shuffle>>std::quoted(x.playlist))||
                    magic!="LMREC1"||x.position<0||x.duration<=0||x.position>x.duration||x.repeat<0||x.repeat>2||x.playlist.size()>120||
                    !readTrack(f,x.song)||!readList(f,x.queue)||!readList(f,x.order))return;
                saved=std::move(x);saved.position=std::min(saved.position,std::max(0,saved.duration-1000));
                recoveryPending=true;
                std::lock_guard lock(mu_);
                title_=saved.song.title;artist_=saved.song.artist;coverUrl_=saved.song.art;ambientPaletteKey_=saved.song.art;coverImageId_.clear();
                elapsed_=saved.position;total_=saved.duration;repeatMode_=saved.repeat;
                standalonePlaylistQueue_=saved.playlistMode;shuffle_=saved.shuffle;
                queueTracks_=saved.queue;playlistOrder_=saved.order;activePlaylist_=saved.playlist;
                info_="Ready to resume - press Play";playing_=false;
            }catch(...){}
        };
        auto saveRecovery=[&](int pos,int dur){
            if(!validTrack(playingTrack)||pos<0||dur<=0)return;
            try{
                Recovery x;x.song=playingTrack;x.position=std::min(pos,dur);x.duration=dur;
                {std::lock_guard lock(mu_);x.repeat=repeatMode_;x.playlistMode=standalonePlaylistQueue_;
                    x.shuffle=shuffle_;x.playlist=activePlaylist_;x.queue=queueTracks_;x.order=playlistOrder_;}
                std::filesystem::create_directories(recoveryPath.parent_path());
                auto tmp=recoveryPath;tmp+=".tmp";std::ofstream f(tmp,std::ios::trunc);
                f<<"LMREC1 "<<x.position<<' '<<x.duration<<' '<<x.repeat<<' '<<x.playlistMode<<' '<<x.shuffle<<' '<<std::quoted(x.playlist)<<'\n';
                auto writeTrack=[&](const Track& t){f<<std::quoted(t.id)<<' '<<std::quoted(t.title)<<' '<<std::quoted(t.artist)<<' '<<std::quoted(t.art)<<'\n';};
                auto writeList=[&](const std::vector<Track>& items){size_t n=std::min<size_t>(items.size(),5000);f<<n<<'\n';for(size_t i=0;i<n;++i)writeTrack(items[i]);};
                writeTrack(x.song);writeList(x.queue);writeList(x.order);f.flush();if(!f)return;f.close();if(f)std::filesystem::rename(tmp,recoveryPath);
            }catch(...){}
        };
        std::deque<Track> downloadPending;
        Track downloadActive;int downloadRetry=0;bool downloadPaused=false,downloadPauseRequested=false,downloadResumeAfterPause=false;
        auto findManagedTrack=[&](const std::string& id){
            std::lock_guard lock(mu_);
            for(const auto* list:{&results_,&searchCache_,&queueTracks_})for(const auto& t:*list)if(t.id==id&&!catalogEntity(t.id))return t;
            return Track{};
        };
        auto enqueueDownloads=[&](const std::vector<Track>& tracks){
            std::set<std::string> queued;for(const auto& t:downloadPending)queued.insert(t.id);
            for(const auto& t:tracks)if(!t.id.empty()&&!catalogEntity(t.id)&&!localTrack(t)&&!t.id.starts_with("local_")&&t.id!=downloadActive.id&&downloadPending.size()<5000&&queued.insert(t.id).second)downloadPending.push_back(t);
            std::lock_guard lock(mu_);offlineStatus_=std::to_string(downloadPending.size())+" queued"+(downloadPaused?" (paused)":"");
        };
        auto batchTracks=[&](const std::string& input){
            std::vector<Track> out;std::set<std::string> seen;std::istringstream in(input);std::string id;
            std::map<std::string,Track> all;{std::lock_guard lock(mu_);for(const auto* list:{&results_,&searchCache_,&queueTracks_})for(const auto& t:*list)if(!catalogEntity(t.id))all.try_emplace(t.id,t);}
            std::getline(in,id);while(std::getline(in,id)&&out.size()<5000)if(seen.insert(id).second){auto it=all.find(id);if(it!=all.end())out.push_back(it->second);}return out;
        };
        auto dayNow=[](){return std::chrono::duration_cast<std::chrono::hours>(std::chrono::system_clock::now().time_since_epoch()).count()/24;};
        auto reportListening=[&](bool persist){
            auto day=dayNow();long long today=0,week=0,month=0;
            for(auto it=listeningDays_.begin();it!=listeningDays_.end();){if(it->first<day-30)it=listeningDays_.erase(it);else{if(it->first==day)today+=it->second;if(it->first<=day&&it->first>=day-6)week+=it->second;if(it->first<=day&&it->first>=day-29)month+=it->second;++it;}}
            auto fmt=[](long long ms){auto m=ms/60000;return std::to_string(m/60)+"h "+std::to_string(m%60)+"m";};
            std::string stats="Today: "+fmt(today)+"\nLast 7 days: "+fmt(week)+"\nLast 30 days: "+fmt(month)+"\nAll time: "+fmt(listeningTotal_);
            if(auto it=localPlaylists_.find("Most Played");it!=localPlaylists_.end()&&!it->second.empty()){
                stats+="\nTop track: "+it->second.front().title;std::map<std::string,long long> artists;
                for(const auto& t:it->second){auto n=localPlayCounts_.find(t.id);if(n!=localPlayCounts_.end()&&!t.artist.empty())artists[t.artist]+=n->second;}
                auto top=std::max_element(artists.begin(),artists.end(),[](const auto& a,const auto& b){return a.second<b.second;});if(top!=artists.end())stats+="\nTop artist: "+top->first;
            }
            {std::lock_guard lock(mu_);listeningStats_=std::move(stats);}
            if(persist)saveListening();
        };
        auto smartMix=[&](const std::string& name){
            std::vector<Track> out;std::set<std::string> seen,heard;auto get=[&](const std::string& n)->const std::vector<Track>&{static const std::vector<Track> empty;auto it=localPlaylists_.find(n);return it==localPlaylists_.end()?empty:it->second;};
            const auto& most=get("Most Played");const auto& recent=get("Recently Played");const auto& favorites=get("Favorites");
            auto append=[&](const std::vector<Track>& tracks){for(const auto& t:tracks)if(out.size()<150&&!heard.contains(t.id)&&seen.insert(t.id).second)out.push_back(t);};
            if(name==SmartMixNames[1]){for(const auto& t:recent)heard.insert(t.id);for(const auto& t:most)heard.insert(t.id);for(const auto& t:favorites)heard.insert(t.id);
                std::vector<Track> pool=discoveryTracks_;
                if(pool.empty()){std::lock_guard lock(mu_);pool=searchCache_;}
                out=lyra_recommend::rank(pool,heard,lyra_recommend::affinity(favorites,most,recent),50);
                if(out.empty()){std::set<std::string> recentIds;for(size_t i=0;i<std::min<size_t>(25,recent.size());++i)recentIds.insert(recent[i].id);
                    for(const auto& t:favorites)if(!recentIds.contains(t.id)&&seen.insert(t.id).second&&out.size()<50)out.push_back(t);}}
            else if(name==SmartMixNames[2])append(most);
            else if(name==SmartMixNames[3]){for(size_t i=0;i<std::min<size_t>(25,recent.size());++i)heard.insert(recent[i].id);append(favorites);}
            else{append(most);append(favorites);append(recent);append(discoveryTracks_);std::mt19937 rng(static_cast<uint32_t>(dayNow()));std::shuffle(out.begin(),out.end(),rng);out=lyra_recommend::rank(out,{},lyra_recommend::affinity(favorites,most,recent),50);}
            if(out.size()>50)out.resize(50);return out;
        };
        auto listeningTick=std::chrono::steady_clock::now(),listeningFlush=listeningTick;bool countedPlaying=false;
        reportListening(false);
        auto lastRecoverySave=std::chrono::steady_clock::now();
        auto finalizeTrack=[&](const Track& tr,int resume,const std::string& key,bool offline){
            playingTrack=tr;
#if defined(LEVI_STANDALONE)
            if(!localPlaylists_.contains("Recently Played")&&localPlaylists_.size()<500)localPlaylists_["Recently Played"]={};
            if(auto it=localPlaylists_.find("Recently Played");it!=localPlaylists_.end()){
                auto& recent=it->second;if(recent.empty()||recent.front().id!=tr.id){std::erase_if(recent,[&](const Track& t){return t.id==tr.id;});recent.insert(recent.begin(),tr);if(recent.size()>500)recent.resize(500);saveLocalPlaylists();}
            }
#endif
            if(resume==0&&!tr.id.empty()&&(localPlayCounts_.contains(tr.id)||localPlayCounts_.size()<5000)){
                auto& count=localPlayCounts_[tr.id];count=std::min(1000000,count+1);
                if(localPlaylists_.contains("Most Played")||localPlaylists_.size()<500){
                    auto& ranked=localPlaylists_["Most Played"];std::erase_if(ranked,[&](const Track& t){return t.id==tr.id;});ranked.push_back(tr);
                    auto countFor=[&](const Track& t){auto it=localPlayCounts_.find(t.id);return it==localPlayCounts_.end()?0:it->second;};
                    std::stable_sort(ranked.begin(),ranked.end(),[&](const Track& a,const Track& b){return countFor(a)>countFor(b);});if(ranked.size()>5000)ranked.resize(5000);saveLocalPlaylists();
                }
                savePlayCounts();
                recordContextPlay(tr); // Beta10 context + recap event
            }
            if(resume>0&&!player.embedded())player.seek(env,std::min(resume,std::max(0,player.duration(env)-1000)));
            {
                std::lock_guard lock(mu_);
                playing_=player.isPlaying(env);total_=player.duration(env);elapsed_=player.position(env);
                playerPositionStamp_=std::chrono::steady_clock::now();
            }
#if defined(LEVI_STANDALONE)
            update(tr.title,tr.artist,offline?"Playing local file":("Embedded "+(player.embedded()?player.backend():std::string("MediaPlayer"))+" streaming"));
            streamResolveMs_=std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now()-streamStartAt).count();
            setStreamDiag(offline?"offline-file":lyra_stream::pathName(
                              lyra_stream::retryPath(pendingAttempt,true)),
                          offline?"Playing offline file":"Playing (embedded)");
            lm_world3d::pinHoloCover({});
            if(offline){
                std::string raw,art,image,paletteKey;
                try{auto path=cachedAudioPath(profileMusicDir(),tr);path.replace_extension(".cover");
                    if(!std::filesystem::is_symlink(path)&&std::filesystem::is_regular_file(path)&&std::filesystem::file_size(path)<=750000){
                        std::ifstream in(path,std::ios::binary);raw.assign(std::istreambuf_iterator<char>(in),{});
                    }}catch(...){}
                if(!raw.empty()){
                    image="levimusic.offline.current";
                    paletteKey="offline-cover:"+tr.id;
                    lm_world3d::pinHoloCover(paletteKey);
                    if(!registerCover(env,paletteKey,image,raw))image.clear();
                    // Use the bounded cached thumbnail for the web UI, not a file URI.
                    static constexpr char abc[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
                    if(raw.size()<=390000){
                        art="data:image/jpeg;base64,";unsigned int n=0;int bits=0;
                        for(unsigned char ch:raw){n=(n<<8)|ch;bits+=8;while(bits>=6){bits-=6;art+=abc[(n>>bits)&63];}}
                        if(bits)art+=abc[(n<<(6-bits))&63];while((art.size()-23)%4)art+='=';
                    }
                }
                std::lock_guard lock(mu_);coverImageId_=image;coverUrl_=art;ambientPaletteKey_=paletteKey;
            }else if(!tr.art.empty()){
                // Publish the new cover identity before decoding; the visual palette
                // holds its current color while this cover is pending.
                {std::lock_guard lock(mu_);coverImageId_.clear();coverUrl_=tr.art;ambientPaletteKey_=tr.art;}
                lm_world3d::pinHoloCover(tr.art);
                std::vector<Track> one{tr};loadTrackCovers(env,one);
                lm_oreui::Palette decoded;
                if((!lm_oreui::knownPalette(tr.art,decoded)||lm_world3d::needsHoloCover(tr.art))&&tr.art.rfind("https://",0)==0)registerCover(env,tr.art,"");
                std::lock_guard lock(mu_);coverImageId_=one.front().imageId;
            }else{
                std::lock_guard lock(mu_);coverImageId_.clear();coverUrl_.clear();ambientPaletteKey_.clear();
            }
#else
            update(tr.title,tr.artist,"Streaming online (Audius)");
#endif
            if(offline){
                auto path=cachedAudioPath(profileMusicDir(),tr);
                path.replace_extension(".lrc");
                std::vector<Lyric> local;
                if(std::filesystem::is_regular_file(path)&&std::filesystem::file_size(path)<500'000){
                    std::ifstream file(path);std::string raw((std::istreambuf_iterator<char>(file)),{});
                    local=parseLrc(raw);
                }
                auto romanPath=path;romanPath.replace_extension(".roman.lrc");
                if(std::filesystem::is_regular_file(romanPath)&&std::filesystem::file_size(romanPath)<500000){
                    std::ifstream rf(romanPath);std::string raw((std::istreambuf_iterator<char>(rf)),{});auto readings=parseLrc(raw);
                    size_t i=0,j=0;while(i<local.size()&&j<readings.size()){if(std::abs(local[i].ms-readings[j].ms)<=15){local[i].romanized=readings[j].line;++i;++j;}else if(local[i].ms<readings[j].ms)++i;else ++j;}
                }
                std::lock_guard lock(mu_);
                selectLyricTrackLocked(tr);lyricsSource_=local;lyricsDisplayBase_=std::move(local);applyLyricOffsetLocked();
                lyricChanged_=std::chrono::steady_clock::now();
            }else queueLyrics(tr,player.duration(env),key,
#if defined(LEVI_STANDALONE)
                        true
#else
                        false
#endif
            );
#if defined(LEVI_STANDALONE)
            bool needSuggestions;
            {std::lock_guard lock(mu_);
                needSuggestions=!standalonePlaylistQueue_&&queueTracks_.size()<7;}
            if(needSuggestions&&!offline&&embeddedEnabled_){
                relatedTrack=tr.id;
                embedded.call("playback","{\"cmd\":\"related\",\"id\":"+jsonQuoted(tr.id)+"}");
            }

#endif
            lyra_camera::finishTrackChange();
            saveRecovery(player.position(env),player.duration(env));
        };
        // Deferred stream retry: backoff without blocking the worker,
        // cancelled by any newer user start (generation mismatch).
        Track retryTrack;int retryResume=0,retryAttempt=0;
        uint64_t retryGen=0;std::chrono::steady_clock::time_point retryAt{},retryDeferUntil{};
        auto scheduleRetry=[&](const Track& tr,int resume,int attemptDone,
                               bool hasOfflineFile,bool timedOut=false){
            if(enabled_&&lyra_stream::canRetry(attemptDone,hasOfflineFile)){
                const int retry=attemptDone+1;
                const auto path=lyra_stream::retryPath(retry,hasOfflineFile);
                const std::string text=timedOut?lyra_stream::timeoutText(retry)
                                               :lyra_stream::statusText(path,retry);
                streamRetries_=retry;streamStartAt=std::chrono::steady_clock::now();
                firstSoundPending=true;
                setStreamDiag(lyra_stream::pathName(path),text);
                update(tr.title,tr.artist,text);
                retryTrack=tr;retryResume=resume;retryAttempt=retry;
                retryGen=streamGen;
                retryAt=std::chrono::steady_clock::now()+
                        std::chrono::milliseconds(lyra_stream::backoffMs(retry));
                // Beta16: bounded window where a blocking retry-1
                // resolve yields to a pending discovery poll.
                retryDeferUntil=retryAt+std::chrono::seconds(8);
                return true;
            }
            lyra_camera::cancelTrackChange();standaloneSource_=0;
            std::string giveUp=lyra_stream::statusText(lyra_stream::Path::GiveUp,attemptDone);
            if(!player.resolveError().empty())giveUp+=" - "+player.resolveError();
            setStreamDiag("failed",giveUp);
            update(tr.title,tr.artist,giveUp);
            return false;
        };
        std::function<void(Track,int,int)> playSelectedImpl=
        [&](Track requested,int attempt,int resumeOverride){
            const int resume=resumeOverride>=0?resumeOverride
                                              :std::exchange(resumePosition,0);
            if(attempt==0){
                // New user intent cancels any deferred retry and the
                // temporary quality drop from the previous track.
                retryTrack={};streamRetries_=0;streamQualityOverride_=-1;
                streamResolveMs_=-1;streamFirstSoundMs_=-1;
                streamStartAt=std::chrono::steady_clock::now();
                firstSoundPending=true;
                if(lyra_stream::duplicateStart(
                       !requested.id.empty()&&requested.id==pendingTrack.id,
                       !pendingTrack.id.empty(),
                       std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now()-pendingSince).count()))
                    return;
            }
            ++streamGen;pendingAttempt=attempt;
            recoveryPending=false;pendingTrack={};pendingKey.clear();pendingResume=0;embeddedLoading_=false;prefetchedTrack.clear();relatedTrack.clear();autoNextQueued=false;
            Track tr;int vol;std::string key;
            {
                std::lock_guard lock(mu_);
                if(requested.id.empty()){if(selected_<0||selected_>=static_cast<int>(results_.size()))return;tr=results_[static_cast<size_t>(selected_)];}else tr=std::move(requested);
                if(catalogEntity(tr.id))return;
                if(attempt==0&&(tr.id!=reconnectId||resume==0)){reconnectId=tr.id;reconnectAttempts=0;lastGoodPosition=0;lastGoodDuration=0;}
                if(!standalonePlaylistQueue_&&!standaloneQueueSelection_){
                    queueTracks_.clear();queueTracks_.push_back(tr);
                }
                else if(queueTracks_.empty()||queueTracks_.front().id!=tr.id){
                    queueTracks_.erase(std::remove_if(queueTracks_.begin(),queueTracks_.end(),
                        [&](const Track& item){return item.id==tr.id;}),queueTracks_.end());
                    queueTracks_.insert(queueTracks_.begin(),tr);
                }
                standaloneQueueSelection_=false;
                vol=volume_;key=apiKey_;
                if(lyra_camera::get("cineEnabled")){
                    lyra_camera::TrackCard card{tr.id.empty()?tr.title+"|"+tr.artist:tr.id,tr.title,tr.artist,tr.imageId,
                        lm_hud_layout::fallbackWidth(tr.title),lm_hud_layout::fallbackWidth(tr.artist)};
                    const auto palette=lm_oreui::paletteFor(tr.art);
                    for(size_t i=0;i<3;++i)card.palette[i]=paletteColor(palette[i]);
                    lyra_camera::beginTrackChange(std::move(card));
                }
                playing_=false;elapsed_=0;total_=0;
                ++lyricPaintRevision_;lyrics_.clear();lyricsSource_.clear();lyricsDisplayBase_.clear();lyric_.clear();++lyricSerial_;
            }
            const auto offlinePath=cachedAudioPath(profileMusicDir(),tr);
            const bool offline=localTrack(tr)||!offlinePath.empty();
#if defined(LEVI_STANDALONE)
            std::string mediaUrl;
            bool ok=false;standaloneSource_=0;
            const bool hasOfflineFile=!offlinePath.empty();
            const auto attemptPath=offline?lyra_stream::Path::OfflineFile
                                          :lyra_stream::retryPath(attempt,hasOfflineFile);
            const int effectiveQuality=attemptPath==lyra_stream::Path::LowerQuality
                ?lyra_stream::droppedQuality(audioQuality_.load())
                :streamQualityOverride_>=0?streamQualityOverride_.load()
                                          :audioQuality_.load();
            if(attemptPath==lyra_stream::Path::LowerQuality)
                streamQualityOverride_=effectiveQuality;
            setStreamDiag(lyra_stream::pathName(attemptPath),
                          attempt==0?lyra_stream::statusText(attemptPath,0)
                                    :lyra_stream::statusText(attemptPath,attempt));
            auto markPending=[&](int source){
                pendingTrack=tr;pendingResume=resume;pendingKey=key;
                pendingGen=streamGen;pendingSince=std::chrono::steady_clock::now();
                standaloneSource_=source;embeddedLoading_=true;};
            if(offline){
                auto path=offlinePath;
                if(path.empty()){lyra_camera::cancelTrackChange();player.release(env);
                    setStreamDiag("failed","Local music file unavailable");
                    update(tr.title,tr.artist,"Local music file unavailable");return;}
                mediaUrl=path.string();
                if(embeddedEnabled_&&asyncPreparation_&&embeddedMedia3_){
                    try{auto activity=lm_web_activity::resolve(env);if(activity){embedded.setContext(activity);env->DeleteLocalRef(activity);}}catch(...){}clearException(env,"local media context");
                    player.tuning(effectiveQuality,bandsCsv());
                    if(player.startEmbedded(env,tr.id,vol,resume,true,crossfade_&&resume==0,crossfadeSeconds_,normalization_,spectrumNeeded(),mediaUrl)){
                        markPending(3);return;
                    }
                }
                ok=player.startUrl(env,mediaUrl,vol,true);if(ok)standaloneSource_=3;
            }else if(embeddedEnabled_&&enabled_){
                if(attemptPath==lyra_stream::Path::Reresolve){
                    // Fresh resolve only; cached URLs just failed.
                    // Beta16: resolve on the embedded async path (Java
                    // resolver thread, stream cache invalidated first)
                    // instead of blocking this worker in localUrls(),
                    // which stalled discovery polling for the whole
                    // resolve. The blocking route remains only as the
                    // compatibility fallback when async is unavailable.
                    streamUrlCache.invalidate(tr.id);
                    if(asyncPreparation_){
                        embedded.call("playback","{\"cmd\":\"invalidate\",\"id\":"+jsonQuoted(tr.id)+"}");
                        if(asyncPreparation_&&embeddedMedia3_){
                            try{auto activity=lm_web_activity::resolve(env);
                                if(activity){embedded.setContext(activity);env->DeleteLocalRef(activity);}}
                            catch(...){}clearException(env,"embedded host context");
                        }
                        update(tr.title,tr.artist,lyra_stream::statusText(attemptPath,attempt));
                        player.tuning(effectiveQuality,bandsCsv());
                        if(player.startEmbedded(env,tr.id,vol,resume,embeddedMedia3_,crossfade_&&resume==0,crossfadeSeconds_,normalization_,spectrumNeeded(),{},enabledCatalogExtensions())){
                            markPending(1);return;
                        }
                    }
                    for(const auto& url:localUrls(tr.id,true)){
                        if(!enabled_)break;
                        if(player.startUrl(env,url,vol,true)){ok=true;standaloneSource_=1;break;}
                    }
                }else{
                    if(asyncPreparation_&&embeddedMedia3_){
                        // The existing Activity resolver is used only for the optional Media3 path.
                        try{auto activity=lm_web_activity::resolve(env);
                            if(activity){embedded.setContext(activity);env->DeleteLocalRef(activity);}}
                        catch(...){}clearException(env,"embedded host context");
                    }
                    update(tr.title,tr.artist,attempt==0?"Embedded engine: preparing audio..."
                        :lyra_stream::statusText(attemptPath,attempt));
                    if(asyncPreparation_)player.tuning(effectiveQuality,bandsCsv());
                    if(asyncPreparation_&&player.startEmbedded(env,tr.id,vol,resume,embeddedMedia3_,crossfade_&&resume==0,crossfadeSeconds_,normalization_,spectrumNeeded(),{},enabledCatalogExtensions())){
                        markPending(1);return;
                    }
                    // Compatibility fallback: embedded resolve (short
                    // URL cache) + blocking platform player.
                    for(const auto& url:localUrls(tr.id)){if(!enabled_)break;if(player.startUrl(env,url,vol,true)){ok=true;standaloneSource_=1;break;}}
                }
            }
            if(!ok){
                player.release(env);
                if(offline){
                    lyra_camera::cancelTrackChange();
                    setStreamDiag("failed","Local audio unavailable");
                    update(tr.title,tr.artist,"Local audio unavailable");
                }else{
                    // Retry ladder: re-resolve -> quality drop ->
                    // offline file -> give up (StreamPolicy).
                    scheduleRetry(tr,resume,attempt,hasOfflineFile);
                }
                return;
            }
#else
            update(tr.title,tr.artist,"Opening Audius stream...");
            std::string base=std::string(API)+"/tracks/"+encode(env,tr.id)+"/stream?app_name="+APP_NAME;
            if(!key.empty())base+="&api_key="+encode(env,key);
            bool ok=player.startUrl(env,base,vol);
            if(!ok){
                update(tr.title,tr.artist,"Retrying backup Audius discovery node...");
                std::string mirror="https://discoveryprovider.audius.co/v1/tracks/"+encode(env,tr.id)
                      +"/stream?app_name="+APP_NAME;
                if(!key.empty())mirror+="&api_key="+encode(env,key);
                ok=player.startUrl(env,mirror,vol);
            }
            if(!ok){update(tr.title,tr.artist,"Stream error - try another song or API key");return;}
#endif
            finalizeTrack(tr,resume,key,offline);
        };
        auto playSelected=[&](Track requested=Track{}){
            playSelectedImpl(std::move(requested),0,-1);};
        bool standaloneWasPlaying=false;
        bool sawWorld=false,lastInWorld=false,pausedForWorld=false;
        std::string pendingDiscoveryTicket,pendingDiscoveryQuery,lastHintRequest,collectionPlay;
        int pendingDiscoveryEpoch=-1,collectionEpoch=-1,collectionPages=0;
        auto hintAt=std::chrono::steady_clock::now();
        // Beta16: a stale discovery finish (ticket/epoch mismatch or a
        // malformed envelope) clears catalogBusy_ when no newer search
        // owns it; previously it returned early and the busy flag (and
        // "Searching...") could stick forever. A newer pending search
        // (live ticket or queued Search job for the current epoch)
        // keeps the flag.
        auto clearBusyIfStale=[&](){
            std::lock_guard lock(mu_);
            const bool newerPending=!pendingDiscoveryTicket.empty()||
                std::any_of(jobs_.begin(),jobs_.end(),[&](const Job& j){
                    return j.action==Action::Search&&j.positionMs==searchEpoch_;});
            if(lyra_stream::staleDiscoveryClearsBusy(true,newerPending))
                catalogBusy_=false;
        };
        auto finishDiscovery=[&](const std::string& raw){
            auto envelope=makeJson(env,raw);
            if(!envelope){pendingDiscoveryTicket.clear();clearBusyIfStale();return;}
            const auto ticket=optString(env,envelope,"ticket"),body=optString(env,envelope,"result");env->DeleteLocalRef(envelope);
            if(ticket!=pendingDiscoveryTicket){clearBusyIfStale();return;}
            pendingDiscoveryTicket.clear();
            {std::lock_guard lock(mu_);if(pendingDiscoveryEpoch!=searchEpoch_){
                const bool newerPending=std::any_of(jobs_.begin(),jobs_.end(),[&](const Job& j){
                    return j.action==Action::Search&&j.positionMs==searchEpoch_;});
                if(lyra_stream::staleDiscoveryClearsBusy(true,newerPending))catalogBusy_=false;
                return;}}
            auto root=makeJson(env,body);
            auto source=root?optString(env,root,"source"):"",heading=root?optString(env,root,"name"):"",subtitle=root?optString(env,root,"subtitle"):"",art=root?optString(env,root,"art"):"",error=root?optString(env,root,"error"):"";
            std::map<std::string,std::string> health;
            if(root){
                if(auto array=optArray(env,root,"extensionHealth")){
                    auto cls=env->GetObjectClass(array);
                    auto length=cls?env->GetMethodID(cls,"length","()I"):nullptr;
                    auto get=cls?env->GetMethodID(cls,"optJSONObject","(I)Lorg/json/JSONObject;"):nullptr;
                    const int count=length?env->CallIntMethod(array,length):0;
                    if(!clearException(env,"extension health"))for(int i=0;get&&i<std::min(lyra_extensions::activeLimit,count);++i){
                        auto row=env->CallObjectMethod(array,get,i);
                        if(clearException(env,"extension health row")||!row)continue;
                        auto url=optString(env,row,"url"),status=optString(env,row,"status");
                        if(url.size()<=300&&status.size()<=100)health.emplace(std::move(url),std::move(status));
                        env->DeleteLocalRef(row);
                    }
                    if(cls)env->DeleteLocalRef(cls);env->DeleteLocalRef(array);
                }
            }
            bool more=root&&optString(env,root,"hasMore")=="true";if(root){if(optString(env,root,"partial")=="true"&&error.empty())error="Partial collection result";env->DeleteLocalRef(root);}
            auto found=parseCatalogSearch(env,body);
            auto query=pendingDiscoveryQuery.starts_with("@more:")?pendingDiscoveryQuery.substr(6):pendingDiscoveryQuery;
            bool plain=!query.starts_with("@")&&!query.starts_with("https://")&&!query.starts_with("http://")&&!query.starts_with("spotify:");
            if(plain){auto local=offlineTracks(profileMusicDir(),query);local.insert(local.end(),found.begin(),found.end());found=std::move(local);}
            if(found.empty()&&error.empty())error="No results or catalog unavailable";
            std::lock_guard lock(mu_);if(pendingDiscoveryEpoch!=searchEpoch_){
                const bool newerPending=std::any_of(jobs_.begin(),jobs_.end(),[&](const Job& j){
                    return j.action==Action::Search&&j.positionMs==searchEpoch_;});
                if(lyra_stream::staleDiscoveryClearsBusy(true,newerPending))catalogBusy_=false;
                return;}
            for(auto& [url,status]:health)extensionHealth_[url]=std::move(status);
            while(extensionHealth_.size()>24)extensionHealth_.erase(extensionHealth_.begin());
            for(auto& t:found){auto it=coverImages_.find(t.art);if(it!=coverImages_.end()){t.imageId=it->second;++coverCacheHits_;}}
            if(!pendingDiscoveryQuery.starts_with("@more:")||!found.empty())searchCache_=std::move(found);
            if(!source.empty())catalogSource_=source;if(!heading.empty())catalogTitle_=heading;if(!subtitle.empty())catalogSubtitle_=subtitle;if(!art.empty())catalogArt_=art;catalogError_=error;catalogMore_=more;catalogBusy_=false;
            if(rightTab_==0){results_=searchCache_;if(!pendingDiscoveryQuery.starts_with("@more:")){selected_=-1;page_=0;}}
            contentChanged_=std::chrono::steady_clock::now();
            if(pendingCollectionSaveEpoch_==searchEpoch_){
                if(!catalogError_.empty()){pendingCollectionSaveEpoch_=-1;info_="Collection save failed: catalog unavailable";}
                else if(catalogMore_){
                    if(collectionSavePages_<64&&queueSearchLocked(catalogQuery_,true)){++collectionSavePages_;return;}
                    pendingCollectionSaveEpoch_=-1;info_="Collection save incomplete; no partial playlist saved";
                }else if(jobs_.size()<30){jobs_.push_front({Action::SaveCollection,{},searchEpoch_});cv_.notify_one();}
                else {pendingCollectionSaveEpoch_=-1;info_="Collection save cancelled: queue busy";}
            }
            if(!collectionPlay.empty()&&collectionEpoch==searchEpoch_){
                if(catalogMore_&&catalogError_.empty()&&collectionPages++<32&&queueSearchLocked(catalogQuery_,true))return;
                if(jobs_.size()<30){jobs_.push_front({Action::PlayCollection,collectionPlay});cv_.notify_one();}collectionPlay.clear();
            }
        };
        while(true){
            Job job{};bool hasJob=false;
            {
                std::unique_lock lock(mu_);
                // Beta14 merged wakeups: fully idle (menu closed, music
                // stopped, nothing pending) wakes 1x/s instead of 10x/s.
                // Enqueued jobs still wake immediately via cv_.notify_one.
                cv_.wait_for(lock,std::chrono::milliseconds(workerIdle_.load()?1000:100),
                    [this]{return shutdown_||!jobs_.empty();});
                if(shutdown_)break;
                if(!jobs_.empty()){
                    job=std::move(jobs_.front());
                    jobs_.pop_front();hasJob=true;
                }
            }
            if(!pendingDiscoveryTicket.empty()){auto r=embedded.call("pollDiscovery","");if(!r.empty())finishDiscovery(r);}
            if(extensionProbeBusy_){
                auto reply=embedded.call("pollExtensionRepository","");
                if(!reply.empty()){
                    auto root=makeJson(env,reply);auto status=root?optString(env,root,"health"):"";if(root)env->DeleteLocalRef(root);
                    if(status.empty())status="Check failed";
                    std::lock_guard lock(mu_);extensionHealth_[extensionProbeUrl_]=status;extensionProbeBusy_=false;info_=status;
                }
            }
            if(extensionRepoBusy_){
                auto reply=embedded.call("pollExtensionRepository","");
                if(!reply.empty()){
                    auto entries=parseCatalogSearch(env,reply,8);auto root=makeJson(env,reply);
                    std::string error=root?optString(env,root,"error"):"Invalid repository";if(root)env->DeleteLocalRef(root);
                    const auto count=entries.size();
                    {std::lock_guard lock(extensionRepoMu_);extensionRepoEntries_=std::move(entries);extensionRepoCount_=int(count);extensionRepoError_=error;extensionRepoBusy_=false;}
                    {std::lock_guard lock(mu_);info_=error.empty()?std::to_string(count)+" extensions found":error;}
                }
            }
            std::string classicHint;
            {std::lock_guard lock(mu_);if(open_&&typing_&&classicExtensionEdit_<0&&!modernMenu_&&rightTab_==0&&query_.size()>=2&&query_.size()<=180)classicHint=query_;}
            if(classicHint!=lastHintRequest){lastHintRequest=classicHint;hintAt=std::chrono::steady_clock::now();}
            if(!classicHint.empty()&&hintAt!=std::chrono::steady_clock::time_point::max()&&std::chrono::steady_clock::now()-hintAt>std::chrono::milliseconds(350)){
                hintAt=std::chrono::steady_clock::time_point::max();embedded.call("suggestDiscovery",classicHint);
            }
            if(!lastHintRequest.empty()||webVisible_){
                auto r=embedded.call("pollSuggestions","");if(!r.empty()){
                    auto root=makeJson(env,r);if(root){
                        auto query=optString(env,root,"query");auto arr=optArray(env,root,"suggestions");std::string first;
                        if(arr){auto cls=env->GetObjectClass(arr);auto get=cls?env->GetMethodID(cls,"optString","(I)Ljava/lang/String;"):nullptr;auto value=get?static_cast<jstring>(env->CallObjectMethod(arr,get,0)):nullptr;if(!clearException(env,"suggestion"))first=fromJava(env,value);if(value)env->DeleteLocalRef(value);if(cls)env->DeleteLocalRef(cls);}
                        // Beta16: arr stays alive until this rebuild finishes;
                        // Beta15 deleted its local ref above and reused it
                        // here (JNI use-after-free crash on search).
                        // Rebuild suggestions from the parsed
                        // array; a string field that merely starts/ends
                        // with brackets can no longer inject invalid
                        // JSON into every snapshot.
                        if(arr){std::string safe="[";auto cls2=env->GetObjectClass(arr);auto lenM=cls2?env->GetMethodID(cls2,"length","()I"):nullptr;auto getM=cls2?env->GetMethodID(cls2,"optString","(I)Ljava/lang/String;"):nullptr;int count=lenM?env->CallIntMethod(arr,lenM):0;if(clearException(env,"suggestion length"))count=0;bool firstOut=true;for(int i=0;getM&&i<std::min(count,20);++i){auto v=static_cast<jstring>(env->CallObjectMethod(arr,getM,i));if(clearException(env,"suggestion row")){if(v)env->DeleteLocalRef(v);continue;}std::string text=fromJava(env,v);if(v)env->DeleteLocalRef(v);if(text.size()>180)text.resize(180);if(!firstOut)safe+=',';firstOut=false;safe+=jsonQuoted(text);}if(cls2)env->DeleteLocalRef(cls2);safe+="]";std::lock_guard lock(mu_);hintQuery_=query;hintJson_=safe;hintFirst_=first;env->DeleteLocalRef(arr);}
                        env->DeleteLocalRef(root);
                    }
                }
            }
            if(offlineBusy_&&!useBridge_){
                static thread_local auto lastOfflinePoll=std::chrono::steady_clock::time_point{};
                auto now=std::chrono::steady_clock::now();
                if(now-lastOfflinePoll>=std::chrono::milliseconds(600)){
                    lastOfflinePoll=now;auto reply=embedded.call("offline","{\"cmd\":\"status\"}");
                    auto root=makeJson(env,reply);if(root){
                        auto status=optString(env,root,"state");auto msg=optString(env,root,"message");
                        auto progress=optString(env,root,"progress");auto song=optString(env,root,"title");
                        std::string rate;
                        {static thread_local long long lastBytes=-1;static thread_local std::chrono::steady_clock::time_point lastAt{};static thread_local double smoothRate=0;
                         long long bytes=0,total=0;try{bytes=std::stoll(optString(env,root,"bytes"));total=std::stoll(optString(env,root,"total"));}catch(...){}
                         int progressPct=0;try{progressPct=std::stoi(progress);}catch(...){}
                         if(status=="running"&&bytes>0&&progressPct<85){
                             auto now=std::chrono::steady_clock::now();
                             if(lastBytes>=0&&bytes<lastBytes)smoothRate=0;
                             if(lastBytes>=0&&bytes>=lastBytes&&now>lastAt){
                                 double dt=std::chrono::duration<double>(now-lastAt).count();
                                 double inst=dt>0?double(bytes-lastBytes)/dt:0;
                                 smoothRate=smoothRate>0?smoothRate*.6+inst*.4:inst;
                             }
                             lastBytes=bytes;lastAt=now;
                             if(smoothRate>1024){
                                 char buf[64];
                                 if(smoothRate>=1048576)std::snprintf(buf,sizeof(buf),"%.1f MB/s",smoothRate/1048576.0);
                                 else std::snprintf(buf,sizeof(buf),"%.0f KB/s",smoothRate/1024.0);
                                 rate=std::string(" · ")+buf;
                                 if(total>bytes){long long eta=llround(double(total-bytes)/smoothRate);
                                     if(eta>0&&eta<3600)rate+=" · "+std::to_string(eta)+"s left";}
                             }
                         }else{lastBytes=-1;smoothRate=0;}}
                        {std::lock_guard lock(mu_);offlineStatus_=song+": "+msg+(status=="running"?" ("+progress+"%"+rate+")":"");}
                        if(status=="done"||status=="error"||status=="cancelled"||status=="paused"){
                            offlineBusy_=false;
                            if((status=="cancelled"||status=="paused")&&downloadPauseRequested&&downloadResumeAfterPause){downloadPauseRequested=false;downloadResumeAfterPause=false;downloadPaused=false;{std::lock_guard lock(mu_);offlineStatus_="Download queue resumed";}}
                            else if((status=="cancelled"||status=="paused")&&downloadPauseRequested){downloadPauseRequested=false;{std::lock_guard lock(mu_);offlineStatus_="Paused: "+downloadActive.title;info_=offlineStatus_;}}
                            else if(status=="cancelled"){std::lock_guard lock(mu_);offlineStatus_="Download cancelled";info_="Download cancelled";}
                            else if(status=="error"&&downloadRetry==0&&!downloadActive.id.empty()){++downloadRetry;}
                            else{downloadActive={};downloadRetry=0;}
                        }
                        env->DeleteLocalRef(root);
                    }else{offlineBusy_=false;downloadActive={};downloadRetry=0;std::lock_guard lock(mu_);offlineStatus_="Download worker unavailable";}
                }
            }
            if(!useBridge_&&!offlineBusy_&&!downloadPaused&&!hasJob){
                if(downloadActive.id.empty()&&!downloadPending.empty()){downloadActive=std::move(downloadPending.front());downloadPending.pop_front();downloadRetry=0;}
                if(!downloadActive.id.empty()){job={Action::OfflineSave,downloadActive.id};hasJob=true;}
            }
            // Beta14: skip the signature/publish block while idle once the
            // empty queue state has actually been published.
            static thread_local bool downloadSigPublishedEmpty=false;
            if(!(downloadPending.empty()&&downloadActive.id.empty()&&workerIdle_.load()&&downloadSigPublishedEmpty))
            {static thread_local size_t queuedSigSize=SIZE_MAX;static thread_local uint64_t queuedSigHash=0;
             // Beta10: order-sensitive signature so a middle reorder (not
             // just front/back/size changes) refreshes the queue state.
             uint64_t hash=1469598103934665603ull;
             for(const auto& t:downloadPending){for(char c:t.id){hash^=uint8_t(c);hash*=1099511628211ull;}hash^=0xff;hash*=1099511628211ull;}
             if(downloadPending.size()!=queuedSigSize||hash!=queuedSigHash){
                 queuedSigSize=downloadPending.size();queuedSigHash=hash;
                 std::string queued,json="[";size_t shown=0;
                 for(const auto& t:downloadPending){if(shown++>=200)break;
                     if(!queued.empty())queued+=',';queued+=t.id;
                     if(shown>1)json+=',';
                     json+="{\"id\":"+jsonQuoted(t.id)+",\"title\":"+jsonQuoted(t.title)+
                           ",\"artist\":"+jsonQuoted(t.artist)+",\"art\":"+jsonQuoted(t.art)+"}";}
                 json+="]";
                 std::lock_guard lock(mu_);
                 if(offlineQueuedIds_!=queued)offlineQueuedIds_=queued;
                 if(offlineQueueJson_!=json)offlineQueueJson_=json;}
             {std::lock_guard lock(mu_);if(offlineActiveId_!=downloadActive.id)offlineActiveId_=downloadActive.id;}
             downloadSigPublishedEmpty=downloadPending.empty()&&downloadActive.id.empty();}
            offlinePaused_=downloadPaused;
            {static thread_local auto lastStatsRefresh=std::chrono::steady_clock::time_point{};
             auto nowStats=std::chrono::steady_clock::now();
             bool menuOpenNow=false;{std::lock_guard lock(mu_);menuOpenNow=open_;}
             if(nowStats-lastStatsRefresh>=std::chrono::seconds(10)&&
                !(spectrumIdle_.load()&&!menuOpenNow&&!webVisible_.load())){
                 lastStatsRefresh=nowStats;refreshProfileStats();refreshOfflineStorage();refreshContextJson();}}
            // Hook preparation is separate from playback and never scans the
            // entire game library during a music command.
#if defined(LEVI_STANDALONE) && !defined(LEVI_UNIFIED)
            lm_world3d::request(worldLyrics3D_,true);
#else
            lm_world3d::request(worldLyrics3D_||immersiveSound_,true);
            const int forcedEnvironment=immersiveMode_.load();
            static thread_local lyra_immersive::Transition environmentTransition;
            const int desiredEnvironment=environmentTransition.update(forcedEnvironment?forcedEnvironment:static_cast<int>(lm_immersive::current()),immersiveSound_.load(),forcedEnvironment!=0,lm_world3d::nowMs());
            if(!useBridge_&&!player.embedded())player.setEnvironment(env,desiredEnvironment);
            else if(!useBridge_)player.effects(desiredEnvironment,normalization_,spectrumNeeded());
#endif
            {   // Beta3 Living World: environment auto-theme + living beat.
                static thread_local lyra_immersive::Transition autoThemeTransition;
                static thread_local int autoThemeEnv=-1;
                static thread_local lyra_sky::Composition autoThemeBaseline{};
                static thread_local bool autoThemeBaselineValid=false;
                static thread_local float livingBeatSmooth=1.f;
                if(ambientAutoTheme_.load()){
                    const int envNow=autoThemeTransition.update(static_cast<int>(lm_immersive::current()),true,false,lm_world3d::nowMs());
                    if(autoThemeBaselineDirty_.exchange(false)&&autoThemeEnv>0){
                        autoThemeBaseline=lm_world3d::ambientComposition();autoThemeBaselineValid=true;
                    }else if(envNow!=autoThemeEnv){
                        if(autoThemeEnv<=0){autoThemeBaseline=lm_world3d::ambientComposition();autoThemeBaselineValid=true;}
                        if(envNow==0){if(autoThemeBaselineValid)applyCompositionPersisted(autoThemeBaseline);}
                        else{
                            const int themeId=envNow==1?ambientCaveTheme_.load():ambientWaterTheme_.load();
                            if(themeId>=1&&themeId<=14)applyCompositionPersisted(lyra_sky::compositions[size_t(themeId-1)]);
                            else if(themeId==0){lyra_sky::Composition custom{};bool have=false;
                                {std::lock_guard lock(settingsFileMu_);const auto it=savedSettings_.find("ambient_custom_composition");
                                 have=it!=savedSettings_.end()&&lyra_sky::decodeComposition(it->second,custom);}
                                if(have)applyCompositionPersisted(custom);}
                        }
                        autoThemeEnv=envNow;autoThemeAppliedEnv_=envNow;
                    }
                }else if(autoThemeEnv>0){
                    if(autoThemeBaselineValid)applyCompositionPersisted(autoThemeBaseline);
                    autoThemeEnv=-1;autoThemeAppliedEnv_=-1;autoThemeBaselineDirty_=false;
                }
                {   // Beta6: auto environment (Ocean underwater, Ember/Crystal in cave).
                    const int envNow=ambientAutoTheme_.load()?autoThemeEnv:-1;
                    lyra_newenv::autoActive()[1]=envNow==2&&ambientWaterEnv_.load()==1;
                    lyra_newenv::autoActive()[2]=envNow==1&&ambientCaveEnv_.load()==1;
                    lyra_newenv::autoActive()[3]=envNow==1&&ambientCaveEnv_.load()==2;
                    // Beta10: mirror choices; World evaluates deep-cave/night
                    // signals and owns autoActive[6]/[8] (Sculk/Fireflies).
                    lyra_newenv::autoThemeOn=ambientAutoTheme_.load();
                    lyra_newenv::autoCaveChoice=ambientCaveEnv_.load();
                    lyra_newenv::autoNightChoice=ambientNightEnv_.load();
                }
                {static thread_local auto livingBeatAt=std::chrono::steady_clock::now();
                 const auto nowBeat=std::chrono::steady_clock::now();
                 const float dtBeat=std::clamp(std::chrono::duration<float>(nowBeat-livingBeatAt).count(),0.f,.5f);
                 livingBeatAt=nowBeat;
                 // Time-based (tau matched to old .08/.05 per nominal 100ms tick).
                 const float kBeat=1.f-std::exp(-dtBeat/1.2f),kRest=1.f-std::exp(-dtBeat/1.95f);
                 if(!ambientLivingBeat_.load())livingBeatSmooth=1.f;
                 else if(playing_&&lm_world3d::audioSpectrumReady.load()){
                    const float target=std::clamp(.55f+lm_world3d::audioEnergy.load()*.7f+lm_world3d::audioOnset.load()*.35f,.4f,1.5f);
                    livingBeatSmooth+=(target-livingBeatSmooth)*kBeat;
                 }else livingBeatSmooth+=(1.f-livingBeatSmooth)*kRest;}
                lm_world3d::ambientLivingBeatGain=livingBeatSmooth;
            }
            const bool inWorld=lm_world3d::inWorld();
            if(!sawWorld&&inWorld){sawWorld=true;lastInWorld=true;}
            else if(sawWorld&&inWorld!=lastInWorld){
                if(!inWorld){
                    if(player.isPlaying(env)){
                        player.toggle(env);pausedForWorld=true;
                        std::lock_guard lock(mu_);playing_=false;
                    }
                    __android_log_print(ANDROID_LOG_INFO,TAG,
                        "world exited; playback auto-pause=%d",int(pausedForWorld));
                }else if(pausedForWorld){
                    if(!player.isPlaying(env)&&player.position(env)>0)player.toggle(env);
                    pausedForWorld=false;
                    __android_log_print(ANDROID_LOG_INFO,TAG,"world entered; playback resumed");
                }
                lastInWorld=inWorld;
            }
            if(lyricsRebuild_.exchange(false)){
#if defined(LEVI_STANDALONE)
                if(!useBridge_){
                    std::lock_guard lock(mu_);
                    if(!lyricsSource_.empty()){
                        lyricRequest_={};
                        lyricRequest_.original=lyricsSource_;
                        lyricRequest_.rebuild=true;
                        lyricRequest_.standalone=true;
                        lyricRequest_.language=romanizationLanguage_;
                        lyricRequest_.serial=++lyricSerial_;
                        lyricPending_=true;
                        lyricCv_.notify_one();
                    }
                }else
#endif
                {
                std::vector<Lyric> raw;
                {std::lock_guard lock(mu_);raw=lyricsSource_;}
                if(romanizeLyrics_||lyric3dRomanized_){
                    romanizeLyrics(env,raw);
                }
                {
                    std::lock_guard lock(mu_);
                    lyricsDisplayBase_=std::move(raw);applyLyricOffsetLocked();
                    lyric_.clear();
                    for(const auto& item:lyrics_){
                        if(item.ms>elapsed_)break;
                        lyric_=item.line;
                    }
                    lyricChanged_=std::chrono::steady_clock::now();
                }
                }
            }
            { // Embedded playback only; companion discovery and dispatch removed.
            if(!warmingAttempted&&engineProfile_!=0&&engineWarmup_&&embeddedEnabled_&&!hasJob&&std::chrono::steady_clock::now()>=warmAt){
                warmingAttempted=true;if(embedded.warm())embedded.call("playback","{\"cmd\":\"warm\"}");
            }
            {   // Beta7 idle gate, Beta14 completed: menu closed AND music
                // stopped AND nothing else pending (discovery, extensions,
                // downloads, related) -> spectrum meter off and status
                // polling fully stops. A loaded-but-paused track keeps a
                // 5s heartbeat poll so engine errors are still detected;
                // any job/menu-open/play wakes the worker immediately and
                // normal polling resumes that same iteration.
                bool menuOpen=false;{std::lock_guard lock(mu_);menuOpen=open_;}
                const bool idle=!menuOpen&&!webVisible_.load()&&!player.isPlaying(env)&&pendingTrack.id.empty()&&!hasJob&&sleepDeadlineMs_.load()==0&&!embeddedLoading_.load()&&pendingDiscoveryTicket.empty()&&!extensionProbeBusy_.load()&&!extensionRepoBusy_.load()&&!offlineBusy_.load()&&downloadPending.empty()&&downloadActive.id.empty()&&relatedTrack.empty();
                spectrumIdle_=idle;workerIdle_=idle;
                static thread_local auto lastPollAt=std::chrono::steady_clock::time_point{};
                const auto nowPoll=std::chrono::steady_clock::now();
                if(!idle||(player.loadedPaused()&&nowPoll-lastPollAt>=std::chrono::seconds(5))){
                    player.poll(env);lastPollAt=nowPoll;}
            }
            if(lm_world3d::ambientEnvironment.load())lm_world3d::ambientPlaying=player.isPlaying(env);embeddedDsp_=player.dsp();embeddedLoading_=player.pending();externalAudioPlaying_=player.externalAudio();ambientLevel_=ambientReactive_?player.intensity():0.f;
            if(discordPresence_.load()||discord_.status()!=lm_discord::Status::Off)
            {   // Beta5 Discord Rich Presence: lazy, opt-in, failure-isolated.
                // Exact-output optimisation: while off and never started,
                // no snapshot strings are copied at all.
                lm_discord::Input din;
                din.enabled=discordPresence_.load();
                din.showCover=discordCover_.load();
                din.showProgress=discordProgress_.load();
                din.activityType=discordActivityType_.load()==1?2:0;
                // Beta10: no placeholder Paused before a real track is
                // chosen this session (recovery title alone does not count).
                din.hasTrack=(!playingTrack.id.empty()||!pendingTrack.id.empty())?1:0;
                din.buffering=player.pending();
                {std::lock_guard lock(mu_);
                 din.title=title_;din.artist=artist_;din.coverUrl=coverUrl_;
                 din.playing=playing_;din.durationMs=total_;
                 din.elapsedMs=elapsed_;
                 if(playing_){
                     const auto age=std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::steady_clock::now()-playerPositionStamp_).count();
                     din.elapsedMs+=std::clamp<int64_t>(age,0,30000);
                 }}
                if(din.durationMs>0)din.elapsedMs=std::min(din.elapsedMs,din.durationMs);
                din.nowMs=std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now().time_since_epoch()).count();
                din.epochMs=std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count();
                // Beta10: offline cover is a data: URL in the UI; Discord
                // gets the track's real HTTPS art instead of a rejection.
                if(din.coverUrl.rfind("data:",0)==0)
                    din.coverUrl=playingTrack.art.rfind("https://",0)==0?playingTrack.art:std::string{};
                // Beta7 launch safety: Discord auto-load waits for a
                // stable launch (world entered or mod menu opened)
                // plus a delay inside the bridge; the config dir is
                // passed only for the plain-text crash marker files.
                din.launchStable=sawWorld||inWorld||webVisible_.load();
                din.markerDir=self_.getConfigDir().string();
                discord_.tick(env,din);
            }
            if(spectrumNeeded()&&player.dsp()){
                if(player.spectrumAvailable())player.publishSpectrum();
                else if(player.isPlaying(env))lm_world3d::publishAudioEnvelope(player.intensity());
                else{lm_world3d::audioSpectrumReady=false;lm_world3d::beatState=2;lyra_music_signal::shared.clear();}
            }else if(!useBridge_.load()){lyra_music_signal::shared.clear();lm_world3d::audioSpectrumReady=false;lm_world3d::beatState=lm_world3d::experimentalBeats.load()?2:0;}
            if(!recoveryChecked){recoveryChecked=true;loadRecovery();}
            // Deferred retry due (cancelled if a newer start won).
            if(!retryTrack.id.empty()&&std::chrono::steady_clock::now()>=retryAt){
                // Beta16: retry attempt 1 normally resolves async and
                // never blocks this worker. Only the blocking
                // compatibility fallback (async preparation off) can
                // stall discovery polling, so it yields to a pending
                // discovery result for a bounded window first.
                if(retryAttempt==1&&!asyncPreparation_&&
                   !pendingDiscoveryTicket.empty()&&
                   std::chrono::steady_clock::now()<retryDeferUntil){
                    retryAt=std::chrono::steady_clock::now()+
                            std::chrono::milliseconds(400);
                }else{
                    Track tr=std::move(retryTrack);retryTrack={};
                    if(retryGen==streamGen&&enabled_)
                        playSelectedImpl(tr,retryAttempt,retryResume);
                }
            }
            if(firstSoundPending&&player.isPlaying(env)){
                streamFirstSoundMs_=std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now()-streamStartAt).count();
                firstSoundPending=false;
            }
            if(!pendingTrack.id.empty()&&pendingGen==streamGen){
                const auto pendingMs=std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now()-pendingSince).count();
                const bool timedOut=!player.ready()&&
                    lyra_stream::pendingTimedOut(pendingMs,pendingAttempt);
                if(player.ready()||player.failed()||timedOut){
                    Track tr=std::move(pendingTrack);pendingTrack={};embeddedLoading_=false;
                    const auto file=cachedAudioPath(profileMusicDir(),tr);
                    const bool offline=localTrack(tr)||!file.empty();
                    const int resume=pendingResume;const std::string key=pendingKey;
                    pendingResume=0;pendingKey.clear();
                    if(player.ready()&&!timedOut){
                        finalizeTrack(tr,resume,key,offline);
                    }else{
                        player.release(env);
                        int v;{std::lock_guard lock(mu_);v=volume_;}
                        bool ok=false;
                        if(offline&&!file.empty())
                            ok=player.startUrl(env,file.string(),v,true);
                        if(ok){standaloneSource_=3;finalizeTrack(tr,resume,key,offline);}
                        else if(offline){
                            lyra_camera::cancelTrackChange();standaloneSource_=0;
                            setStreamDiag("failed","Local audio unavailable");
                            update(tr.title,tr.artist,"Local audio unavailable");
                        }else{
                            scheduleRetry(tr,resume,pendingAttempt,
                                          !file.empty(),timedOut);
                        }
                    }
                }
            }
            if(!relatedTrack.empty()){
                auto data=embedded.call("playback","{\"cmd\":\"relatedResult\",\"id\":"+jsonQuoted(relatedTrack)+"}");
                if(!data.empty()){
                    auto suggestions=parseCatalogSearch(env,data,24);std::lock_guard lock(mu_);
                    if(!standalonePlaylistQueue_&&playingTrack.id==relatedTrack){
                        std::set<std::string> heard;auto recent=localPlaylists_.find("Recently Played");if(recent!=localPlaylists_.end())for(size_t i=0;i<std::min<size_t>(35,recent->second.size());++i)heard.insert(recent->second[i].id);
                        auto collection=[&](const char* name)->const std::vector<Track>&{static const std::vector<Track> empty;auto it=localPlaylists_.find(name);return it==localPlaylists_.end()?empty:it->second;};
                        heard.insert(playingTrack.id);
                        const auto taste=lyra_recommend::affinity(collection("Favorites"),collection("Most Played"),collection("Recently Played"));
                        auto ranked=lyra_recommend::rank(suggestions,heard,taste,24,playingTrack.artist);
                        for(auto it=ranked.rbegin();it!=ranked.rend();++it){std::erase_if(discoveryTracks_,[&](const Track& t){return t.id==it->id;});discoveryTracks_.insert(discoveryTracks_.begin(),*it);if(discoveryTracks_.size()>100)discoveryTracks_.resize(100);}
                        for(const auto& t:queueTracks_)heard.insert(t.id);
                        auto next=lyra_recommend::rank(ranked,heard,taste,queueTracks_.size()<7?7-queueTracks_.size():0,playingTrack.artist);
                        for(auto& item:next)queueTracks_.push_back(std::move(item));
                    }
                    relatedTrack.clear();
                }
            }
            int coalescedSkips=0;
            if(hasJob){
                // Rapid-skip coalescing: queued transport jobs collapse
                // to the latest intent so a burst of Next/Seek/Select
                // taps cannot pile up stream starts. Extra Next/
                // Previous taps still count as extra skips.
                std::lock_guard lock(mu_);
                if((job.action==Action::Next||job.action==Action::Previous)&&
                   job.query!="auto-fade"){
                    while(!jobs_.empty()&&jobs_.front().action==job.action&&
                          jobs_.front().query!="auto-fade"){
                        jobs_.pop_front();++coalescedSkips;}
                }else if(job.action==Action::Seek){
                    while(!jobs_.empty()&&jobs_.front().action==Action::Seek){
                        job.positionMs=jobs_.front().positionMs;jobs_.pop_front();}
                }else if(job.action==Action::Select){
                    while(!jobs_.empty()&&jobs_.front().action==Action::Select){
                        job.query=jobs_.front().query;jobs_.pop_front();}
                }
            }
            if(hasJob){
                switch(job.action){
                    case Action::ExtensionProbe:{
                        if(embedded.call("startExtensionHealth",job.query).empty()){
                            std::lock_guard lock(mu_);extensionHealth_[job.query]="Check unavailable";extensionProbeBusy_=false;info_="Check unavailable";
                        }
                        break;
                    }
                    case Action::ExtensionRepository:{
                        if(embedded.call("startExtensionRepository",job.query).empty()){
                            {std::lock_guard lock(extensionRepoMu_);extensionRepoError_="Repository unavailable";extensionRepoBusy_=false;}
                            std::lock_guard lock(mu_);info_="Repository unavailable";
                        }
                        break;
                    }
                    case Action::Search:{
                        {std::lock_guard lock(mu_);if(job.positionMs!=searchEpoch_)break;}
                        pendingDiscoveryQuery=job.query;pendingDiscoveryEpoch=job.positionMs;if(collectionEpoch!=searchEpoch_){collectionPlay.clear();collectionPages=0;}
                        if(job.query=="offline"){
                            auto found=offlineTracks(profileMusicDir());
                            std::lock_guard lock(mu_);if(searchEpoch_==job.positionMs){searchCache_=std::move(found);if(rightTab_==0)results_=searchCache_;catalogBusy_=false;catalogMore_=false;}
                            pendingDiscoveryTicket.clear();break;
                        }
                        std::string discoveryInput=job.query;{std::lock_guard lock(mu_);if(job.positionMs==searchEpoch_&&!collectionRefreshName_.empty()&&job.query.starts_with("@browse:"))discoveryInput="@refresh:"+job.query;}
                        const auto extensions=enabledCatalogExtensions(false);
                        auto request="{\"query\":"+jsonQuoted(canonicalSpotifyShare(discoveryInput))+",\"mode\":"+std::to_string(discoveryMode_.load())+",\"extensions\":"+extensions+"}";
                        pendingDiscoveryTicket=embedded.call("startDiscovery",request);
                        if(pendingDiscoveryTicket.empty()){std::lock_guard lock(mu_);if(searchEpoch_==job.positionMs){catalogError_="Discovery unavailable";catalogBusy_=false;catalogMore_=false;if(pendingCollectionSaveEpoch_==searchEpoch_){pendingCollectionSaveEpoch_=-1;info_="Collection save failed: discovery unavailable";}}}
                        break;
                    }
                    case Action::Suggest:embedded.call("suggestDiscovery",job.query);break;
                    case Action::Radio:{
                        std::string seed=job.query.empty()?playingTrack.id:job.query;
                        if(seed.size()!=11||catalogEntity(seed)){std::lock_guard lock(mu_);info_="Play an online song to start radio";break;}
                        if(seed!=playingTrack.id){
                            auto target=findManagedTrack(seed);if(target.id.empty())break;
                            {std::lock_guard lock(mu_);results_={target};selected_=0;standalonePlaylistQueue_=false;standaloneQueueSelection_=false;shuffle_=false;playlistOrder_.clear();}
                            playSelected(target);
                        }else{
                            {std::lock_guard lock(mu_);queueTracks_={playingTrack};standalonePlaylistQueue_=false;standaloneQueueSelection_=false;shuffle_=false;playlistOrder_.clear();info_="Starting song radio";}
                            relatedTrack=seed;embedded.call("configureDiscovery",std::to_string(discoveryMode_.load()));embedded.call("playback","{\"cmd\":\"related\",\"force\":true,\"id\":"+jsonQuoted(seed)+"}");
                        }
                        break;
                    }
                    case Action::SaveCollection:{
                        std::vector<Track> songs;std::string name,refresh;CollectionMeta meta;
                        {std::lock_guard lock(mu_);
                            if(job.positionMs!=searchEpoch_||pendingCollectionSaveEpoch_!=searchEpoch_)break;
                            pendingCollectionSaveEpoch_=-1;
                            if(!saveableCatalogQuery(catalogQuery_)||catalogBusy_||catalogMore_||!catalogError_.empty()){info_="Collection save incomplete";break;}
                            name=collectionSaveTitle_.empty()?catalogTitle_:collectionSaveTitle_;
                            refresh=collectionRefreshName_;meta={catalogQuery_,name,catalogSubtitle_.empty()?collectionSaveArtist_:catalogSubtitle_,catalogArt_.empty()?collectionSaveArt_:catalogArt_};
                            std::set<std::string> seen;for(const auto& t:searchCache_)if(!t.id.empty()&&!catalogEntity(t.id)&&seen.insert(t.id).second)songs.push_back(t);
                        }
                        name.erase(std::remove_if(name.begin(),name.end(),[](unsigned char ch){return ch<32||ch==127;}),name.end());
                        auto first=name.find_first_not_of(' '),last=name.find_last_not_of(' ');
                        name=first==std::string::npos?std::string{}:name.substr(first,last-first+1);
                        // Reject oversized or reserved names instead of truncating UTF-8
                        // or overwriting an existing collection.
                        if(name.empty()||name.size()>96||name=="Offline"||name=="Favorites"||libraryReadOnly(name)||name.starts_with("@")||songs.empty()||songs.size()>5000){
                            std::lock_guard lock(mu_);info_="Collection save failed: unsupported name or size";break;}
                        if(!refresh.empty())name=refresh;
                        auto existing=savedCollectionName(meta.source);
                        if(refresh.empty()&&existing.empty()&&localPlaylists_.contains(name)){
                            const auto title=name;
                            for(int suffix=2;suffix<=500;++suffix){auto candidate=title+" ("+std::to_string(suffix)+")";if(candidate.size()>120)break;if(!localPlaylists_.contains(candidate)){name=std::move(candidate);break;}}
                        }
                        const bool replacing=!refresh.empty()&&existing==refresh&&localPlaylists_.contains(refresh);
                        if((!existing.empty()&&!replacing)||(!refresh.empty()&&!replacing)||
                           (!replacing&&(localPlaylists_.contains(name)||localPlaylists_.size()>=500))){
                            std::lock_guard lock(mu_);info_="Collection already exists or Library is full";break;}
                        if(meta.source.size()>1100||meta.title.size()>400||meta.artist.size()>350||meta.art.size()>1000||std::any_of(songs.begin(),songs.end(),[](const Track& t){return t.id.size()>350||t.title.size()>400||t.artist.size()>350||t.art.size()>1000;})){
                            std::lock_guard lock(mu_);info_="Collection metadata exceeds storage bounds";break;}
                        const auto count=songs.size();
                        std::vector<Track> previous;CollectionMeta previousMeta;
                        if(replacing)previous=std::move(localPlaylists_[name]);
                        lyra_library_view::stamp(songs,previous,libraryAddedNow());
                        localPlaylists_[name]=std::move(songs);
                        {std::lock_guard metaLock(collectionMetaMu_);if(replacing)previousMeta=collectionMeta_.at(name);collectionMeta_[name]=std::move(meta);}
                        if(!saveLocalPlaylists()){
                            {std::lock_guard metaLock(collectionMetaMu_);if(replacing)collectionMeta_[name]=std::move(previousMeta);else collectionMeta_.erase(name);}
                            if(replacing)localPlaylists_[name]=std::move(previous);else localPlaylists_.erase(name);
                            std::lock_guard lock(mu_);info_="Collection save failed: storage";break;
                        }
                        {std::lock_guard lock(mu_);if(std::find(playlistNames_.begin(),playlistNames_.end(),name)==playlistNames_.end())playlistNames_.push_back(name);info_="Saved to Library: "+name+" ("+std::to_string(count)+" tracks)";}
                        break;
                    }
                    case Action::PlayCollection:{
                        {std::lock_guard lock(mu_);if(!catalogQuery_.starts_with("@browse:")||catalogBusy_)break;
                            if(catalogMore_&&catalogError_.empty()&&collectionPages<32){collectionPlay=job.query;collectionEpoch=searchEpoch_;++collectionPages;if(queueSearchLocked(catalogQuery_,true)){info_="Loading collection tracks";break;}collectionPlay.clear();}
                            collectionPages=0;std::vector<Track> songs;for(const auto& t:searchCache_)if(!catalogEntity(t.id))songs.push_back(t);
                            if(songs.empty())break;
                            playlistOrder_=songs;shuffle_=job.query=="shuffle";if(shuffle_){std::mt19937 rng(std::random_device{}());std::shuffle(songs.begin(),songs.end(),rng);}
                            results_=songs;queueTracks_=songs;selected_=0;standalonePlaylistQueue_=true;standaloneQueueSelection_=false;
                        }playSelected();break;
                    }
                    case Action::Select:{
#if defined(LEVI_STANDALONE)
                        {std::lock_guard lock(mu_);standalonePlaylistQueue_=false;shuffle_=false;playlistOrder_.clear();}
#endif
                        if(!job.query.empty()){auto target=findManagedTrack(job.query);if(!target.id.empty())playSelected(target);}else playSelected();break;
                    }
#if defined(LEVI_STANDALONE)
                    case Action::DownloadControl:
                        if(job.query.starts_with("move\n")){
                            // Beta10 reorder pending downloads only; the
                            // active transfer (downloadActive) is untouched.
                            auto rest=job.query.substr(5);
                            auto cut=rest.find('\n');
                            std::string op=cut==std::string::npos?rest:rest.substr(0,cut);
                            std::string value=cut==std::string::npos?"":rest.substr(cut+1);
                            std::string id=value,target;
                            if(op=="move"){auto nl=value.find('\n');
                                if(nl!=std::string::npos){id=value.substr(0,nl);target=value.substr(nl+1);}}
                            auto it=std::find_if(downloadPending.begin(),downloadPending.end(),
                                [&](const Track& t){return t.id==id;});
                            if(it!=downloadPending.end()&&downloadPending.size()>1){
                                const size_t idx=size_t(it-downloadPending.begin());
                                Track track=*it;downloadPending.erase(it);
                                size_t at=downloadPending.size();
                                if(op=="top")at=0;
                                else if(op=="bottom")at=downloadPending.size();
                                else if(op=="up")at=idx>0?idx-1:0;
                                else if(op=="down")at=std::min(downloadPending.size(),idx+1);
                                else if(op=="move"){auto tt=std::find_if(downloadPending.begin(),downloadPending.end(),
                                    [&](const Track& t){return t.id==target;});
                                    at=tt==downloadPending.end()?downloadPending.size():size_t(tt-downloadPending.begin());}
                                downloadPending.insert(downloadPending.begin()+ptrdiff_t(at),std::move(track));
                                std::lock_guard lock(mu_);
                                offlineStatus_=std::to_string(downloadPending.size())+" queued"+(downloadPaused?" (paused)":"");
                                info_="Download queue reordered";}
                        }
                        else if(job.query=="pause"){downloadPaused=true;if(offlineBusy_){downloadPauseRequested=true;
                            // Beta7: "pause" preserves .part for resume. Old engines
                            // return "" for unknown cmds -> fall back to cancel
                            // (old behavior, .part deleted) so pause never hangs.
                            if(embedded.call("offline","{\"cmd\":\"pause\"}")!="ok")embedded.call("offline","{\"cmd\":\"cancel\"}");{std::lock_guard lock(mu_);offlineStatus_="Pausing download";}}else{std::lock_guard lock(mu_);offlineStatus_=downloadActive.id.empty()?"Download queue paused":"Paused: "+downloadActive.title;}}
                        else if(offlineBusy_&&downloadPauseRequested){downloadResumeAfterPause=true;{std::lock_guard lock(mu_);offlineStatus_="Resuming download";}}
                        else{downloadPaused=false;downloadPauseRequested=false;{std::lock_guard lock(mu_);offlineStatus_="Download queue resumed";}}break;
                    case Action::SleepTimer:{
                        int minutes=0;try{minutes=std::stoi(job.query);}catch(...){}
                        if(sleepFadeStartMs_.exchange(0)){int restore;{std::lock_guard lock(mu_);restore=volume_;}player.setVolume(env,restore);}
                        sleepEndOfTrack_=false;sleepEndOfPlaylist_=false;sleepTracksLeft_=-1;
                        if(minutes>0){sleepDeadlineMs_=lm_world3d::nowMs()+int64_t(minutes)*60000;sleepRemainingSec_=minutes*60;}
                        else if(minutes==-1){sleepEndOfTrack_=true;sleepDeadlineMs_=0;sleepRemainingSec_=-1;}
                        else if(minutes==-2){ // Beta10 end of playlist
                            sleepDeadlineMs_=0;sleepRemainingSec_=-1;sleepEndOfPlaylist_=true;
                            int left=1;{std::lock_guard lock(mu_);
                                if(standalonePlaylistQueue_&&!queueTracks_.empty())
                                    left=int(queueTracks_.size());}
                            sleepTracksLeft_=std::max(1,left);}
                        else{sleepDeadlineMs_=0;sleepRemainingSec_=-1;}
                        if(minutes!=0){ // remember last choice per profile (Beta9)
                            {std::lock_guard lock(profileExtraMu_);sleepChoice_=job.query;}
                            saveProfileExtras();}
                        {std::lock_guard lock(mu_);info_=minutes>0?"Sleep timer: "+std::to_string(minutes)+" min":minutes==-1?"Sleep timer: end of track":minutes==-2?"Sleep timer: end of playlist ("+std::to_string(sleepTracksLeft_.load())+" tracks)":"Sleep timer off";}
                        break;}

                    case Action::Profile:{
                        auto split=job.query.find('\n');
                        std::string op=split==std::string::npos?job.query:job.query.substr(0,split);
                        std::string arg=split==std::string::npos?"":job.query.substr(split+1);
                        auto setInfo=[&](const std::string& text){std::lock_guard lock(mu_);info_=text;};
                        if(op=="profileSwitch"){if(!switchProfile(arg))setInfo("Profile switch failed");}
                        else if(op=="profileCreate"){
                            auto id=createProfile(arg);
                            if(id.empty())setInfo("Could not create profile (max 3)");
                            else{switchProfile(id);setInfo("Profile created: "+arg);}
                        }
                        else if(op=="profileDelete"){if(!deleteProfile(arg))setInfo("Profile delete failed");}
                        else if(op=="profileRename"){
                            auto cut=arg.find('\n');
                            if(cut!=std::string::npos&&profiles_.rename(arg.substr(0,cut),arg.substr(cut+1))==lyra_profiles::Status::Ok){saveProfiles();setInfo("Profile renamed");}
                            else setInfo("Profile rename failed");
                        }
                        else if(op=="profileColor"||op=="profileIcon"){
                            auto cut=arg.find('\n');int n=-1;
                            if(cut!=std::string::npos){try{n=std::stoi(arg.substr(cut+1));}catch(...){}}
                            if(cut!=std::string::npos){
                                auto status=op=="profileColor"
                                    ?profiles_.setColor(arg.substr(0,cut),n)
                                    :profiles_.setIcon(arg.substr(0,cut),n);
                                if(status==lyra_profiles::Status::Ok)saveProfiles();
                            }
                        }
                        else if(op=="profileAutoDownload"){
                            auto cut=arg.find('\n');
                            if(cut!=std::string::npos&&profiles_.setAutoDownload(arg.substr(0,cut),arg.substr(cut+1)=="1")==lyra_profiles::Status::Ok)saveProfiles();
                        }
                        break;}
                    // Beta9 library/import commands. Contracts (webui):
                    //  importPreview: value=url -> state.importPreview
                    //    {url,name,count,tracks:[first 10 titles]} (no save)
                    //  importConfirm: value=newline-separated urls (max 10),
                    //    setting="download" (or a leading "download" line, or
                    //    the profile autoDownload flag) auto-downloads new
                    //    tracks; merges+dedupe into active profile and
                    //    remembers each source URL in state.importedSources.
                    //  importSync: value=playlist name, setting="remove"
                    //    deletes tracks missing at source, else keep+report
                    //    missing count in info. Also accepts
                    //    namedCommand("importSync",name,"remove").
                    //  dedupePlaylist: value=playlist name.
                    //  playlistCover: namedCommand("playlistCover",name,cover)
                    //    cover is an opaque string ("color:N"/"icon:N"/
                    //    "collage"); "none"/"clear"/"" clears. Exposed in
                    //    state.playlistCovers.
                    //  pruneDownloads: value="preview" -> state.prunePreview
                    //    [{id,title,artist,bytes}] least-recently-played
                    //    first; value=<count> deletes that many files+meta.
                    case Action::Library:{
                        auto first=job.query.find('\n');
                        auto second=first==std::string::npos?first:job.query.find('\n',first+1);
                        std::string op=job.query.substr(0,first);
                        std::string setting=second==std::string::npos?"":job.query.substr(first+1,second-first-1);
                        std::string value=second==std::string::npos?"":job.query.substr(second+1);
                        auto setInfo=[&](const std::string& text){std::lock_guard lock(mu_);info_=text;};
                        auto trim=[](std::string text){
                            auto b=text.find_first_not_of(" \t\r\n");
                            if(b==std::string::npos)return std::string{};
                            auto e=text.find_last_not_of(" \t\r\n");
                            return text.substr(b,e-b+1);};
                        auto splitLines=[&](const std::string& text){
                            std::vector<std::string> lines;std::istringstream in(text);std::string line;
                            while(std::getline(in,line)){line=trim(line);if(!line.empty())lines.push_back(line);}
                            return lines;};
                        auto importable=[](const std::string& url){
                            return (youtubeUrl(url)&&url.find("list=")!=std::string::npos)||
                                url.rfind("spotify:playlist:",0)==0||url.rfind("spotify:album:",0)==0||
                                (url.rfind("https://open.spotify.com/",0)==0&&
                                 (url.find("/playlist/")!=std::string::npos||url.find("/album/")!=std::string::npos));};
                        if(op=="importPreview"){
                            auto urls=splitLines(value);
                            std::string url=urls.empty()?"":urls.front();
                            if(url.empty()||!importable(url)){
                                setInfo("Import preview: paste a public YouTube or Spotify playlist URL");break;}
                            setInfo("Loading import preview...");
                            auto imported=localPlaylist(url);
                            if(imported.tracks.empty()){
                                {std::lock_guard lock(profileExtraMu_);
                                 importPreviewJson_="{\"url\":"+jsonQuoted(url)+
                                    ",\"name\":\"\",\"count\":0,\"tracks\":[],\"error\":\"Playlist unavailable or empty\"}";}
                                setInfo("Import preview failed: playlist unavailable or empty");break;
                            }
                            std::string name=imported.name;if(name.size()>96)name.resize(96);
                            std::string json="{\"url\":"+jsonQuoted(url)+",\"name\":"+jsonQuoted(name)+
                                ",\"count\":"+std::to_string(imported.tracks.size())+",\"tracks\":[";
                            for(size_t i=0;i<std::min<size_t>(imported.tracks.size(),10);++i){
                                if(i)json+=',';json+=jsonQuoted(imported.tracks[i].title);}
                            json+="]}";
                            {std::lock_guard lock(profileExtraMu_);importPreviewJson_=json;}
                            setInfo("Import preview: "+name+" ("+std::to_string(imported.tracks.size())+" tracks)");
                        }
                        else if(op=="importConfirm"){
                            bool autoDownload=setting=="download"||setting=="autoDownload"||
                                setting=="1"||setting=="true"||profiles_.active().autoDownload;
                            auto urls=splitLines(value);
                            if(!urls.empty()&&(urls.front()=="download"||urls.front()=="autoDownload")){
                                autoDownload=true;urls.erase(urls.begin());}
                            if(urls.empty()){setInfo("Import: paste a playlist URL first");break;}
                            if(urls.size()>10)urls.resize(10);
                            size_t importedPlaylists=0,addedTracks=0,failed=0;
                            std::vector<Track> toDownload;
                            for(const auto& url:urls){
                                if(!importable(url)){++failed;continue;}
                                auto imported=localPlaylist(url);
                                if(imported.tracks.empty()){++failed;continue;}
                                std::string name=imported.name;if(name.size()>96)name.resize(96);
                                if(name.empty()||libraryReadOnly(name)||name=="Offline")name="Imported Playlist";
                                lyra_library_view::stamp(imported.tracks,{},libraryAddedNow());
                                size_t before=localPlaylists_.contains(name)?localPlaylists_[name].size():0;
                                size_t added=mergeSyncedTracks(name,imported.tracks,url);
                                if(!localPlaylists_.contains(name)){++failed;continue;}
                                ++importedPlaylists;addedTracks+=added;
                                if(autoDownload){
                                    auto& list=localPlaylists_[name];
                                    for(size_t k=before;k<list.size();++k)toDownload.push_back(list[k]);
                                }
                            }
                            if(importedPlaylists==0){
                                setInfo("Import failed: playlist unavailable, empty or no reliable matches");break;}
                            if(!saveLocalPlaylists()){setInfo("Import save failed: check storage");break;}
                            {std::lock_guard lock(mu_);rebuildPlaylistNamesLocked();}
                            if(!toDownload.empty())enqueueDownloads(toDownload);
                            setInfo("Imported "+std::to_string(importedPlaylists)+" playlist(s), "+
                                std::to_string(addedTracks)+" new tracks"+
                                (failed?", "+std::to_string(failed)+" failed":"")+
                                (toDownload.empty()?"":", downloading "+std::to_string(toDownload.size())));
                        }
                        else if(op=="importSync"){
                            std::string name=value,mode=setting;
                            if((value=="remove"||value=="keep"||value.empty())&&
                               !setting.empty()&&setting!="remove"&&setting!="keep"){
                                name=setting;mode=value;}
                            name=trim(name);
                            std::string url=importedSourceFor(name);
                            if(url.empty()||!localPlaylists_.contains(name)){
                                setInfo("Sync unavailable: no imported source for "+name);break;}
                            setInfo("Syncing "+name+"...");
                            auto imported=localPlaylist(url);
                            if(imported.tracks.empty()){
                                setInfo("Sync failed: source unavailable; local playlist untouched");break;}
                            std::set<std::string> remote,existing;
                            for(const auto& t:imported.tracks)remote.insert(t.id);
                            for(const auto& t:localPlaylists_[name])existing.insert(t.id);
                            size_t missing=0;
                            for(const auto& t:localPlaylists_[name])if(!remote.contains(t.id))++missing;
                            std::vector<Track> fresh;
                            for(const auto& t:imported.tracks)if(!existing.contains(t.id))fresh.push_back(t);
                            lyra_library_view::stamp(imported.tracks,{},libraryAddedNow());
                            size_t added=mergeSyncedTracks(name,imported.tracks,url);
                            size_t removed=0;
                            if(mode=="remove"&&missing>0){
                                auto& list=localPlaylists_[name];
                                size_t oldSize=list.size();
                                std::erase_if(list,[&](const Track& t){return !remote.contains(t.id);});
                                removed=oldSize-list.size();
                            }
                            if(!saveLocalPlaylists()){setInfo("Sync save failed: check storage");break;}
                            if((profiles_.active().autoDownload||mode=="download")&&added>0)enqueueDownloads(fresh);
                            setInfo("Synced "+name+": +"+std::to_string(added)+" new"+
                                (mode=="remove"
                                    ?(removed?", removed "+std::to_string(removed)+" missing":"")
                                    :(missing?", "+std::to_string(missing)+" missing at source (kept)":"")));
                        }
                        else if(op=="dedupePlaylist"){
                            std::string name=trim(value.empty()?setting:value);
                            auto it=localPlaylists_.find(name);
                            if(it==localPlaylists_.end()){setInfo("Dedupe: playlist not found");break;}
                            auto before=it->second;std::set<std::string> seen;
                            std::erase_if(it->second,[&](const Track& t){
                                return !t.id.empty()&&!seen.insert(t.id).second;});
                            size_t removed=before.size()-it->second.size();
                            if(removed&&!saveLocalPlaylists()){
                                it->second=std::move(before);
                                setInfo("Dedupe save failed: check storage");break;}
                            {std::lock_guard lock(mu_);
                             if(activePlaylist_==name&&libraryMode_==2){
                                 results_=it->second;
                                 lyra_library_view::sort(results_,librarySortMode_);}}
                            setInfo(removed?"Removed "+std::to_string(removed)+
                                                " duplicate(s) from "+name
                                            :"No duplicates in "+name);
                        }
                        else if(op=="playlistCover"){
                            std::string name=trim(setting),cover=trim(value);
                            if(name.empty()){ // fallback value="name|cover"
                                auto cut=value.rfind('|');
                                if(cut!=std::string::npos){
                                    name=trim(value.substr(0,cut));
                                    cover=trim(value.substr(cut+1));}}
                            if(name.empty()||cover.size()>120){
                                setInfo("Playlist cover: invalid");break;}
                            {std::lock_guard lock(profileExtraMu_);
                             if(cover.empty()||cover=="none"||cover=="clear")
                                 playlistCovers_.erase(name);
                             else playlistCovers_[name]=cover;}
                            saveProfileExtras();
                            setInfo("Playlist cover updated: "+name);
                        }
                        else if(op=="momentPlay"){
                            // Beta10 Classic parity: play a moment's track.
                            const auto* moment=momentsStore_.find(trim(value));
                            if(!moment||moment->trackId.empty()){
                                setInfo("Moment not found");break;}
                            Track track;track.id=moment->trackId;
                            track.title=moment->title;track.artist=moment->artist;
                            track.art=moment->art;
                            playSelected(track);
                        }
                        else if(op=="contextMix"){
                            // Beta10: namedCommand("contextMix",contextId,
                            // "play"|"shuffle"|"save").
                            const auto context=lyra_context::contextFromId(setting);
                            if(!context||*context==lyra_context::Context::CinematicAfk){
                                setInfo("Context mix unavailable");break;}
                            auto songs=contextMixTracks(*context);
                            const std::string name=lyra_context::mixName(*context);
                            if(songs.empty()){
                                setInfo(name+" is empty - play music in that context first");break;}
                            if(value=="save"){
                                std::string dest=name;int suffix=2;
                                while(localPlaylists_.contains(dest))
                                    dest=name+" "+std::to_string(suffix++);
                                if(localPlaylists_.size()>=500){
                                    setInfo("Playlist limit reached");break;}
                                lyra_library_view::stamp(songs,{},libraryAddedNow());
                                localPlaylists_[dest]=songs;
                                if(!saveLocalPlaylists()){
                                    localPlaylists_.erase(dest);
                                    setInfo("Save failed: check storage");break;}
                                {std::lock_guard lock(mu_);rebuildPlaylistNamesLocked();}
                                setInfo("Saved as playlist: "+dest);break;}
                            if(value!="play"&&value!="shuffle"){
                                setInfo("Context mix: play, shuffle or save");break;}
                            {std::lock_guard lock(mu_);
                             playlistOrder_=songs;shuffle_=value=="shuffle";
                             if(shuffle_){std::mt19937 rng(std::random_device{}());
                                 std::shuffle(songs.begin(),songs.end(),rng);}
                             results_=songs;queueTracks_=songs;selected_=0;
                             activePlaylist_="Context / "+name;libraryMode_=2;
                             standalonePlaylistQueue_=true;
                             standaloneQueueSelection_=false;
                             info_=name;}
                            playSelected();
                        }
                        else if(op=="momentCapture"){
                            setInfo(captureMoment(playingTrack)
                                ?"Moment captured - see Library > Moments"
                                :"Moment needs a playing track");
                        }
                        else if(op=="momentDelete"){
                            const std::string id=trim(value.empty()?setting:value);
                            if(momentsStore_.remove(id)){
                                saveContextMoments();refreshContextJson();
                                setInfo("Moment deleted");}
                            else setInfo("Moment not found");
                        }
                        else if(op=="momentImage"){
                            setInfo(saveMomentImage(setting,value)
                                ?"Card image saved to profile moments folder"
                                :"Card image save failed");
                        }
                        else if(op=="pruneDownloads"){
                            std::string arg=trim(value.empty()?setting:value);
                            // Least-recently-played first: absent from
                            // Recently Played (or furthest back), then lowest
                            // play count, then oldest file. Never prune the
                            // playing or actively downloading track.
                            struct Candidate{
                                std::string id,title,artist;long long bytes=0;
                                int recentRank=1000000,plays=0;int64_t mtime=0;
                                std::filesystem::path path;};
                            std::map<std::string,int> recentRank;
                            if(auto it=localPlaylists_.find("Recently Played");
                               it!=localPlaylists_.end())
                                for(size_t i=0;i<it->second.size();++i)
                                    recentRank.emplace(it->second[i].id,int(i));
                            std::vector<Candidate> candidates;std::error_code ec;
                            auto dir=profileMusicDir();
                            if(std::filesystem::is_directory(dir,ec)){
                                for(const auto& e:std::filesystem::directory_iterator(dir,ec)){
                                    if(ec)break;
                                    if(!e.is_regular_file(ec)||e.is_symlink(ec)||
                                       !allowedAudio(e.path()))continue;
                                    Candidate c;c.path=e.path();
                                    c.id=e.path().stem().string();c.title=c.id;
                                    if(c.id==downloadActive.id||c.id==playingTrack.id)continue;
                                    c.bytes=static_cast<long long>(e.file_size(ec));
                                    if(c.bytes<=0)continue;
                                    auto meta=e.path();meta.replace_extension(".meta");
                                    if(std::filesystem::is_regular_file(meta,ec)&&
                                       std::filesystem::file_size(meta,ec)<4000){
                                        std::ifstream src(meta);std::string art;
                                        src>>std::quoted(c.title)>>std::quoted(c.artist)>>
                                            std::quoted(art);
                                    }
                                    if(auto rr=recentRank.find(c.id);rr!=recentRank.end())
                                        c.recentRank=rr->second;
                                    if(auto pc=localPlayCounts_.find(c.id);
                                       pc!=localPlayCounts_.end())c.plays=pc->second;
                                    auto wt=std::filesystem::last_write_time(e.path(),ec);
                                    if(!ec)c.mtime=std::chrono::duration_cast<
                                        std::chrono::seconds>(wt.time_since_epoch()).count();
                                    candidates.push_back(std::move(c));
                                }
                            }
                            std::sort(candidates.begin(),candidates.end(),
                                [](const Candidate& a,const Candidate& b){
                                    if(a.recentRank!=b.recentRank)
                                        return a.recentRank>b.recentRank;
                                    if(a.plays!=b.plays)return a.plays<b.plays;
                                    return a.mtime<b.mtime;});
                            if(arg=="preview"||arg.empty()){
                                size_t shown=std::min<size_t>(candidates.size(),50);
                                std::string json="[";
                                for(size_t i=0;i<shown;++i){
                                    if(i)json+=',';
                                    json+="{\"id\":"+jsonQuoted(candidates[i].id)+
                                        ",\"title\":"+jsonQuoted(candidates[i].title)+
                                        ",\"artist\":"+jsonQuoted(candidates[i].artist)+
                                        ",\"bytes\":"+std::to_string(candidates[i].bytes)+"}";}
                                json+="]";
                                {std::lock_guard lock(profileExtraMu_);
                                 prunePreviewJson_=json;}
                                setInfo(candidates.empty()?"No downloads to prune"
                                    :std::to_string(candidates.size())+
                                        " download(s), least recently played first");
                                break;
                            }
                            int count=0;try{count=std::stoi(arg);}catch(...){}
                            if(count<=0){setInfo("Prune: give a count or preview");break;}
                            size_t target=std::min<size_t>(size_t(count),candidates.size());
                            size_t deleted=0;long long freed=0;
                            for(size_t i=0;i<target;++i){
                                std::error_code rec;
                                if(std::filesystem::remove(candidates[i].path,rec)){
                                    ++deleted;freed+=candidates[i].bytes;
                                    for(const char* ext:{".meta",".lrc",".part",
                                                          ".part.meta",".cover"})
                                        std::filesystem::remove(
                                            dir/(candidates[i].id+ext),rec);
                                }
                            }
                            {std::lock_guard lock(profileExtraMu_);
                             prunePreviewJson_="[]";}
                            refreshOfflineStorage();
                            std::string msg="Pruned "+std::to_string(deleted)+
                                " download(s), freed "+
                                std::to_string(freed/1048576)+" MB";
                            {std::lock_guard lock(mu_);info_=msg;offlineStatus_=msg;}
                        }
                        break;}
                    case Action::Backup:{
                        if(job.query=="export"||job.query=="exportAll"){
                            bool ok=exportBackup(job.query=="exportAll");
                            std::lock_guard lock(mu_);info_=ok?"Backup saved: levimusic-backup.json in mod config":"Backup export failed";
                        }else{
                            int added=importBackup(env);
                            std::lock_guard lock(mu_);info_=added>=0?"Backup restored ("+std::to_string(added)+" new tracks merged)":"No valid levimusic-backup.json in mod config";
                        }
                        break;}
                    case Action::OfflineCancel:
                        downloadPending.clear();downloadActive={};downloadRetry=0;downloadPaused=false;downloadPauseRequested=false;downloadResumeAfterPause=false;
                        embedded.call("offline","{\"cmd\":\"cancel\"}");
                        {std::lock_guard lock(mu_);offlineStatus_="Download cancelled";info_="Download cancelled";}break;
                    case Action::BatchManage:{
                        auto split=job.query.find('\n');if(split==std::string::npos)break;auto op=job.query.substr(0,split);auto tracks=batchTracks(job.query);
                        if(op=="download"){enqueueDownloads(tracks);break;}
                        std::string dest=op=="favorite"?"Favorites":job.context;
                        if(dest.empty()||libraryReadOnly(dest)||dest=="Offline")break;
                        if(op!="remove"&&!localPlaylists_.contains(dest)&&localPlaylists_.size()<500)localPlaylists_[dest]={};
                        auto it=localPlaylists_.find(dest);if(it==localPlaylists_.end())break;
                        auto old=it->second;
                        for(const auto& t:tracks){if(op=="remove")std::erase_if(it->second,[&](const Track& x){return x.id==t.id;});
                            else if(it->second.size()<5000&&std::none_of(it->second.begin(),it->second.end(),[&](const Track& x){return x.id==t.id;})){auto added=t;added.addedAt=libraryAddedNow();it->second.push_back(std::move(added));}}
                        if(!saveLocalPlaylists())it->second=std::move(old);
                        {std::lock_guard lock(mu_);if(activePlaylist_==dest&&libraryMode_==2){results_=it->second;lyra_library_view::sort(results_,librarySortMode_);}playlistNames_.clear();playlistNames_.push_back("Offline");playlistNames_.push_back("Recently Added");for(auto mix:SmartMixNames)if(!localPlaylists_.contains(std::string(mix)))playlistNames_.emplace_back(mix);for(const auto& p:localPlaylists_)if(p.first!="Recently Added")playlistNames_.push_back(p.first);info_="Collection updated";}
                        break;
                    }
                    case Action::OfflineSave:{
                        Track track;std::string language;int duration=0;
                        if(offlineBusy_||downloadPaused){auto t=findManagedTrack(job.query);enqueueDownloads(std::vector<Track>{t});break;}
                        if(downloadActive.id==job.query)track=downloadActive;
                        {std::lock_guard lock(mu_);
                            for(const auto* list:{&results_,&searchCache_,&queueTracks_}){
                                auto found=std::find_if(list->begin(),list->end(),[&](const Track& item){return item.id==job.query;});
                                if(found!=list->end()){track=*found;break;}
                            }
                            language=romanizationLanguage_;if(track.id==playingTrack.id)duration=total_;
                        }
                        if(track.id.empty()||catalogEntity(track.id)||localTrack(track)||track.id.size()>80){
                            downloadActive={};std::lock_guard lock(mu_);offlineStatus_="Choose an online track";break;
                        }
                        downloadActive=track;
                        auto folder=profileMusicDir();
                        if(embeddedEnabled_){
                            auto request="{\"cmd\":\"start\",\"id\":"+jsonQuoted(track.id)+",\"title\":"+jsonQuoted(track.title)+
                                ",\"artist\":"+jsonQuoted(track.artist)+",\"art\":"+jsonQuoted(track.art)+
                                ",\"folder\":"+jsonQuoted(folder.string())+",\"duration\":"+std::to_string(duration)+",\"language\":"+jsonQuoted(language)+"}";
                            auto answer=embedded.call("offline",request);
                            if(answer=="ok"||answer=="busy"){
                                offlineBusy_=true;std::lock_guard lock(mu_);offlineStatus_=answer=="ok"?"Starting offline download":"Another offline download is running";break;
                            }
                        }
                        // Embedded offline worker unavailable: fall back
                        // to a direct embedded resolve + download.
                        std::filesystem::path saved;
                        for(const auto& source:localUrls(track.id,true)){
                            saved=downloadAudio(env,source,folder,track.id);
                            if(!saved.empty())break;
                        }
                        if(saved.empty()){downloadActive={};downloadRetry=0;std::lock_guard lock(mu_);offlineStatus_="Offline save failed";break;}
                        try{std::ofstream meta(folder/(track.id+".meta"),std::ios::trunc);
                            meta<<std::quoted(track.title)<<' '<<std::quoted(track.artist)<<' '<<std::quoted(track.art)<<'\n';}catch(...){}
                        auto lyrics=searchLyrics(env,track,duration);
                        if(!lyrics.empty()){std::ofstream lrc(folder/(track.id+".lrc"),std::ios::trunc);
                            for(const auto& line:lyrics)lrc<<lm_timing::enhancedLrcLine(line.ms,lm_lyric::normalize(line.line),line.words)<<'\n';}
                        downloadActive={};downloadRetry=0;{std::lock_guard lock(mu_);offlineStatus_="Saved to Offline: "+track.title;}
                        break;
                    }
#endif
                    case Action::PlayPause:
                        lyra_camera::cancelTrackChange();
                        if(recoveryPending){
                            {std::lock_guard lock(mu_);results_=saved.playlistMode?saved.order:saved.queue;
                                if(saved.playlistMode&&saved.shuffle){results_=saved.queue;for(const auto& t:saved.order)if(std::none_of(results_.begin(),results_.end(),[&](const Track& item){return item.id==t.id;}))results_.push_back(t);}
                                auto it=std::find_if(results_.begin(),results_.end(),[&](const Track& t){return t.id==saved.song.id;});
                                if(it==results_.end()){results_.insert(results_.begin(),saved.song);selected_=0;}else selected_=int(it-results_.begin());
                                standalonePlaylistQueue_=saved.playlistMode;standaloneQueueSelection_=!saved.playlistMode;
                                shuffle_=saved.shuffle;playlistOrder_=saved.order;queueTracks_=saved.queue;activePlaylist_=saved.playlist;}
                            resumePosition=saved.position;playSelected();
                        }else if(player.embedded()&&player.ended()){
                            if(!playingTrack.id.empty())playSelected(playingTrack);else playSelected();
                        }else if(player.isPlaying(env)){
                            player.toggle(env);
                            pausedSince=std::chrono::steady_clock::now();
                            pausedStampValid=true;
                            {std::lock_guard lock(mu_);playing_=false;}
                            setStreamDiag("","Paused");
                        }else if(player.embedded()||player.position(env)>0){
                            const auto pausedMs=pausedStampValid?
                                std::chrono::duration_cast<std::chrono::milliseconds>(
                                    std::chrono::steady_clock::now()-pausedSince).count():0;
                            if(lyra_stream::longPause(pausedMs)&&
                               !lyra_stream::reuseAfterPause(player.loadedPaused(),
                                   player.failed(),player.ended())&&
                               !playingTrack.id.empty()){
                                // Stream died during a long pause:
                                // re-resolve at the paused position
                                // (URL cache makes this cheap when fresh).
                                resumePosition=std::max(1,lastGoodPosition);
                                setStreamDiag("re-resolve",
                                    "Resuming after long pause - re-resolving");
                                playSelected(playingTrack);
                            }else{
                                // Reuse the loaded stream, even after a
                                // long pause; no re-resolve needed.
                                player.toggle(env);
                                {std::lock_guard lock(mu_);playing_=true;}
                                if(lyra_stream::longPause(pausedMs))
                                    setStreamDiag("","Resumed (stream reused)");
                            }
                            pausedStampValid=false;
                        }else playSelected();
                        break;
                    case Action::RepeatCycle:{
                        std::lock_guard lock(mu_);repeatMode_=repeatMode_==1?2:repeatMode_==2?0:1;
                        break;
                    }
                    case Action::ShuffleToggle:{
                        std::lock_guard lock(mu_);
                        if(!standalonePlaylistQueue_||playlistOrder_.empty()||queueTracks_.empty()){info_="Shuffle needs a playlist";break;}
                        Track current=queueTracks_.front();auto order=playlistOrder_;shuffle_=!shuffle_;
                        if(shuffle_){
                            std::erase_if(order,[&](const Track& item){return item.id==current.id;});
                            std::mt19937 rng(static_cast<uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count()));std::shuffle(order.begin(),order.end(),rng);order.insert(order.begin(),current);
                        }else{
                            auto it=std::find_if(order.begin(),order.end(),[&](const Track& item){return item.id==current.id;});
                            if(it!=order.end())std::rotate(order.begin(),it,order.end());else order.insert(order.begin(),current);
                        }
                        queueTracks_=std::move(order);info_="Queue updated";break;
                    }
                    case Action::Previous:
                    case Action::Next:{
                        if(job.query=="auto-fade"&&sleepEndOfTrack_.load()){autoNextQueued=false;break;}
                        if(job.action==Action::Next&&sleepEndOfPlaylist_.load()){
                            // Beta10: each advance counts toward playlist end.
                            if(sleepTracksLeft_.load()<=1){
                                if(job.query=="auto-fade"){autoNextQueued=false;break;}
                                sleepEndOfPlaylist_=false;sleepTracksLeft_=-1; // manual skip past end disarms
                            }else sleepTracksLeft_--;}
                        if(job.query=="auto-fade"&&!player.isPlaying(env)&&!player.ended()){autoNextQueued=false;break;}
                        Track target;
                        {
                            std::lock_guard lock(mu_);
                            if(standalonePlaylistQueue_&&queueTracks_.size()>1){
                                const int steps=int((1+coalescedSkips)%int(queueTracks_.size()));
                                if(job.action==Action::Next)std::rotate(queueTracks_.begin(),queueTracks_.begin()+steps,queueTracks_.end());
                                else std::rotate(queueTracks_.begin(),queueTracks_.end()-steps,queueTracks_.end());
                                target=queueTracks_.front();standaloneQueueSelection_=true;
                            }else if(job.action==Action::Next&&queueTracks_.size()>1){
                                const int drop=std::min<int>(1+coalescedSkips,int(queueTracks_.size())-1);
                                queueTracks_.erase(queueTracks_.begin(),queueTracks_.begin()+drop);target=queueTracks_.front();standaloneQueueSelection_=true;
                            }else if(job.action==Action::Previous&&!playingTrack.id.empty()){
                                auto recent=localPlaylists_.find("Recently Played");
                                if(recent!=localPlaylists_.end())for(const auto& t:recent->second)if(t.id!=playingTrack.id&&!catalogEntity(t.id)){target=t;break;}
                                if(!target.id.empty()){std::erase_if(queueTracks_,[&](const Track& t){return t.id==target.id;});queueTracks_.insert(queueTracks_.begin(),target);standaloneQueueSelection_=true;}
                            }
                            if(target.id.empty()){lyra_camera::cancelTrackChange();autoNextQueued=false;info_="No more songs in the queue";}
                        }
                        if(!target.id.empty())playSelected(target);break;
                    }
                    case Action::Stop:
                        lyra_camera::cancelTrackChange();
                        recoveryPending=false;playingTrack={};pendingTrack={};relatedTrack.clear();prefetchedTrack.clear();embeddedLoading_=false;
                        retryTrack={};++streamGen;streamRetries_=0;streamQualityOverride_=-1;
                        setStreamDiag("idle","Stopped");
                        try{std::filesystem::remove(recoveryPath);}catch(...){}
                        player.release(env);
                        {std::lock_guard lock(mu_);
                            playing_=false;elapsed_=0;total_=0;++lyricPaintRevision_;lyrics_.clear();lyricsSource_.clear();lyricsDisplayBase_.clear();lyric_.clear();++lyricSerial_;
                        }
                        update("Aurelis Lyra","Stopped","Choose a song to play");break;
                    case Action::SetVolume:{
                        int v;{std::lock_guard lock(mu_);v=volume_;}
                        player.setVolume(env,v);break;
                    }
                    case Action::Seek:
                        if(job.positionMs>=0){lyra_camera::cancelTrackChange();lyra_camera::notifySeek();player.seek(env,job.positionMs);autoNextQueued=false;
                            if(pausedStampValid)setStreamDiag("","Seek (stream reused)");}
                        break;
                    case Action::OpenBrowser:
#if defined(LEVI_STANDALONE)
                        if(browserEnabled_) openEmbeddedBrowser(env,self_.getModDir());
#endif
                        break;
#if defined(LEVI_STANDALONE)
                    case Action::PlaylistList:{
                        if(!localPlaylists_.contains("Favorites")&&localPlaylists_.size()<500){localPlaylists_["Favorites"]={};saveLocalPlaylists();}
                        std::vector<std::string> names;
                        names.push_back("Offline");names.push_back("Recently Added");
                        for(auto mix:SmartMixNames)if(!localPlaylists_.contains(std::string(mix)))names.emplace_back(mix);
                        for(const auto& item:localPlaylists_)if(item.first!="Recently Added")names.push_back(item.first);
                        {std::lock_guard lock(mu_);playlistNames_=std::move(names);
                            libraryMode_=1;page_=0;selected_=-1;results_.clear();}
                        break;
                    }
                    case Action::PlaylistCreate:{
                        std::string name=job.query;
                        if(libraryReadOnly(name)||name=="Offline"){update("Automatic collection",name,"Managed by Aurelis Lyra");break;}
                        if(name.rfind("https://",0)==0||(name.rfind("spotify:playlist:",0)==0||name.rfind("spotify:album:",0)==0)){
                            const bool playlistLink=(youtubeUrl(name)&&name.find("list=")!=std::string::npos)||(name.rfind("spotify:playlist:",0)==0||name.rfind("spotify:album:",0)==0)||(name.rfind("https://open.spotify.com/",0)==0&&(name.find("/playlist/")!=std::string::npos||name.find("/album/")!=std::string::npos));
                            if(!playlistLink){update("Playlist URL required","Library","Use a public YouTube or Spotify playlist");break;}
                            update("Importing playlist","Online playlist","Reading public metadata and matching tracks...");
                            const std::string sourceUrl=name;
                            auto imported=localPlaylist(name);
                            if(imported.tracks.empty()){
                                update("Playlist import failed","Online playlist","Public playlist unavailable, empty or no reliable matches");break;
                            }
                            name=imported.name;
                            if(name.size()>96)name.resize(96);
                            if(localPlaylists_.contains(name)){
                                update("Playlist already imported",name,"Rename it before importing again");break;
                            }
                            lyra_library_view::stamp(imported.tracks,{},libraryAddedNow());
                             localPlaylists_[name]=std::move(imported.tracks);
                            if(!saveLocalPlaylists()){
                                localPlaylists_.erase(name);update("Playlist save failed",name,"Check storage");break;
                            }
                            rememberImportedSource(name,sourceUrl);
                            std::vector<std::string> names{"Offline"};
                            for(const auto& item:localPlaylists_)names.push_back(item.first);
                            {std::lock_guard lock(mu_);playlistNames_=std::move(names);
                                activePlaylist_=name;libraryMode_=1;page_=0;query_.clear();}
                            update("Playlist imported",name,"Saved locally with "+
                                std::to_string(localPlaylists_[name].size())+" tracks"+(imported.partial?" (partial import)":""));break;
                        }
                        name.erase(0,name.find_first_not_of(" \t\r\n"));
                        auto end=name.find_last_not_of(" \t\r\n");
                        if(end!=std::string::npos)name.erase(end+1);
                        if(name.empty()||name.size()>96||name.find_first_of("\r\n")!=std::string::npos){
                            update("Playlist name invalid","Library","Enter a shorter name");break;
                        }
                        if(localPlaylists_.size()>=500&&!localPlaylists_.contains(name)){
                            update("Playlist limit reached",name,"Maximum 500 playlists");break;
                        }
                        if(localPlaylists_.contains(name)){
                            update("Playlist exists",name,"Open it from the list");break;
                        }
                        localPlaylists_[name]={};
                        if(!saveLocalPlaylists()){
                            localPlaylists_.erase(name);
                            update("Playlist save failed",name,"Check free storage");break;
                        }
                        std::vector<std::string> names{"Offline"};
                        for(const auto& item:localPlaylists_)names.push_back(item.first);
                        {std::lock_guard lock(mu_);playlistNames_=std::move(names);
                            activePlaylist_=name;libraryMode_=1;page_=0;query_.clear();selected_=-1;}
                        update("Playlist created",name,"Open it or tap P+ in Search to add songs");
                        break;
                    }
                    case Action::PlaylistRename:{
                        auto split=job.query.find('\n');
                        if(split==std::string::npos)break;
                        auto old=job.query.substr(0,split),name=job.query.substr(split+1);
                        if(old=="Offline"||smartMixName(old)||smartMixName(name)||name.empty()||name.size()>96||
                            localPlaylists_.contains(name)||name=="Offline"){
                            update("Rename unavailable",old,"Choose a unique playlist name");break;
                        }
                        auto node=localPlaylists_.extract(old);
                        if(node.empty())break;
                        node.key()=name;localPlaylists_.insert(std::move(node));
                        {std::lock_guard metaLock(collectionMetaMu_);auto m=collectionMeta_.extract(old);if(!m.empty()){m.key()=name;collectionMeta_.insert(std::move(m));}}
                        if(!saveLocalPlaylists()){
                            {std::lock_guard metaLock(collectionMetaMu_);auto m=collectionMeta_.extract(name);if(!m.empty()){m.key()=old;collectionMeta_.insert(std::move(m));}}
                            auto revert=localPlaylists_.extract(name);
                            revert.key()=old;localPlaylists_.insert(std::move(revert));
                            update("Rename failed",old,"Check storage");break;
                        }
                        {std::lock_guard lock(profileExtraMu_);
                         auto src=importedSources_.extract(old);
                         if(!src.empty()){src.key()=name;importedSources_.insert(std::move(src));}
                         auto cov=playlistCovers_.extract(old);
                         if(!cov.empty()){cov.key()=name;playlistCovers_.insert(std::move(cov));}}
                        saveProfileExtras();
                        std::vector<std::string> names{"Offline"};
                        for(const auto& p:localPlaylists_)names.push_back(p.first);
                        {std::lock_guard lock(mu_);playlistNames_=std::move(names);
                            if(activePlaylist_==old)activePlaylist_=name;query_.clear();}
                        update("Playlist renamed",name,"Saved locally");break;
                    }
                    case Action::PlaylistDelete:{
                        if(job.query=="Offline"||smartMixName(job.query))break;
                        auto node=localPlaylists_.extract(job.query);
                        if(node.empty())break;
                        decltype(collectionMeta_)::node_type metadata;
                        {std::lock_guard metaLock(collectionMetaMu_);metadata=collectionMeta_.extract(job.query);}
                        if(!saveLocalPlaylists()){
                            {std::lock_guard metaLock(collectionMetaMu_);if(!metadata.empty())collectionMeta_.insert(std::move(metadata));}
                            localPlaylists_.insert(std::move(node));
                            update("Delete failed",job.query,"Check storage");break;
                        }
                        {std::lock_guard lock(profileExtraMu_);
                         importedSources_.erase(job.query);playlistCovers_.erase(job.query);}
                        saveProfileExtras();
                        std::vector<std::string> names{"Offline"};
                        for(const auto& p:localPlaylists_)names.push_back(p.first);
                        {std::lock_guard lock(mu_);playlistNames_=std::move(names);
                            if(activePlaylist_==job.query)activePlaylist_.clear();}
                        update("Playlist deleted",job.query,"Songs were not deleted");break;
                    }
                    case Action::PlaylistOpen:{
                        if(job.query.starts_with(LibrarySearchPrefix)){
                            auto terms=lyra_library_view::tokens(job.query.substr(LibrarySearchPrefix.size()));
                            std::vector<Track> matches;std::set<std::string> seen;
                            lyra_library_view::collect(offlineTracks(profileMusicDir()),"Offline",terms,seen,matches);
                            for(const auto& item:localPlaylists_){
                                if(matches.size()>=5000)break;
                                lyra_library_view::collect(item.second,item.first,terms,seen,matches);
                            }
                            // Beta10: Context Mix + Moments titles searchable.
                            for(int i=0;i<lyra_context::kMixCount;++i){
                                const auto context=static_cast<lyra_context::Context>(i);
                                lyra_library_view::collect(contextMixTracks(context),
                                    lyra_context::mixName(context),terms,seen,matches);
                            }
                            for(const auto& moment:momentsStore_.moments()){
                                if(matches.size()>=5000)break;
                                if(moment.trackId.empty()||seen.contains(moment.trackId))continue;
                                const auto hay=libraryLower(moment.title+" "+moment.artist+
                                    " "+moment.lyric+" moments "+moment.context);
                                if(std::all_of(terms.begin(),terms.end(),
                                    [&](const std::string& term){
                                        return hay.find(term)!=std::string::npos;})){
                                    seen.insert(moment.trackId);
                                    Track track;track.id=moment.trackId;
                                    track.title=moment.title;track.artist=moment.artist;
                                    track.art=moment.art;matches.push_back(std::move(track));}
                            }
                            lyra_library_view::sort(matches,1);
                            if(librarySortMode_!=0&&librarySortMode_!=1)lyra_library_view::sort(matches,librarySortMode_);
                            loadTrackCovers(env,matches);
                            std::lock_guard lock(mu_);results_=std::move(matches);activePlaylist_=job.query;libraryMode_=2;page_=0;selected_=-1;break;
                        }
                        if(smartMixName(job.query)&&!localPlaylists_.contains(job.query)){
                            auto songs=smartMix(job.query);lyra_library_view::sort(songs,librarySortMode_);loadTrackCovers(env,songs);std::lock_guard lock(mu_);if(songs.empty())info_="Play a few songs first - this mix needs listening history";results_=std::move(songs);activePlaylist_=job.query;libraryMode_=2;page_=0;selected_=-1;break;
                        }
                        if(job.query=="Recently Added"){
                            std::vector<Track> songs;std::set<std::string> seen;
                            if(auto it=localPlaylists_.find("Recently Added");it!=localPlaylists_.end())for(const auto& t:it->second)if(seen.insert(t.id).second)songs.push_back(t);
                            for(const auto& p:localPlaylists_)if(!libraryReadOnly(p.first))for(auto it=p.second.rbegin();it!=p.second.rend();++it)if(seen.insert(it->id).second&&songs.size()<5000)songs.push_back(*it);
                            lyra_library_view::sort(songs,librarySortMode_);loadTrackCovers(env,songs);std::lock_guard lock(mu_);results_=std::move(songs);activePlaylist_=job.query;libraryMode_=2;page_=0;selected_=-1;break;
                        }
                        if(job.query=="Offline"){
                            auto songs=offlineTracks(profileMusicDir());
                            lyra_library_view::sort(songs,librarySortMode_);loadTrackCovers(env,songs);
                            std::lock_guard lock(mu_);results_=std::move(songs);
                            activePlaylist_="Offline";libraryMode_=2;page_=0;selected_=-1;
                            break;
                        }
                        auto it=localPlaylists_.find(job.query);
                        if(it==localPlaylists_.end())break;
                        auto songs=it->second;lyra_library_view::sort(songs,librarySortMode_);loadTrackCovers(env,songs);
                        {std::lock_guard lock(mu_);results_=std::move(songs);activePlaylist_=job.query;
                            libraryMode_=2;page_=0;selected_=-1;}
                        break;
                    }
                    case Action::PlaylistAdd:{
                        std::string name;Track track;
                        {std::lock_guard lock(mu_);name=activePlaylist_;
                            auto it=std::find_if(searchCache_.begin(),searchCache_.end(),
                                [&](const Track& song){return song.id==job.query;});
                            if(it!=searchCache_.end())track=*it;
                        }
                        auto it=localPlaylists_.find(name);
                        if(it==localPlaylists_.end()||track.id.empty()||catalogEntity(track.id)){
                            update("Choose a playlist","Library","Create or open a playlist, then tap P+");break;
                        }
                        auto& songs=it->second;
                        if(std::any_of(songs.begin(),songs.end(),[&](const Track& song){return song.id==track.id;})){
                            update("Already in playlist",name,track.title);break;
                        }
                        if(songs.size()>=5000){update("Playlist full",name,"Maximum 5000 songs");break;}
                        track.addedAt=libraryAddedNow();songs.push_back(track);
                        const bool hadRecent=localPlaylists_.contains("Recently Added");
                        const bool updateRecent=name!="Recently Added"&&(hadRecent||localPlaylists_.size()<500);
                        std::vector<Track> previousRecent;
                        if(updateRecent){
                            auto& recent=localPlaylists_["Recently Added"];previousRecent=recent;
                            std::erase_if(recent,[&](const Track& t){return t.id==track.id;});
                            recent.insert(recent.begin(),track);if(recent.size()>5000)recent.resize(5000);
                        }
                        if(!saveLocalPlaylists()){
                            songs.pop_back();
                            if(updateRecent){if(hadRecent)localPlaylists_["Recently Added"]=std::move(previousRecent);else localPlaylists_.erase("Recently Added");}
                            update("Playlist save failed",name,"Check free storage");break;
                        }
                        update("Added to playlist",name,track.title);break;
                    }
                    case Action::PlaylistRemove:{
                        std::string name;
                        {std::lock_guard lock(mu_);name=activePlaylist_;}
                        auto it=localPlaylists_.find(name);
                        if(it==localPlaylists_.end())break;
                        auto before=it->second;
                        std::erase_if(it->second,[&](const Track& song){return song.id==job.query;});
                        if(!saveLocalPlaylists()){
                            it->second=std::move(before);
                            update("Remove failed",name,"Check free storage");break;
                        }
                        {std::lock_guard lock(mu_);results_=it->second;lyra_library_view::sort(results_,librarySortMode_);
                            page_=std::min(page_,std::max(0,int(results_.size())-1));selected_=-1;}
                        break;
                    }
                    case Action::PlaylistPlay:{
                        std::vector<Track> songs;
                        {std::lock_guard lock(mu_);if(libraryMode_!=2||activePlaylist_.empty())break;songs=results_;}
                        auto selected=std::find_if(songs.begin(),songs.end(),[&](const Track& t){return t.id==job.query;});
                        if(selected==songs.end())break;
                        const int index=int(selected-songs.begin());
                        {std::lock_guard lock(mu_);results_=std::move(songs);selected_=index;
                            standaloneQueueSelection_=false;standalonePlaylistQueue_=true;
                            playlistOrder_=results_;shuffle_=false;
                            queueTracks_.clear();
                            const int n=static_cast<int>(results_.size());
                            for(int i=0;i<n;++i)
                                queueTracks_.push_back(results_[static_cast<size_t>((selected_+i)%n)]);
                        }
                        playSelected();break;
                    }
                    case Action::QueueAdd:{
                        std::lock_guard lock(mu_);
                        auto it=std::find_if(searchCache_.begin(),searchCache_.end(),
                            [&](const Track& item){return item.id==job.query;});
                        if(it!=searchCache_.end()&&!catalogEntity(it->id)&&queueTracks_.size()<5000&&
                           std::none_of(queueTracks_.begin(),queueTracks_.end(),
                           [&](const Track& item){return item.id==job.query;}))
                            queueTracks_.push_back(*it);
                        break;
                    }
                    case Action::QueueRemove:{
                        std::lock_guard lock(mu_);
                        if(queueTracks_.size()>1){std::erase_if(playlistOrder_,[&](const Track& t){return t.id==job.query&&t.id!=queueTracks_.front().id;});
                            queueTracks_.erase(std::remove_if(queueTracks_.begin()+1,queueTracks_.end(),[&](const Track& item){return item.id==job.query;}),queueTracks_.end());
                            if(standalonePlaylistQueue_){results_=queueTracks_;playlistOrder_=queueTracks_;selected_=0;}
                        }
                        break;
                    }
                    case Action::QueueEdit:{
                        auto split=job.query.find('\n');if(split==std::string::npos)break;auto op=job.query.substr(0,split),id=job.query.substr(split+1);
                        if(op=="save"){
                            if(id.empty()||id.size()>96||libraryReadOnly(id)||id=="Offline"||localPlaylists_.contains(id)||localPlaylists_.size()>=500)break;
                            {std::lock_guard lock(mu_);if(queueTracks_.empty())break;localPlaylists_[id]=queueTracks_;lyra_library_view::stamp(localPlaylists_[id],{},libraryAddedNow());}
                            if(!saveLocalPlaylists())localPlaylists_.erase(id);else{std::lock_guard lock(mu_);playlistNames_.push_back(id);info_="Queue saved as "+id;}break;
                        }
                        if(op=="removeMulti"){
                            std::set<std::string> ids;std::istringstream in(id);std::string line;
                            while(std::getline(in,line))if(!line.empty())ids.insert(line);
                            std::lock_guard lock(mu_);if(queueTracks_.empty())break;
                            auto& q=queueTracks_;
                            std::erase_if(playlistOrder_,[&](const Track& t){
                                return ids.contains(t.id)&&t.id!=q.front().id;});
                            q.erase(std::remove_if(q.begin()+1,q.end(),
                                [&](const Track& t){return ids.contains(t.id);}),q.end());
                            standalonePlaylistQueue_=true;standaloneQueueSelection_=false;
                            shuffle_=false;results_=q;playlistOrder_=q;selected_=0;
                            info_="Queue updated";break;
                        }
                        auto target=findManagedTrack(id);
                        std::lock_guard lock(mu_);if(queueTracks_.empty())break;
                        auto& q=queueTracks_;
                        if(op=="clear")q.resize(1);
                        else{
                            std::string before; if(op=="move"){auto n=id.find('\n');if(n==std::string::npos)break;before=id.substr(n+1);id.resize(n);}
                            auto it=std::find_if(q.begin()+1,q.end(),[&](const Track& t){return t.id==id;});
                            if(id==q.front().id)break;
                            if(op=="next"){if(it!=q.end()){auto t=*it;q.erase(it);q.insert(q.begin()+1,t);}else if(!target.id.empty()&&q.size()<5000)q.insert(q.begin()+1,target);else break;}
                            else if(it!=q.end()){
                                auto pos=std::distance(q.begin(),it);
                                if(op=="up"&&pos>1)std::iter_swap(it,it-1);
                                else if(op=="down"&&it+1!=q.end())std::iter_swap(it,it+1);
                                else if(op=="top"&&pos>1){auto t=*it;q.erase(it);q.insert(q.begin()+1,t);}
                                else if(op=="bottom"&&it+1!=q.end()){auto t=*it;q.erase(it);q.push_back(t);}
                                else if(op=="move"&&before!=id&&before!=q.front().id){
                                    auto dest=std::find_if(q.begin()+1,q.end(),[&](const Track& t){return t.id==before;});if(dest==q.end())break;auto moving=*it;q.erase(it);dest=std::find_if(q.begin()+1,q.end(),[&](const Track& t){return t.id==before;});q.insert(dest,moving);
                                }else break;
                            }else break;
                        }
                        standalonePlaylistQueue_=true;standaloneQueueSelection_=false;shuffle_=false;results_=q;playlistOrder_=q;selected_=0;info_="Queue updated";break;
                    }
                    case Action::QueuePlay:{
                        bool found=false;
                        {std::lock_guard lock(mu_);
                         auto it=std::find_if(queueTracks_.begin(),queueTracks_.end(),
                            [&](const Track& item){return item.id==job.query;});
                         if(it!=queueTracks_.end()){
                             Track next=*it;
                             queueTracks_.erase(queueTracks_.begin(),it);
                             results_.push_back(next);selected_=static_cast<int>(results_.size())-1;
                             standaloneQueueSelection_=true;standalonePlaylistQueue_=false;
                             page_=std::max(0,selected_-2);found=true;
                         }}
                        if(found){auto target=findManagedTrack(job.query);if(!target.id.empty())playSelected(target);}
                        break;
                    }
#endif
                    case Action::Pair: break; // obsolete legacy action
#if !defined(LEVI_STANDALONE)
                    case Action::PlaylistList:case Action::PlaylistOpen:
                    case Action::PlaylistPlay:case Action::PlaylistCreate:case Action::PlaylistRename:
                    case Action::PlaylistDelete:case Action::PlaylistAdd:
                    case Action::PlaylistRemove:
#endif
                    case Action::QueueRefresh:
#if !defined(LEVI_STANDALONE)
                    case Action::QueuePlay:case Action::QueueRemove:case Action::QueueAdd:case Action::QueueEdit:case Action::BatchManage:case Action::DownloadControl:case Action::SleepTimer:case Action::Backup:case Action::Profile:case Action::Library:
#endif
                        break;
                }
            }
            bool playing=player.isPlaying(env);
            int pos=player.position(env),dur=player.duration(env);
            {   // Sleep timer fade-out. Beta10: timed sleep fades over the
                // final 30s ending at the deadline; end-of-track/playlist
                // fades over the final ~8s of the last track. Smootherstep
                // into the Beta7 equal-power curve = zero slope at both
                // ends; volume only sent when the integer value changes.
                static thread_local int sleepFadeVolume=75,sleepFadeSent=-1;
                const int64_t deadline=sleepDeadlineMs_.load();
                int64_t sleepFadeStart=sleepFadeStartMs_.load();
                auto smoother=[](float t){t=std::clamp(t,0.f,1.f);
                    return t*t*t*(t*(t*6.f-15.f)+10.f);};
                auto applyFade=[&](float t){
                    {std::lock_guard lock(mu_);if(volume_!=sleepFadeVolume)sleepFadeVolume=volume_;}
                    const int v=int(std::lround(sleepFadeVolume*
                        lyra_newenv::equalPowerOut(smoother(t))));
                    if(v!=sleepFadeSent){sleepFadeSent=v;player.setVolume(env,v);}};
                if(deadline>0){
                    const int64_t now=lm_world3d::nowMs();
                    sleepRemainingSec_=int(std::max<int64_t>(0,(deadline-now+999)/1000));
                    const int64_t fadeStart=deadline-30000;
                    if(now>=fadeStart&&!sleepFadeStart){sleepFadeStart=fadeStart;sleepFadeStartMs_=fadeStart;sleepFadeSent=-1;{std::lock_guard lock(mu_);sleepFadeVolume=volume_;}}
                    if(sleepFadeStart){
                        applyFade(float(now-sleepFadeStart)/30000.f);
                        if(now>=deadline){
                            if(player.isPlaying(env))player.toggle(env);
                            int restore;{std::lock_guard lock(mu_);restore=volume_;playing_=false;info_="Sleep timer: playback stopped";}
                            player.setVolume(env,restore);sleepFadeSent=-1;
                            sleepDeadlineMs_=0;sleepRemainingSec_=-1;sleepFadeStartMs_=0;playing=false;
                        }
                    }
                }else if((sleepEndOfTrack_.load()||
                          (sleepEndOfPlaylist_.load()&&sleepTracksLeft_.load()<=1))&&
                         playing&&dur>0&&dur-pos>0&&dur-pos<=8000){
                    if(!sleepFadeStart){sleepFadeStart=lm_world3d::nowMs();sleepFadeStartMs_=sleepFadeStart;sleepFadeSent=-1;{std::lock_guard lock(mu_);sleepFadeVolume=volume_;}}
                    applyFade(1.f-float(dur-pos)/8000.f);
                }else if(sleepFadeStart){ // cancelled mid-fade: restore volume
                    int restore;{std::lock_guard lock(mu_);restore=volume_;}
                    player.setVolume(env,restore);sleepFadeStartMs_=0;sleepFadeSent=-1;
                }
            }
            if(player.embedded()&&pendingTrack.id.empty()&&playing&&dur>0){
                std::string next;Track nextTrack;bool repeatOne=false;{std::lock_guard lock(mu_);repeatOne=repeatMode_==2;if(queueTracks_.size()>1){nextTrack=queueTracks_[1];next=nextTrack.id;}}
                if(!repeatOne&&dur-pos<=90000&&dur-pos>10000)prefetchNextLyrics(nextTrack,"",true); // Beta7: 60s->90s
                if(!repeatOne&&next.size()==11&&next!=prefetchedTrack&&
                   lyra_stream::shouldPrefetch(dur-pos,dur,engineProfile_.load(),
                       crossfade_.load(),crossfadeSeconds_.load(),smartPrefetch_.load())){
                    prefetchedTrack=next;player.prefetch(next);}
                if(crossfade_&&!sleepEndOfTrack_.load()&&!(sleepEndOfPlaylist_.load()&&sleepTracksLeft_.load()<=1)&&!autoNextQueued&&!repeatOne&&next.size()==11&&dur-pos<=crossfadeSeconds_*1000&&dur-pos>0){autoNextQueued=true;addJob(Action::Next,"auto-fade");}
            }
            if(playing&&dur>0){lastGoodPosition=pos;lastGoodDuration=dur;}
            if(player.embedded()&&pendingTrack.id.empty()&&player.failed()){
                player.release(env);playing=false;pos=lastGoodPosition;dur=lastGoodDuration;standaloneSource_=0;
                if(!playingTrack.id.empty()&&dur>0){
                    saveRecovery(pos,dur);
                    if(enabled_&&lastInWorld&&
                       lyra_stream::canRetry(reconnectAttempts,
                           !cachedAudioPath(profileMusicDir(),playingTrack).empty())){
                        {std::lock_guard lock(mu_);standaloneQueueSelection_=true;}
                        reconnectId=playingTrack.id;
                        scheduleRetry(playingTrack,std::max(1,pos),reconnectAttempts,
                            !cachedAudioPath(profileMusicDir(),playingTrack).empty());
                        ++reconnectAttempts;
                    }else {recoveryChecked=true;loadRecovery();
                        setStreamDiag("failed","Playback interrupted - press Play to resume");
                        update(playingTrack.title,playingTrack.artist,"Playback interrupted - press Play to resume");}
                }
            }
            if(player.embedded()){player.effects(desiredEnvironment,normalization_,spectrumNeeded());
                // Beta14: cache the bands CSV string; player.tuning() is
                // still called every iteration so its own dedupe (and
                // re-send after release/reset) semantics are unchanged.
                static thread_local std::array<int,10> lastTuningBands{};
                static thread_local std::string lastBandsCsv;
                std::array<int,10> bandsNow{};for(int i=0;i<10;++i)bandsNow[size_t(i)]=eqBands_[size_t(i)].load();
                if(bandsNow!=lastTuningBands||lastBandsCsv.empty()){
                    lastTuningBands=bandsNow;lastBandsCsv=bandsCsv();}
                player.tuning(streamQualityOverride_>=0?streamQualityOverride_.load():audioQuality_.load(),lastBandsCsv);}
            if(recoveryPending){pos=saved.position;dur=saved.duration;}
            const auto recoveryNow=std::chrono::steady_clock::now();
            {bool count=playing&&!recoveryPending&&pendingTrack.id.empty();
                // Beta15: credit tolerates worker stalls (blocking
                // embedded calls). The old 1s cap dropped listening
                // time on every long tick, which could pin the weekly
                // recap at 0 min despite recorded plays.
                const auto credit=lyra_stream::listeningCreditMs(
                    std::chrono::duration_cast<std::chrono::milliseconds>(
                        recoveryNow-listeningTick).count(),countedPlaying,count);
                if(credit>0){listeningDays_[dayNow()]+=credit;listeningTotal_+=credit;}
                if(recoveryNow-listeningFlush>=std::chrono::seconds(15)||(countedPlaying&&!count)){
                    listeningFlush=recoveryNow;reportListening(true);
                    refreshProfileStats();refreshContextJson();}
                countedPlaying=count;listeningTick=recoveryNow;}

            if(!recoveryPending&&pendingTrack.id.empty()&&dur>0&&(recoveryNow-lastRecoverySave>std::chrono::seconds(5)||playing!=standaloneWasPlaying)){
                lastRecoverySave=recoveryNow;saveRecovery(pos,dur);
            }
#if defined(LEVI_STANDALONE)
            if(!recoveryPending&&pendingTrack.id.empty()&&!playing&&!autoNextQueued&&dur>0&&(player.embedded()?player.ended():(standaloneWasPlaying&&pos>=dur-1500))){
                bool hasNext,repeatOne;
                {std::lock_guard lock(mu_);
                    hasNext=standalonePlaylistQueue_||queueTracks_.size()>1;
                    repeatOne=repeatMode_==2;}
                if(sleepEndOfTrack_.load()||(sleepEndOfPlaylist_.load()&&sleepTracksLeft_.load()<=1)){
                    const bool playlistEnd=!sleepEndOfTrack_.load();
                    sleepEndOfTrack_=false;sleepEndOfPlaylist_=false;sleepTracksLeft_=-1;
                    sleepFadeStartMs_=0;{int restore;{std::lock_guard lock(mu_);restore=volume_;}player.setVolume(env,restore);}
                    {std::lock_guard lock(mu_);playing_=false;
                     info_=playlistEnd?"Sleep timer: stopped at end of playlist":"Sleep timer: stopped at end of track";}}
                else if(repeatOne&&!playingTrack.id.empty()){lyra_camera::expectTrackChange();playSelected(playingTrack);}
                else if(hasNext){lyra_camera::expectTrackChange();autoNextQueued=true;addJob(Action::Next);}
            }
            standaloneWasPlaying=playing;
#endif
            {
                std::lock_guard lock(mu_);
                playing_=pendingTrack.id.empty()&&playing;elapsed_=pendingTrack.id.empty()?pos:0;
                playerPositionStamp_=std::chrono::steady_clock::now();
                if(dur>0&&pendingTrack.id.empty())total_=dur;
                if(playing&&pendingTrack.id.empty()&&!lyrics_.empty()){
                    const auto next=std::upper_bound(lyrics_.begin(),lyrics_.end(),pos,[](int time,const Lyric& line){return time<line.ms;});
                    const std::string current=next==lyrics_.begin()?std::string{}:(next-1)->line;
                    if(lyric_!=current){lyric_=current;lyricChanged_=std::chrono::steady_clock::now();}
                }
            }
            } // Native Standalone or legacy Audius mode.
        }
        if(!useBridge_){reportListening(true);if(!recoveryPending)saveRecovery(player.position(env),player.duration(env));}
        player.release(env);embedded.reset();
    }
};
} // namespace
PL_REGISTER_MOD(LeviMusic, LeviMusic::instance())


