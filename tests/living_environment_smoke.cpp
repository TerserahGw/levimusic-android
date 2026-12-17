#include "../src/LivingEnvironment.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lyra_living;
 assert(species(8,32,0)==9&&species(8,0,0)==0&&species(9,0,1)==9);
 int total=0;for(unsigned i=0;i<80;++i){int s=species(10,0,i);assert(living(s));if(s==9)++total;}
 assert(total==10);
 auto p=target(0,false,true);assert(p.local==1);
 auto cave=target(4,false,true);assert(cave.spirit>1&&cave.petals<1);
 auto underwater=target(0,true,true);assert(underwater.wind<.5f);
 auto q=blend(p,cave,.016f,false);assert(q.petals<p.petals&&q.petals>cave.petals);
 assert(target(4,true,false).wind==1);
 for(int s:{2,3,6,9})for(int t=0;t<1000;++t){
  auto w=wind(t*.25f,.8f,1.f,p);
  auto m=motion(s,t*.25f,2.f,.7f,w,p,.8f);
  assert(std::isfinite(m.x)&&std::abs(m.x)<1.f&&std::abs(m.y)<1.f&&std::abs(m.z)<1.f);
  assert(pulse(s,t*.25f,1.f,.6f,.9f)>=0&&pulse(s,t*.25f,1.f,.6f,.9f)<=1);
 }
 for(size_t l=0;l<100;++l)for(size_t n=0;n<100;++n)if(extras(n,l,20,4))assert(n+4+std::min(size_t(20),l/4)<=l);
}
