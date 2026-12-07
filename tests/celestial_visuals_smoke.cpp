#include "../src/CelestialVisuals.hpp"
#include "../src/OreUIPalette.hpp"
#include <cassert>
int main(){
 using namespace lyra_sky;
 Palette gray{{{.2f,.2f,.2f},{.5f,.5f,.5f},{.8f,.8f,.8f}}};
 auto p=grade(gray,0,1,1,1);for(auto c:p)assert(hsv(c).s>.5f&&hsv(c).v>.7f);
 Palette red{{{.8f,.1f,.1f},{.4f,.02f,.02f},{.6f,.06f,.06f}}};
 auto r=grade(red,0,1,1,1);assert(r[0][0]>r[0][1]&&r[0][0]>r[0][2]);
 auto x=blend({1,0,0},{0,1,1},.5f);assert(hsv(x).s>.9f);
 Transition tr;tr.update(p,0,1);for(int i=0;i<6;++i)tr.update(r,.2f,1);assert(tr.current==r);
 for(int tier=0;tier<4;++tier)for(unsigned mask=0;mask<32;++mask)assert(celestialReserve(tier,mask,100)<=100);
 assert(skyVisibility(0)==1&&skyVisibility(2)<1&&skyVisibility(4)==0&&skyVisibility(5)==0);
 assert(curtainHeight(100,0,1)==32&&curtainAltitude(100,0,1)==44);
 for(int i=0;i<100;++i){auto z=shade(p,i%3,i*.01f);assert(hsv(z).s>.3f);assert(std::abs(curtainFold(i*.1f,3,0,64))<.2f);}
 std::vector<unsigned char> pixels(64*4);for(size_t i=0;i<pixels.size();i+=4){pixels[i]=220;pixels[i+1]=40;pixels[i+2]=70;pixels[i+3]=255;}
 assert(lm_oreui::extractWorldPalette(pixels)[0]=="#dc2846");
 for(size_t i=0;i<pixels.size();i+=4){pixels[i]=pixels[i+1]=pixels[i+2]=128;}
 assert(lm_oreui::extractWorldPalette(pixels)[0]=="#808080");
}
