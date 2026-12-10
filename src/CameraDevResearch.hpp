#pragma once
// Dev1: read-only camera binding evidence; never modifies Minecraft code/data.
#include "WorldLyricsBindings.hpp"
#include "NativeCandidate26703.hpp"
#include <android/log.h>
#include <elf.h>
#include <atomic>
#include <cstdint>
#include <string_view>
#if defined(LYRA_MINSA_RESEARCH)
#include <minsa/api/memory/Signature.h>
#endif
namespace lyra_camera_dev {
inline constexpr std::string_view setup66="FF 03 04 D1 EE 3B 00 FD ED 33 08 6D EB 2B 09 6D E9 23 0A 6D FD 7B 0B A9 FA 67 0C A9 F8 5F 0D A9 F6 57 0E A9 F4 4F 0F A9";
inline constexpr std::string_view transform66="28 00 80 52 E0 03 22 1E E1 03 22 1E 02 01 22 1E E3 03 22 1E 49 00 80 52";
inline constexpr std::string_view basis66="75 7A 11 BD 72 12 43 FD 10 2A 33 1E 76 7E 11 BD";
inline constexpr std::string_view basis70="75 82 11 BD 72 16 43 FD 10 2A 33 1E 76 86 11 BD";
template<class Image> bool exact(const Image& image,uintptr_t rva,std::string_view pattern){
    const auto size=lm_world3d::patternBytes(pattern);
    const auto at=image.base+rva;
    return image.contains(at,size,PF_R|PF_X)&&lm_world3d::matchesPattern({reinterpret_cast<const uint8_t*>(at),size},pattern);
}
template<class Image> void run(const Image& image){
    static std::atomic<bool> once{false};
    if(!image.selected||once.exchange(true))return;
    const bool v66=image.selected->name=="1.26.66.1";
    const bool v70=image.selected->name=="1.26.70.3";
    if(!v66&&!v70){__android_log_print(ANDROID_LOG_INFO,"LyraCameraDev","unsupported research profile; no camera writes");return;}
    const bool setup=v66&&exact(image,0xB7CFDC8,setup66);
    const bool transform=v66&&exact(image,0x9C75AA8,transform66);
    const auto rva=v66?uintptr_t(0xb7d02a8):lyra_26703::cameraEvidenceRva;
    const auto pattern=v66?basis66:basis70;
    const bool basis=exact(image,rva,pattern);
    __android_log_print(ANDROID_LOG_INFO,"LyraCameraDev","profile=%s oldSetup=%d oldTransform=%d basis=%d; read-only; 26.70 old hooks not mapped",v66?"1.26.66.1":"1.26.70.3",int(setup),int(transform),int(basis));
#if defined(LYRA_MINSA_RESEARCH)
    // Minsa returns first match only: diagnostic comparison, never authority to hook.
    const auto candidate=minsa::memory::resolveSignature("libminecraftpe.so",pattern);
    __android_log_print(ANDROID_LOG_INFO,"LyraCameraDev","Minsa first-match=%d matches audited RVA=%d; no hook installed",int(candidate!=0),int(candidate==image.base+rva&&basis));
#else
    __android_log_print(ANDROID_LOG_INFO,"LyraCameraDev","Minsa adapter disabled; authorized SDK not supplied");
#endif
}
}
