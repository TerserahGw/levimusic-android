#pragma once
#include <algorithm>
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace lyra_recommend {
inline std::string normalizedKey(const std::string& input){
    std::string s;bool space=false;
    for(char c:input){
        if(c==' '||c=='\t'||c=='\r'||c=='\n'){space=!s.empty();continue;}
        if(space){s.push_back(' ');space=false;}
        s.push_back(c>='A'&&c<='Z'?char(c-'A'+'a'):c);
    }
    return s;
}
inline std::string artistKey(std::string s){
    s=normalizedKey(s);
    for(const std::string suffix:{" - topic"," topic"," vevo"," official"})
        if(s.ends_with(suffix)){s.resize(s.size()-suffix.size());break;}
    auto first=s.find_first_not_of(" \t\r\n"),last=s.find_last_not_of(" \t\r\n");
    s=first==std::string::npos?std::string{}:s.substr(first,last-first+1);
    if(s=="unknown"||s=="unknown artist"||s=="<unknown>")s.clear();
    return s;
}
template<class T> std::map<std::string,int> affinity(const std::vector<T>& favorites,const std::vector<T>& most,const std::vector<T>& recent){
    std::map<std::string,int> out;
    auto add=[&](const std::vector<T>& list,int weight,size_t limit){
        for(size_t i=0;i<std::min(limit,list.size());++i){
            auto key=artistKey(list[i].artist);if(!key.empty())out[key]=std::min(18,out[key]+weight);
        }
    };
    add(favorites,4,100);add(most,3,50);add(recent,1,40);return out;
}
// Preserve provider ranking, then lightly prefer known artists and diversify repeated artists.
template<class T> std::vector<T> rank(const std::vector<T>& candidates,const std::set<std::string>& excluded,
    const std::map<std::string,int>& taste,size_t limit,const std::string& seedArtist={}){
    struct Candidate {T track;std::string artist;int affinity=0;size_t position=0;};
    std::vector<Candidate> pool;pool.reserve(std::min<size_t>(150,candidates.size()));std::vector<T> out;out.reserve(limit);auto seen=excluded;
    std::set<std::pair<std::string,std::string>> recordingNames;
    for(const auto& t:candidates)if(pool.size()<150&&!t.id.empty()&&!t.id.starts_with("browse:")&&seen.insert(t.id).second){
        auto key=artistKey(t.artist);
        // Exact normalized title+artist only: do not merge remixes or live variants.
        if constexpr(requires { t.title; }){
            auto title=normalizedKey(t.title);
            if(!key.empty()&&!title.empty()&&!recordingNames.emplace(key,title).second)continue;
        }
        auto it=taste.find(key);
        pool.push_back({t,std::move(key),it==taste.end()?0:it->second,pool.size()});
    }
    std::map<std::string,int> used;auto seed=artistKey(seedArtist);
    while(!pool.empty()&&out.size()<limit){
        size_t best=0;int bestScore=-100000;
        for(size_t i=0;i<pool.size();++i){
            const auto& key=pool[i].artist;
            int score=60-static_cast<int>(pool[i].position)*2+pool[i].affinity;
            if(!key.empty()){if(key==seed)score+=8;score-=used[key]*14;}
            if(score>bestScore){bestScore=score;best=i;}
        }
        const auto& key=pool[best].artist;if(!key.empty())++used[key];
        out.push_back(std::move(pool[best].track));pool.erase(pool.begin()+static_cast<std::ptrdiff_t>(best));
    }
    return out;
}
}
