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

 // Beta11 KEYBIND dispatch decisions.
 // Media secondary defaults fire only with no explicit binding on the code.
 assert(resolve(b,85)==index("keyPlay")&&resolve(b,87)==index("keyNext"));
 assert(resolve(b,88)==index("keyPrevious")&&resolve(b,86)==index("keyStop"));
 assert(resolve(b,1024|85)==-1); // chords never fall back
 {auto c=b;c[size_t(index("keyHud"))]=85; // explicit binding wins
  assert(resolve(c,85)==index("keyHud"));}
 {auto c=b;c[size_t(index("keyPlay"))]=0; // cleared action: secondary
  assert(resolve(c,85)==index("keyPlay"));} // default still fires
 assert(resolve(b,43)==0&&resolve(b,999)==-1&&resolve(b,0)==-1);
 // Typing gate: plain printable binds type text while focused (default
 // O/U/K/L letters must remain typeable in search); chords and
 // non-printable binds fire; unbound editing keys stay text.
 assert(gate(0,43,true)==Gate::Text);        // O while typing
 assert(gate(1,49,true)==Gate::Text);        // U while typing
 assert(gate(4,39,true)==Gate::Text);        // K while typing
 assert(gate(0,1024|43,true)==Gate::Fire);   // Ctrl+O while typing
 assert(gate(19,111,true)==Gate::Fire);      // Esc-bound Close
 assert(gate(2,87,true)==Gate::Fire);        // media Next
 assert(gate(-1,67,true)==Gate::Text);       // backspace
 assert(gate(-1,66,true)==Gate::Text);       // enter
 assert(gate(-1,20,true)==Gate::Ignore);     // unbound arrow passes on
 assert(gate(0,43,false)==Gate::Fire&&gate(-1,43,false)==Gate::Ignore);
 assert(printable(29)&&printable(62)&&!printable(111)&&!printable(1024|43));
 // Test mode blocks everything except Open.
 assert(!testModeBlocks(0,true)&&testModeBlocks(19,true));
 assert(testModeBlocks(4,true)&&!testModeBlocks(4,false));
 // Held/capture expiry boundaries.
 assert(!expired(9999,0,heldTtlMs)&&expired(10000,0,heldTtlMs)==false);
 assert(expired(20000,10000,heldTtlMs)&&!expired(19999,10000,heldTtlMs));
 assert(expired(9000,1000,captureTtlMs)&&!expired(8999,1000,captureTtlMs));
 assert(heldTtlMs==10000&&captureTtlMs==8000);
}
