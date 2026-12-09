#include "../src/NativeProbeGuard.hpp"
#include "../src/NativeMaterialKey26703.hpp"
#include <cassert>
#include <sys/mman.h>
#include <unistd.h>
static void fixture(){}
int main(){
    lyra_probe::ReadableMaps m;
    const size_t page=size_t(sysconf(_SC_PAGESIZE));
    void* p=mmap(nullptr,page*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(p!=MAP_FAILED);
    assert(mprotect(static_cast<char*>(p)+page,page,PROT_NONE)==0);
    assert(m.refresh(1000));
    auto address=reinterpret_cast<uintptr_t>(p);
    int v=123;std::memcpy(p,&v,sizeof(v));
    int out=0;assert(m.read(address,out)&&out==123);
    assert(!m.contains(address+page,1)&&!m.contains(address+page-1,2));
    assert(!m.contains(address,4,true)&&m.contains(reinterpret_cast<uintptr_t>(&fixture),4,true));
    assert(m.contains(address,4,false,true));
    assert(!m.contains(reinterpret_cast<uintptr_t>(&fixture),4,false,true));
    assert(mprotect(p,page,PROT_READ)==0);
    assert(m.refresh(1300)&&m.contains(address,4)&&!m.contains(address,4,false,true));
    assert(!m.contains(0,4)&&!m.contains(UINTPTR_MAX,4));
    assert(munmap(p,page*2)==0);
    assert(m.refresh(1600)&&!m.contains(address,4));
    using namespace lyra_material26703;
    Key key{};
    constexpr std::string_view name="name_tag_depth_tested";
    key.hash=hash(name);
    key.storage[0]=uint8_t(name.size()*2);
    std::memcpy(key.storage.data()+1,name.data(),name.size());
    assert(constructed(key,name,m));
    key.discriminator=42; // previous constructor placed hash here
    assert(!matches(key,name,m));
    key.discriminator=0;key.hash=0;
    assert(!constructed(key,name,m));
    key.hash=hash(name);key.cache=123;
    assert(matches(key,name,m)&&!constructed(key,name,m));
    Key view{};view.hash=hash(name);view.discriminator=1;
    const char* str=name.data();size_t length=name.size();
    std::memcpy(view.storage.data(),&str,8);
    std::memcpy(view.storage.data()+8,&length,8);
    assert(m.refresh(1700)&&matches(view,name,m)&&!constructed(view,name,m));
    view.discriminator=0xffffffff;
    assert(!matches(view,name,m));
}
