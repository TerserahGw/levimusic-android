#include "../src/LyraRecommendations.hpp"
#include <cassert>
struct Track {std::string id,artist;};
int main(){
    using namespace lyra_recommend;
    std::vector<Track> favorites{{"fav","Artist A - Topic"},{"fav2","Artist A"}};
    std::vector<Track> most{{"m","Artist A"}},recent{{"heard","Artist C"}};
    auto taste=affinity(favorites,most,recent);
    assert(taste.at("artist a")==11);
    std::vector<Track> input{{"seed","Artist A"},{"heard","Artist C"},{"one","Artist A"},{"two","Artist A"},{"three","Artist B"},{"four","Artist A"},{"one","Duplicate"},{"browse:MPREtest","Album"},{"five","Artist D"}};
    const std::set<std::string> excluded{"seed","heard"};
    auto result=rank(input,excluded,taste,5,"Artist A");
    assert(result.size()==5&&result.front().id=="one");
    std::set<std::string> ids;for(const auto& t:result){assert(!excluded.contains(t.id)&&!t.id.starts_with("browse:"));assert(ids.insert(t.id).second);}
    assert(std::find_if(result.begin(),result.begin()+4,[](const Track& t){return t.artist=="Artist B";})!=result.begin()+4);
    assert(rank(input,excluded,taste,0).empty());
    assert(artistKey("Artist A - Topic")=="artist a");
    assert(artistKey("  Artist   A - Topic  ")=="artist a");
    struct Recording {std::string id,artist,title;};
    std::vector<Recording> recordings{{"a","Artist A","Song"},{"b","Artist A - Topic","  SONG  "},{"c","Artist A","Song (Live)"},{"d","Artist B","Song"}};
    auto unique=rank(recordings,{},taste,10);
    assert(unique.size()==3&&std::none_of(unique.begin(),unique.end(),[](const Recording& t){return t.id=="b";}));
}
