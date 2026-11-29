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
    std::vector<unsigned char> tri;
    for(int y=0;y<96;++y)for(int x=0;x<96;++x){
        if(x<32)tri.insert(tri.end(),{220,45,55,255});
        else if(x<64)tri.insert(tri.end(),{45,205,90,255});
        else tri.insert(tri.end(),{45,85,225,255});
    }
    const auto three=lm_oreui::extractPalette(tri);
    assert(three[0]!=three[1]&&three[1]!=three[2]&&three[0]!=three[2]);
    std::cout<<"Ore UI cover palette and thumbnail smoke passed\n";
}
