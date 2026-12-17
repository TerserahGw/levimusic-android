#include "../src/ModernAppearance.hpp"
#include <cassert>
#include <string>
int main(){
 using namespace lyra_glass;
 assert(options.size()==11);
 for(const auto& o:options){assert(find(o.key)==&o);assert(parse(o,std::to_string(o.initial),-1)==o.initial);assert(parse(o,"999",-1)==-1);assert(parse(o,"1evil",-1)==-1);assert(parse(o,"",-1)==-1);}
 assert(find("hud")==nullptr);assert(find("modernCoverGlow")->initial==35);assert(parse(*find("modernCoverGlow"),"25",-1)==25);assert(parse(*find("modernCoverGlow"),"51",-1)==-1);assert(parse(*find("modernBackgroundTransparency"),"0",-1)==0);assert(parse(*find("modernBackgroundTransparency"),"100",-1)==100);assert(parse(*find("modernBackgroundTransparency"),"101",-1)==-1);assert(parse(*find("modernStyle"),"2",-1)==2);assert(parse(*find("modernOpacity"),"44",-1)==-1);
}
