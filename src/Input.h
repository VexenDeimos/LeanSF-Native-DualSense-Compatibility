#pragma once
#include <cstdint>
#include <span>
#include <optional>
namespace leancompat {
struct Pad {
    std::uint16_t buttons{};
    std::uint8_t lt{}, rt{};
    std::int16_t lx{}, ly{}, rx{}, ry{};
    bool operator==(const Pad&) const = default;
};
constexpr std::int16_t axis(std::uint8_t v) noexcept {
    const int x=int(v)-128;
    return static_cast<std::int16_t>(x<0?x*256:x*32767/127);
}
constexpr std::int16_t invert(std::int16_t v) noexcept {
    return v==-32768?32767:static_cast<std::int16_t>(-v);
}
constexpr std::optional<Pad> decode(std::span<const std::uint8_t> r) noexcept {
    std::size_t o;
    if(r.size()==64&&r[0]==1)o=1;
    else if(r.size()==78&&r[0]==0x31)o=2;
    else return {};
    const auto p=r.subspan(o);const auto a=p[7],b=p[8];
    constexpr std::uint16_t hats[]={1,9,8,10,2,6,4,5,0};
    if((a&15)>8)return {};
    Pad s{};s.buttons=hats[a&15];
    if(a&0x10)s.buttons|=0x4000;
    if(a&0x20)s.buttons|=0x1000;
    if(a&0x40)s.buttons|=0x2000;
    if(a&0x80)s.buttons|=0x8000;
    if(b&1)s.buttons|=0x0100;
    if(b&2)s.buttons|=0x0200;
    if(b&0x10)s.buttons|=0x0020;
    if(b&0x20)s.buttons|=0x0010;
    if(b&0x40)s.buttons|=0x0040;
    if(b&0x80)s.buttons|=0x0080;
    s.lt=p[4];s.rt=p[5];s.lx=axis(p[0]);s.ly=invert(axis(p[1]));s.rx=axis(p[2]);s.ry=invert(axis(p[3]));
    return s;
}
constexpr bool canSupply(unsigned index,bool requestedAbsent,bool othersAbsent) noexcept {
    return index==0&&requestedAbsent&&othersAbsent;
}
struct Packet {
    std::uint32_t n{};bool valid{};Pad last{};
    std::uint32_t update(const Pad& p) noexcept {if(!valid||!(p==last)){++n;last=p;valid=true;}return n;}
    void invalidate() noexcept {valid=false;}
};
}
