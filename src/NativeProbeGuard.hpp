#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
namespace lyra_probe {
struct Range { uintptr_t begin,end; bool executable; bool writable=false; };
struct ReadableMaps {
    std::vector<Range> ranges;
    int64_t refreshed=-1;
    bool refresh(int64_t now){
        ranges.clear();refreshed=now;
        auto* file=std::fopen("/proc/self/maps","r");
        if(!file)return false;
        char line[1024];unsigned long long a,b;char permissions[5];
        while(std::fgets(line,sizeof(line),file)){
            if(std::sscanf(line,"%llx-%llx %4s",&a,&b,permissions)==3&&permissions[0]=='r'&&a<b){
                ranges.push_back({uintptr_t(a),uintptr_t(b),permissions[2]=='x',permissions[1]=='w'});
            }
        }
        std::fclose(file);
        std::sort(ranges.begin(),ranges.end(),[](const Range& a,const Range& b){return a.begin<b.begin;});
        return !ranges.empty();
    }
    bool contains(uintptr_t address,size_t size,bool executable=false,bool writable=false)const{
        if(!address||!size)return false;
        const auto it=std::upper_bound(ranges.begin(),ranges.end(),address,[](uintptr_t a,const Range& b){return a<b.begin;});
        if(it==ranges.begin())return false;
        const auto& r=*std::prev(it);
        return address>=r.begin&&address<r.end&&size<=r.end-address&&(!executable||r.executable)&&(!writable||r.writable);
    }
    bool ensure(int64_t now){
        if(refreshed<0||now<refreshed||now-refreshed>=500)return refresh(now);
        return !ranges.empty();
    }
    template<class T> bool read(uintptr_t address,T& out)const{
        if(!contains(address,sizeof(T)))return false;
        std::memcpy(&out,reinterpret_cast<const void*>(address),sizeof(T));return true;
    }
};
// A mapped address is not a proof of C++ type or lifetime. This guard only
// rejects obviously unsafe addresses before existing exact-profile accesses.
}
