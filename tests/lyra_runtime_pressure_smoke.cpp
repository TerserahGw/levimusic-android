#include "../src/LyraRuntimePressure.hpp"
#include <cassert>
int main(){
 using namespace lyra_pressure;
 assert(requested(-1,0,0)==0&&requested(99,0,0)==0);
 assert(requested(3,3000,8000)==1&&requested(4,3000,8000)==2);
 assert(requested(-1,250,4000)==2&&requested(-1,500,4000)==1);
 assert(requested(-1,800,4000)==0&&requested(0,9000,4000)==0);
 Filter f;assert(f.update(2,true)==2);
 assert(f.update(0,true)==2&&f.update(0,true)==2&&f.update(0,true)==1);
 assert(f.update(0,true)==1&&f.update(0,true)==1&&f.update(0,true)==0);
 assert(f.update(1,true)==1&&f.update(2,true)==2&&f.update(0,false)==0);
 RenderFilter frames;for(int i=0;i<100;++i)assert(frames.update(33.3f,true)==0);
 for(int i=0;i<8;++i){frames.update(50.f,true);}assert(frames.level==1);
 for(int i=0;i<5;++i){frames.update(80.f,true);}assert(frames.level==2);
 for(int i=0;i<155;++i){frames.update(16.7f,true);}assert(frames.level==1);
 assert(frames.update(300.f,true)==0&&frames.update(80.f,false)==0);
}
