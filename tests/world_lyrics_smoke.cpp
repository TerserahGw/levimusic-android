#include "../src/WorldLyrics3D.hpp"
#include <cassert>
namespace {
int originals=0,meshes=0,vertices=0,declared=0,batchVertices=0;
float maxChroma=0.f;
bool captureFlightVertices=false;
std::vector<lm_world3d::Vec3> flightVertices;
float shader[4]{.2f,.3f,.4f,.5f};
int environmentFixture=0;
void* regionFixture=nullptr;
void original(void*,void*,void*){++originals;}
void* fixtureBlockSource(void*){return regionFixture;}
bool fixtureWater(void*){return environmentFixture==2;}
bool fixtureSolid(void*,const lm_immersive::BlockPos& position){
    return environmentFixture==1&&(position.y>=67||std::abs(position.x)>=2||std::abs(position.z)>=2);
}
void begin(void*,void*,int mode,int count,int){assert(mode==1);declared=count;batchVertices=0;}
void color(void*,float r,float,float b,float){assert(shader[0]==1.f);maxChroma=std::max(maxChroma,std::abs(r-b));}
void vertex(void*,float x,float y,float z){assert(std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z));++vertices;++batchVertices;if(captureFlightVertices)flightVertices.push_back({x,y,z});}
void mesh(void*,void*,void* material,char*){assert(material);assert(batchVertices==declared);++meshes;}
}
int main(){
    using namespace lm_world3d;
    {
        lyra_sky::AtmosphereDirector director;
        for(int i=0;i<10;++i)director.update(4,false,true,.1f);
        assert(director.gain<.05f);
        for(int i=0;i<5;++i)director.update(0,false,true,.1f);
        assert(director.gain<.05f); // incomplete scans must not flash the sky
        for(int i=0;i<25;++i)director.update(0,false,true,.1f);
        assert(std::abs(director.gain-.65f)<.01f);
        for(int i=0;i<25;++i)director.update(1,false,true,.1f);
        assert(director.gain>.99f);
        for(int i=0;i<10;++i)director.update(1,true,true,.1f);
        assert(director.gain<.01f);
        lyra_sky::GroundFollow ground;
        for(int i=0;i<20;++i)ground.update(62.4f,64.06f,true,.1f);
        assert(std::abs(ground.y-64.06f)<.02f);
        for(int i=0;i<20;++i)ground.update(62.4f,1000.f,false,.1f);
        assert(std::abs(ground.y-62.4f)<.02f);
    }
    // Original fixtures explicitly cover the retained pre-migration/cinematic
    // reference path; the initialized ordinary renderer is tested below too.
    assert(!lyricScaleReady.load());
    lyricV3Enabled=false; // baseline Beta2 fixtures must exercise the original path
    assert(otherDistanceTenths==18&&otherHeightTenths==0&&
           otherVerticalRangeTenths==4&&otherFontPercent==140);
    assert(lyricHeightTenths==0&&lyricVerticalRangeTenths==2);
    assert(lyricScatterFov==60&&firstPlacement==0&&
           lyricTrailFollow&&lyricPalette==0);
    otherDistanceTenths=38;lyricDistanceMode=1;lyricDistanceFirst=22;lyricDistanceBack=38;lyricDistanceFront=38;otherHeightTenths=13;lyricTrailFollow=false;
    const std::vector<lm_timing::WordCue> sample{{21070,21307,"I"},
        {21307,21753,"wanna"},{21753,22304,"take"},{22304,22487,"you"}};
    assert(lm_timing::revealedText("I wanna take you",sample,21069).empty());
    assert(lm_timing::revealedText("I wanna take you",sample,21070)=="I");
    assert(lm_timing::revealedText("I wanna take you",sample,21500)=="I wanna");
    assert(lm_timing::revealedText("I wanna take you",sample,22487)=="I wanna take you");
    assert(lm_timing::revealedText("ordinary line",{},10)=="ordinary line");
    const std::vector<lm_timing::WordCue> japanese{{100,250,"夜"},{250,400,"に"},
        {400,600,"駆"},{600,800,"ける"}};
    assert(lm_timing::revealedText("夜に駆ける",japanese,100)=="夜");
    assert(lm_timing::sourceWordIndex(2,4,4)==2);
    assert(lm_timing::sourceWordIndex(2,4,8)==4);
    auto pixels=glyphs("HELLO 123");
    assert(!pixels.empty() && pixels.size()*20 < 50000);
    assert(latinDisplay("lirik") == "lirik");
    assert(latinDisplay("yomi \xe6\x97\xa5\xe6\x9c\xac") == "yomi ");
    assert(latinDisplay("\xe6\x97\xa5\xe6\x9c\xac").find('?')==std::string::npos);
    assert(!glyphs("lirik").empty());
    const auto block=bitmapMesh("HELLO");
    assert(block.blocky&&block.scale==.011f&&block.pixels.size()==glyphs("HELLO").size());
    const std::array<GlyphMesh,2> blockPair{bitmapMesh("ONE"),bitmapMesh("TWO")};
    const auto blockPhrase=joinTimedMeshes(blockPair,2,true);
    assert(blockPhrase.blocky&&blockPhrase.firstWord==2&&blockPhrase.wordCount==2);
    assert(blockPhrase.pixels.size()==blockPair[0].pixels.size()+blockPair[1].pixels.size());
    assert(matchesPattern({reinterpret_cast<const uint8_t*>("\xEE\x0F\x16\xFC"),4}, "EE 0F ? FC"));
    assert(!matchesPattern({reinterpret_cast<const uint8_t*>("\xEE\x0F\x16\xFC"),4}, "EE 0F 17 FC"));
    auto id=profiles[0].buildId;
    std::array<uint8_t,36> note{4,0,0,0,20,0,0,0,3,0,0,0,'G','N','U',0};
    auto hex=[](char c){return c>='0'&&c<='9'?c-'0':c-'a'+10;};
    for(size_t i=0;i<20;++i)note[16+i]=uint8_t(hex(id[i*2])*16+hex(id[i*2+1]));
    assert(matchesBuildId(note,id));
    note[17]^=1;assert(!matchesBuildId(note,id));
    // The enclosure probe resolves the live BlockSource from the actor's
    // Dimension, synchronously while its callback is still valid.
    alignas(8) std::array<char,0x300> actorFixture{},sourceFixture{};
    std::array<void*,15> dimensionVtable{};
    struct FakeDimension {void** vtable;std::array<char,0xC8> padding{};void* source{};}
        dimensionFixture{dimensionVtable.data()};
    dimensionVtable[14]=reinterpret_cast<void*>(&fixtureBlockSource);
    dimensionFixture.source=sourceFixture.data();
    auto* dimensionPointer=&dimensionFixture;
    std::memcpy(actorFixture.data()+0x1E0,&dimensionPointer,sizeof(dimensionPointer));
    std::array<uintptr_t,56> sourceVtable{};
    sourceVtable[0x1B8/sizeof(uintptr_t)]=reinterpret_cast<uintptr_t>(&fixtureSolid);
    const auto sourceTable=reinterpret_cast<uintptr_t>(sourceVtable.data());
    std::memcpy(sourceFixture.data(),&sourceTable,sizeof(sourceTable));
    regionFixture=sourceFixture.data();
    lm_immersive::supported=true;lm_immersive::isInWater=fixtureWater;
    lm_immersive::isSolid=fixtureSolid;
    lm_immersive::request(true);
    environmentFixture=1;
    auto probeTime=lm_immersive::nowMs()-1000;
    for(int i=0;i<8;++i)lm_immersive::observePlayer(actorFixture.data(),0,64,0,1,0,false,false,true,probeTime+i*100);
    assert(lm_immersive::snapshot().sampled>0);
    assert(lm_immersive::currentProbeState()==lm_immersive::ProbeState::Valid);
    assert(lm_immersive::current()==lm_immersive::Environment::Cave);
    environmentFixture=2;
    // A one-tick contact must not activate underwater visuals. Confirm
    // sustained contact using three independent water samples.
    for(int i=0;i<2;++i){
        lm_immersive::observePlayer(actorFixture.data(),0,64,0,1,0,false,false,true,probeTime+800+i*100);
        assert(!lm_immersive::snapshot(0,1,probeTime+800+i*100).inWater);
    }
    lm_immersive::observePlayer(actorFixture.data(),0,64,0,1,0,false,false,true,probeTime+1000);
    assert(lm_immersive::snapshot(0,1,probeTime+1000).inWater);
    environmentFixture=0;
    for(int i=0;i<10;++i)lm_immersive::observePlayer(actorFixture.data(),0,64,0,2,0,false,false,true,probeTime+1000+i*100);
    const auto empty=lm_immersive::snapshot(0,2,probeTime+1900);
    assert(empty.terrain.kind==lyra_terrain::Kind::Unknown);
    assert(lm_immersive::snapshot(0,1,probeTime+1900).sampled==0);
    assert(lm_immersive::snapshot(0,2,probeTime+4500).sampled==0);
    dimensionFixture.source=nullptr;
    lm_immersive::observePlayer(actorFixture.data(),0,64,0,2,0,false,false,true,probeTime+2500);
    assert(lm_immersive::snapshot(0,2,probeTime+2500).sampled==0);
    dimensionFixture.source=reinterpret_cast<void*>(0x20000);
    assert(lm_immersive::playerRegion(actorFixture.data())==nullptr);
    dimensionFixture.source=sourceFixture.data();
    lm_immersive::observePlayer(actorFixture.data(),0,64,0,0,0,false,false,false,probeTime+2600);
    assert(lm_immersive::snapshot(0,2,probeTime+2600).sampled==0);
    lm_immersive::request(false);
    // The actual detour submits local world glyphs once, restores game color,
    // and leaves Minecraft's original world-render call intact.
    profile=&profiles[0];originalRender=original;
    tessBegin=begin;tessColor=color;tessVertex=vertex;renderMesh=mesh;
    material=std::make_shared<int>(1);
    alignas(8) std::array<char,0x900> player{},rendererPlayer{},renderer{},screen{};
    alignas(8) std::array<char,128> tess{};
    auto ptr=[](char* base,size_t off,auto value){std::memcpy(base+off,&value,sizeof(value));};
    auto rp=rendererPlayer.data();auto t=tess.data();auto holder=shader;
    ptr(renderer.data(),profile->rendererPlayer,rp);
    ptr(screen.data(),profile->tessellator,t);
    ptr(screen.data(),0x30,holder);
    Vec3 cam{100.f,67.f,200.f};ptr(rp,profile->camera,cam);
    pose={0.f,35.f,reinterpret_cast<uintptr_t>(player.data()),0x2345678,nowMs(),{100.f,65.f,200.f}};
    enabled=true;installed=true;publish("HELLO WORLD",0,4000,0,true);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(originals==1&&meshes==1&&vertices==declared&&declared>0);
    assert(shader[0]==.2f&&shader[1]==.3f&&shader[2]==.4f&&shader[3]==.5f);
    assert(active());
    assert(scene.panels.size()==2);
    const auto anchor=scene.panels.front().anchor,right=scene.panels.front().right;
    lyricScatterFov=0;
    auto first=lyricAnchor(pose,cam,47,false);
    auto thirdNarrow=lyricAnchor(pose,{100.f,68.f,196.f},47,true);
    lyricScatterFov=140;
    auto firstWide=lyricAnchor(pose,cam,47,false);
    assert(magnitude2(first-firstWide)>.01f);
    auto third=lyricAnchor(pose,{100.f,68.f,196.f},47,true);
    assert(magnitude2(third-thirdNarrow)<.0001f);
    assert(magnitude2(third-pose.position)>magnitude2(firstWide-pose.position));
    otherDistanceTenths=52;lyricDistanceBack=52;lyricDistanceFront=52;
    auto farther=lyricAnchor(pose,{100.f,68.f,196.f},47,true);
    assert(magnitude2(farther-third)>1.f);
    assert(magnitude2(lyricAnchor(pose,cam,47,false)-firstWide)<.0001f);
    otherDistanceTenths=38;lyricDistanceBack=38;lyricDistanceFront=38;
    otherHeightTenths=25;
    assert(std::abs(lyricAnchor(pose,{100.f,68.f,196.f},47,true).y-third.y-1.2f)<.001f);
    assert(magnitude2(lyricAnchor(pose,cam,47,false)-firstWide)<.0001f);
    otherHeightTenths=13;
    auto orbitBase=lyricAnchor(pose,{100.f,68.f,196.f},79,true);
    auto firstOrbit=orbitAnchor(pose,orbitBase,0,8);
    auto lastOrbit=orbitAnchor(pose,orbitBase,7,8);
    assert(magnitude2(lastOrbit-firstOrbit)>9.f);
    for(size_t i=1;i<8;++i){
        auto a=orbitAnchor(pose,orbitBase,i-1,8)-pose.position;
        auto b=orbitAnchor(pose,orbitBase,i,8)-pose.position;
        assert(a.x*b.z-a.z*b.x>0.f); // reading order travels around the player
        assert(magnitude2(a-b)>1.f);
        assert(std::abs(std::hypot(b.x,b.z)-3.8f)<.001f);
    }
    for(int mode=1;mode<=2;++mode){
        auto a=scatteredAnchor(pose,orbitBase,0,8,mode,79);
        auto b=scatteredAnchor(pose,orbitBase,4,8,mode,79);
        assert(magnitude2(a-b)>25.f); // opposite sectors, not a tight cluster
        assert(magnitude2(scatteredAnchor(pose,orbitBase,2,8,mode,79)-
                          scatteredAnchor(pose,orbitBase,2,8,mode,79))<.0001f);
    }
    auto fan=firstFanAnchor(pose,firstWide,0,6);
    assert(magnitude2(fan-firstWide)>.1f);
    lyricVerticalRangeTenths=0;
    auto levelAnchor=lyricAnchor(pose,cam,47,false);
    lyricVerticalRangeTenths=15;
    auto variedAnchor=lyricAnchor(pose,cam,47,false);
    assert(std::abs(variedAnchor.y-levelAnchor.y)<=1.5001f);
    assert(std::abs(variedAnchor.y-levelAnchor.y)>.001f);
    lyricVerticalRangeTenths=8;
    assert(splitLyric("One long lyric line that should appear across different parts").size()>=4);
    const auto scriptParts=splitUnicodeLyric("夜に駆ける 한국어 مرحبا Привет");
    assert(scriptParts.size()==5);
    assert(scriptParts[2]=="한국어"&&scriptParts[3]=="مرحبا"&&scriptParts[4]=="Привет");
    auto wrapped=splitUnicodeLyric("あいうえおかきくけこさしすせそ");
    assert(wrapped.size()==5);
    const auto punct=splitUnicodeLyric("君の名前、忘れない。");
    assert(punct.size()>1);std::string restored;for(const auto& part:punct)restored+=part;
    assert(restored=="君の名前、忘れない。");
    assert(lm_lyrics_glyphs::independentRun("君、名前。"));
    assert(!lm_lyrics_glyphs::independentRun("が"));
    assert(splitUnicodeLyric("君とLove歌う",2)==std::vector<std::string>({"君と","Love","歌う"}));
    assert(splitUnicodeLyric("がきく",1)==std::vector<std::string>({"が","き","く"}));
    assert(splitUnicodeLyric("夜🎵に駆ける",1)==std::vector<std::string>({"夜🎵に駆ける"}));
    auto many=splitUnicodeLyric(std::string(40,'a')+" "+std::string("あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみむめも")+" tail",1);
    assert(many.size()==37&&many.back()=="tail"); // Beta5 cap 64: no 32 lump
    std::string rejoined;for(const auto& part:wrapped)rejoined+=part;
    assert(rejoined=="あいうえおかきくけこさしすせそ");
    assert(unicodeParts("夜に駆ける",japanese).size()==4);
    assert(unicodeParts("夜に駆ける",{},1).size()==5);
    assert(unicodeParts("one two three four",{},3,2,false)==std::vector<std::string>({"one two","three four"}));
    assert(unicodeParts("one two, three four",{},3,4,true)==std::vector<std::string>({"one two,","three four"}));
    assert(!timedGroups("夜に駆ける",japanese,4,true).empty()); // exact token grouping retains authentic source indices
    assert(unicodeParts("مرحبا",{},1,4,true).size()==1);
    const std::vector<lm_timing::WordCue> groupCues{{100,400,"one"},{400,800,"two"},{800,1200,"three"}};
    const auto groupPlan=timedGroups("one two three",groupCues,2,false);
    assert(groupPlan.size()==2&&groupPlan[0].first==0&&groupPlan[0].tokens.size()==2&&groupPlan[1].first==2);
    assert(lm_lyrics_glyphs::phraseBoundary("名前、")&&lm_lyrics_glyphs::phraseBoundary("좋아！")&&!lm_lyrics_glyphs::phraseBoundary("don't"));
    const std::vector<lm_timing::WordCue> pauseCues{{100,300,"one"},{700,900,"two"},{900,1100,"three"}};
    const auto pausePlan=timedGroups("one two three",pauseCues,4,true);
    assert(pausePlan.size()==2&&pausePlan[0].tokens.size()==1&&pausePlan[1].first==1);
    const auto jpPlan=timedGroups("夜に駆ける",japanese,2,false);
    assert(jpPlan.size()==2&&jpPlan[0].tokens.size()==2);
    std::array<GlyphMesh,2> sourceMeshes;
    for(auto& mesh:sourceMeshes){mesh.width=10;mesh.pixels.push_back({0,0,0,255});}
    const auto joined=joinTimedMeshes(sourceMeshes,0,true);
    assert(joined.pixels.size()==2&&joined.pixels[0].word==0&&joined.pixels[1].word==1&&joined.width>20);
    Panel grouped;grouped.explicitWordMap=true;grouped.sourceWord=0;grouped.wordCount=2;
    assert(timedWordAlpha(grouped,groupCues,3,300,0,0)>0&&timedWordAlpha(grouped,groupCues,3,300,0,1)==0);
    assert(timedWordAlpha(grouped,groupCues,3,650,1,1)>0);
    std::array<uint8_t,49> mask{};mask[24]=255;
    auto crisp=rasterMesh(mask,7,7,4,1);
    assert(crisp.pixels.size()==1&&crisp.outline.size()==24);
    for(const auto& edge:crisp.outline)
        assert(edge.x!=crisp.pixels[0].x||edge.y!=crisp.pixels[0].y);
    assert(panelClearance({0,0,2},.6f,{0,0,0},{.08f,0,2},.6f)<1.f);
    assert(panelClearance({0,.8f,2},.6f,{0,0,0},{0,0,2},.6f)>1.f);
    lyricPalette=3;
    assert(lyricTint(0,0)!=lyricTint(1,0));
    lyricPalette=1;
    assert(splitUnicodeLyric("Sebagainya")==std::vector<std::string>{"Sebagainya"});
    assert(splitTimedLyric("Sebagainya")==std::vector<std::string>{"Sebagainya"});
    auto longWord=splitLyric("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMN");
    assert(longWord.size()==1&&longWord[0]=="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMN");
    auto firstPanel=layoutAnchor({0,0,0},{1,0,0},0,8,.9f);
    auto secondPanel=layoutAnchor({0,0,0},{1,0,0},1,8,.9f);
    auto fifthPanel=layoutAnchor({0,0,0},{1,0,0},4,8,.9f);
    assert(firstPanel.x<secondPanel.x&&firstPanel.y>fifthPanel.y);
    assert(cueFade(0,0,4000)==cueFade(3800,0,4000));
    assert(cueFade(4000,0,4000)==1.f);
    assert(cueFade(4700,0,4000)==0.f);
    assert(transitionFade(1000,1080,0,100)==1.f);
    assert(transitionFade(1300,1080,0,100)<transitionFade(1300,1080,3,100));
    assert(transitionFade(2000,1080,0,100)==0.f);
    assert(riseForProgress(0.f)==0.f);
    assert(riseForProgress(.5f)>0.f&&riseForProgress(.5f)<riseForProgress(1.f));
    assert(riseForProgress(1.f)<.7f);
    const float corrected=advanceCueClock(700.f,620.f,16.f,true);
    assert(corrected>700.f&&corrected<716.f); // correction cannot jerk backward
    assert(advanceCueClock(700.f,2500.f,16.f,true)==2500.f); // deliberate seek
    assert(advanceCueClock(700.f,1000.f,16.f,false)==1000.f); // paused seek
    assert(!shouldReveal(100,100,true,false));
    assert(shouldReveal(100,100,true,true));
    assert(shouldReveal(341,100,true,false));
    int white=0;
    for(int i=0;i<20;++i)if(lyricTint(i,0)==std::array<float,3>{1.f,1.f,1.f})++white;
    assert(white>=16);
    cam.x+=1.f;ptr(rp,profile->camera,cam);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(meshes==2&&scene.panels.front().anchor.x==anchor.x&&scene.panels.front().right.x==right.x);
    pose.position.x+=1.f;
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(meshes==3&&std::abs(scene.panels.front().anchor.x-anchor.x)<.001f);
    pose.pitch=60.f;
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(meshes==4&&std::abs(scene.panels.front().anchor.y-anchor.y)<.001f);
    publish("NEXT LINE HAS MANY WORDS TO SPLIT INTO PARTS",0,5000,300,true);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(meshes==5&&scene.panels.size()>1&&magnitude2(scene.panels.front().anchor-anchor)>.1f);
    assert(scene.panels[1].born-scene.panels[0].born>0);
    assert(magnitude2(scene.panels[0].anchor-scene.panels[1].anchor)>.1f);
    assert(!scene.previous.empty()&&scene.previousUntil>nowMs());
    assert(scene.previousFadeStart>nowMs());
    assert(scene.previous[0].transitionAlpha>0.f);
    assert(scene.previous[0].transitionAlpha<=scene.previous[0].visibleAlpha);
    for(size_t i=1;i<scene.panels.size();++i)
        assert(magnitude2(scene.panels[i].anchor-scene.panels[i-1].anchor)>.1f);
    // A new line in another camera mode uses its own font and orbit layout.
    cam={100.f,68.f,196.f};ptr(rp,profile->camera,cam);
    otherFontPercent=140;
    publish("THIS LINE SPLITS INTO SEVERAL ORDERED PARTS AROUND THE PLAYER",0,5000,600,true);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.panels.size()>4&&scene.panels[0].fontPercent==140);
    for(size_t i=1;i<scene.panels.size();++i)
        assert(magnitude2(scene.panels[i].anchor-scene.panels[i-1].anchor)>1.f);
    otherFontPercent=115;
    lyricTrailFollow=true;
    auto trail=scene.panels.front().anchor;
    scene.filteredPlayer=scene.panels.front().spawnPlayer;
    auto filtered=scene.filteredPlayer;
    pose.position.x=filtered.x+2.f;
    scene.lastFrame=nowMs()-100;
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.panels.front().anchor.x==trail.x);
    assert(scene.filteredPlayer.x>filtered.x&&scene.filteredPlayer.x<pose.position.x);
    assert(scene.panels.front().visualAnchor.x>trail.x&&
           scene.panels.front().visualAnchor.x<trail.x+2.f);
    assert(scene.panels.front().visualLift>0.f&&scene.panels.front().visualLift<.7f);
    lyricTrailFollow=false;
    experimentalBeats=true;beatStrength=.8f;beatUpdated=nowMs();
    scene.panels[1].born=nowMs();scene.panels[1].partIndex=4;
    beatPulseSerial=1;beatPulseTime=nowMs();
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(meshes==8&&declared>0&&maxChroma>.1f);
    assert(scene.panels[1].appeared>0&&scene.panels[1].entryStrength>.4f);
    experimentalBeats=false;
    publish("");
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(meshes==9&&!scene.previous.empty());
    scene.previousUntil=nowMs()-1;
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(meshes==9);
    enabled=false;renderHook(renderer.data(),screen.data(),nullptr);
    assert(originals==11&&meshes==9);
    enabled=true;
    publish("FADE TEST",0,1000,500,true);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(!scene.panels.empty()&&scene.panels.front().visibleAlpha>0.f);
    publish("FADE TEST",0,1000,3000,true); // same lyric, now fully faded
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.panels.front().visibleAlpha==0.f);
    publish("NEW CUE",3000,5000,3000,true);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(!scene.previous.empty()&&scene.previous.front().transitionAlpha==0.f);
    scene=Scene{};
    pose.position={100.f,65.f,200.f};pose.yaw=0.f;pose.time=nowMs();
    cam={100.f,66.6f,200.f};ptr(rp,profile->camera,cam);
    const std::vector<lm_timing::WordCue> timed{{1000,1300,"I"},
        {1300,1800,"wanna"},{1800,2500,"care"}};
    publish("I wanna care",1000,2500,1000,false,timed);
    renderHook(renderer.data(),screen.data(),nullptr);
    const int firstWordVertices=declared;
    const auto firstWordAnchor=scene.panels.front().anchor;
    const auto prematureSecondAnchor=scene.panels[1].anchor;
    assert(firstWordVertices>0&&scene.words.size()==3);
    pose.yaw=90.f;pose.time=nowMs();
    publish("I wanna care",1000,2500,1400,false,timed);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(declared>firstWordVertices);
    assert(scene.panels.front().anchor.x==firstWordAnchor.x);
    assert(scene.panels[1].anchor.x<pose.position.x-.7f);
    assert(magnitude2(scene.panels[1].anchor-prematureSecondAnchor)>.1f);
    const auto secondFacing=scene.panels[1].facing;
    pose.yaw=180.f;pose.time=nowMs();
    publish("I wanna care",1000,2500,2000,false,timed);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(declared>firstWordVertices);
    assert(scene.panels[2].anchor.z<pose.position.z-.5f);
    assert(scene.panels[1].facing.x==secondFacing.x);
    const auto oldCue=scene.serial;
    publish("I wanna care",3000,4500,3000,false,timed);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.serial!=oldCue); // repeated line with a new timestamp
    scene=Scene{};
    cam={100.f,68.f,196.f};ptr(rp,profile->camera,cam);
    pose.time=nowMs();
    publish("I wanna care",1000,2500,1000,false,timed);
    renderHook(renderer.data(),screen.data(),nullptr);
    const auto thirdFirst=scene.panels.front().anchor;
    cam={104.f,68.f,200.f};ptr(rp,profile->camera,cam);
    pose.time=nowMs();
    publish("I wanna care",1000,2500,1400,false,timed);
    renderHook(renderer.data(),screen.data(),nullptr);
    const auto newRay=normalized(scene.panels[1].anchor-cam);
    const auto gaze=normalized(pose.position+Vec3{0,1.6f,0}-cam);
    assert(newRay.x*gaze.x+newRay.y*gaze.y+newRay.z*gaze.z>.4f);
    assert(scene.panels.front().anchor.x==thirdFirst.x);
    const std::vector<lm_timing::WordCue> cjkWords{{5000,5350,"夜"},
        {5350,5700,"に"},{5700,6300,"駆け"},{6300,6800,"る"}};
    const auto exactCjk=unicodeParts("夜に駆ける",cjkWords);
    assert(exactCjk.size()==4&&exactCjk[0]=="夜"&&exactCjk[2]=="駆け");
    const auto punctuatedCjk=unicodeParts("夜に、駆ける",cjkWords);
    assert(punctuatedCjk.size()==4&&punctuatedCjk[0]=="夜"&&
           punctuatedCjk[1]=="に"&&punctuatedCjk[2]=="、駆け"&&
           punctuatedCjk[3]=="る");
    std::string rebuiltCjk;for(const auto& part:punctuatedCjk)rebuiltCjk+=part;
    assert(rebuiltCjk=="夜に、駆ける");
    assert(lm_timing::revealedText("夜に、駆ける",cjkWords,5350)=="夜に");
    assert(lm_timing::revealedText("夜に、駆ける",cjkWords,5700)=="夜に、駆け");
    const std::vector<lm_timing::WordCue> mismatchedCjk{{5000,5500,"yoru"},
        {5500,6000,"ni"},{6000,6500,"kakeru"}};
    assert(unicodeParts("夜に駆ける",mismatchedCjk)==splitUnicodeLyric("夜に駆ける"));
    scene=Scene{};
    std::vector<GlyphMesh> unicodeMesh;
    for(size_t i=0;i<splitUnicodeLyric("夜に駆ける 한국어").size();++i){
        GlyphMesh m;m.width=20;m.scale=.016f;
        m.pixels.push_back({0,0,0,180});
        unicodeMesh.push_back(m);
    }
    cam={100.f,66.6f,200.f};ptr(rp,profile->camera,cam);
    publish("夜に駆ける 한국어",5000,8000,5000,false,{},unicodeMesh,0);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.panels.size()==unicodeMesh.size());
    assert(scene.panels.front().pixels.front().coverage==180);
    assert(scene.panels.front().pixelScale==.016f);
    scene=Scene{};pose.time=nowMs();
    std::vector<GlyphMesh> cjkMeshes(exactCjk.size());
    for(auto& mesh:cjkMeshes){mesh.width=12;mesh.scale=.016f;mesh.pixels.push_back({0,0,0,255});}
    publish("夜に駆ける",5000,7000,5000,false,cjkWords,cjkMeshes,0);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.panels.size()==4&&scene.panels[0].sourceWord==0&&
           scene.panels[1].sourceWord==1&&scene.panels[1].appeared==0);
    publish("夜に駆ける",5000,7000,5900,false,cjkWords,cjkMeshes,0);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.panels[1].appeared>0&&scene.panels[2].appeared>0&&scene.panels[3].appeared==0);
    scene=Scene{};
    pose.time=nowMs();
    const std::vector<lm_timing::WordCue> fadeWords{{100,200,"one"},
        {200,300,"two"},{300,400,"three"},{400,500,"four"},{500,900,"five"}};
    std::vector<GlyphMesh> fadeMeshes(5);
    for(auto& part:fadeMeshes){part.width=12;part.pixels.push_back({0,0,0,255});}
    publish("one two three four five",100,2000,100,false,fadeWords,fadeMeshes);
    renderHook(renderer.data(),screen.data(),nullptr);
    publish("one two three four five",100,2000,1000,false,fadeWords,fadeMeshes);
    renderHook(renderer.data(),screen.data(),nullptr);
    publish("next",1200,3000,1200,false);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.previous.size()==5);
    assert(scene.previous.front().transitionWords[0]==0.f);
    assert(scene.previous.back().transitionWords[0]>0.f);
    lyricTrailFollow=true;
    const auto frozenExit=scene.previous.back().visualAnchor;
    pose.position.x+=1.5f;pose.time=nowMs();scene.lastFrame=nowMs()-100;
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.previous.back().visualAnchor.x==frozenExit.x&&
           scene.previous.back().visualAnchor.y==frozenExit.y&&
           scene.previous.back().visualAnchor.z==frozenExit.z);
    lyricTrailFollow=false;
    scene=Scene{};pose.time=nowMs();
    publish("ORIGINAL",0,4000,100,true,{}, {},0,"romanized reading");
    renderHook(renderer.data(),screen.data(),nullptr);
    bool foundReading=false;
    for(const auto& panel:scene.panels)if(panel.reading){
        foundReading=true;assert(panel.fontPercent<lyricFontPercent.load());
    }
    assert(foundReading);
    // All six styles exercise the actual native draw callback with fake bindings.
    // The fixture verifies the emitted vertex count matches tessBegin exactly.
    for(int style=0;style<=lm_lyrics_animation::maxStyle;++style){
        lyricAnimationStyle=style;
        scene=Scene{};pose.time=nowMs();
        const auto before=meshes;
        publish("HELLO",1000,5000,1100,false,{}, {},0,{},"track A");
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(meshes>before&&!scene.panels.empty());
        const float age=scene.panels.front().animationAge;
        pose.time=nowMs();
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(scene.panels.front().animationAge==age);
        const auto epoch=scene.explicitEpoch;
        notifySeek();
        publish("HELLO",1000,5000,1200,false,{}, {},0,{},"track A");
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(scene.explicitEpoch!=epoch&&scene.previous.empty());
        GlyphMesh noteMesh;noteMesh.width=12;noteMesh.pixels.push_back({0,0,0,255});
        const std::array<GlyphMesh,1> noteMeshes{noteMesh};
        publish("♪",2000,5000,2000,false,{},noteMeshes,0,{},"track A",true);
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(!scene.previous.empty());
        assert(scene.explicitEpoch!=epoch); // normal instrumental boundary is not a seek
        const auto instrumentalEpoch=scene.explicitEpoch;
        publish("VOCAL",2200,5000,2200,false,{}, {},0,{},"track A",false);
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(scene.explicitEpoch==instrumentalEpoch&&!scene.previous.empty());
        publish("NEW",3000,6000,3000,false,{}, {},0,{},"track B");
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(scene.previous.empty());
    }
    // A paused transition remains frozen, and toggling effects cannot revive it.
    lyricAnimationStyle=int(lm_lyrics_animation::Style::Cinematic);
    lyricExitAnimation=true;lyricSmoothTransition=true;
    scene=Scene{};pose.time=nowMs();
    publish("ONE",1000,5000,1200,false,{}, {},0,{},"pause fixture");
    renderHook(renderer.data(),screen.data(),nullptr);
    publish("TWO",1300,5000,1300,false,{}, {},0,{},"pause fixture");
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(!scene.previous.empty());
    const auto fadeAt=scene.previousFadeStart;
    scene.lastFrame=nowMs()-200;
    pose.time=nowMs();
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.previousFadeStart>=fadeAt+190);
    lyricExitAnimation=false;
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.previous.empty());
    lyricExitAnimation=true;
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.previous.empty());
    lyricAnimationStyle=0;
    const std::array<float,3> widths{10.f,10.f,10.f};
    const auto ends=lm_lyrics_glyphs::boundaries(widths,8.f);
    assert(ends.size()==2&&lm_lyrics_glyphs::groupAt(9.f,ends)==0&&lm_lyrics_glyphs::groupAt(24.f,ends)==1);
    assert(lm_lyrics_glyphs::independentRun("夜に駆")&&!lm_lyrics_glyphs::independentRun("fi")&&!lm_lyrics_glyphs::independentRun("á"));
    std::vector<uint8_t> raster(40*8,255);
    auto indexedRaster=rasterMesh(raster,40,8,8,2,ends);
    assert(std::any_of(indexedRaster.pixels.begin(),indexedRaster.pixels.end(),[](const Pixel& p){return p.group==2;}));
    // Typewriter actually emits fewer vertices before subsequent glyph groups reveal.
    lyricAnimationStyle=int(lm_lyrics_animation::Style::Typewriter);
    scene=Scene{};pose.time=nowMs();
    GlyphMesh typed;typed.width=20;typed.pixels={{0,0,0,255,0},{3,0,0,255,1},{6,0,0,255,2}};
    const std::array<GlyphMesh,1> typedMeshes{typed};
    publish("ABC",0,4000,100,false,{},typedMeshes,0,{},"typewriter fixture");
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(declared==4);
    publish("ABC",0,4000,450,false,{},typedMeshes,0,{},"typewriter fixture");
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(declared==12);
    lyricAnimationStyle=0;
    // All effects combined must preserve the tessellator vertex-count contract.
    lyricFxGlow=true;lyricFxSplit=true;lyricFxParticles=true;lyricFxTrail=true;lyricFxColorMode=2;
    scene=Scene{};pose.time=nowMs();
    publish("EFFECTS",0,5000,1000,false,{}, {},0,{},"fx fixture");
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(!scene.panels.empty()&&scene.panels.front().fxMask!=0&&scene.panels.front().fxParticles>0);
    assert(scene.panels.front().blocky);
    assert(declared<=32000*4);
    auto& fxPanel=scene.panels.front();
    fxPanel.trailReady=true;fxPanel.trailStamp=nowMs();
    fxPanel.trailPrevious=fxPanel.visualAnchor+Vec3{.2f,0,0};
    renderHook(renderer.data(),screen.data(),nullptr);
    assert((scene.panels.front().fxMask&lm_lyrics_fx::Trail)!=0);
    for(int style=1;style<=lm_lyrics_animation::maxStyle;++style){
        lyricAnimationStyle=style;pose.time=nowMs();
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(declared<=32000*4);
    }
    lyricAnimationStyle=0;
    lyricFxGlow=false;lyricFxSplit=false;lyricFxParticles=false;lyricFxTrail=false;lyricFxColorMode=0;
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.panels.front().fxMask==0&&scene.panels.front().fxParticles==0);
    using namespace lm_lyrics_placement;
    for(int mode=1;mode<=7;++mode){
        lyricLayoutMode=mode;lyricTrackingMode=0;scene=Scene{};pose.time=nowMs();
        publish("ONE TWO THREE FOUR",0,5000,900,false,{}, {},0,{},"placement fixture");
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(scene.panels.size()>1);
        for(const auto& p:scene.panels){
            assert(p.layoutMode==mode&&std::isfinite(p.anchor.x)&&std::isfinite(p.anchor.y)&&std::isfinite(p.anchor.z));
        }
    }
    // A live setting change must move the same cue without another publish.
    lyricLayoutMode=1;scene=Scene{};pose.time=nowMs();
    publish("ONE TWO THREE FOUR",0,5000,900,false,{}, {},0,{},"live layout fixture");
    renderHook(renderer.data(),screen.data(),nullptr);
    auto scatterAnchor=scene.panels.front().cameraLocal;
    const auto cueSerial=scene.serial;
    lyricLayoutMode=5;pose.time=nowMs();
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.serial==cueSerial&&scene.panels.front().layoutMode==5);
    assert(magnitude2(scene.panels.front().cameraLocal-scatterAnchor)>.01f);
    lyricLayoutMode=4;scene=Scene{};pose.time=nowMs();
    publish("ONE TWO THREE FOUR",0,5000,900,false,{}, {},0,{},"stack fixture");
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(std::abs(scene.panels[0].cameraLocal.x-scene.panels[1].cameraLocal.x)<.001f);
    assert(std::abs(scene.panels[0].cameraLocal.z-scene.panels[1].cameraLocal.z)<.001f);
    assert(scene.panels[0].cameraLocal.y>scene.panels[1].cameraLocal.y);
    lyricLayoutMode=7;lyricTrackingMode=3;scene=Scene{};pose.time=nowMs();
    publish("ANCHOR TEST",0,5000,1000,false,{}, {},0,{},"tracking fixture");
    renderHook(renderer.data(),screen.data(),nullptr);
    const auto fixed=scene.panels.front().visualAnchor;
    pose.position.x+=.25f;pose.time=nowMs();scene.lastFrame=nowMs()-100;
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(magnitude2(scene.panels.front().visualAnchor-fixed)<.0001f);
    lyricTrackingMode=1;scene.lastFrame=nowMs()-100;pose.time=nowMs();
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(magnitude2(scene.panels.front().visualAnchor-fixed)>.0001f);
    lyricLayoutMode=0;lyricTrackingMode=0;
    assert(exitFade(0)==1.f&&exitFade(620)==0.f&&exitFade(310)>.49f);
    // Camera-local roundtrip preserves pitch/yaw projection including third-person camera motion.
    Pose pitched=pose;pitched.pitch=45.f;pitched.yaw=90.f;
    auto firstBasis=cameraBasis(pitched,pitched.position+Vec3{0,1.6f,0});
    const Vec3 local{.5f,.3f,2.f};
    assert(magnitude2(cameraLocal(firstBasis,cameraWorld(firstBasis,local))-local)<.0001f);
    auto thirdBasis=cameraBasis(pitched,pitched.position+Vec3{0,4.8f,-4.f});
    assert(magnitude2(cameraLocal(thirdBasis,cameraWorld(thirdBasis,local))-local)<.0001f);
    auto measured=lm_lyrics_visualizer::decode("1000,0,0,0,0,0,0,0,0,0,0,0","-500,500,-500,500,-500,500,-500,500,-500,500,-500,500,-500,500,-500,500,-500,500,-500,500,-500,500,-500,500");
    assert(measured.valid);
    assert(!lm_lyrics_visualizer::decode("1001","").valid);
    const auto ringBass=lm_lyrics_visualizer::segment(7,0,measured),ringQuiet=lm_lyrics_visualizer::segment(7,3,measured);
    assert(std::hypot(ringBass.x1-ringBass.x0,ringBass.y1-ringBass.y0)>std::hypot(ringQuiet.x1-ringQuiet.x0,ringQuiet.y1-ringQuiet.y0));
    const auto trace=lm_lyrics_visualizer::segment(8,0,measured);
    assert(trace.y1>trace.y0&&lm_lyrics_visualizer::segments(8)==23);
    // Exercise the real tessellation callback, not only the visualizer math.
    lyricAnimationStyle=0;lyricLayoutMode=7;lyricTrackingMode=2;experimentalBeats=true;audioWave=true;
    GlyphMesh visualNote;visualNote.width=12;visualNote.pixels.push_back({0,0,0,255});
    const std::array<GlyphMesh,1> visualNotes{visualNote};
    for(int visualStyle=7;visualStyle<=8;++visualStyle){
        scene=Scene{};pose.time=nowMs();
        publishVisualSignal(measured);publishSpectrum(.8f,.3f,.2f,.4f,120.f,.8f,uint64_t(visualStyle));
        publish("♫",0,5000,1000,true,{},visualNotes,0,{},"visualizer fixture",true,2,visualStyle);
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(!scene.panels.empty()&&scene.panels.front().visualSegments==lm_lyrics_visualizer::segments(visualStyle));
        assert(declared==int((1+14+lm_lyrics_visualizer::segments(visualStyle))*4)); // +14 Beta12 instrumental note
        audioSpectrumReady=false;pose.time=nowMs();
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(scene.panels.front().visualSegments==0&&declared==(1+14)*4);
    }
    experimentalBeats=false;lyricLayoutMode=0;lyricTrackingMode=0;
    // Third-person lyrics occupy the camera-facing world hemisphere, not a fixed screen plane.
    Pose arcPose{};arcPose.position={0,64,0};
    Vec3 arcCam{0,66,-5};const auto arcBasis=cameraBasis(arcPose,arcCam);
    const auto left=thirdPersonArc(arcPose,arcCam,arcBasis,-.35f,-.055f,3.f,1.2f);
    const auto mid=thirdPersonArc(arcPose,arcCam,arcBasis,0.f,-.055f,3.f,1.2f);
    const auto rightArc=thirdPersonArc(arcPose,arcCam,arcBasis,.35f,-.055f,3.f,1.2f);
    assert(std::abs(left.x-rightArc.x)>2.f&&mid.z<-.9f);
    for(auto point:{left,mid,rightArc}){auto q=cameraLocal(arcBasis,point-arcCam);assert(q.z>0&&std::abs(q.y/q.z+.055f)<.01f);}
    // A spatial mode MUST occupy both sides of the player and remain near
    // body height even if camera pitch or distance changes.
    for(int m:{1,2,3,6}){
        bool near=false,far=false;float minX=10.f,maxX=-10.f;
        for(size_t i=0;i<8;++i){
            auto p=spatialLyricAnchor(arcPose,m,i,8,123,1.8f,.55f,.4f,240.f);
            auto delta=p-arcPose.position;
            near|=delta.z<-.10f;far|=delta.z>.10f;
            minX=std::min(minX,delta.x);maxX=std::max(maxX,delta.x);
            assert(delta.y>=.30f&&delta.y<=.80f);
            assert(std::hypot(delta.x,delta.z)>1.1f);
        }
        assert(near&&far&&maxX-minX>1.5f);
    }
    // Validate the native render path, not only the world-space helper.
    pose.position={100.f,65.f,200.f};pose.time=nowMs();cam={100.f,67.f,195.f};ptr(rp,profile->camera,cam);
    lyricAroundPlayer=true;otherHeightTenths=0;otherVerticalRangeTenths=4;otherDistanceTenths=18;lyricDistanceBack=18;lyricDistanceFront=18;
    lyricTrackingMode=1;lyricAnimationStyle=0;
    otherArcSpread=360;
    for(int m:{1,2,3,6}){
        lyricLayoutMode=m;scene=Scene{};pose.time=nowMs();
        publish("ONE TWO THREE FOUR FIVE SIX SEVEN EIGHT",0,5000,1500,false,{}, {},0,{},"spatial fixture");
        renderHook(renderer.data(),screen.data(),nullptr);
        bool near=false,far=false;for(const auto& p:scene.panels){
            assert(p.playerSpatial);const auto d=p.anchor-pose.position;
            near|=d.z<-.1f;far|=d.z>.1f;assert(d.y>.30f&&d.y<.81f);assert(std::hypot(d.x,d.z)<=1.501f);
        }
        assert(near&&far);
    }
    lyricV2Radius=8;pose.time=nowMs();
    renderHook(renderer.data(),screen.data(),nullptr);
    for(const auto& p:scene.panels)if(p.playerSpatial){const auto d=p.anchor-pose.position;assert(std::hypot(d.x,d.z)<=.801f);}
    lyricV2Radius=15;
    lyricLayoutMode=0;lyricTrackingMode=0;
    lyricV2Motion=true;lyricV2Entrance=1;lyricV2Idle=1;lyricV2Echo=true;
    scene=Scene{};pose.time=nowMs();
    publish("LAYERED MOTION",0,5000,1000,false,{}, {},0,{},"layered fixture");
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.layeredMotion&&!scene.panels.empty());
    lyricV2Motion=false;lyricV2Echo=false;
    lyricV2Next=true;
    auto preview=std::make_shared<std::vector<GlyphMesh>>();
    GlyphMesh previewMesh;previewMesh.width=12;previewMesh.pixels=glyphs("NEXT");preview->push_back(previewMesh);
    scene=Scene{};pose.time=nowMs();
    publish("CURRENT",0,3000,1600,false,{}, {},0,{},"preview fixture",false,0,0,preview,3000);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(!scene.panels.empty()&&scene.words.empty());
    lyricV2Next=false;
    publish("CURRENT",0,3000,1600,false,{}, {},0,{},"preview fixture");
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(!currentNextMeshes);
    // Check full grouped render and preview together; fixture asserts the
    // tessellator's declared and emitted vertex counts on every draw.
    lyricV2Motion=true;lyricV2Entrance=2;lyricV2Echo=true;lyricV2Glitch=true;
    lyricV2WordSize=80;lyricV2Next=true;lyricV2Persistent=true;
    const std::vector<lm_timing::WordCue> combined{{0,400,"one"},{400,800,"two"}};
    std::array<GlyphMesh,2> combinedTokens;
    for(auto& m:combinedTokens){m.width=18;m.pixels=glyphs("ONE");}
    const std::array<GlyphMesh,1> combinedMesh{joinTimedMeshes(combinedTokens,0,true)};
    scene=Scene{};pose.time=nowMs();
    publish("one two",0,2000,450,false,combined,combinedMesh,compositionStyle(0,3,2,false),{},"combined fixture",false,0,0,preview,2000);
    renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.panels.size()==1&&scene.panels.front().explicitWordMap&&scene.panels.front().wordCount==2);
    assert(declared<=32000*4);
    lyricV2Motion=false;lyricV2Echo=false;lyricV2Glitch=false;lyricV2WordSize=0;lyricV2Next=false;lyricV2Persistent=false;
    // Movement fixture: all supported layouts, three camera perspectives,
    // high-speed translation across the old 32-block reset distance.
    lyricV3Enabled=true;lyricV3Mode=0;lyricV3Lag=3;lyricTrackingMode=2;
    lyricV5Dynamic=false;lyricV5Cone=false;
    for(int mode:{1,2,3,4,6,7})for(int cameraSide:{-1,0,1}){
        lyricLayoutMode=mode;scene=Scene{};pose.position={100,65,200};pose.yaw=0;pose.time=nowMs()-1000;
        publish("ONE TWO THREE FOUR FIVE SIX",0,12000,1800,false,{}, {},0,{},"motion fixture",false);
        const int64_t sampleBase=nowMs();
        for(int i=0;i<20;++i){
            pose.position.z=200.f+2.f*float(i);pose.time=sampleBase+50*i;
            cam=pose.position+Vec3{0,1.6f,5.f*float(cameraSide)};ptr(rp,profile->camera,cam);
            if(scene.lastFrame)scene.lastFrame=nowMs()-50;
            renderHook(renderer.data(),screen.data(),nullptr);
        }
        assert(scene.movementBlend>.8f&&scene.movement.speed>35.f&&!scene.panels.empty());
        for(const auto& panel:scene.panels){
            assert(panel.motionSlotValid&&std::isfinite(panel.motionScale)&&panel.motionScale>0.f);
            assert(magnitude2(panel.visualAnchor-pose.position)<900.f);
        }
        assert(scene.panels.front().spawnPlayer.z<205.f); // no distance-driven cue restart
        assert(declared<=32000*4);
        // Teleport recovery resets motion without extrapolating the jump.
        pose.position.x+=200.f;pose.time+=50;cam.x+=200.f;ptr(rp,profile->camera,cam);
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(scene.movementBlend==0.f&&scene.movement.speed==0.f);
    }
    // Each mode uses a readable camera-facing target across all three views.
    for(int style=0;style<4;++style)for(int side:{-1,0,1}){
        lyricV4Style=style;lyricLayoutMode=2;lyricTrackingMode=2;scene=Scene{};
        pose.position={100,65,200};pose.yaw=0;
        publish("FLIGHT APPROACH TEST",0,12000,1800,false,{}, {},0,{},"flight fixture",false);
        const int64_t stamp=nowMs();
        for(int i=0;i<30;++i){
            pose.position.z=200.f+2.f*float(i);pose.time=stamp+50*i;
            cam=pose.position+Vec3{0,1.6f,float(side)*5.f};ptr(rp,profile->camera,cam);
            if(scene.lastFrame)scene.lastFrame=nowMs()-50;
            renderHook(renderer.data(),screen.data(),nullptr);
        }
        assert(scene.movementBlend>.8f&&!scene.panels.empty());
        const auto b=cameraBasis(pose,cam,side?1:0);
        bool visible=false;
        for(const auto& p:scene.panels){
            auto loc=cameraLocal(b,p.visualAnchor-cam);
            assert(std::isfinite(loc.z)&&p.motionScale>0.f&&p.motionFit>=.249f&&p.motionFit<=1.001f);
            if(p.appeared){visible|=loc.z>.5f;assert(loc.z>0.f);}
        }
        assert(visible&&declared<=32000*4);
    }
    // Beta5: representative low-camera glide and vertical paths, all three perspectives.
    lyricV5Dynamic=true;lyricV5Cone=true;lyricV5Guardian=true;
    lyricV4Style=1;
    for(auto motion:{Vec3{0,4.3f,0},Vec3{0,-11,0},Vec3{0,-3,31.8f},Vec3{0,0,70}})for(int side:{-1,0,1}){
        scene=Scene{};lyricLayoutMode=2;lyricTrackingMode=2;
        pose.position={100,65,200};pose.yaw=0;pose.pitch=0;
        const bool glide=std::hypot(motion.x,motion.z)>20;
        lyricV5Glide=0; // automatic posture inference, not manual override
        publish("FLIGHT VISIBILITY TEST",0,12000,1800,false,{}, {},0,{},"flight beta5 fixture",false);
        const auto base=pose.position;const auto stamp=nowMs();
        for(int i=0;i<40;++i){
            pose.position=base+motion*(.05f*float(i));pose.time=stamp+50*i;
            cam=pose.position+Vec3{0,glide?.4f:1.6f,5.f*float(side)};ptr(rp,profile->camera,cam);
            if(scene.lastFrame)scene.lastFrame=nowMs()-50;
            renderHook(renderer.data(),screen.data(),nullptr);
        }
        assert(scene.movementBlend>.35f&&!scene.panels.empty());
        assert(scene.perspective==(side==0?0:side<0?1:2));
        assert(scene.forwardSpan>=4.f&&scene.forwardSpan<=64.01f);
        if(glide)assert(scene.lowPosture>.40f);
        if(std::abs(motion.y)>std::hypot(motion.x,motion.z))assert(scene.verticalFlight&&scene.flightForward.y*motion.y>0.f);
        Pose corrected=pose;corrected.position.y-=1.15f*scene.lowPosture;
        const auto b=cameraBasis(corrected,cam,side?1:0);
        bool visible=false;
        for(const auto& p:scene.panels)if(p.appeared){
            auto loc=cameraLocal(b,p.visualAnchor-cam);
            visible|=loc.z>.5f&&std::abs(loc.x/loc.z)<.50f&&std::abs(loc.y/loc.z)<.35f;
            assert(std::isfinite(loc.z)&&p.motionScale>0.f);
            if(side==0&&scene.verticalFlight)assert(loc.y*motion.y>0.f);
        }
        assert(visible&&declared<=32000*4);
    }
    lyricV5Glide=0;lyricV4Style=0;
    // Real log representative speeds, default Approach, backward flight,
    // abrupt reversal and uneven 20-64 ms render intervals.
    for(int side:{-1,0,1}){
        scene=Scene{};lyricLayoutMode=1;lyricTrackingMode=2;pose.position={100,65,200};pose.yaw=0;pose.pitch=0;
        publish("ONE TWO THREE FOUR FIVE SIX",0,12000,1800,false,{}, {},0,{},"flight log fixture",false);
        const auto stamp=nowMs();
        for(int i=0;i<100;++i){
            const Vec3 v=i<20?Vec3{0,8,0}:i<40?Vec3{0,-12,0}:i<60?Vec3{0,0,12}:i<80?Vec3{0,0,-12}:Vec3{0,-3,45};
            pose.position=pose.position+v*.05f;pose.time=stamp+50*i;
            cam=pose.position+Vec3{0,i>=80?.4f:1.6f,5.f*float(side)};ptr(rp,profile->camera,cam);
            if(scene.lastFrame)scene.lastFrame=nowMs()-(i%3==0?64: i%3==1?20:36);
            renderHook(renderer.data(),screen.data(),nullptr);
            assert(declared<=32000*4);
            if(scene.movementBlend>.8f&&i>3)for(const auto& p:scene.panels)if(p.appeared){
                assert(std::isfinite(p.visualAnchor.x)&&std::isfinite(p.visualAnchor.y)&&std::isfinite(p.visualAnchor.z));
                assert(p.motionOffset.z>=.79f&&std::abs(p.motionOffset.x)<.50f&&std::abs(p.motionOffset.y)<.34f);
            }
        }
        assert(!scene.panels.empty());
    }
    // Same-cue flight perspective changes: check the emitted mesh and
    // reveal timestamp continuity, not only the panel anchor.
    lyricLayoutMode=1;lyricTrackingMode=2;lyricV4Style=1;lyricV3Mode=0;
    lyricV5Dynamic=true;lyricV5Guardian=true;lyricV5Glide=2;scene=Scene{};
    pose.position={100,65,200};pose.yaw=0;pose.pitch=0;
    publish("ONE TWO THREE",0,12000,1800,false,{}, {},0,{},"flight camera fixture",false);
    const int64_t switchStamp=nowMs();
    int64_t originalReveal=0;
    for(int i=0;i<96;++i){
        const int side=i<32?0:i<64?-1:1;
        pose.position.z+=1.6f;pose.time=switchStamp+50*i;
        cam=pose.position+Vec3{0,.4f,5.f*float(side)};ptr(rp,profile->camera,cam);
        if(scene.lastFrame)scene.lastFrame=nowMs()-50;
        flightVertices.clear();captureFlightVertices=true;
        renderHook(renderer.data(),screen.data(),nullptr);
        captureFlightVertices=false;
        if(!scene.panels.empty()&&scene.panels.front().appeared){
            if(!originalReveal)originalReveal=scene.panels.front().appeared;
            assert(scene.panels.front().appeared==originalReveal);
        }
        if(i%32==31){
            assert(scene.perspective==(side==0?0:side<0?1:2));
            assert(originalReveal>0&&!flightVertices.empty());
            Pose corrected=pose;corrected.position.y-=1.15f*scene.lowPosture;
            const auto b=cameraBasis(corrected,cam,side?1:0);
            size_t inside=0;
            for(const auto& vertex:flightVertices){
                const auto local=cameraLocal(b,vertex);
                if(local.z>.1f&&std::abs(local.x/local.z)<.70f&&std::abs(local.y/local.z)<.50f)++inside;
            }
            assert(inside*100>=flightVertices.size()*90);
        }
    }
    lyricV5Glide=0;lyricV4Style=0;
    lyricV3Mode=3;lyricTrackingMode=3;lyricLayoutMode=2;scene=Scene{};pose.time=nowMs();
    renderHook(renderer.data(),screen.data(),nullptr);assert(scene.movementBlend==0.f);
    // Player and Elastic preserve their own shared world-space layout
    // through high speed and stop, independently from camera facing.
    for(int tracking:{1,4}){
        scene=Scene{};lyricTrackingMode=tracking;lyricLayoutMode=2;pose.position={100,65,200};pose.yaw=0;
        publish("ONE TWO THREE FOUR",0,12000,1800,false,{}, {},0,{},"world tracking fixture",false);
        const auto stamp=nowMs();
        for(int i=0;i<60;++i){
            if(i<30)pose.position.z+=1.6f;
            pose.time=stamp+50*i;cam=pose.position+Vec3{0,1.6f,0};ptr(rp,profile->camera,cam);
            if(scene.lastFrame)scene.lastFrame=nowMs()-50;
            renderHook(renderer.data(),screen.data(),nullptr);
            for(const auto& p:scene.panels)assert(!p.motionOffsetValid&&std::isfinite(p.visualAnchor.z)&&magnitude2(p.visualAnchor-pose.position)<900.f);
        }
        assert(!scene.panels.empty());
    }
    // Beta2: start, fast motion, stop and restart without recreating the
    // active cue, including an instrumental stage and every camera.
    lyricV3Mode=0;lyricLayoutMode=2;lyricV4Style=1;lyricTrailFollow=true;
    for(int mode:{0,1,2,3,4})for(int side:{-1,0,1})for(bool instrumental:{false,true}){
        lyricTrackingMode=mode;
        scene=Scene{};pose.position={100,65,200};pose.yaw=0;pose.pitch=0;
        const std::string cue=instrumental?"♫":"ONE TWO THREE";
        const std::string track=instrumental?"beta2 instrumental":"beta2 lyrics";
        const auto stamp=nowMs();int64_t reveal=0;uint64_t cueSerial=0;
        bool fastSeen=false,stopSeen=false;Vec3 fixedAnchor{};
        const std::span<const GlyphMesh> note=instrumental?std::span<const GlyphMesh>(visualNotes):std::span<const GlyphMesh>{};
        for(int i=0;i<100;++i){
            const bool fast=i>=20&&i<55;
            if(fast)pose.position.z+=1.6f;
            pose.time=stamp+50*i;
            cam=pose.position+Vec3{0,1.6f,5.f*float(side)};ptr(rp,profile->camera,cam);
            publish(cue,0,20000,1800+50*i,true,{},note,0,{},track,instrumental,instrumental?2:0,0);
            if(scene.lastFrame)scene.lastFrame=nowMs()-50;
            renderHook(renderer.data(),screen.data(),nullptr);
            fastSeen|=fast&&(mode==3?scene.movement.speed>20.f:scene.movementBlend>.6f);
            stopSeen|=i>75&&scene.movementBlend<.1f;
            if(!scene.panels.empty()&&scene.panels.front().appeared){
                const auto& panel=scene.panels.front();
                if(!reveal){reveal=panel.appeared;cueSerial=scene.serial;fixedAnchor=panel.visualAnchor;}
                assert(panel.appeared==reveal&&scene.serial==cueSerial);
                if(mode==3)assert(magnitude2(panel.visualAnchor-fixedAnchor)<.0001f);
                assert(std::isfinite(panel.visualAnchor.z)&&std::isfinite(panel.animationAge));
                assert(declared<=32000*4);
            }
        }
        if(!(reveal&&fastSeen&&stopSeen))std::fprintf(stderr,"Beta2 fixture mode=%d side=%d instrumental=%d reveal=%lld fast=%d stop=%d\n",mode,side,int(instrumental),static_cast<long long>(reveal),int(fastSeen),int(stopSeen));
        assert(reveal&&fastSeen&&stopSeen);
    }
    // Beta4: unequal render/tick cadence, moving or stationary camera yaw.
    // Test all tracking modes and both vocal/instrumental panels.
    lyricV3Mode=0;lyricLayoutMode=2;lyricV4Style=1;lyricTrailFollow=true;
    for(int mode:{0,1,2,3,4})for(int side:{-1,0,1})for(bool turn:{false,true})for(bool instrumental:{false,true}){
        lyricTrackingMode=mode;scene=Scene{};pose.position={100,65,200};pose.yaw=0;pose.pitch=0;
        const auto stamp=nowMs();const std::span<const GlyphMesh> note=instrumental?std::span<const GlyphMesh>(visualNotes):std::span<const GlyphMesh>{};
        const std::string track="beta4 "+std::to_string(mode)+std::to_string(side)+std::to_string(turn)+std::to_string(instrumental);
        Vec3 actual=pose.position,fixed{},previousRelative{};int64_t reveal=0;bool previousKnown=false;float maximumStep=0.f;
        for(int i=0;i<180;++i){
            const float speed=i<25?0.f:i<100?32.f:i<130?8.f:0.f;
            actual.z+=speed*.01f;
            if(i%5==0){pose.position=actual;pose.time=stamp+10*i;pose.yaw=turn?float(i)*.23f:0.f;}
            const float rad=(turn?float(i)*.23f:0.f)*.01745329252f;
            cam=actual+Vec3{std::sin(rad)*5.f*float(side),1.6f,std::cos(rad)*5.f*float(side)};ptr(rp,profile->camera,cam);
            publish(instrumental?"♫":"ONE TWO THREE",0,20000,1800+i*10,true,{},note,0,{},track,instrumental,instrumental?2:0,0);
            if(scene.lastFrame)scene.lastFrame=nowMs()-10;
            renderHook(renderer.data(),screen.data(),nullptr);
            if(!scene.panels.empty()&&scene.panels.front().appeared){
                const auto& panel=scene.panels.front();if(!reveal){reveal=panel.appeared;fixed=panel.visualAnchor;}
                assert(panel.appeared==reveal&&std::isfinite(panel.visualAnchor.z)&&std::isfinite(panel.animationAge));
                if(mode==3)assert(magnitude2(panel.visualAnchor-fixed)<.0001f);
                const auto relative=panel.visualAnchor-cam;
                if(previousKnown&&mode!=2&&mode!=3&&i>40&&i<95)maximumStep=std::max(maximumStep,lm_lyrics_motion::length(relative-previousRelative));
                previousRelative=relative;previousKnown=true;
                assert(declared<=32000*4);
                if(mode!=2&&mode!=3&&side!=0){assert(panel.screenFit>0.f&&panel.screenFit<=1.f);}
            }
        }
        if(!(reveal&&maximumStep<1.5f))std::fprintf(stderr,"Beta4 mode=%d side=%d turn=%d instrumental=%d step=%f\n",mode,side,int(turn),int(instrumental),maximumStep);
        assert(reveal&&maximumStep<1.5f);
    }
    // Beta5 matrix: all tracking modes, perspectives, movement types, camera
    // turning and vocal/instrumental cues with real renderer calls (360 cases).
    lyricV3Mode=0;lyricLayoutMode=6;lyricV4Style=3;lyricTrailFollow=true;
    const float speeds[]={0.f,2.8f,6.5f,12.f,10.f,32.f};
    for(int mode:{0,1,2,3,4})for(int side:{-1,0,1})for(int movement=0;movement<6;++movement)for(bool turn:{false,true})for(bool instrumental:{false,true}){
        lyricTrackingMode=mode;scene=Scene{};pose.position={100,65,200};pose.yaw=0;pose.pitch=0;
        const auto stamp=nowMs();const std::span<const GlyphMesh> note=instrumental?std::span<const GlyphMesh>(visualNotes):std::span<const GlyphMesh>{};
        const std::string track="beta5 "+std::to_string(mode)+std::to_string(side)+std::to_string(movement)+std::to_string(turn)+std::to_string(instrumental);
        Vec3 actual=pose.position,fixed{},previous{};int64_t reveal=0;bool known=false;float maxStep=0.f;
        for(int i=0;i<110;++i){
            const float speed=i>=15&&i<75?speeds[movement]:0.f;
            if(movement==4)actual.y+=speed*.02f;else actual.z+=speed*.02f;
            if(i%3==0){pose.position=actual;pose.time=stamp+20*i;pose.yaw=turn?float(i)*.30f:0.f;pose.pitch=turn?12.f*std::sin(float(i)*.04f):0.f;}
            const float rad=(turn?float(i)*.30f:0.f)*.01745329252f;
            cam=actual+Vec3{std::sin(rad)*5.f*float(side),1.6f+float(side)*(turn?.35f*std::sin(float(i)*.05f):0.f),std::cos(rad)*5.f*float(side)};ptr(rp,profile->camera,cam);
            publish(instrumental?"♫":"ONE TWO THREE",0,20000,1800+i*20,true,{},note,0,{},track,instrumental,instrumental?2:0,0);
            if(scene.lastFrame)scene.lastFrame=nowMs()-20;
            renderHook(renderer.data(),screen.data(),nullptr);
            if(!scene.panels.empty()&&scene.panels.front().appeared){
                const auto& p=scene.panels.front();if(!reveal){reveal=p.appeared;fixed=p.visualAnchor;}
                assert(p.appeared==reveal&&std::isfinite(p.animationAge)&&std::isfinite(p.visualAnchor.z));
                if(mode==3)assert(magnitude2(p.visualAnchor-fixed)<.0001f);
                if(p.screenContinuity.known&&mode!=2&&mode!=3&&side!=0){
                    const auto a=p.screenContinuity.value;
                    if(known)maxStep=std::max(maxStep,std::hypot(a.x-previous.x,a.y-previous.y));
                    previous=a;known=true;assert(p.screenFit>0.f&&p.screenFit<=1.f);
                }else known=false;
                assert(declared<=32000*4);
            }
        }
        if(!reveal||maxStep>.65f)std::fprintf(stderr,"Beta5 matrix mode=%d side=%d motion=%d turn=%d instrument=%d step=%f\n",mode,side,movement,int(turn),int(instrumental),maxStep);
        assert(reveal&&maxStep<=.65f);
    }
    // Stable: discontinuity within the same cue must not revive stale lyrics in Classic.
    lyricAnimationStyle=0;lyricV2Motion=false;lyricLayoutMode=6;lyricTrackingMode=2;scene=Scene{};
    pose.position={100,65,200};pose.yaw=0;pose.pitch=0;pose.time=nowMs();cam=pose.position+Vec3{0,1.6f,0};ptr(rp,profile->camera,cam);
    publish("ONE TWO",0,12000,3500,false,{}, {},0,{},"stable seek fixture");renderHook(renderer.data(),screen.data(),nullptr);
    const auto stableEpoch=scene.explicitEpoch;
    publish("ONE TWO",0,12000,300,false,{}, {},0,{},"stable seek fixture");renderHook(renderer.data(),screen.data(),nullptr);
    assert(scene.explicitEpoch!=stableEpoch&&scene.previous.empty());
    lyricV3Mode=0;lyricTrackingMode=0;lyricLayoutMode=0;
    // Global size updates the current cue without moving fixed anchors.
    lyricTrackingMode=3;lyricTrailFollow=false;
    for(int side:{-1,0,1})for(int layout=0;layout<=8;++layout){
        scene=Scene{};lyricGlobalScale=100;lyricLayoutMode=layout;
        pose.position={100,65,200};pose.yaw=0;pose.pitch=0;pose.time=nowMs();
        cam=pose.position+Vec3{0,1.6f,float(side)*5.f};ptr(rp,profile->camera,cam);
        publish("ONE TWO",0,12000,3500,false,{}, {},0,{},"global scale fixture "+std::to_string(side)+"-"+std::to_string(layout));
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(!scene.panels.empty());
        const auto initial=scene.panels.front().anchor;const int font=scene.panels.front().fontPercent;
        lyricGlobalScale=150;scene.lastFrame=nowMs()-20;
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(!scene.panels.empty()&&scene.panels.front().fontPercent==font*150/100);
        assert(magnitude2(scene.panels.front().anchor-initial)<.0001f);
    }
    lyricGlobalScale=100;lyricTrackingMode=0;lyricLayoutMode=0;
    // Timed first-word continuity: fixed camera, later words must not reinitialize
    // the first panel. Cover both third-person views and a packed shared layout.
    lyricTrackingMode=1;lyricLayoutMode=2;lyricUniversalStabilizer=true;lyricTrailFollow=true;
    for(int side:{-1,1}){
        scene=Scene{};pose.position={100,65,200};pose.yaw=0;pose.pitch=0;
        cam=pose.position+Vec3{0,1.6f,5.f*float(side)};ptr(rp,profile->camera,cam);
        const std::vector<lm_timing::WordCue> words{{0,600,"You"},{600,1200,"will"},{1200,2000,"stay"}};
        Vec3 prior{};int64_t reveal=0;bool known=false;
        for(int i=0;i<37;++i){
            pose.time=nowMs();publish("You will stay",0,5000,i*50,true,words,{},compositionStyle(0,3,1,false),{},"beta8 timed entry "+std::to_string(side));
            if(scene.lastFrame)scene.lastFrame=nowMs()-50;
            renderHook(renderer.data(),screen.data(),nullptr);
            if(!scene.panels.empty()&&scene.panels.front().appeared){
                const auto& p=scene.panels.front();if(!reveal)reveal=p.appeared;assert(p.appeared==reveal);
                const auto anchor=p.visualAnchor;assert(std::isfinite(anchor.x)&&std::isfinite(anchor.y)&&std::isfinite(anchor.z));
                if(known&&i>=6)assert(magnitude2(anchor-prior)<2.25f);
                prior=anchor;known=true;
            }
        }
        assert(known&&reveal);
    }
    // Initialized ordinary renderer: exercise the actual render hook, not
    // merely the scale-selection helper. Check each layout and perspective
    // on the same cue, including fixed world anchors and live glyph geometry.
    lyricScaleReady=true;lyricScaleMode=1;
    lyricV3Enabled=false;lyricV2Motion=false;lyricAnimationStyle=0;
    lyricTrackingMode=3;lyricTrailFollow=false;lyricAroundPlayer=false;
    lyricFxGlow=false;lyricFxSplit=false;lyricFxParticles=false;lyricFxTrail=false;
    experimentalBeats=false;
    ambientEnvironment=false;
    for(int side:{-1,0,1})for(int layout=1;layout<=8;++layout){
        scene=Scene{};lyricLayoutMode=layout;
        lyricScaleFirst=100;lyricScaleBack=100;lyricScaleFront=100;
        pose.position={100,65,200};pose.yaw=0;pose.pitch=0;pose.time=nowMs();
        cam=pose.position+Vec3{0,1.6f,5.f*float(side)};ptr(rp,profile->camera,cam);
        publish("ONE",0,12000,3500,false,{}, {},0,{},"universal renderer "+std::to_string(side)+"-"+std::to_string(layout));
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(!scene.panels.empty()&&scene.panels.front().layoutMode==layout);
        const int perspective=side<0?1:side>0?2:0;
        assert(scene.perspective==perspective&&scene.ordinaryScale.value==1.f);
        const auto fixedAnchor=scene.panels.front().anchor;
        const auto serial=scene.serial;
        const auto appeared=scene.panels.front().appeared;
        auto& slider=side<0?lyricScaleBack:side>0?lyricScaleFront:lyricScaleFirst;
        slider=400;pose.time=nowMs();scene.lastFrame=nowMs()-20;
        captureFlightVertices=true;flightVertices.clear();
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(scene.serial==serial&&scene.ordinaryScale.value==4.f);
        assert(magnitude2(scene.panels.front().anchor-fixedAnchor)<.0001f);
        assert(scene.panels.front().appeared==appeared);
        assert(!flightVertices.empty());
        const float large=magnitude2(flightVertices[1]-flightVertices[0]);
        slider=100;pose.time=nowMs();scene.lastFrame=nowMs()-20;flightVertices.clear();
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(scene.ordinaryScale.value==1.f&&!flightVertices.empty());
        const float small=magnitude2(flightVertices[1]-flightVertices[0]);
        assert(small>0.f&&large>small*4.f);
        captureFlightVertices=false;flightVertices.clear();
    }
    // Beta21: player-spatial ring follows distance 120 (12 blocks):
    // anchors land beyond the old 4-block radius cap, and non-raster
    // primary panels carry a contour outline.
    lyricAroundPlayer=true;lyricLayoutMode=2;lyricTrackingMode=1;
    lyricDistanceMode=1;lyricDistanceFirst=120;lyricDistanceBack=120;lyricDistanceFront=120;
    lyricV2Radius=15;otherArcSpread=360;otherHeightTenths=0;otherVerticalRangeTenths=4;
    scene=Scene{};pose.position={100,65,200};pose.yaw=0;pose.pitch=0;pose.time=nowMs();
    cam=pose.position+Vec3{0,1.6f,-5.f};ptr(rp,profile->camera,cam);
    publish("ONE TWO THREE FOUR FIVE SIX SEVEN EIGHT",0,12000,3500,false,{}, {},0,{},"beta21 spatial");
    renderHook(renderer.data(),screen.data(),nullptr);
    float maxRing=0.f;bool spatialSeen=false;
    for(const auto& p:scene.panels)if(p.playerSpatial&&!p.reading){
        spatialSeen=true;const auto d=p.anchor-pose.position;
        maxRing=std::max(maxRing,std::hypot(d.x,d.z));
    }
    assert(spatialSeen&&maxRing>4.f);
    assert(!scene.panels.empty()&&!scene.panels.front().outline.empty());
    // Beta21: Line romanization shares primary depth at distance 120,
    // first person (was capped at visibleDistance 3.1) and third
    // person (was missing the distance-past-4 term).
    lyricAroundPlayer=false;lyricLayoutMode=10;lyricTrackingMode=3;
    for(int side:{0,-1}){
        scene=Scene{};pose.time=nowMs();
        cam=pose.position+Vec3{0,1.6f,5.f*float(side)};ptr(rp,profile->camera,cam);
        publish("HELLO WORLD",0,12000,3500,false,{}, {},0,"hello world reading",
                side?"beta21 line third":"beta21 line first");
        renderHook(renderer.data(),screen.data(),nullptr);
        float primaryZ=0.f,readingZ=0.f;bool readingSeen=false;
        for(const auto& p:scene.panels){
            if(p.reading){readingSeen=true;readingZ=p.cameraLocal.z;
                assert(!p.outline.empty());} // romanization contour
            else if(primaryZ==0.f)primaryZ=p.cameraLocal.z;
        }
        assert(readingSeen&&primaryZ>4.f&&readingZ>4.f);
        assert(std::abs(readingZ-primaryZ)<1.5f);
    }
    lyricDistanceFirst=22;lyricDistanceBack=38;lyricDistanceFront=38;
    lyricScaleReady=false;
    lyricTrackingMode=0;lyricLayoutMode=0;
    // Ambient-only render: verify mesh submission, shader restoration, independent toggle and all styles.
    // Force seasonal effects off so ambient mesh counts do not depend on the
    // calendar date the test runs on (e.g. winter snow on 2026-12-24..26
    // otherwise emits meshes during the ground hide-on-glide check below).
    seasonalPreview=-1;
    enabled=false;ambientEnvironment=false;ambientPlaying=true;ambientGround=true;
    pose.position={100,65,200};pose.yaw=0;pose.pitch=0;pose.time=nowMs();cam=pose.position+Vec3{0,1.6f,0};ptr(rp,profile->camera,cam);
    int beforeAmbient=meshes;renderHook(renderer.data(),screen.data(),nullptr);assert(meshes==beforeAmbient);
    ambientEnvironment=true;ambientStyle=7;ambientIntensity=100;lyricQualityProfile=3;globalAdaptivePerformance=false;++ambientEpoch;
    for(int i=0;i<12;++i){std::this_thread::sleep_for(std::chrono::milliseconds(30));pose.time=nowMs();renderHook(renderer.data(),screen.data(),nullptr);}
    assert(meshes>beforeAmbient);assert(shader[0]==.2f&&shader[1]==.3f&&shader[2]==.4f&&shader[3]==.5f);
    for(int style=0;style<=8;++style){
        ambientStyle=style;ambientGroundStyle=style%7;++ambientEpoch;
        const int startMesh=meshes;
        for(int frame=0;frame<5;++frame){std::this_thread::sleep_for(std::chrono::milliseconds(40));pose.time=nowMs();renderHook(renderer.data(),screen.data(),nullptr);}
        assert(meshes>startMesh&&declared<=1600*4);
        assert(shader[0]==.2f&&shader[1]==.3f&&shader[2]==.4f&&shader[3]==.5f);
    }
    for(int mode=7;mode<=12;++mode){ambientGroundStyle=mode;ambientStyle=8;ambientStars=false;ambientPetals=false;ambientFireflies=false;ambientAurora=false;ambientDust=false;++ambientEpoch;const int start=meshes;for(int frame=0;frame<5;++frame){std::this_thread::sleep_for(std::chrono::milliseconds(40));pose.time=nowMs();renderHook(renderer.data(),screen.data(),nullptr);}assert(meshes>start&&declared<=1600*4);}
    // Ultra Aurora-only: actual submitted geometry, finite vertices, vertical
    // alpha gradient, and all three camera-relative axes during fast flight.
    ambientStyle=8;ambientAurora=true;ambientAuroraMode=0;ambientGround=false;lyricQualityProfile=4;lyricFxQuality=3;ambientAuroraRadius=100;
    pose.position={100,65,200};pose.nativeFlight=true;pose.gliding=true;pose.onGround=false;++ambientEpoch;
    captureFlightVertices=true;flightVertices.clear();const int ultraStart=meshes;
    for(int i=0;i<22;++i){std::this_thread::sleep_for(std::chrono::milliseconds(35));pose.position={100.f+1.1f*i,65.f+5.f*std::sin(i*.2f),200.f+.6f*i};pose.time=nowMs();cam=pose.position+Vec3{0,1.6f,0};ptr(rp,profile->camera,cam);renderHook(renderer.data(),screen.data(),nullptr);assert(declared<=3600*4);}
    assert(meshes>ultraStart&&!flightVertices.empty());
    assert(std::any_of(flightVertices.begin(),flightVertices.end(),[](const Vec3& v){return std::hypot(v.x,v.z)>65.f;}));
    assert(std::any_of(flightVertices.begin(),flightVertices.end(),[](const Vec3& v){return v.y>10.f;}));
    assert(shader[0]==.2f&&shader[1]==.3f&&shader[2]==.4f&&shader[3]==.5f);
    // Direct overhead view: require an actual nonzero horizontal area from
    // submitted aurora geometry, not just a successful mesh counter.
    ambientNebula=false;ambientMeteor=false;ambientConstellation=false;ambientHalo=false;ambientStream=false;
    ambientRealAuroraVolume=1;ambientRealAuroraGlow=100;ambientSkyEnvironment=false;
    pose.pitch=-89.f;pose.position={100,65,200};flightVertices.clear();
    const int overheadStart=meshes;
    for(int i=0;i<14;++i){
        std::this_thread::sleep_for(std::chrono::milliseconds(35));
        pose.position.x+=12.f;pose.time=nowMs();
        cam=pose.position+Vec3{0,1.6f,0};ptr(rp,profile->camera,cam);
        renderHook(renderer.data(),screen.data(),nullptr);
        assert(declared<=3600*4);
    }
    assert(meshes>overheadStart&&!flightVertices.empty());
    bool underside=false;
    for(size_t i=0;i+3<flightVertices.size();i+=4){
        const auto a=flightVertices[i],b=flightVertices[i+1],c=flightVertices[i+2];
        const float area=std::abs((b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x));
        if(area>1.f&&a.y>10.f){underside=true;break;}
    }
    assert(underside);
    assert(lyra_ambient::poseJump(Vec3{12,0,0},35));
    assert(!lyra_ambient::visualDiscontinuity(Vec3{12,0,0},35));
    assert(lyra_ambient::visualDiscontinuity(Vec3{100,0,0},35));
    pose.pitch=0;ambientSkyEnvironment=true;
    ambientAuroraMode=1;++ambientEpoch;const int classicStart=meshes;
    for(int i=0;i<12;++i){std::this_thread::sleep_for(std::chrono::milliseconds(30));pose.time=nowMs();renderHook(renderer.data(),screen.data(),nullptr);assert(declared<=3600*4);}
    assert(meshes>classicStart);ambientAuroraMode=0;
    captureFlightVertices=false;flightVertices.clear();ambientAurora=false;ambientGround=true;lyricQualityProfile=3;lyricFxQuality=2;pose.gliding=false;
    // Beta2: sky effects are real geometry, respect renderer cap, and do not alter game state.
    ambientGround=false;ambientStyle=8;ambientAurora=false;ambientSkyEnvironment=false;
    pose.nativeFlight=false;pose.waterKnown=false;pose.pitch=-35;pose.position={100,65,200};
    std::array<std::atomic<bool>*,5> skyToggles{&ambientNebula,&ambientMeteor,&ambientConstellation,&ambientHalo,&ambientStream};
    for(size_t k=0;k<skyToggles.size();++k){
        for(auto* v:skyToggles)*v=false;
        *skyToggles[k]=true;++ambientEpoch;
        const int start=meshes;
        for(int frame=0;frame<32;++frame){
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
            pose.yaw=float(frame)*15.f;pose.time=nowMs();cam=pose.position+Vec3{0,1.6f,0};ptr(rp,profile->camera,cam);
            renderHook(renderer.data(),screen.data(),nullptr);assert(declared<=1600*4);
        }
        if(k!=1)assert(meshes>start);
        assert(shader[0]==.2f&&shader[1]==.3f&&shader[2]==.4f&&shader[3]==.5f);
    }
    for(auto* v:skyToggles)*v=true;
    ++ambientEpoch;
    for(int frame=0;frame<24;++frame){std::this_thread::sleep_for(std::chrono::milliseconds(30));pose.yaw=float(frame)*15.f;pose.time=nowMs();renderHook(renderer.data(),screen.data(),nullptr);assert(declared<=1600*4);}
    for(auto* v:skyToggles)*v=false;
    ambientSkyEnvironment=true;pose.pitch=0;pose.yaw=0;
    // Beta8: ground-only path fades to no mesh while swimming or gliding, then returns.
    ambientGroundStyle=7;ambientStyle=8;ambientGround=true;ambientGroundHideWater=true;ambientGroundHideGlide=true;ambientGroundHideFlight=true;
    pose.nativeFlight=true;pose.onGround=true;pose.gliding=false;pose.waterKnown=true;pose.inWater=false;++ambientEpoch;
    auto ambientFrames=[&](int n){for(int i=0;i<n;++i){std::this_thread::sleep_for(std::chrono::milliseconds(50));pose.time=nowMs();renderHook(renderer.data(),screen.data(),nullptr);}};
    int meshBefore=meshes;ambientFrames(14);assert(meshes>meshBefore);
    pose.inWater=true;pose.onGround=false;ambientFrames(22);meshBefore=meshes;ambientFrames(3);assert(meshes==meshBefore);
    pose.inWater=false;pose.onGround=true;ambientFrames(24);assert(meshes>meshBefore);
    pose.onGround=false;pose.gliding=true;ambientFrames(22);meshBefore=meshes;ambientFrames(3);assert(meshes==meshBefore);
    pose.gliding=false;pose.onGround=true;ambientFrames(24);assert(meshes>meshBefore);
    // Seasonal preview still renders on demand (and only then in this test).
    ambientGround=false;seasonalPreview=1;meshBefore=meshes;ambientFrames(30);assert(meshes>meshBefore);
    seasonalPreview=-1;ambientFrames(30);meshBefore=meshes;ambientFrames(3);assert(meshes==meshBefore);
    // An exact water query remains available without enabling immersive audio.
    environmentFixture=2;assert(!lm_immersive::enabled&&lm_immersive::waterKnown()&&lm_immersive::waterAtPlayer(actorFixture.data()));environmentFixture=0;
    pose.nativeFlight=false;pose.waterKnown=false;pose.onGround=false;ambientGround=false;
    // World switches invalidate the field. No rendering on stale/missing world.
    pose.world=0;beforeAmbient=meshes;renderHook(renderer.data(),screen.data(),nullptr);assert(meshes==beforeAmbient);
    pose.world=0x2345678;pose.time=nowMs();
    ambientEnvironment=false;beforeAmbient=meshes;renderHook(renderer.data(),screen.data(),nullptr);assert(meshes==beforeAmbient);
    // Recover a raster on the same cue without requiring a seek or new lyric.
    publish("RASTER RECOVERY",0,4000,500,false,{}, {},0,{},"raster recovery");
    const auto beforeRaster=lyricSerial;
    GlyphMesh recoveredMesh;recoveredMesh.pixels=glyphs("RASTER");
    const auto recovered=std::make_shared<const std::vector<GlyphMesh>>(std::vector<GlyphMesh>{recoveredMesh});
    publish("RASTER RECOVERY",0,4000,500,false,{}, {},0,{},"raster recovery",false,0,0,{},0,recovered);
    assert(currentMeshes==recovered&&lyricSerial==beforeRaster+1);
    publish("RASTER RECOVERY",0,4000,500,false,{}, {},0,{},"raster recovery",false,0,0,{},0,recovered);
    assert(lyricSerial==beforeRaster+1);
    publish("");assert(!currentMeshes);
    const auto indexed=glyphs("ABC");
    assert(std::any_of(indexed.begin(),indexed.end(),[](const Pixel& p){return p.group==2;}));
    return 0;
}


