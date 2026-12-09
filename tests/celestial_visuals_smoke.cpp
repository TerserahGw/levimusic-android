#include "../src/CelestialVisuals.hpp"
#include "../src/OreUIPalette.hpp"
#include <cassert>
int main(){
 assert(lyra_sky::effectPalette(lyra_sky::fallback,0)==lyra_sky::fallback);
 assert(lyra_sky::effectPalette(lyra_sky::fallback,2)!=lyra_sky::effectPalette(lyra_sky::fallback,7));
 auto colors=lyra_sky::fallback;auto target=lyra_sky::effectPalette(colors,5);lyra_sky::smoothEffectPalette(colors,target,0.f,true);assert(colors==target);
 using namespace lyra_sky;
 Palette gray{{{.2f,.2f,.2f},{.5f,.5f,.5f},{.8f,.8f,.8f}}};
 auto p=grade(gray,0,1,1,1);for(auto c:p)assert(hsv(c).s>.5f&&hsv(c).v>.7f);
 Palette red{{{.8f,.1f,.1f},{.4f,.02f,.02f},{.6f,.06f,.06f}}};
 auto r=grade(red,0,1,1,1);assert(r[0][0]>r[0][1]&&r[0][0]>r[0][2]);
 auto x=blend({1,0,0},{0,1,1},.5f);assert(hsv(x).s>.9f);
 Transition tr;tr.update(p,0,1);for(int i=0;i<6;++i)tr.update(r,.2f,1);assert(tr.current==r);
 for(int tier=0;tier<4;++tier)for(unsigned mask=0;mask<32;++mask)assert(celestialReserve(tier,mask,100)<=100);
 for(unsigned mask=1;mask<32;++mask){const unsigned n=enabledCount(mask);for(size_t q=0;q<120;++q){size_t sum=0;for(unsigned j=0;j<n;++j)sum+=quota(q,n,j);assert(sum==q);}}
 for(unsigned mask=1;mask<32;++mask)for(size_t q=0;q<540;++q){size_t sum=0;for(unsigned i=0;i<5;++i)sum+=weightedQuota(q,mask,i);assert(sum==q);}
 for(size_t i=0;i<compositions.size();++i){Composition decoded{};assert(decodeComposition(encodeComposition(compositions[i]),decoded));assert(decoded==compositions[i]&&compositionId(decoded)==int(i+1));assert(!decodeComposition(encodeComposition(decoded)+",1",decoded));}
 Composition malformed{};assert(!decodeComposition("1,1,2",malformed));
 assert(densitySlots(10,50)==5&&advanceClock(2,.1f,0)==2&&advanceClock(2,.1f,200)>2.19f);
 assert(slotFade(0,1)==1&&slotFade(1,1)==0&&slotFade(1,1.5f)>.4f);
 assert(meteorEnvelope(0)==0&&meteorEnvelope(1)==0&&meteorEnvelope(.5f)==1);
 assert(auroraBand(0)==0&&auroraBand(1)==0&&auroraBand(.2f)>.9f);
 assert(qualityCount(10,5,.1f)==5&&qualityCount(5,10,.1f)<10);
 const auto near=placement(18,44,150),far=placement(90,220,400);
 assert(near.altitude==18&&near.radius==44&&near.size==1.5f);
 assert(far.radius==220&&far.size==4&&auroraBase(18,2)==30);
 const auto smooth=smoothPlacement(near,far,.1f,false);assert(smooth.radius>44&&smooth.radius<220&&smooth.altitude>18&&smooth.altitude<90);
 for(int n=1;n<=5;++n){const float a=volumeAlpha(.6f,n);assert(std::abs(1.f-std::pow(1.f-a,n)-.6f)<.0001f);}
 assert(nebulaLayers(48,8,3,5)==4&&nebulaLayers(24,8,3,5)==1&&nebulaLayers(3,8,1,5)==0);
 assert(nebulaDensity(0,0)==1&&nebulaDensity(1,0)==0&&nebulaDensity(0,1)<1);
 assert(skyVisibility(0)==1&&skyVisibility(2)<1&&skyVisibility(4)==0&&skyVisibility(5)==0);
 assert(curtainHeight(100,0,1)==32&&curtainAltitude(100,0,1)==44);
 for(int i=0;i<100;++i){auto z=shade(p,i%3,i*.01f);assert(hsv(z).s>.3f);assert(std::abs(curtainFold(i*.1f,3,0,64))<.2f);}
 std::vector<unsigned char> pixels(64*4);for(size_t i=0;i<pixels.size();i+=4){pixels[i]=220;pixels[i+1]=40;pixels[i+2]=70;pixels[i+3]=255;}
 assert(lm_oreui::extractWorldPalette(pixels)[0]=="#dc2846");
 for(size_t i=0;i<pixels.size();i+=4){pixels[i]=pixels[i+1]=pixels[i+2]=128;}
 assert(lm_oreui::extractWorldPalette(pixels)[0]=="#808080");
}
