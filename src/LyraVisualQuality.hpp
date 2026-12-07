#pragma once
#include <array>
#include <map>
#include <string>
#include <string_view>
namespace lyra_quality {
using Settings=std::map<std::string,std::string>;
inline constexpr std::array<const char*,3> keys{"uiQualityMode","lyricQualityProfile","lyricFxQuality"};
inline constexpr std::array<int,3> limits{3,4,3};
using Values=std::array<int,3>;
inline constexpr Values defaults{0,0,1};
inline int digit(std::string_view v,int max,int fallback){return v.size()==1&&v[0]>='0'&&v[0]<='0'+max?v[0]-'0':fallback;}
inline int get(const Settings& s,const char* k,int max,int fallback){auto i=s.find(k);return i==s.end()?fallback:digit(i->second,max,fallback);}
inline Values read(const Settings& s){Values v{};for(size_t i=0;i<v.size();++i)v[i]=get(s,keys[i],limits[i],defaults[i]);return v;}
inline void write(Settings& s,const Values& v){for(size_t i=0;i<v.size();++i)s[keys[i]]=std::to_string(v[i]);}
inline Values preset(int q){return q==0?Values{3,1,0}:q==1?Values{2,2,1}:q==4?Values{1,4,3}:Values{1,3,2};}
inline std::string encode(const Values& v){std::string s;for(int x:v)s+=char('0'+x);return s;}
inline Values custom(const Settings& s,const Values& fallback){auto i=s.find("visualCustom");if(i==s.end()||i->second.size()!=3)return fallback;Values v{};for(size_t n=0;n<v.size();++n){v[n]=digit(std::string_view(i->second).substr(n,1),limits[n],-1);if(v[n]<0)return fallback;}return v;}
inline int mode(const Settings& s){return get(s,"globalVisualQuality",4,3);}
inline int index(std::string_view k){for(size_t n=0;n<keys.size();++n)if(k==keys[n])return int(n);return -1;}
inline void initialize(Settings& s,bool fresh,int recommended){auto v=read(s);auto saved=custom(s,v);int q=fresh?(recommended<0?0:recommended>2?2:recommended):mode(s);s["visualCustom"]=encode(saved);s["globalVisualQuality"]=std::to_string(q);write(s,q==3?saved:preset(q));}
inline bool select(Settings& s,int q){if(q<0||q>4)return false;auto v=read(s);if(mode(s)==3)s["visualCustom"]=encode(v);auto saved=custom(s,v);s["visualCustom"]=encode(saved);s["globalVisualQuality"]=std::to_string(q);write(s,q==3?saved:preset(q));return true;}
inline bool edit(Settings& s,int i,int value){if(i<0||i>=int(keys.size())||value<0||value>limits[size_t(i)])return false;auto v=read(s);v[size_t(i)]=value;s["globalVisualQuality"]="3";s["visualCustom"]=encode(v);write(s,v);return true;}
}
