#include "../src/CosmeticRuntime.hpp"
#include <cassert>

int main(){
    using namespace lyra_cosmetic;
    static_assert(catalog.size()==4);
    std::string_view id,name;
    assert(splitKey("astralCrown.enabled",id,name));
    assert(id=="astralCrown"&&name=="enabled");
    assert(!splitKey("unknown.enabled",id,name));
    assert(!splitKey("astralCrown.enabled.extra",id,name));
    assert(validValue("enabled","true")&&!validValue("enabled","yes"));
    assert(validValue("scale","50")&&validValue("scale","160")&&!validValue("scale","161"));
    assert(validValue("offset","-100")&&!validValue("offset","-101"));
    assert(storageKey("lunarSpirit","glow")=="cos_lunarSpirit_glow");

    Anchor a; a.update({1,2,3},.5f,.016f);
    assert(a.ready&&a.value.x==1&&a.value.y==2&&a.value.z==3);
    a.update({2,2,3},.6f,.016f);
    assert(a.value.x>1&&a.value.x<2&&a.yaw>.5f&&a.yaw<.6f);
    a.update({100,0,0},0,.016f);
    assert(a.value.x==100&&a.value.y==0&&a.value.z==0);

    assert(posture(false,false)==Posture::Standing&&bodyHeight(Posture::Standing)>1.7f);
    assert(posture(true,false)==Posture::Gliding&&bodyHeight(Posture::Gliding)<1.f);
    assert(posture(false,true)==Posture::Swimming&&bodyHeight(Posture::Swimming)<bodyHeight(Posture::Gliding));
    Visibility fade;const float in=fade.update(true,.05f),out=fade.update(false,.05f);
    assert(in>0.f&&in<1.f&&out<in);
}
