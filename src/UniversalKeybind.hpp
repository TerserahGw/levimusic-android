#pragma once
#include <array>
#include <string>
#include <string_view>
#include <map>
#include <charconv>
namespace lyra_keys {
struct Action { const char* key; const char* label; int initial; const char* group; };
inline constexpr std::array<Action,48> actions{{
 {"keyOpen","Open / Close Aurelis Lyra",43,"Interface"},
 {"keySearch","Open Search",49,"Interface"},
 {"keyNext","Next Track",40,"Music"},
 {"keyPrevious","Previous Track",38,"Music"},
 {"keyPlay","Play / Pause",39,"Music"},
 {"keyStop","Stop Playback",0,"Music"},
 {"keyRepeat","Toggle Repeat",0,"Music"},
 {"keyShuffle","Toggle Shuffle",0,"Music"},
 {"keyVolumeUp","Volume Up",0,"Music"},
 {"keyVolumeDown","Volume Down",0,"Music"},
 {"keyLyrics","Toggle Lyrics",0,"Lyrics"},
 {"keyHud","Toggle HUD",36,"Interface"},
 {"keyMute","Toggle Mute",0,"Music"},
 {"keySeekForward","Seek Forward",0,"Music"},
 {"keySeekBackward","Seek Backward",0,"Music"},
 {"keySettings","Open Settings",0,"Interface"},
 {"keyQueue","Open Queue",0,"Interface"},
 {"keyLibrary","Open Library",0,"Interface"},
 {"keyHudStyle","Cycle HUD Style",0,"Interface"},
 {"keyClose","Close Player",0,"Interface"},
 {"keyWorldLyrics","Toggle 3D Lyrics",0,"Lyrics"},
 {"keyHudLyrics","Toggle HUD Lyrics",0,"Lyrics"},
 {"keyRomanize","Toggle Romanization",0,"Lyrics"},
 {"keyLyricGlow","Toggle Lyric Glow",0,"Lyrics"},
 {"keyLyricKaraoke","Toggle Word Karaoke",0,"Lyrics"},
 {"keyLyricTrail","Toggle Lyric Trails",0,"Lyrics"},
 {"keyLyricAnimation","Cycle Lyric Animation",0,"Lyrics"},
 {"keyEnvironment","Toggle Environment",0,"Environment"},
 {"keyGround","Toggle Ground Visualizer",0,"Environment"},
 {"keyHologram","Toggle Hologram",0,"Environment"},
 {"keyAurora","Toggle Aurora",0,"Environment"},
 {"keyNebula","Toggle Nebula",0,"Environment"},
 {"keyMeteor","Toggle Meteor",0,"Environment"},
 {"keyHalo","Toggle Astral Halo",0,"Environment"},
 {"keyStream","Toggle Celestial Stream",0,"Environment"},
 {"keySpirit","Toggle Spirit Lights",0,"Environment"},
 {"keyResonance","Toggle Resonance",0,"Environment"},
 {"keyCine","Toggle Cinematic Camera",0,"Camera"},
 {"keyCineManual","Toggle Manual Cinematic",0,"Camera"},
 {"keyCineBars","Toggle Letterbox",0,"Camera"},
 {"keyCineLyrics","Toggle Cinematic Lyrics",0,"Camera"},
 {"keyCineRoll","Toggle Camera Roll",0,"Camera"},
 {"keyCineBeat","Toggle Beat Camera",0,"Camera"},
 {"keyCineTransition","Toggle Track Transition",0,"Camera"},
 {"keyImmersive","Toggle Immersive Sound",0,"Audio"},
 {"keyCrossfade","Toggle Crossfade",0,"Audio"},
 {"keyNormalization","Toggle Loudness Normalization",0,"Audio"},
 {"keyEqualizer","Cycle Equalizer Preset",0,"Audio"},
}};
using Bindings=std::array<int,actions.size()>;
inline constexpr Bindings defaults(){Bindings b{};for(size_t i=0;i<b.size();++i)b[i]=actions[i].initial;return b;}
inline constexpr std::array<int,12> legacy{{139,136,140,138,137,141,135,134,133,132,131,142}};
inline int index(std::string_view k){for(size_t i=0;i<actions.size();++i)if(k==actions[i].key)return int(i);return -1;}
inline bool valid(int v){return v==0||(v>0&&v<8192&&(v&1023)>0);}
inline int parse(std::string_view s){int n=-1;auto r=std::from_chars(s.data(),s.data()+s.size(),n);return r.ec==std::errc{}&&r.ptr==s.data()+s.size()&&valid(n)?n:-1;}
inline int conflict(const Bindings& b,int target,int code){if(!code)return -1;for(size_t i=0;i<b.size();++i)if(int(i)!=target&&b[i]==code)return int(i);return -1;}
inline void migrate(std::map<std::string,std::string>& saved){
 if(saved.contains("keybindSchema2"))return;
 // Keep existing custom values; legacy built-in values cannot be distinguished from deliberate identical bindings.
 Bindings b=defaults();std::array<bool,actions.size()> custom{};
 for(size_t i=0;i<b.size();++i){auto it=saved.find(actions[i].key);if(it==saved.end())continue;const int v=parse(it->second);if(v>=0&&(i>=legacy.size()||v!=legacy[i])){b[i]=v;custom[i]=true;}}
 for(size_t i=0;i<b.size();++i)if(!custom[i]&&b[i])for(size_t j=0;j<b.size();++j)if(custom[j]&&b[i]==b[j]){b[i]=0;break;}
 for(size_t i=0;i<b.size();++i){saved[actions[i].key]=std::to_string(b[i]);}
 saved["keybindSchema2"]="1";
}
inline int modifier(int k){return k==113||k==114?1024:k==57||k==58?2048:k==59||k==60?4096:0;}
}
