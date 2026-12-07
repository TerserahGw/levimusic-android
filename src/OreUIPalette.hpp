#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <map>
#include <mutex>
#include <string>
#include <vector>
namespace lm_oreui {
using Palette=std::array<std::string,3>;
inline const Palette neutral{"#435372","#39425a","#a7bbef"};
inline std::mutex paletteMutex;
inline std::map<std::string,Palette> palettes,worldPalettes;
inline std::map<std::string,std::string> thumbnails;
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
    const auto& tertiary=buckets[2].w>buckets[0].w*.08?buckets[2]:secondary;
    // Preserve up to three genuinely different cover buckets. The third color
    // is lifted for readable accents, but no longer derived from primary only.
    return {color(buckets[0],.48,20),color(secondary,.40,18),color(tertiary,.52,92)};
}
// World colors deliberately bypass UI dimming/lifting; prioritize chromatic hue bins.
inline Palette extractWorldPalette(const std::vector<unsigned char>& pixels){
 struct Bucket{double r=0,g=0,b=0,w=0;};
 std::array<Bucket,12> buckets{};
 for(size_t i=0;i+3<pixels.size();i+=16){
  const int r=pixels[i],g=pixels[i+1],b=pixels[i+2],hi=std::max({r,g,b}),lo=std::min({r,g,b}),d=hi-lo;
  if(pixels[i+3]<160||hi<24||d<12)continue;
  float h=hi==r?float(g-b)/d:hi==g?2.f+float(b-r)/d:4.f+float(r-g)/d;if(h<0)h+=6;
  auto& v=buckets[std::clamp(int(h*2),0,11)];const double weight=double(d)/255*(.4+.6*hi/255.);
  v.r+=r*weight;v.g+=g*weight;v.b+=b*weight;v.w+=weight;
 }
 std::sort(buckets.begin(),buckets.end(),[](const auto& a,const auto& b){return a.w>b.w;});
 if(buckets[0].w<=0)return {"#808080","#808080","#808080"};
 Palette out{};for(size_t i=0;i<3;++i){const auto& v=buckets[i].w>=buckets[0].w*.08?buckets[i]:buckets[0];out[i]=rgb(int(std::lround(v.r/v.w)),int(std::lround(v.g/v.w)),int(std::lround(v.b/v.w)));}
 return out;
}
inline bool knownWorldPalette(const std::string& url,Palette& result){std::lock_guard lock(paletteMutex);auto i=worldPalettes.find(url);if(i==worldPalettes.end())return false;result=i->second;return true;}
// A small self-contained PNG, sampled from the already-decoded 96x96 cover.
// No network or JavaScript image downloader is needed by Gameface.
inline void appendBE(std::vector<unsigned char>& v,uint32_t x){
    for(int i=24;i>=0;i-=8)v.push_back(static_cast<unsigned char>(x>>i));
}
inline uint32_t crc32(const unsigned char* p,size_t n){
    uint32_t crc=0xffffffffU;
    for(size_t i=0;i<n;++i){
        crc^=p[i];
        for(int j=0;j<8;++j)crc=(crc>>1)^((crc&1U)?0xedb88320U:0U);
    }
    return crc^0xffffffffU;
}
inline void chunk(std::vector<unsigned char>& png,const char* type,const std::vector<unsigned char>& data){
    appendBE(png,static_cast<uint32_t>(data.size()));
    size_t start=png.size();
    png.insert(png.end(),type,type+4);png.insert(png.end(),data.begin(),data.end());
    appendBE(png,crc32(png.data()+start,png.size()-start));
}
inline std::string base64(const std::vector<unsigned char>& data){
    static constexpr char chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;out.reserve((data.size()+2)/3*4);
    for(size_t i=0;i<data.size();i+=3){
        uint32_t v=uint32_t(data[i])<<16;
        if(i+1<data.size())v|=uint32_t(data[i+1])<<8;
        if(i+2<data.size())v|=data[i+2];
        out+=chars[(v>>18)&63];out+=chars[(v>>12)&63];
        out+=i+1<data.size()?chars[(v>>6)&63]:'=';
        out+=i+2<data.size()?chars[v&63]:'=';
    }
    return out;
}
inline std::string coverThumbnail(const std::vector<unsigned char>& pixels){
    constexpr size_t src=96,side=64;
    if(pixels.size()!=src*src*4)return {};
    std::vector<unsigned char> raw;
    raw.reserve(side*(side*3+1));
    for(size_t y=0;y<side;++y){
        raw.push_back(0);
        for(size_t x=0;x<side;++x){
            const size_t pos=((y*src/side)*src+x*src/side)*4;
            raw.insert(raw.end(),pixels.begin()+pos,pixels.begin()+pos+3);
        }
    }
    // zlib with a single final stored DEFLATE block (raw < 65536).
    uint16_t n=static_cast<uint16_t>(raw.size()),inv=uint16_t(~n);
    std::vector<unsigned char> z{0x78,0x01,0x01,static_cast<unsigned char>(n),
        static_cast<unsigned char>(n>>8),static_cast<unsigned char>(inv),static_cast<unsigned char>(inv>>8)};
    z.insert(z.end(),raw.begin(),raw.end());
    uint32_t a=1,b=0;
    for(unsigned char c:raw){a=(a+c)%65521U;b=(b+a)%65521U;}
    appendBE(z,(b<<16)|a);
    std::vector<unsigned char> png{137,80,78,71,13,10,26,10},ihdr;
    appendBE(ihdr,side);appendBE(ihdr,side);
    ihdr.insert(ihdr.end(),{8,2,0,0,0});
    chunk(png,"IHDR",ihdr);chunk(png,"IDAT",z);chunk(png,"IEND",{});
    return "data:image/png;base64,"+base64(png);
}
inline std::string thumbnailFor(const std::string& url){
    std::lock_guard lock(paletteMutex);
    auto i=thumbnails.find(url);
    return i==thumbnails.end()?std::string{}:i->second;
}
inline void rememberPalette(const std::string& url,const std::vector<unsigned char>& pixels){
    if(url.empty())return;
    auto p=extractPalette(pixels);auto world=extractWorldPalette(pixels);
    auto thumb=coverThumbnail(pixels);
    std::lock_guard lock(paletteMutex);
    if(palettes.size()>=128&&!palettes.contains(url)){
        thumbnails.erase(palettes.begin()->first);worldPalettes.erase(palettes.begin()->first);palettes.erase(palettes.begin());
    }
    if(!thumb.empty())thumbnails[url]=std::move(thumb);
    palettes[url]=std::move(p);worldPalettes[url]=std::move(world);
}
inline bool knownPalette(const std::string& url,Palette& result){std::lock_guard lock(paletteMutex);auto i=palettes.find(url);if(i==palettes.end())return false;result=i->second;return true;}
inline Palette paletteFor(const std::string& url){
    std::lock_guard lock(paletteMutex);
    auto i=palettes.find(url);
    return i==palettes.end()?neutral:i->second;
}
}
