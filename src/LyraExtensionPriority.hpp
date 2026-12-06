#pragma once
#include <algorithm>
#include <string>
#include <set>
#include <vector>
namespace lyra_extensions {
inline constexpr int slots=6,activeLimit=3;
struct Source{int slot;int priority;bool enabled;bool audio;std::string url;};
inline std::vector<Source> ordered(std::vector<Source> sources,bool audioOnly){
    std::stable_sort(sources.begin(),sources.end(),[](const Source& a,const Source& b){return a.priority<b.priority||(a.priority==b.priority&&a.slot<b.slot);});
    std::vector<Source> result;std::set<std::string> seen;int active=0;
    for(const auto& source:sources){
        if(!source.enabled||source.url.empty()||!seen.insert(source.url).second)continue;
        if(active++>=activeLimit)break;
        if(!audioOnly||source.audio)result.push_back(source);
    }
    return result;
}
}
