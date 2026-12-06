#include "../src/AmbientEnvironment.hpp"
#include <cassert>
int main(){
 using namespace lyra_ambient;
 assert(budget(0,0,0).count==32&&budget(1,0,0).radius==16.f&&budget(2,0,0).radius==25.f);
 assert(budget(2,2,0).count==32&&budget(2,0,50).count==96);
 Particle p{};const auto b=budget(2,0,0);
 for(unsigned i=0;i<100;++i){spawn(p,i,10,20,30,b);assert(std::hypot(p.x-10,p.z-30)<=25.001f);assert(std::abs(p.y-20)<=10.001f);assert(opacity(p,0,b.radius)==0.f);p.age=1;assert(opacity(p,0,b.radius)>.99f);assert(opacity(p,25,b.radius)==0.f);}
 assert(style(0,.1f)==3&&style(0,.9f)==5&&style(7,.1f)==7);
}
