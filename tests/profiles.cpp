#include "LeanBuilds.h"
#include <array>
#include <cstdlib>
#include <iostream>
#include <string>
using namespace leancompat;
void require(bool b,const char* why) {
    if(!b){std::cerr<<"Profile check failed: "<<why<<'\n';std::exit(1);}
}
int main(){
    require(std::size(supported)==2,"expected both 2.7.2 and 2.9.0");
    require(identify(1590272,"d98e46a2e28bf15c03f75239fe65e37f893205700b495c0b5ad4ee145bd9c508")
        ==&supported[1],"2.9.0 release not recognized");
    for(const auto& profile:supported){
        const auto size=profile.fileSize;
        std::string hash=profile.digest;
        require(hash.size()==64 && knownSize(size) && identify(size,hash)==&profile,"version selection");
        require(!identify(size-1,hash),"wrong length");
        hash[0]=hash[0]=='0'?'1':'0';
        require(!identify(size,hash),"unknown build");
        for(const auto& list:{profile.menuChecks,profile.tickChecks}){
            require(!list.empty(),"no instruction checks");
            for(auto span:list)require(span.first>=0x1000 && span.end>span.first &&
               span.end<=profile.imageSize && span.end-0xc00<=size,"invalid span");
        }
        for(auto offset:{profile.iat,profile.leanOrig,profile.tickVtable})
            require(offset%8==0 && offset+8<profile.imageSize,"invalid pointer slot");
        for(auto offset:{profile.left,profile.right,profile.adsAt,profile.modify,profile.select,profile.back,
              profile.layout,profile.layoutMode,profile.rowStep,profile.wheel})
            require(offset%4==0 && offset+4<profile.imageSize,"invalid field");
        for(auto offset:profile.methods)require(offset>=0x1000 && offset<profile.imageSize,"bad menu method");
        std::cout<<"PASS: version, layout and unsupported-file tests for LeanSF "<<profile.version<<'\n';
    }
    static_assert(supported[1].stub()==std::array<unsigned char,6>{0xff,0x25,0xf5,0xd9,0,0});
    static_assert(supported[0].stub()==std::array<unsigned char,6>{0xff,0x25,0xe5,0xc9,0,0});
}
