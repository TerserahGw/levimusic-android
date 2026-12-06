#include "../src/LyraExtensionPriority.hpp"
#include <cassert>
int main(){
    using namespace lyra_extensions;
    std::vector<Source> s{{0,4,true,true,"a"},{1,1,true,false,"b"},{2,2,true,true,"c"},{3,2,true,true,"c"},{4,3,true,false,"d"},{5,1,false,true,"e"}};
    auto v=ordered(s,false);assert(v.size()==3&&v[0].url=="b"&&v[1].url=="c"&&v[2].url=="d");
    auto a=ordered(s,true);assert(a.size()==1&&a[0].url=="c");
    s[4].enabled=false;assert(ordered(s,true).size()==2);
}
