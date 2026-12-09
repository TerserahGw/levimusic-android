#include "../src/LyricsAnimation.hpp"
#include <cassert>
#include <cmath>
#include <limits>
int main(){
    using namespace lm_lyrics_animation;
    assert(styleFromInt(-1)==Style::Classic);
    assert(styleFromInt(99)==Style::Drift);
    for(auto style:{Style::Cinematic,Style::Drift}){
        const auto idle=sample(style,0,3,100,60,true),still=sample(style,0,3,100,60,false);
        assert(idle.lift==still.lift&&idle.tilt==still.tilt);
    }
    const auto classic=sample(Style::Classic,250,0,100,60,true);
    assert(classic.scale==1.f&&classic.lift==0.f&&classic.tilt==0.f&&classic.alpha==1.f);
    for(int s=0;s<=maxStyle;++s)for(int age=-100;age<=2000;age+=10){
        auto m=sample(styleFromInt(s),float(age),3,100,60,true);
        assert(std::isfinite(m.scale)&&std::isfinite(m.lift)&&std::isfinite(m.tilt));
        assert(m.scale>0.f&&m.alpha>=0.f&&m.alpha<=1.f);
    }
    auto editStart=sample(Style::Edit,0,0,100,60,true);
    auto editEnd=sample(Style::Edit,1000,0,100,60,true);
    assert(editStart.scale<1.f&&std::abs(editEnd.scale-1.f)<.001f);
    assert(sample(Style::Edit,100,0,200,60,true).alpha>sample(Style::Edit,100,0,50,60,true).alpha);
    assert(sample(Style::Cinematic,500,0,100,0,false).scale==1.f);
    assert(sample(Style::Cinematic,1000,0,100,60,false).tilt==0.f);
    assert(groupMotion(Style::Typewriter,0,1,100,60,true).alpha==0.f);
    assert(groupMotion(Style::Typewriter,200,1,100,60,true).alpha==1.f);
    assert(groupMotion(Style::Typewriter,0,0,100,60,true).alpha==1.f);
    assert(groupMotion(Style::Typewriter,50,1,100,60,true).alpha==0.f);
    assert(sample(Style::Edit,0,0,100,60,true).scale<.65f);
    assert(sample(Style::Edit,250,0,100,60,true).scale>1.15f);
    assert(sample(Style::Cinematic,0,0,100,60,true).lift<-.2f);
    assert(std::abs(groupMotion(Style::Wave,900,0,100,60,true).lift)>.05f);
    for(int s=0;s<=maxStyle;++s)for(int age=0;age<1000;age+=7)for(unsigned g=0;g<12;++g)
        assert(groupVisible(styleFromInt(s),float(age),g,100)==(groupMotion(styleFromInt(s),float(age),g,100,60,true).alpha>0.f));
    assert(groupMotion(Style::Wave,1000,1,100,0,true).lift==0.f);
    for(int entrance=0;entrance<6;++entrance)for(int idle=0;idle<5;++idle)for(int age=0;age<3000;age+=25){
        auto m=layered(entrance,idle,float(age),440,1800,100,100,2,.8f);
        assert(std::isfinite(m.scale)&&m.scale>0.f&&m.alpha>=0.f&&m.alpha<=1.f);
    }
    for(int style=0;style<5;++style){auto m=layeredExit(style,1.f,100,0);assert(m.alpha==0.f&&m.scale>0.f);}
    assert(directorBand(std::numeric_limits<float>::quiet_NaN())==1);
    assert(std::isfinite(layered(0,4,900,440,1800,100,100,0,std::numeric_limits<float>::quiet_NaN()).scale));
    assert(directorBand(.1f)==0&&directorBand(.5f)==1&&directorBand(.9f)==2);
    assert(directorBand(.31f,0)==0&&directorBand(.62f,2)==2);
    assert(direction(2,0).entrance==1&&direction(0,3).exit==3&&direction(2,2).idle==4);
    assert(discontinuity(1000,3000)&&!discontinuity(1000,1100));
    assert(karaokeWeight(99,100,200)==0.f);
    assert(karaokeWeight(100,100,200)==1.f);
    assert(karaokeWeight(200,100,200)<1.f);
    for(int e=0;e<6;++e)for(int age=-100;age<700;age+=5){auto w=timedWord(float(age),0,100,e,100);assert(w.scale>=.85f&&w.scale<=1.10f&&std::isfinite(w.lift)&&w.settled>=.83f&&w.settled<=1.f);}
    assert(timedWord(100,0,100,2,100).settled==1.f);
    assert(timedWord(300,0,100,2,100).settled<.85f);
    assert(timedWord(500,0,100,1,100).scale==1.f);
 {auto shortV=lm_lyrics_animation::expression(105,100,250,.6f,.4f);auto longV=lm_lyrics_animation::expression(600,100,1500,.6f,.4f);auto ended=lm_lyrics_animation::expression(1800,100,1500,.6f,.4f);assert(shortV.scale>1.f&&longV.glow>shortV.glow&&ended.scale==1.f&&ended.glow==0.f);}
}
