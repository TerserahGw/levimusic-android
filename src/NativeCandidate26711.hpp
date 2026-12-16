#pragma once
#include "NativeCandidate26703.hpp"

namespace lyra_26711 {
// Android ARM64 hotfix. Shared object layouts are verified separately from
// the relocated function entries before the world renderer can install.
inline constexpr std::string_view buildId="fe42af0577971740c92ff18cd32978ef4287d824";
inline constexpr std::string_view sha256="7ae9279191234d091f3c987ecb08014c45ee220e2bd735f3a63bae28c0e8d329";
inline constexpr std::array<lm_world3d::Binding,lm_world3d::BindingCount> bindings{{
    {0xa4f8d0c,"E8 0F 19 FC FD 7B 01 A9 FC 6F 02 A9 FA 67 03 A9 F8 5F 04 A9 F6 57 05 A9 F4 4F 06 A9 FD 43 00 91 FF C3 09 D1 54 D0 3B D5 F3 03 00 AA 88 16 40 F9"},
    {0xad69980,"FF 83 07 D1 EE AB 00 FD ED B3 15 6D EB AB 16 6D E9 A3 17 6D FD FB 18 A9 FC CF 00 F9 FA 67 1A A9 F8 5F 1B A9 F6 57 1C A9 F4 4F 1D A9 FD 23 06 91 57 D0 3B D5 F3 03 00 AA F4 03 02 AA E8 16 40 F9"},
    {0xa1ed7d0,"FD 7B BC A9 F8 5F 01 A9 F6 57 02 A9 F4 4F 03 A9 FD 03 00 91 08 60 4A 39 09 54 49 39 08 01 09 2A 28 0E 00 35 F3 03 00 AA 1F 90 02 B9 F6 03 04 2A"},
    {0xa1edd84,"E8 6F A8 52 0C 50 49 39 04 01 27 1E 00 08 24 1E 21 08 24 1E 42 08 24 1E 63 08 24 1E 08 00 38 1E 29 00 38 1E 4A 00 38 1E 6B 00 38 1E EC 02 00 37"},
    {0xa1ee020,"FF C3 02 D1 EA 1B 00 FD E9 23 04 6D FD 7B 05 A9 FC 6F 06 A9 FA 67 07 A9 F8 5F 08 A9 F6 57 09 A9 F4 4F 0A A9 FD 43 01 91 5B D0 3B D5 68 17 40 F9"},
    {0xad31764,"FD 7B BC A9 FC 5F 01 A9 F6 57 02 A9 F4 4F 03 A9 FD 03 00 91 FF C3 09 D1 57 D0 3B D5 F6 03 00 AA E0 03 01 AA E8 16 40 F9 F4 03 03 AA F5 03 02 AA"},
    {0x902bccc,"80 8C 05 F0 00 20 33 91 A1 83 00 D1 A2 43 01 D1 E4 83 01 91 E3 03 14 AA 25 00 80 52 1E D2 46 94 F4 37 40 F9 FF 7F 06 A9 F4 06 00 B4 81 22 00 91"}
}};
inline constexpr lm_world3d::Profile profile{
    "1.26.71.1",buildId,lyra_26703::rendererPlayer,lyra_26703::camera,
    lyra_26703::tessellator,lyra_26703::rotation,lyra_26703::level,bindings
};
inline constexpr std::uintptr_t materialGroup=0x141bece8;
inline constexpr lm_world3d::Binding renderCoordinates{0xad699f0,"68 22 42 F9 0C E4 00 2F 0D E4 00 2F 0E E4 00 2F 09 1D 46 BD 0A 21 46 BD 00 29 46 BD 01 2D 46 BD 0B 25 46 BD"};
inline constexpr lm_world3d::Binding tessContext{0x8d431b4,"3A 5B 40 F9 E0 03 1A AA A2 00 80 52 43 00 80 52 E4 03 1F 2A 82 A9 52 94"};
inline constexpr lm_world3d::Binding ctorThunk{0xda03308,"DD 28 71 15"};
inline constexpr lm_world3d::Binding ctor{0x1364d67c,"FF 03 01 D1 FD 7B 02 A9 F4 4F 03 A9 FD 83 00 91 54 D0 3B D5 F3 03 00 AA 88 16 40 F9 A8 83 1F F8 E2 01 00 B4"};
inline constexpr lm_world3d::Binding ctorLayout{0x1364d6dc,"E0 03 00 91 68 02 00 F9 B3 35 06 94 E0 03 C0 3D E8 0B 40 F9 7F 22 00 B9 7F 16 00 F9 60 82 80 3C 68 0E 00 F9"};
inline constexpr lm_world3d::Binding keyDispatch{0x1364d168,"68 22 40 B9 1F 05 00 31 00 06 00 54 58 51 00 90 18 03 25 91 E9 3F 00 91 08 7B 68 F8 E9 0B 00 F9 E0 43 00 91 61 22 00 91 00 01 3F D6"};
inline constexpr lm_world3d::Binding meshReturn{0xa1e08ec,"C9 26 40 F9 88 26 00 A9 89 00 00 B4"};
inline constexpr lm_world3d::Binding materialLookup{0xa1e0a20,"00 80 00 D1 93 FF FF 17"};
inline constexpr lm_world3d::Binding materialPointee{0xa1e0870,"FF C3 01 D1 FD 7B 01 A9 FB 13 00 F9 FA 67 03 A9 F8 5F 04 A9 F6 57 05 A9 F4 4F 06 A9 FD 43 00 91 5A D0 3B D5 F4 03 08 AA F3 03 00 AA 48 17 40 F9"};
inline constexpr lm_world3d::Binding materialMap{0xa1e05b0,"78 1E 40 F9 D8 05 00 B5 F8 03 13 AA 00 8F 45 F8 18 12 02 94 1F 7F 00 A9 18 83 1F F8 68 02 03 91"};
inline constexpr lm_world3d::Binding materialUse{0xa26920c,"00 0A 80 52 77 42 00 91 67 AC DD 94 C1 02 40 F9 F4 03 00 AA E0 5F 00 A9 FF 43 00 39 1F 54 81 A8 92 63 DE 94 21 03 23 9E 68 0E 40 F9 60 22 40 BD"};
inline constexpr lm_world3d::Binding del{0xda04500,"2C 5F 77 15"};
inline constexpr lm_world3d::Binding delTarget{0x137dc1b0,"D0 45 00 F0 11 0A 41 F9 10 42 08 91 20 02 1F D6"};
inline constexpr lm_world3d::Binding isGliding{0xf2d45d0,"01 04 80 52 82 EA 0A 14"};
inline constexpr lm_world3d::Binding onGround{0xfaf4b70,"09 04 40 F9 0A 14 8F 52 0A 52 B8 72 2B A1 43 A9"};
inline constexpr lm_world3d::Binding cameraBasis{0xad9ab44,"75 82 11 BD 72 16 43 FD 10 2A 33 1E 76 86 11 BD 31 2A 34 1E 77 8A 11 BD 67 8E 11 BD 70 92 11 BD D0 08 25 1E 71 96 11 BD"};
inline constexpr lm_world3d::Binding water{0xf58f438,"FF 43 01 D1 FD 7B 02 A9 F6 57 03 A9 F4 4F 04 A9 FD 83 00 91 56 D0 3B D5"};
inline constexpr lm_world3d::Binding solid{0xfcc7ea0,"09 00 40 F9 23 08 40 B9 28 08 40 29 24 E1 40 F9 E1 03 08 2A 80 00 1F D6"};
inline constexpr lm_world3d::Binding waterLayout{0xf58f49c,"88 1A 41 F9 00 E4 00 2F 89 1E 41 F9"};
inline constexpr lm_world3d::Binding actorLayout{0xf5b2d18,"88 22 41 F9 00 10 2E 1E 09 21 40 2D E0 03 14 AA DD 63 3D 97 03 E4 00 2F 04 10 3C 1E 80 FA 40 F9"};
}
