#include "../src/LyricsFlightDynamics.hpp"
#include <cassert>
struct V{float x=0,y=0,z=0;};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V operator*(V a,float n){return {a.x*n,a.y*n,a.z*n};}
int main(){
 using namespace lm_flight;
 assert(vertical(V{0,4.3f,0})&&vertical(V{0,-11,0})&&!vertical(V{0,1,32}));
 assert(activation(V{0,4.3f,0},4.3f,70,0,false,true)>.5f);
 assert(activation(V{0,4.3f,0},4.3f,70,0,false,false)==0);
 assert(std::abs(distance(31.8f,8,64,3)-27.44f)<.01f);
 assert(distance(80,8,64,3)==64);
 for(V v:{V{0,1,0},V{0,-1,0},V{0,0,1},V{.4f,-.6f,.8f}}){
    auto b=basis(v,V{1,0,0});assert(std::abs(projection(b.forward,b.right))<.001f);
    auto p=coneOffset(b,32,.8f,.6f,-.2f,22,60,20);
    const float z=projection(p,b.forward);
    assert(z>20&&z<32);
    assert(length(p-b.forward*z)<=z*std::tan(11.f*.0174532925f)+.001f);
 }
 const float low=lowPosture(V{0,-3,31.8f},V{0,.4f,0},0);
 assert(low>.9f&&lowPosture(V{0,4.3f,0},V{0,1.6f,0},0)==0);
 assert(perspective(V{0,.4f,0},V{},V{},V{0,0,1},low,0)==0);
 assert(perspective(V{0,.4f,-5},V{},V{},V{0,0,1},1,0)==1);
 assert(perspective(V{0,.4f,5},V{},V{},V{0,0,1},1,0)==2);
 auto s=safeLocal(V{8,50,-1},3,64,.1f,.1f);
 assert(s.z==3&&std::abs(s.x/s.z)<=.381f&&std::abs(s.y/s.z)<=.211f);
 assert(scaleAtDepth(32,2)==16);
 assert(lowPosture(V{0,0,12},V{0,1.6f,0},0)<.01f);
 assert(lowPosture(V{0,0,24},V{0,1.6f,0},0)<.01f);
 Composition<V> comp;
 auto a=comp.update({0,.13f,25},16,true,.75f);
 auto b=comp.update({0,-.13f,5},64,false,.75f);
 assert(b.y<a.y&&b.y>-.13f&&b.z<25&&b.z>5);
 auto near=packedLocal(V{.03f,.10f,8},-.3f,.12f,.1f,.75f,.5f,false);
 auto far=packedLocal(V{.03f,.10f,32},-.3f,.12f,.1f,.75f,.5f,false);
 assert(std::abs(near.x/near.z-far.x/far.z)<.0001f&&std::abs(near.y/near.z-far.y/far.z)<.0001f);
 assert(animationGain(1,64)>.72f&&animationGain(1,64)<.75f);assert(animationGain(1,16,100)==1.f);assert(animationGain(0,64)==1.f);
 assert(thirdPersonLowering(0,40,1)==0.f);
 assert(thirdPersonLowering(1,40,1)>.08f&&thirdPersonLowering(2,40,1)>.08f);
 assert(thirdPersonLowering(1,3,1)==0.f);
 auto step=smoothAngular(V{0,.1f,30},V{.2f,-.1f,4},64,.75f,.3f);
 assert(step.x>0&&step.x<.09f&&step.y>-.1f&&step.z>20&&step.z<30);
 auto slots=packFront({.8f,.5f,.6f,.3f},{.12f,.12f,.12f,.12f});
 assert(slots[0].x<0&&slots[1].x>0&&slots[0].y>slots[2].y);
 for(int mode=1;mode<=7;++mode){auto layout=packFront(std::vector<float>(8,.25f),std::vector<float>(8,.09f),mode,13);for(auto s:layout)assert(std::abs(s.x)>.20f&&std::abs(s.x)<.38f&&std::abs(s.y)<.26f&&s.scale>0);}
 for(int n=1;n<=8;++n){auto orbit=packFront(std::vector<float>(n,.25f),std::vector<float>(n,.09f),2,0);for(int i=0;i<n;++i)for(int j=0;j<i;++j)assert(std::abs(orbit[i].x-orbit[j].x)+std::abs(orbit[i].y-orbit[j].y)>.01f);}
 auto group=groupFit(-.65f,.45f,-.4f,.3f);assert(group.scale<1.f);assert(-.65f*group.scale+group.x>=-.381f&&.45f*group.scale+group.x<=.381f);assert(-.4f*group.scale+group.y>=-.231f&&.3f*group.scale+group.y<=.231f);assert(detailTier(0,55,5)==2&&detailTier(2,30,5)==1&&detailTier(1,20,5)==0);
 const auto fit=compositionFit(V{.07f,.11f,24},.85f,.7f,.7f,false);
 auto n=composedLocal(V{.07f,.11f,8},-.3f,.12f,.1f,fit,.3f);
 auto f=composedLocal(V{.07f,.11f,32},-.3f,.12f,.1f,fit,.3f);
 assert(std::abs(n.x/n.z-f.x/f.z)<.001f&&std::abs(n.y/n.z-f.y/f.z)<.001f);

 // A distant flight page must preserve angular separation. Test all views,
 // vertical flight and high-speed movement; no change to anchored mode.
 for(int view=0;view<3;++view)for(float speed:{4.f,18.f,45.f,80.f}){
     const auto a=spatialFit(V{0,0,5},1.8f,.19f,1.5f,0.f,.7f,view,speed,1.f);
     const auto b=spatialFit(V{0,0,60},1.8f,.19f,1.5f,0.f,.7f,view,speed,1.f);
     assert(b.x>.9f&&b.x>=a.x-.05f&&b.y>.9f);
     const auto vert=spatialFit(V{0,.10f,30},1.8f,.19f,1.5f,1.f,.7f,view,speed,1.f);
     assert(vert.y<=b.y&&vert.y>=.48f);
     auto left=composedLocal(V{0,0,60},-.30f,-.12f,spatialDepth(1,view,1.f,0.f),b,.78f);
     auto right=composedLocal(V{0,0,60},.30f,.12f,spatialDepth(2,view,1.f,0.f),b,.78f);
     assert(right.x/right.z-left.x/left.z>.54f);
     assert(std::abs(left.z-right.z)>.1f);
 }
 auto offset=spreadPlayerOffset(V{1,2,3},1.f,1.f);
 assert(offset.x>1.29f&&offset.y==2&&offset.z>3.89f);
 for(int view=0;view<3;++view){
     auto slow=spatialFit(V{0,0,24},2.f,.19f,1.5f,0.f,.7f,view,4.f,0.f);
     auto fast=spatialFit(V{0,0,24},2.f,.19f,1.5f,0.f,.7f,view,40.f,1.f);
     assert(fast.x>=slow.x&&fast.y>=slow.y&&fast.scale<=1.f);
 }
 auto wide=groupFit(-.40f,.40f,-.25f,.25f,.43f,.285f);
 assert(wide.scale>.98f);
    auto narrow=spatialFit(V{0,0,30},1.8f,.19f,1.5f,0.f,.7f,0,32.f,1.f,60);
    auto wideVertical=spatialFit(V{0,0,30},1.8f,.19f,1.5f,0.f,.7f,0,32.f,1.f,130);
    assert(wideVertical.y>narrow.y);
    auto closeFront=packFront(std::vector<float>(8,.25f),std::vector<float>(8,.25f),8,0,0);
    auto spacedFront=packFront(std::vector<float>(8,.25f),std::vector<float>(8,.25f),8,0,100);
    assert(spacedFront[0].scale<closeFront[0].scale);
 // Screen extents and near-plane fallback across mode/view/movement matrix.
 for(int mode=0;mode<5;++mode)for(int view=0;view<3;++view)for(int motion=0;motion<6;++motion)for(int turn=0;turn<2;++turn)for(int instrument=0;instrument<2;++instrument){
   const auto a=screenTarget(V{float(turn)*4.f-2.f,float(motion)*.7f,float(motion)-1.f},-.24f,.12f,5.f+view);
   assert(std::isfinite(a.x)&&std::isfinite(a.y)&&a.z>=1.2f);
   ScreenBounds b;b.add(a.x,a.y,.13f,.07f);b.add(.36f,-.2f,.15f,.08f);
   const auto fit=b.fit(.43f,.26f);
   assert(b.minX*fit.scale+fit.x>=-.431f&&b.maxX*fit.scale+fit.x<=.431f);
   assert(b.minY*fit.scale+fit.y>=-.261f&&b.maxY*fit.scale+fit.y<=.261f);
 }
}
