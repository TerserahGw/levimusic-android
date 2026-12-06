#include "../src/LyraLibraryStorage.hpp"
#include <cassert>
#include <sstream>
struct Track {std::string id,title,artist,art;int64_t addedAt=0;};
int main(){
    using namespace lm_library;
    std::map<std::string,std::vector<Track>> lists;
    std::map<std::string,CollectionMeta> meta;
    std::istringstream legacy("LMPL1 1\n\"Old\" 1\n\"abcdefghijk\" \"Song\" \"Artist\" \"\"\n");
    assert(read(legacy,lists,meta)&&lists.at("Old").size()==1&&meta.empty());
    assert(lists.at("Old")[0].addedAt==0);
    std::istringstream old2("LMPL2 1\n\"Old2\" 1\n\"\" \"\" \"\" \"\"\n\"abcdefghijk\" \"Song\" \"Artist\" \"\"\n");
    std::map<std::string,std::vector<Track>> oldLists;std::map<std::string,CollectionMeta> oldMeta;
    assert(read(old2,oldLists,oldMeta)&&oldLists.at("Old2")[0].addedAt==0);
    std::vector<Track> tracks;
    for(int i=0;i<2000;++i)tracks.push_back({std::to_string(i),"歌 \"quoted\"","Artist","https://example.org/art",1700000000000LL+i});
    lists.emplace("Album",tracks);
    meta.emplace("Album",CollectionMeta{"@browse:MPRE1234","アルバム","Artist","https://example.org/cover"});
    std::ostringstream out;assert(write(out,lists,meta));
    std::map<std::string,std::vector<Track>> restored;
    std::map<std::string,CollectionMeta> restoredMeta;
    std::istringstream encoded(out.str());
    assert(read(encoded,restored,restoredMeta));
    assert(restored.at("Album").size()==2000&&restored.at("Album")[1999].id=="1999");
    assert(restored.at("Album")[0].title==tracks[0].title&&restoredMeta.at("Album").art==meta.at("Album").art);
    assert(restored.at("Album")[1999].addedAt==1700000001999LL&&restored.at("Old")[0].addedAt==0);
    std::istringstream badDate("LMPL3 1\n\"Bad\" 1\n\"\" \"\" \"\" \"\"\n\"x\" \"y\" \"z\" \"\" -1\n");
    assert(!read(badDate,restored,restoredMeta)&&restored.at("Album").size()==2000);
    std::istringstream truncated(out.str().substr(0,out.str().size()-30));
    assert(!read(truncated,restored,restoredMeta)&&restored.at("Album").size()==2000);
    std::istringstream duplicate("LMPL2 2\n\"A\" 0\n\"@browse:VL1234\" \"A\" \"\" \"\"\n\"B\" 0\n\"@browse:VL1234\" \"B\" \"\" \"\"\n");
    assert(!read(duplicate,restored,restoredMeta));
    std::istringstream oversized("LMPL1 1\n\"Bad\" 5001\n");
    assert(!read(oversized,restored,restoredMeta));
    std::istringstream oversizedField("LMPL1 1\n\""+std::string(100000,'x')+"\" 0\n");
    assert(!read(oversizedField,restored,restoredMeta)&&restored.at("Album").size()==2000);
    std::istringstream exactField("\""+std::string(120,'a')+"\"");std::string field;
    assert(readField(exactField,field,120)&&field.size()==120);
    std::istringstream escapedField("\"a\\\"b\\\\c\"");
    assert(readField(escapedField,field,5)&&field=="a\"b\\c");
    meta.emplace("Old",meta.at("Album"));std::ostringstream bad;
    assert(!write(bad,lists,meta));
}
