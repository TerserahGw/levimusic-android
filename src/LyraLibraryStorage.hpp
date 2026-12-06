#pragma once
#include <istream>
#include <cstdint>
#include <charconv>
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
// Bound memory while parsing, not after an arbitrarily long quoted value has been allocated.
inline bool readField(std::istream& file,std::string& value,size_t max){
    value.clear();file>>std::ws;
    if(file.peek()!='"'){
        while(file.good()){
            int c=file.peek();
            if(c==std::char_traits<char>::eof()||c==' '||c=='\t'||c=='\r'||c=='\n'||c=='\v'||c=='\f')break;
            if(value.size()>=max)return false;
            value.push_back(static_cast<char>(file.get()));
        }
        return !value.empty();
    }
    file.get();
    char c;
    while(file.get(c)){
        if(c=='"')return true;
        if(c=='\\'&&!file.get(c))return false;
        if(value.size()>=max)return false;
        value.push_back(c);
    }
    return false;
}
inline constexpr size_t maxTotalTracks=100000;
inline constexpr int64_t maxAddedAt=253402300799999LL;
inline bool readAddedAt(std::istream& file,int64_t& value){
    std::string token;
    if(!readField(file,token,15))return false;
    auto result=std::from_chars(token.data(),token.data()+token.size(),value);
    return result.ec==std::errc{}&&result.ptr==token.data()+token.size()&&value>=0&&value<=maxAddedAt;
}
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
    if(!readField(file,header,5)||!(file>>count)||(header!="LMPL1"&&header!="LMPL2"&&header!="LMPL3")||count>500)return false;
    std::map<std::string,std::vector<Track>> loaded;
    std::map<std::string,CollectionMeta> metadata;
    std::set<std::string> identities;
    size_t totalTracks=0;
    for(size_t i=0;i<count;++i){
        std::string name;size_t size=0;
        if(!readField(file,name,120)||!(file>>size)||name.empty()||size>5000||size>maxTotalTracks-totalTracks||loaded.contains(name))return false;
        totalTracks+=size;
        if(header!="LMPL1"){
            CollectionMeta m;
            if(!readField(file,m.source,1100)||!readField(file,m.title,400)||!readField(file,m.artist,350)||!readField(file,m.art,1000)||!validMeta(m))return false;
            if(!m.source.empty()){
                if(!identities.insert(m.source).second)return false;
                metadata.emplace(name,std::move(m));
            }
        }
        auto& songs=loaded[name];songs.reserve(size);
        for(size_t j=0;j<size;++j){
            Track t;
            if(!readField(file,t.id,350)||!readField(file,t.title,400)||!readField(file,t.artist,350)||!readField(file,t.art,1000)||!validTrack(t))return false;
            if(header=="LMPL3"&&!readAddedAt(file,t.addedAt))return false;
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
    size_t totalTracks=0;
    for(const auto& entry:collections){
        if(entry.second.size()>maxTotalTracks-totalTracks)return false;
        totalTracks+=entry.second.size();
    }
    file<<"LMPL3 "<<collections.size()<<'\n';
    for(const auto& [name,songs]:collections){
        if(name.empty()||name.size()>120||songs.size()>5000)return false;
        file<<std::quoted(name)<<' '<<songs.size()<<'\n';
        const auto it=metadata.find(name);const CollectionMeta empty{};
        const auto& m=it==metadata.end()?empty:it->second;
        file<<std::quoted(m.source)<<' '<<std::quoted(m.title)<<' '<<std::quoted(m.artist)<<' '<<std::quoted(m.art)<<'\n';
        for(const auto& t:songs){
            if(!validTrack(t)||t.addedAt<0||t.addedAt>maxAddedAt)return false;
            file<<std::quoted(t.id)<<' '<<std::quoted(t.title)<<' '<<std::quoted(t.artist)<<' '<<std::quoted(t.art)<<' '<<t.addedAt<<'\n';
        }
    }
    return bool(file);
}
}
