#pragma once
#include <array>
#include <charconv>
#include <string_view>
namespace lyra_glass {
struct Option {const char* key; int low,high,initial;};
// Persisted separately from global presets. No Classic UI or world renderer state.
inline constexpr std::array<Option,11> options{{
 {"modernStyle",0,2,0},{"modernBackgroundTransparency",0,100,100},{"modernOpacity",45,100,78},{"modernBlur",0,100,50},
 {"modernEdge",0,100,45},{"modernRefraction",0,100,55},{"modernTint",0,3,0},
 {"modernMotion",0,3,0},{"modernAdaptive",0,1,1},{"modernInteraction",0,1,1},{"modernCoverGlow",0,50,35}
}};
inline const Option* find(std::string_view key){for(const auto& o:options)if(key==o.key)return &o;return nullptr;}
inline int parse(const Option& o,std::string_view v,int fallback){
 if(v.empty())return fallback;
 int n=0;const auto result=std::from_chars(v.data(),v.data()+v.size(),n);
 return result.ec==std::errc{}&&result.ptr==v.data()+v.size()&&n>=o.low&&n<=o.high?n:fallback;
}
}
