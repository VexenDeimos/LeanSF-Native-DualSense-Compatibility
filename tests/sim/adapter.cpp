// Exercise the production modules with a non-executable copy of a known mod.
// All external calls use doubles. No Starfield or LeanSF code is executed.
#include <iostream>
#include <cassert>
#include "../../src/main.cpp"
#include "../../src/MenuBridge.cpp"
namespace sim {
inline int xbox=-1;
inline std::optional<leancompat::Pad> sample=leancompat::Pad{};
DWORD get(DWORD i,XINPUT_STATE* out){
    if(int(i)!=xbox||!out)return ERROR_DEVICE_NOT_CONNECTED;
    *out={};out->Gamepad.wButtons=0x8000;return 0;
}
template<class T> T field(const std::vector<std::uint8_t>& bytes,std::size_t off){
    assert(off+sizeof(T)<=bytes.size());T x;std::memcpy(&x,bytes.data()+off,sizeof x);return x;
}
template<class T> void put(unsigned rva,T x){
    assert(rva+sizeof(T)<=image.size());std::memcpy(image.data()+rva,&x,sizeof x);
}
void mapFile(const std::vector<std::uint8_t>& bytes,const leancompat::LeanBuild& p){
    const auto nt=field<DWORD>(bytes,60);
    const auto opt=nt+24;
    const auto sections=opt+field<std::uint16_t>(bytes,nt+20);
    const auto base=field<ULONGLONG>(bytes,opt+24);
    image.resize(p.imageSize);
    protection.resize(image.size()/4096,PAGE_READONLY);
    std::memcpy(image.data(),bytes.data(),field<DWORD>(bytes,opt+60));
    for(unsigned i=0;i<field<std::uint16_t>(bytes,nt+6);++i){
        const auto s=sections+i*40;
        const auto count=field<DWORD>(bytes,s+8),start=field<DWORD>(bytes,s+12);
        const auto size=field<DWORD>(bytes,s+16),raw=field<DWORD>(bytes,s+20),flags=field<DWORD>(bytes,s+36);
        assert(start+size<=image.size()&&raw+size<=bytes.size());
        std::memcpy(image.data()+start,bytes.data()+raw,size);
        for(auto j=start;j<start+count;j+=4096)
            protection.at(j>>12)=flags&0x20000000?PAGE_EXECUTE_READ:flags&0x80000000?PAGE_READWRITE:PAGE_READONLY;
    }
    for(unsigned i=0;i<p.methods.size();++i){
        auto where=p.tickVtable+i*8;
        assert(field<ULONGLONG>(image,where)==base+p.methods[i]);
        put(where,image.data()+p.methods[i]);
    }
    input=reinterpret_cast<FARPROC>(&get);
    put(p.iat,input);
    eventSlot=image.data()+p.leanThunk;
    put(p.leanOrig,gameCode());
}
}
namespace leancompat {
void updatePrompts(bool,Bindings){}
void Hid::reset() noexcept {}
std::optional<Pad> Hid::poll(){length_=64;return sim::sample;}
}
int main(int argc,char** argv){
    using namespace leancompat;
    assert(argc==3);
    std::string scenario=argv[2];
    std::ifstream file(argv[1],std::ios::binary);
    std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file),{}};
    auto profile=identify(bytes.size(),sha256(bytes));
    assert(profile);
    const auto& p=*profile;
    sim::mapFile(bytes,p);
    sim::path=std::filesystem::path(argv[1]).wstring();
    auto& image=sim::image;
    if(scenario=="missing")sim::loaded=false;
    if(scenario=="ordinal")sim::sameOrdinal=false;
    if(scenario=="foreign")sim::put(p.iat,&sim::windows);
    if(scenario=="stub")image[p.stubRva]^=0x01;
    if(scenario=="menu")image[p.menuChecks.front().first]^=0x01;
    if(scenario=="tick")image[p.tickChecks.front().first]^=0x01;
    if(scenario=="conflict")sim::eventSlot=&sim::windows;
    if(scenario=="write")sim::failWrite=image.data()+p.iat;
    auto initial=sim::field<void*>(image,p.iat);
    const bool active=install();
    if(scenario=="missing"||scenario=="ordinal"||scenario=="foreign"||scenario=="stub"||scenario=="write"){
        assert(!active && initial==sim::field<void*>(image,p.iat) && !mod.load());return 0;
    }
    assert(active && sim::field<GetState>(image,p.iat)==&translated);
    if(scenario=="menu"){assert(!mod.load() && !tickActive.load());return 0;}
    assert(mod.load()==image.data() && tickActive.load()==(scenario!="tick"));
    image[p.padEnabled]=image[p.inspect]=image[p.modOn]=1;
    sim::put(p.rowStep,3.f);
    sim::put(p.wheel,0);
    sim::put(p.modify,0x4000);sim::put(p.select,0x1000);sim::put(p.back,0x2000);sim::put(p.layout,0x200);
    XINPUT_STATE state{};
    auto poll=[&](int buttons){
        sim::now+=30;
        sim::sample->buttons=buttons;
        assert(translated(0,&state)==0 && state.Gamepad.wButtons==buttons);
        return sim::field<int>(image,p.wheel);
    };
    assert(poll(0)==0);
    if(scenario=="conflict"){assert(poll(2)==0 && !hookActive.load() && sim::eventSlot==&sim::windows);return 0;}
    assert(hookActive.load());
    assert(poll(2)==3 && poll(2)==3 && poll(0)==3 && poll(4)==2);
    image[p.confirm]=1;assert(poll(0)==2 && poll(2)==2);
    image[p.confirm]=0;image[p.boxOn]=1;assert(poll(0)==2 && poll(8)==2);
    sim::xbox=1;assert(translated(0,&state)==ERROR_DEVICE_NOT_CONNECTED);
    assert(translated(1,&state)==0 && state.Gamepad.wButtons==0x8000);
    sim::xbox=0;assert(translated(0,&state)==0 && state.Gamepad.wButtons==0x8000);
    sim::xbox=-1;sim::sample.reset();assert(translated(0,&state)==ERROR_DEVICE_NOT_CONNECTED);
}
