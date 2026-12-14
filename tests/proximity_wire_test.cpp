#include "../src/LyraProximityReceiveGate.hpp"
#include <cassert>
using namespace lyra_proximity;
int main(){
    Frame f{"host","room","song",1,{8,0,0},32,1000,200000,Playback::playing};
    auto b=wire::encode(f);assert(b);
    auto decoded=wire::decode(*b);assert(decoded&&decoded->track=="song"&&decoded->position.x==8);
    for(std::size_t n=0;n<b->size();++n)assert(!wire::decode(std::span(*b).first(n)));
    auto extra=*b;extra.push_back(0);assert(!wire::decode(extra));
    extra=*b;extra[3]=2;assert(!wire::decode(extra));
    extra=*b;extra[12]=5;assert(!wire::decode(extra));
    Frame large=f;large.peer=large.session=large.track=std::string(128,'a');
    assert(wire::encode(large)->size()==wire::maxPacket);
    ReceiveGate gate;assert(gate.enter("room","me"));gate.settings().enabled=true;
    assert(!gate.receive(*b,"host",100));
    assert(!gate.observe({"other","host",{8,0,0},100,true},100));
    assert(!gate.observe({"room","host",{8,0,0},100,false},100));
    assert(gate.observe({"room","host",{8,0,0},100,true},100));
    assert(!gate.receive(*b,"spoof",100));
    assert(gate.receive(*b,"host",100));
    assert(!gate.receive(*b,"host",101));
    auto s=gate.select({},100,false);assert(s&&s->frame.position.x==8);
    assert(!gate.select({},100,true));
    assert(gate.observe({"room","host",{12,0,0},200,true},200));
    s=gate.select({},200,false);assert(s&&s->frame.position.x==12);
    f.sequence++;f.position={0,0,0};assert(!gate.receive(*wire::encode(f),"host",200));
    gate.remove("host");assert(!gate.select({},200,false));
    assert(gate.observe({"room","host",{8,0,0},300,true},300));
    assert(!gate.select({},300,false));
    assert(!gate.receive(*b,"host",300));
    f.position={8,0,0};assert(gate.receive(*wire::encode(f),"host",300));
    assert(gate.select({},300,false));
    assert(!gate.select({},1801,false));
    gate.leave();assert(!gate.receive(*wire::encode(f),"host",1900));
}
