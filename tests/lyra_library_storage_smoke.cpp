#include "../src/LyraLibraryStorage.hpp"
#include <cassert>
#include <sstream>
struct Track {std::string id,title,artist,art;};
int main(){
    using namespace lm_library;
    std::map<std::string,std::vector<Track>> lists;
    std::map<std::string,CollectionMeta> meta;
    std::istringstream legacy("LMPL1 1\n\"Old\" 1\n\"abcdefghijk\" \"Song\" \"Artist\" \"\"\n");
    assert(read(legacy,lists,meta)&&lists.at("Old").size()==1&&meta.empty());
    std::vector<Track> tracks;
    for(int i=0;i<128;++i)tracks.push_back({std::to_string(i),"歌 \"quoted\"","Artist","https://example.org/art"});
    lists.emplace("Album",tracks);
    meta.emplace("Album",CollectionMeta{"@browse:MPRE1234","アルバム","Artist","https://example.org/cover"});
    std::ostringstream out;assert(write(out,lists,meta));
    std::map<std::string,std::vector<Track>> restored;
    std::map<std::string,CollectionMeta> restoredMeta;
    std::istringstream encoded(out.str());
    assert(read(encoded,restored,restoredMeta));
    assert(restored.at("Album").size()==128&&restored.at("Album")[127].id=="127");
    assert(restored.at("Album")[0].title==tracks[0].title&&restoredMeta.at("Album").art==meta.at("Album").art);
    std::istringstream truncated(out.str().substr(0,out.str().size()-30));
    assert(!read(truncated,restored,restoredMeta)&&restored.at("Album").size()==128);
    std::istringstream duplicate("LMPL2 2\n\"A\" 0\n\"@browse:VL1234\" \"A\" \"\" \"\"\n\"B\" 0\n\"@browse:VL1234\" \"B\" \"\" \"\"\n");
    assert(!read(duplicate,restored,restoredMeta));
    std::istringstream oversized("LMPL1 1\n\"Bad\" 5001\n");
    assert(!read(oversized,restored,restoredMeta));
    meta.emplace("Old",meta.at("Album"));std::ostringstream bad;
    assert(!write(bad,lists,meta));
}
