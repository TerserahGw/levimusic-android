#include "../src/LyraProximity.hpp"
#include <cassert>
#include <limits>
using namespace lyra_proximity;
int main(){
    assert(attenuation(0,32)==1);
    assert(attenuation(8,32)==.75f);
    assert(attenuation(32,32)==0);
    assert(!Session::resonance(.749f,false));
    assert(Session::resonance(.75f,false));
    assert(!Session::resonance(1,true));
    auto stereo=spatial({}, {8,0,0},0,32,100);
    assert(stereo.left>stereo.right&&stereo.proximity==.75f);
    assert(fade(0,1,250)>0&&fade(0,1,250)<1);
    Session s;assert(s.enter("room","me"));
    Frame f{"host","room","song",1,{8,0,0},32,1000,200000,Playback::playing};
    assert(!s.ingest(f,"host",100));
    s.settings.enabled=true;
    assert(!s.publish({}, "song",1000,200000,Playback::playing,true));
    s.settings.broadcast=true;
    assert(!s.publish({}, "song",1000,200000,Playback::playing,false));
    assert(!s.publish({}, "offline:private.mp3",1000,200000,Playback::playing,true));
    auto outbound=s.publish({}, "song",1000,200000,Playback::playing,true);
    assert(outbound&&outbound->peer=="me"&&outbound->sequence==1);
    assert(s.publish({}, "song",1100,200000,Playback::playing,true)->sequence==2);
    assert(!s.ingest(f,"wrong",100));
    assert(s.ingest(f,"host",100));
    assert(!s.ingest(f,"host",110));
    assert(!s.select({},100,true));
    auto p=s.select({},100,false);assert(p&&p->frame.peer=="host");
    assert(targetPosition(*p,500)==1400);
    assert(reconcile(*p,500,"",0,false).action==SyncAction::load);
    assert(reconcile(*p,500,"song",100,false).action==SyncAction::seek);
    assert(reconcile(*p,500,"song",1400,false).action==SyncAction::play);
    s.mute("host",true);assert(!s.select({},500,false));s.mute("host",false);
    Frame other=f;other.peer="other";other.position={16,0,0};assert(s.ingest(other,"other",500));
    assert(s.select({},500,false)->frame.peer=="host");
    f.sequence++;f.playback=Playback::paused;f.positionMs=1200;
    assert(s.ingest(f,"host",600));p=s.select({},600,false);assert(p);
    assert(targetPosition(*p,800)==1200);
    assert(reconcile(*p,800,"song",1200,true).action==SyncAction::pause);
    f.sequence++;f.playback=Playback::stopped;assert(s.ingest(f,"host",700));
    assert(s.select({},700,false)->frame.peer=="other");
    assert(!s.select({},5000,false));
    f.sequence++;f.session="foreign";assert(!s.ingest(f,"host",5100));
    f.session="room";f.position.x=std::numeric_limits<float>::quiet_NaN();assert(!s.ingest(f,"host",5100));
    s.leave();assert(!s.select({},5200,false));
}
