#include "../src/UniversalKeybind.hpp"
#include <cassert>
#include <algorithm>
int main(){
 using namespace lyra_keys;
 auto b=defaults();
 assert(b.size()==48&&std::count_if(b.begin(),b.end(),[](int x){return x!=0;})==6);
 assert(b[0]==43&&b[1]==49&&b[2]==40&&b[3]==38&&b[4]==39&&b[11]==36);
 assert(parse("0")==0&&parse("1064")==1064&&parse("1024")==-1&&parse("8192")==-1&&parse("9x")==-1);
 assert(conflict(b,1,43)==0&&conflict(b,1,0)==-1);
 std::map<std::string,std::string> s{{"keyOpen","139"},{"keyPrevious","45"},{"keyStop","43"},{"worldLyrics3D","false"}};
 migrate(s);assert(s["keyOpen"]=="0"&&s["keyPrevious"]=="45"&&s["worldLyrics3D"]=="false"&&s["keyStop"]=="43");
 s["keyOpen"]="0";migrate(s);assert(s["keyOpen"]=="0");
}
