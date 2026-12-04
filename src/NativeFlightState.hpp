#pragma once
#include <cstdint>

namespace lm_native_flight {
// Read-only flight-state adapter. Unknown native data must never be
// interpreted as a confirmed non-gliding state.
struct GlideLatch {
    std::int64_t lastGlideSample=0;
    bool update(bool known,bool gliding,bool ground,std::int64_t sample,std::int64_t now) {
        if(!known||ground||sample<=0||now<sample||now-sample>350) {
            lastGlideSample=0;return false;
        }
        if(gliding){lastGlideSample=sample;return true;}
        return lastGlideSample>0&&now>=lastGlideSample&&now-lastGlideSample<=300;
    }
};
inline float posture(int mode,bool known,bool gliding,float fallback) {
    if(mode==1)return 0.f;
    if(mode==2)return 1.f;
    return known?(gliding?1.f:0.f):fallback;
}
}
