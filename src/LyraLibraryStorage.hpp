#pragma once
#include <istream>
#include <ostream>
#include <iomanip>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>
#include <utility>

namespace lm_library {
struct CollectionMeta {std::string source,title,artist,art;};
inline bool sourceValid(std::string_view s){
    return s.size()<=1100&&(s.starts_with("@browse:MPRE")||s.starts_with("@browse:VL"));
}
inline bool validMeta(const CollectionMeta& m){
    return (m.source.empty()||sourceValid(m.source))&&m.title.size()<=400&&m.artist.size()<=350&&m.art.size()<=1000;
}
template<class Track> bool validTrack(const Track& t){
    return !t.id.empty()&&t.id.size()<=350&&t.title.size()<=400&&t.artist.size()<=350&&t.art.size()<=1000;
}
template<class Track>
bool read(std::istream& file,std::map<std::string,std::vector<Track>>& destination,std::map<std::string,CollectionMeta>& destinationMeta){
    std::string header;size_t count=0;
    if(!(file>>header>>count)||(header!="LMPL1"&&header!="LMPL2")||count>500)return false;
    std::map<std::string,std::vector<Track>> loaded;
    std::map<std::string,CollectionMeta> metadata;
    std::set<std::string> identities;
    for(size_t i=0;i<count;++i){
        std::string name;size_t size=0;
        if(!(file>>std::quoted(name)>>size)||name.empty()||name.size()>120||size>5000||loaded.contains(name))return false;
        if(header=="LMPL2"){
            CollectionMeta m;
            if(!(file>>std::quoted(m.source)>>std::quoted(m.title)>>std::quoted(m.artist)>>std::quoted(m.art))||!validMeta(m))return false;
            if(!m.source.empty()){
                if(!identities.insert(m.source).second)return false;
                metadata.emplace(name,std::move(m));
            }
        }
        auto& songs=loaded[name];songs.reserve(size);
        for(size_t j=0;j<size;++j){
            Track t;
            if(!(file>>std::quoted(t.id)>>std::quoted(t.title)>>std::quoted(t.artist)>>std::quoted(t.art))||!validTrack(t))return false;
            songs.push_back(std::move(t));
        }
    }
    file>>std::ws;
    if(!file.eof()||file.bad())return false;
    destination=std::move(loaded);destinationMeta=std::move(metadata);return true;
}
template<class Track>
bool write(std::ostream& file,const std::map<std::string,std::vector<Track>>& collections,const std::map<std::string,CollectionMeta>& metadata){
    if(collections.size()>500)return false;
    std::set<std::string> identities;
    for(const auto& [name,m]:metadata){
        if(!collections.contains(name)||!sourceValid(m.source)||!validMeta(m)||!identities.insert(m.source).second)return false;
    }
    file<<"LMPL2 "<<collections.size()<<'\n';
    for(const auto& [name,songs]:collections){
        if(name.empty()||name.size()>120||songs.size()>5000)return false;
        file<<std::quoted(name)<<' '<<songs.size()<<'\n';
        const auto it=metadata.find(name);const CollectionMeta empty{};
        const auto& m=it==metadata.end()?empty:it->second;
        file<<std::quoted(m.source)<<' '<<std::quoted(m.title)<<' '<<std::quoted(m.artist)<<' '<<std::quoted(m.art)<<'\n';
        for(const auto& t:songs){
            if(!validTrack(t))return false;
            file<<std::quoted(t.id)<<' '<<std::quoted(t.title)<<' '<<std::quoted(t.artist)<<' '<<std::quoted(t.art)<<'\n';
        }
    }
    return bool(file);
}
}
