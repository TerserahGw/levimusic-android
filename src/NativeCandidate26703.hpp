#pragma once
#include "WorldLyricsBindings.hpp"
namespace lyra_26703 {
// Exact bindings from the user-provided 1.26.70.3 ARM64 ELF.  Every object
// offset below is backed by a second, independently matched 1.26.66.1 code
// path; scripts/audit_native_26703.py asserts the actual AArch64 loads and
// branch targets before this profile is accepted by CI.
inline constexpr std::string_view buildId="c49cfa3e05869104c8915406b8865945b9d9c8a7";
inline constexpr std::string_view sha256="0ce861be6f1cee8b7d401c858bdbe5c76b0a35c72f1186d2e794e6c4b5cbae3d";
inline constexpr std::array<lm_world3d::Binding,7> bindings{{
 {0xa4d327c,"E8 0F 19 FC FD 7B 01 A9 FC 6F 02 A9 FA 67 03 A9 F8 5F 04 A9 F6 57 05 A9 F4 4F 06 A9 FD 43 00 91 FF C3 09 D1 54 D0 3B D5 F3 03 00 AA 88 16 40 F9"},
 {0xad43ec4,"FF 83 07 D1 EE AB 00 FD ED B3 15 6D EB AB 16 6D E9 A3 17 6D FD FB 18 A9 FC CF 00 F9 FA 67 1A A9 F8 5F 1B A9 F6 57 1C A9 F4 4F 1D A9 FD 23 06 91 57 D0 3B D5 F3 03 00 AA F4 03 02 AA E8 16 40 F9"},
 {0xa1c7d40,"FD 7B BC A9 F8 5F 01 A9 F6 57 02 A9 F4 4F 03 A9 FD 03 00 91 08 60 4A 39 09 54 49 39 08 01 09 2A 28 0E 00 35 F3 03 00 AA 1F 90 02 B9 F6 03 04 2A"},
 {0xa1c82f4,"E8 6F A8 52 0C 50 49 39 04 01 27 1E 00 08 24 1E 21 08 24 1E 42 08 24 1E 63 08 24 1E 08 00 38 1E 29 00 38 1E 4A 00 38 1E 6B 00 38 1E EC 02 00 37"},
 {0xa1c8590,"FF C3 02 D1 EA 1B 00 FD E9 23 04 6D FD 7B 05 A9 FC 6F 06 A9 FA 67 07 A9 F8 5F 08 A9 F6 57 09 A9 F4 4F 0A A9 FD 43 01 91 5B D0 3B D5 68 17 40 F9"},
 {0xad0bca8,"FD 7B BC A9 FC 5F 01 A9 F6 57 02 A9 F4 4F 03 A9 FD 03 00 91 FF C3 09 D1 57 D0 3B D5 F6 03 00 AA E0 03 01 AA E8 16 40 F9 F4 03 03 AA F5 03 02 AA"},
 {0x900662c,"80 8C 05 B0 00 20 2C 91 A1 83 00 D1 A2 43 01 D1 E4 83 01 91 E3 03 14 AA 25 00 80 52 22 D1 46 94 F4 37 40 F9 FF 7F 06 A9 F4 06 00 B4 81 22 00 91"}
}};
inline constexpr size_t rendererPlayer=0x440,camera=0x61c,tessellator=0xb0;
inline constexpr size_t stateVector=0x230,rotation=0x240,level=0x1f0;
inline constexpr size_t dimension=0x1e0,blockSource=0xd0,solidVtableSlot=0x1c0;
inline constexpr size_t cameraForward=0x1180,cameraUp=0x118c;
inline constexpr uintptr_t isGlidingRva=0xf2ae3a0,onGroundRva=0xface91c;
inline constexpr uintptr_t waterRva=0xf5691e4,solidRva=0xfca1bf8;
inline constexpr uintptr_t cameraEvidenceRva=0xad75088;
inline constexpr lm_world3d::Profile profile{
 "1.26.70.3",buildId,rendererPlayer,camera,tessellator,rotation,level,bindings
};
inline constexpr bool hookReady=true;
}
