#include "../src/ModernAppearance.hpp"
#include <cassert>
#include <string>
int main(){
 using namespace lyra_glass;
 assert(options.size()==9);
 for(const auto& o:options){assert(find(o.key)==&o);assert(parse(o,std::to_string(o.initial),-1)==o.initial);assert(parse(o,"999",-1)==-1);assert(parse(o,"1evil",-1)==-1);assert(parse(o,"",-1)==-1);}
 assert(find("hud")==nullptr);assert(parse(*find("modernStyle"),"2",-1)==2);assert(parse(*find("modernOpacity"),"44",-1)==-1);
}
