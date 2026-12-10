#include "Input.h"
#include <array>
#include <cstdlib>
#include <iostream>
using namespace leancompat;
void check(bool c){if(!c){std::cerr<<"failure\n";std::exit(1);}}
template<std::size_t N> void test(){
    constexpr std::size_t o=N==64?1:2;std::array<std::uint8_t,N> r{};r[0]=N==64?1:0x31;
    for(int i=0;i<4;++i)r[o+i]=128;
    r[o+7]=8;
    auto p=decode(r);check(p&&*p==Pad{});
    constexpr std::uint16_t hats[]={1,9,8,10,2,6,4,5,0};
    for(unsigned i=0;i<9;++i){r[o+7]=i;check(decode(r)->buttons==hats[i]);}
    for(unsigned i=9;i<16;++i){r[o+7]=i;check(!decode(r));}
    constexpr std::uint16_t face[]={0x4000,0x1000,0x2000,0x8000};
    for(unsigned i=0;i<4;++i){r[o+7]=8|(0x10<<i);check(decode(r)->buttons==face[i]);}
    r[o+7]=8;constexpr std::uint16_t mask[]={0x100,0x200,0,0,0x20,0x10,0x40,0x80};
    for(unsigned i=0;i<8;++i){r[o+8]=1<<i;check(decode(r)->buttons==mask[i]);}
    r[o+8]=0x40;r[o+7]=6;r[o+4]=255;r[o+5]=120;r[o]=0;r[o+1]=0;r[o+2]=255;r[o+3]=255;
    p=decode(r);check(p&&p->buttons==0x44&&p->lt==255&&p->rt==120&&p->lx==-32768&&p->ly==32767&&p->rx==32767&&p->ry==-32767);
    r[o+7]=8;r[o+8]=0;r[o+4]=0;check(decode(r)->buttons==0&&decode(r)->lt==0);
    r[0]=0;check(!decode(r));
}
int main(){test<64>();test<78>();std::array<std::uint8_t,10> truncated{};check(!decode(truncated));
    check(axis(128)==0&&axis(0)==-32768&&axis(255)==32767);
    for(unsigned i=0;i<5;++i)for(bool a:{false,true})for(bool b:{false,true})check(canSupply(i,a,b)==(i==0&&a&&b));
    Packet t;Pad p{};check(t.update(p)==1&&t.update(p)==1);p.buttons=4;check(t.update(p)==2&&t.update(p)==2);p.buttons=0;check(t.update(p)==3);t.invalidate();check(t.update(p)==4);
    std::cout<<"USB/BT report, axes, buttons, combinations, release, malformed report, slot policy and packet tests passed\n";
}
