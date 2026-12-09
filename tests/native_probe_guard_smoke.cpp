#include "../src/NativeProbeGuard.hpp"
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
}
