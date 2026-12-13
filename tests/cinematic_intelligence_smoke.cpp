#include "../src/CinematicDirectorCore.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lyra_music_signal;
 FrameAge age;assert(age.update(10,40,1000)==40);assert(age.update(10,40,1300)==340);assert(age.update(10,40,1400)>350);
 age.invalidate();assert(age.update(10,10,1401)==1000);assert(age.update(11,20,1402)==20);
 Bus bus;bus.publish(.5f,.3f,.2f,.8f,.6f,120,.9f,1,1000);
 assert(bus.read().fresh(1000));assert(nextBeatMs(bus.read(),1000,5000)==-1);
 bus.publish(.5f,.3f,.2f,.8f,.6f,120,.9f,2,1200);
 auto s=bus.read();assert(nextBeatMs(s,1300,5000)==5400);
 assert(!s.fresh(1600));
 bus.publish(.5f,.3f,.2f,.8f,.6f,120,.9f,3,1400,-1.f,120);assert(bus.read().beatAt==1280);assert(nextBeatMs(bus.read(),1500,5000)==5280);
 bus.clear();assert(!bus.read().valid);Sample copied=s;assert(bus.tryRead(copied)&&!copied.valid);
 bus.publish(NAN,.3f,.2f,.8f,.6f,120,.9f,0,2000);assert(bus.read().bass==0);
 lyra_cine_smart::Cue c;c.elapsed=20000;c.trackDuration=100000;c.audioValid=true;c.energy=.2f;c.timed=true;c.next=21500;c.phraseEnd=20500;
 lyra_cine_intel::Story story;story.update(c,1000);assert(story.family(c)==2);
 auto p=lyra_cine_intel::plan(c,s,1300,2);assert(p.beat==20400&&p.lyric==21500&&p.phrase==20500);
 auto d=lyra_cine_intel::alignDuration(10250,p,s,c.elapsed);assert(d>=10250&&d<=10500);
 c.elapsed=1000;story.update(c,1100);assert(story.position==1000);
 c.elapsed=40000;c.energy=.95f;story.update(c,2000);assert(story.phase==lyra_cine_smart::Phase::Climax);
 c.audioValid=false;story.update(c,2100);assert(story.phase!=lyra_cine_smart::Phase::Climax);
 c.elapsed=2147483600;c.trackDuration=2147483647;c.next=2147483640;c.phraseEnd=-1;
 auto edge=lyra_cine_intel::plan(c,s,1300,2);assert(edge.lyric==2147483640&&edge.beat==-1);
 lyra_cine_intel::DirectorCore director;lyra_cine_intel::Settings settings;uint32_t directorSeed=31;
 c.elapsed=20000;c.trackDuration=100000;c.audioValid=true;c.energy=.2f;
 auto first=director.choose(directorSeed,c,s,1300,-1,settings);assert(first.shot>=0&&first.duration>=7500&&first.intelligent);
 settings.beatDelayMs=120;auto delayed=director.choose(directorSeed,c,s,1300,first.shot,settings);assert(delayed.timeline.beat==first.timeline.beat+120);
 c.elapsed=20000;c.trackDuration=100000;
 assert(director.endpointBeatHold(c,s,1300,0,250)==0);
 assert(director.endpointBeatHold(c,s,1300,200,250)==100);
 assert(director.endpointBeatHold(c,s,1300,200,50)==0);
 assert(director.endpointBeatHold(c,s,1600,200,250)==0);
 c.trackDuration=20050;assert(director.endpointBeatHold(c,s,1300,200,250)==0);c.trackDuration=100000;
 settings.entryOverhead=960;auto entry=director.choose(directorSeed,c,s,1300,first.shot,settings);assert(entry.duration>=7500);
 settings.group=2;auto manual=director.choose(directorSeed,c,s,1350,first.shot,settings);assert(lyra_cine::family(manual.shot)==1&&!manual.intelligent);
 director.resetStory();assert(director.phase()==lyra_cine_smart::Phase::Neutral);
 // Fresh director state after seek/pause must not immediately interrupt a path.
 lyra_cine_smart::Cue afterSeek{};afterSeek.elapsed=30000;afterSeek.trackDuration=100000;afterSeek.audioValid=true;afterSeek.energy=.95f;
 assert(director.earlyCut(afterSeek,5000,15000,30000,7)==-1);
 assert(director.earlyCut(afterSeek,5100,15100,30000,7)==-1);
 director.resetStory();
 assert(!lyra_cine_intel::DirectorCore::shouldAdvance(30000,20000,true));
 assert(!lyra_cine_intel::DirectorCore::shouldAdvance(19999,20000,false));
 assert(lyra_cine_intel::DirectorCore::shouldAdvance(20000,20000,false));
 settings.group=0;settings.audioAware=false;c.timed=false;c.vocal=false;c.energy=.99f;c.audioValid=true;
 auto silent=director.choose(directorSeed,c,s,1300,first.shot,settings);
 assert(silent.phase==lyra_cine_smart::Phase::Neutral&&silent.timeline.beat==-1);
 assert(lyra_cine_intel::motionSignature(5)==lyra_cine_intel::motionSignature(12));assert(lyra_cine_intel::motionSignature(7)!=lyra_cine_intel::motionSignature(15));
 using lyra_cine_intel::moodShotBias;
 using Phase=lyra_cine_intel::Phase;
 assert(moodShotBias(0,5,Phase::Build)==0.f);
 assert(moodShotBias(1,19,Phase::Quiet)>moodShotBias(1,23,Phase::Quiet));
 assert(moodShotBias(2,6,Phase::Climax)>0.f&&moodShotBias(2,6,Phase::Dense)==0.f);
 assert(moodShotBias(3,12,Phase::Instrumental)>0.f);
 assert(moodShotBias(4,5,Phase::Build)>0.f);
 assert(moodShotBias(5,23,Phase::Quiet)<0.f);
 lyra_cine_intel::ShotMemory memory;uint32_t seed=17;int last=-1;
 for(int i=0;i<200;++i){int shot=memory.select(seed,2,lyra_cine_smart::Phase::Intro,false,last);assert(shot>=0&&shot<lyra_cine::shotCount&&shot!=last);last=shot;}
}
