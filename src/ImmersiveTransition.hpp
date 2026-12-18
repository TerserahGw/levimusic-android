#pragma once
#include <algorithm>
#include <cstdint>
namespace lyra_immersive {
// Debounce automatic classification; explicit modes and disable remain immediate.
struct Transition {
    int current=0,pending=0;int64_t since=0;
    int update(int raw,bool enabled,bool forced,int64_t now){
        raw=std::clamp(raw,0,2);
        if(!enabled||forced){current=enabled?raw:0;pending=current;since=now;return current;}
        if(raw==current){pending=current;since=now;return current;}
        if(raw!=pending||now<since){pending=raw;since=now;}
        const int delay=raw==2?180:raw==1?650:400;
        if(now-since>=delay){current=pending;since=now;}
        return current;
    }
};
}
