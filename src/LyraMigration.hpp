#pragma once
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>
namespace lyra_migration {
inline bool supportedId(std::string_view id) {
    auto safe=[](unsigned char c){
        return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-';
    };
    if(id.size()==11)return std::all_of(id.begin(),id.end(),safe);
    // Backup restore also carries offline/local/spotify playlist entries.
    for(std::string_view prefix:{"offline:","local_","spotify:"}){
        if(id.starts_with(prefix)){
            std::string_view rest=id.substr(prefix.size());
            return !rest.empty()&&id.size()<=80&&rest.find("..")==std::string_view::npos&&
                std::all_of(rest.begin(),rest.end(),[&](unsigned char c){return safe(c)||c=='.'||c==':';});
        }
    }
    return false;
}
inline bool validText(const std::string& value,size_t max) {
    return value.size()<=max && value.find_first_of("\r\n\0",0,3)==std::string::npos;
}
template<class T> bool merge(std::map<std::string,std::vector<T>>& library,const std::string& name,
                             const std::vector<T>& tracks,size_t& added) {
    if(name.empty()||!validText(name,120)||(!library.contains(name)&&library.size()>=500))return false;
    auto found=library.find(name);
    std::vector<T> result=found==library.end()?std::vector<T>{}:found->second;
    std::set<std::string> ids;
    for(const auto& t:result)ids.insert(t.id);
    size_t count=0;
    for(const auto& t:tracks){
        if(!supportedId(t.id)||t.title.empty()||!validText(t.title,400)||!validText(t.artist,350)||!validText(t.art,1000))return false;
        if(ids.insert(t.id).second){if(result.size()>=5000)return false;result.push_back(t);++count;}
    }
    library[name]=std::move(result);added+=count;
    return true;
}
}
