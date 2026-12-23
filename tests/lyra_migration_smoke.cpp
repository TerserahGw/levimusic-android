#include "../src/LyraMigration.hpp"
#include <cassert>
struct Track {std::string id,title,artist,art;};
int main(){
    using namespace lyra_migration;
    assert(supportedId("dQw4w9WgXcQ"));
    assert(!supportedId("spotify_abcdefghijklmnopqrstuv"));
    assert(!supportedId("../bad/path"));
    assert(supportedId("offline:my-song_1"));
    assert(supportedId("local_abc123"));
    assert(supportedId("spotify:track:abcdefghijklmnopqrstuv"));
    assert(!supportedId("offline:../escape"));
    assert(!supportedId("offline:"));
    assert(!supportedId("offline:a/b"));
    assert(!validText("bad\nname",120));
    std::map<std::string,std::vector<Track>> lib{{"Favorites",{{"abcdefghijk","Existing","Artist",""}}}};
    size_t added=0;
    std::vector<Track> incoming{{"abcdefghijk","Must not overwrite","Artist",""},{"lmnopqrstuv","New","Artist",""},{"lmnopqrstuv","Duplicate","Artist",""}};
    assert(merge(lib,"Favorites",incoming,added));
    assert(added==1&&lib.at("Favorites").size()==2&&lib.at("Favorites")[0].title=="Existing");
    assert(merge(lib,"Favorites",incoming,added)&&added==1);
    auto old=lib.at("Favorites").size();
    const std::vector<Track> invalid{{"zzzzzzzzzzz","Okay","",""},{"bad","Invalid","",""}};
    assert(!merge(lib,"Favorites",invalid,added));
    assert(lib.at("Favorites").size()==old&&added==1);
    assert(!merge(lib,"Bad\nName",{},added));
    std::vector<Track> huge;
    for(int i=0;i<5000;++i){auto id=std::to_string(i);id=std::string(11-id.size(),'0')+id;huge.push_back({id,"Song","",""});}
    assert(merge(lib,"Full",huge,added));
    const std::vector<Track> overflow{{"newtrack123","Overflow","",""}};
    assert(!merge(lib,"Full",overflow,added));
    assert(lib.at("Full").size()==5000);
    assert(merge(lib,"Empty",{},added));
}
