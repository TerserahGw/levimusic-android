#include "../src/LyraLibraryView.hpp"
#include <cassert>
struct Track{std::string id,title,artist;};
int main(){
    using namespace lyra_library_view;
    std::vector<Track> t{{"1","Zebra","A"},{"2","apple","C"},{"3","Apple","B"}};
    auto copy=t;sort(copy,1);assert(copy[0].id=="3"&&copy[1].id=="2");
    copy=t;sort(copy,2);assert(copy[0].id=="1"&&copy[1].id=="3");
    copy=t;sort(copy,3);assert(copy[0].id=="3"&&t[0].id=="1");
    auto q=tokens(" APPLE   mix ");std::set<std::string> seen;std::vector<Track> out;
    collect(t,"Daily Mix",q,seen,out,1);assert(out.size()==1&&out[0].id=="2");
    collect(t,"Daily Mix",q,seen,out,2);assert(out.size()==2&&out[1].id=="3");
    collect(t,"Daily Mix",q,seen,out,3);assert(out.size()==2);
    assert(tokens(" ").empty());
}
