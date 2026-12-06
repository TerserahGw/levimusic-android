#include "../src/AmbientEnvironment.hpp"
#include <cassert>
int main(){
 using namespace lyra_ambient;
 assert(budget(0,0,0).count==48&&budget(1,0,0).radius==32.f&&budget(2,0,0).radius==50.f);
 assert(budget(2,2,0).count==48&&budget(2,0,50).count==160);
 Particle p{};const auto b=budget(2,0,0);
 for(unsigned i=0;i<100;++i){spawn(p,i,10,20,30,b);assert(std::hypot(p.x-10,p.z-30)<=50.001f);assert(std::abs(p.y-20)<=20.001f);assert(opacity(p,0,b.radius)==0.f);p.age=1;assert(opacity(p,0,b.radius)>.99f);assert(opacity(p,50,b.radius)==0.f);}
 assert(style(0,.1f)==3&&style(0,.9f)==5&&style(7,.1f)==7);
 assert(mixedStyle(0,0)==0&&mixedStyle(3,0)==1&&mixedStyle(3,1)==2&&mixedStyle(3,2)==1);
 std::array<float,12> bands{};bands[11]=1;assert(band(bands,0.f)==0&&band(bands,1.f)==1);
 float recovery=0;int q=adaptiveTier(2,0,recovery,.016f);assert(q==0);for(int i=0;i<12;++i)q=adaptiveTier(q,2,recovery,.2f);assert(q==1);
 for(unsigned i=0;i<100;++i){spawn(p,i,0,0,0,b);leadSpawn(p,0,0,40,12,b.radius);assert(std::hypot(p.x,p.z)<=b.radius+.001f);}
 assert(coverStyle(.8f,.2f,.4f,.4f)==2&&coverStyle(.1f,.2f,.8f,.4f)==1&&coverStyle(.4f,.4f,.4f,.4f)==6);
 assert(coverStyle(.8f,.2f,.4f,.9f)==5);
 assert((fadeCueWindow(0,0)==std::array<size_t,2>{0,0}));assert((fadeCueWindow(100,50)==std::array<size_t,2>{46,52}));assert((fadeCueWindow(100,100)==std::array<size_t,2>{96,100}));
 float vis=0;for(int i=0;i<6;++i)vis=visibility(vis,true,.1f);assert(vis==1);for(int i=0;i<8;++i)vis=visibility(vis,false,.1f);assert(vis==0);
 Palette x{},y{};y[0][0]=1;PaletteTransition transition;transition.update(x,0,4);transition.update(y,.2f,4);assert(transition.current[0][0]>0&&transition.current[0][0]<1);const auto current=transition.current;transition.update(x,0,4);assert(transition.current==current);for(int i=0;i<21;++i)transition.update(x,.2f,4);assert(transition.current==x);assert(beatEnvelope(0,1,.1f)==1&&beatEnvelope(1,0,.1f)<1);
 p.age=.3f;p.life=8;assert(opacity(p,0,25,.14f)>opacity(p,0,25,.65f));
}
