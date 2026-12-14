#pragma once
#include <array>
#include <cstdint>
#include <string_view>
namespace lyra_proximity::native26703 {
// Candidate entrypoints, independently matched in the exact user-provided ELF.
// BedrockTools reference: QYCottage/BedrockTools@4e44324d215987e1bef5cbe249151c844b678d1d
// MIT (see third-party/BedrockTools-MIT.txt). Do NOT call before ABI/device validation.
inline constexpr std::string_view buildId="c49cfa3e05869104c8915406b8865945b9d9c8a7";
inline constexpr std::string_view sha256="0ce861be6f1cee8b7d401c858bdbe5c76b0a35c72f1186d2e794e6c4b5cbae3d";
struct Candidate { std::string_view name; std::uintptr_t rva; std::string_view prefix; };
inline constexpr std::array<Candidate,5> candidates{{
    {"LevelGetRuntimeActorList",0xfc37aac,"00 38 42 F9 E0 A7 02 14 08 14 40 F9 68 00 00 B4 08 01 40 39 68 00 00 36 00 1C 40 F9 C0 03 5F D6"},
    {"ActorIsPlayer",0xf56a78c,"09 08 40 F9 EA B1 84 52 AA 2B BF 72 2B A1 43 A9 08 01 0B CB 08 FD 43 D3 08 05 00 51 0C 01 0A 8A"},
    {"ActorGetNameTag",0xf581550,"FF C3 01 D1 FD 7B 04 A9 F5 2B 00 F9 F4 4F 06 A9 FD 03 01 91 55 D0 3B D5 F3 03 08 AA F4 03 00 AA"},
    {"BlockSourceGetDimensionId",0xfc9d1c0,"00 1C 40 F9 08 00 40 F9 01 11 40 F9 20 00 1F D6 00 1C 40 F9 C0 03 5F D6"},
    {"PlayerListPacketRead",0xd24c0b8,"FF 43 04 D1 FD 7B 0D A9 FC 5F 0E A9 F6 57 0F A9 F4 4F 10 A9 FD 43 03 91 56 D0 3B D5 00 E4 00 6F F5 03 08 AA"}
}};
inline constexpr bool deviceValidated=false;
}
