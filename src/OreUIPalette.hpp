#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <map>
#include <mutex>
#include <string>
#include <vector>
namespace lm_oreui {
using Palette=std::array<std::string,3>;
inline const Palette neutral{"#435372","#39425a","#a7bbef"};
inline std::mutex paletteMutex;
inline std::map<std::string,Palette> palettes;
inline std::string rgb(int r,int g,int b){
    char buf[8];
    std::snprintf(buf,sizeof(buf),"#%02x%02x%02x",
        unsigned(std::clamp(r,0,255)),unsigned(std::clamp(g,0,255)),unsigned(std::clamp(b,0,255)));
    return buf;
}
inline Palette extractPalette(const std::vector<unsigned char>& pixels){
    struct Bucket{double r=0,g=0,b=0,w=0;};
    std::array<Bucket,64> buckets{};
    for(size_t i=0;i+3<pixels.size();i+=16){
        int r=pixels[i],g=pixels[i+1],b=pixels[i+2];
        int hi=std::max({r,g,b}),lo=std::min({r,g,b});
        if(pixels[i+3]<160||hi<30||lo>238)continue;
        double weight=0.15+(hi-lo)/255.0;
        auto& v=buckets[size_t((r>>6)*16+(g>>6)*4+(b>>6))];
        v.r+=r*weight;v.g+=g*weight;v.b+=b*weight;v.w+=weight;
    }
    std::sort(buckets.begin(),buckets.end(),[](const auto& a,const auto& b){return a.w>b.w;});
    if(buckets[0].w<=0)return neutral;
    auto color=[](const Bucket& v,double scale,int lift){
        return rgb(int(v.r/v.w*scale)+lift,int(v.g/v.w*scale)+lift,int(v.b/v.w*scale)+lift);
    };
    const auto& secondary=buckets[1].w>buckets[0].w*.14?buckets[1]:buckets[0];
    return {color(buckets[0],.48,20),color(secondary,.36,18),color(buckets[0],.45,138)};
}
inline void rememberPalette(const std::string& url,const std::vector<unsigned char>& pixels){
    if(url.empty())return;
    auto p=extractPalette(pixels);
    std::lock_guard lock(paletteMutex);
    if(palettes.size()>=128&&!palettes.contains(url))palettes.erase(palettes.begin());
    palettes[url]=std::move(p);
}
inline Palette paletteFor(const std::string& url){
    std::lock_guard lock(paletteMutex);
    auto i=palettes.find(url);
    return i==palettes.end()?neutral:i->second;
}
}
