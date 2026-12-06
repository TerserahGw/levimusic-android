#include "../src/LyraLibraryView.hpp"
#include <cassert>
struct Track{std::string id,title,artist;int64_t addedAt=0;};
int main(){
    using namespace lyra_library_view;
    std::vector<Track> t{{"1","Zebra","A",0},{"2","apple","C",100},{"3","Apple","B",200}};
    auto copy=t;sort(copy,1);assert(copy[0].id=="3"&&copy[1].id=="2");
    copy=t;sort(copy,2);assert(copy[0].id=="1"&&copy[1].id=="3");
    copy=t;sort(copy,3);assert(copy[0].id=="3"&&copy[1].id=="2"&&copy[2].id=="1"&&t[0].id=="1");
    std::vector<Track> refreshed{{"3","Apple","B"},{"1","Zebra","A"},{"4","New","D"}};
    stamp(refreshed,t,300);assert(refreshed[0].addedAt==200&&refreshed[1].addedAt==0&&refreshed[2].addedAt==300);
    auto q=tokens(" APPLE   mix ");std::set<std::string> seen;std::vector<Track> out;
    collect(t,"Daily Mix",q,seen,out,1);assert(out.size()==1&&out[0].id=="2");
    collect(t,"Daily Mix",q,seen,out,2);assert(out.size()==2&&out[1].id=="3");
    collect(t,"Daily Mix",q,seen,out,3);assert(out.size()==2);
    assert(tokens(" ").empty());
}
