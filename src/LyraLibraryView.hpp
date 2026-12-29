#pragma once
#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <sstream>
#include <vector>
#include <set>
#include <utility>
namespace lyra_library_view {
inline std::string key(std::string s){
    for(char& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    return s;
}
template<class Track> void sort(std::vector<Track>& tracks,int mode){
    if(mode==3){
        std::stable_sort(tracks.begin(),tracks.end(),[](const Track& a,const Track& b){return a.addedAt>b.addedAt;});return;
    }
    if(mode!=1&&mode!=2)return;
    struct Keyed{std::string first,second;Track track;};
    std::vector<Keyed> items;items.reserve(tracks.size());
    for(auto& t:tracks)items.push_back({key(mode==1?t.title:t.artist),key(mode==1?t.artist:t.title),std::move(t)});
    std::stable_sort(items.begin(),items.end(),[](const Keyed& a,const Keyed& b){return a.first<b.first||(a.first==b.first&&a.second<b.second);});
    tracks.clear();for(auto& item:items)tracks.push_back(std::move(item.track));
}
// Preserve the timestamp on refresh, including unknown legacy dates.
template<class Track> void stamp(std::vector<Track>& tracks,const std::vector<Track>& old,int64_t now){
    std::map<std::string,int64_t> prior;
    for(const auto& t:old)prior.try_emplace(t.id,t.addedAt);
    for(auto& t:tracks){auto it=prior.find(t.id);t.addedAt=it==prior.end()?now:it->second;}
}
inline std::vector<std::string> tokens(std::string_view query){
    std::istringstream input{key(std::string(query.substr(0,512)))};
    std::vector<std::string> out;out.reserve(32);std::string term;
    while(input>>term){if(out.size()>=32)return {};out.push_back(std::move(term));}
    return out;
}
template<class Track> void collect(const std::vector<Track>& source,std::string_view collection,const std::vector<std::string>& terms,std::set<std::string>& seen,std::vector<Track>& out,size_t limit=5000){
    if(terms.empty()||out.size()>=limit)return;
    out.reserve(std::min(limit, out.size()+source.size()));
    const auto name=key(std::string(collection));
    for(const auto& t:source){
        if(out.size()>=limit)break;
        if(t.id.empty()||seen.contains(t.id))continue;
        const auto hay=key(t.title+" "+t.artist)+" "+name;
        if(std::all_of(terms.begin(),terms.end(),[&](const auto& term){return hay.find(term)!=std::string::npos;})){
            seen.insert(t.id);out.push_back(t);
        }
    }
}
}
