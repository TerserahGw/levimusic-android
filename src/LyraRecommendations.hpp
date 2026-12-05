#pragma once
#include <algorithm>
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace lyra_recommend {
inline std::string artistKey(std::string s){
    for(char& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    for(const std::string suffix:{" - topic"," topic"," vevo"," official"})
        if(s.ends_with(suffix)){s.resize(s.size()-suffix.size());break;}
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
    std::vector<T> pool,out;auto seen=excluded;
    for(const auto& t:candidates)if(pool.size()<150&&!t.id.empty()&&!t.id.starts_with("browse:")&&seen.insert(t.id).second)pool.push_back(t);
    std::map<std::string,int> used;auto seed=artistKey(seedArtist);
    while(!pool.empty()&&out.size()<limit){
        size_t best=0;int bestScore=-100000;
        for(size_t i=0;i<pool.size();++i){
            auto key=artistKey(pool[i].artist);auto it=taste.find(key);
            int score=60-static_cast<int>(i)*2+(it==taste.end()?0:it->second);
            if(!key.empty()){if(key==seed)score+=8;score-=used[key]*14;}
            if(score>bestScore){bestScore=score;best=i;}
        }
        auto key=artistKey(pool[best].artist);if(!key.empty())++used[key];
        out.push_back(std::move(pool[best]));pool.erase(pool.begin()+static_cast<std::ptrdiff_t>(best));
    }
    return out;
}
}
