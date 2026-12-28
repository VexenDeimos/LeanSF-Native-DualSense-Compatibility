#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <span>
#include <string_view>

namespace leancompat {
using Rva=std::uint32_t;
struct CodeSpan {Rva first,end;};
struct LeanBuild {
    const char* version;
    const char* digest;
    std::size_t fileSize;
    Rva imageSize,iat,importRva,thunkRva,nameRva,stubRva;
    Rva padEnabled,left,right,adsOnly,adsAt;
    Rva modify,select,back,layout,layoutMode;
    Rva inspect,modOn,boxOn,confirm,grid,wheel,rowStep;
    Rva leanOrig,leanThunk,tickVtable;
    std::array<Rva,6> methods;
    std::span<const CodeSpan> menuChecks,tickChecks;
    constexpr std::array<unsigned char,6> stub() const noexcept {
        const auto d=iat-(stubRva+6);
        return {0xff,0x25,static_cast<unsigned char>(d),static_cast<unsigned char>(d>>8),
            static_cast<unsigned char>(d>>16),static_cast<unsigned char>(d>>24)};
    }
};
inline constexpr CodeSpan menu272[]{
    {0x6398a,0x6399e},{0x8a351,0x8a3cf},{0x8ac59,0x8ac64},{0x874ca,0x874d0},
    {0x58b66,0x58b79},{0x7a012,0x7a048},{0x43a24,0x43a8c},{0x5895a,0x58975},
    {0x8ac64,0x8ac71},{0x8af01,0x8af28},{0x62f0d,0x62f14},{0x8a8b0,0x8a8d7},{0x8b362,0x8b388}
};
inline constexpr CodeSpan tick272[]{
    {0x58bfb,0x58c02},{0x58c79,0x58c7e},{0x842a0,0x842b8},{0x93710,0x93719}
};
// 2.9.0 has a larger controller settings block and non-contiguous menu state.
// Include the pad-vs-key label selector and both cached and discovery polls.
inline constexpr CodeSpan menu290[]{
    {0x76e99,0x76eab},{0x7702a,0x7703e},{0xab681,0xab6ff},{0xabf89,0xabfa1},
    {0xa7daa,0xa7db0},{0x6b496,0x6b4a9},{0x94801,0x94837},{0x47904,0x4796c},
    {0x6b28a,0x6b2a5},{0xac231,0xac258},{0x761ed,0x761f4},{0xabbe0,0xabc0b},
    {0xac692,0xac6b8},{0x96071,0x96078},{0x7a78f,0x7a7b6},{0x96719,0x96722},
    {0x967d5,0x967e0},{0x52c39,0x52c53},{0x52cbb,0x52cd2}
};
inline constexpr CodeSpan tick290[]{
    {0x6b52b,0x6b532},{0x6b5a9,0x6b5ae},{0xa1950,0xa1968},{0xb7660,0xb7669}
};
inline constexpr LeanBuild supported[]{
    {"2.7.2","5f62a2ae9f7e416205b8eb80076696199b0a515107790bc93cdc80e044b6c5fc",1390592,
     0x166000,0xdc718,0x141ddc,0x142688,0x1429f0,0xcfd2d,
     0x14d87c,0x14d880,0x14d884,0x14d888,0x14d88c,
     0x14dc3c,0x14dc44,0x14dc48,0x14dc68,0x14dc58,
     0x14de66,0x14de6d,0x14de67,0x14df8f,0x14df8d,0x14def8,0x14deec,
     0x14df48,0x8a320,0x1036e8,
     {0x92840,0x92840,0x93710,0x95bd0,0x92df0,0x94630},menu272,tick272},
    {"2.9.0","d98e46a2e28bf15c03f75239fe65e37f893205700b495c0b5ad4ee145bd9c508",1590272,
     0x197000,0x101728,0x16f7b8,0x170070,0x1703f0,0xf3d2d,
     0x17bf0c,0x17bf10,0x17bf14,0x17bf18,0x17bf1c,
     0x17c308,0x17c310,0x17c314,0x17c334,0x17c324,
     0x17c50e,0x17c66d,0x17c50f,0x17c79d,0x17c767,0x17c700,0x17c6f4,
     0x17c750,0xab650,0x12e970,
     {0xb6770,0xb6770,0xb7660,0xb9ae0,0xb6d20,0xb84d0},menu290,tick290},
};
constexpr const LeanBuild* identify(std::size_t size,std::string_view digest) noexcept {
    for(const auto& item:supported)if(item.fileSize==size && digest==item.digest)return &item;
    return nullptr;
}
constexpr bool knownSize(std::size_t size) noexcept {
    for(const auto& item:supported)if(item.fileSize==size)return true;
    return false;
}
}
