#include "../src/OreUIPalette.hpp"
#include <cassert>
#include <iostream>
int main(){
    std::vector<unsigned char> red, blue;
    for(int i=0;i<96*96;++i){
        red.insert(red.end(),{210,55,40,255});
        blue.insert(blue.end(),{40,80,210,255});
    }
    const auto r=lm_oreui::extractPalette(red), b=lm_oreui::extractPalette(blue);
    assert(r!=b);
    assert(lm_oreui::extractPalette({})==lm_oreui::neutral);
    for(const auto& c:r)assert(c.size()==7&&c[0]=='#');
    lm_oreui::rememberPalette("red",red);
    assert(lm_oreui::paletteFor("red")==r);
    assert(lm_oreui::paletteFor("unknown")==lm_oreui::neutral);
    const auto thumb=lm_oreui::thumbnailFor("red");
    assert(thumb.starts_with("data:image/png;base64,iVBORw0KGgo"));
    assert(thumb.size()<24000);
    assert(lm_oreui::thumbnailFor("unknown").empty());
    assert(lm_oreui::coverThumbnail({}).empty());
    assert(thumb!=lm_oreui::coverThumbnail(blue));
    std::cout<<"Ore UI cover palette and thumbnail smoke passed\n";
}
