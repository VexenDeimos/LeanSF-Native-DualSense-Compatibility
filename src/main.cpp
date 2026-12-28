#include "SFSE/SFSE.h"
#include "Hid.h"
#include "SadMappedButtons.h"
#include "MenuBridge.h"
#include "LeanBuilds.h"
#include <Xinput.h>
#include <bcrypt.h>
#include <array>
#include <atomic>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <vector>
#include <string>
#undef ERROR
namespace {
using GetState=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
static_assert(sizeof(XINPUT_STATE)==16);
std::atomic<GetState> original{nullptr};
std::atomic<bool> installed{false};
struct Runtime {std::mutex lock;leancompat::Hid input;leancompat::Packet packet;std::uint32_t lastMapped{};};
Runtime& runtime(){static auto* r=new Runtime;return *r;}
// Optional SAD mapping interface: diagnostics only, V1 ABI unchanged.
std::uint32_t readSadMappedButtons(std::uint32_t transport) noexcept {
    static unsigned last=0xFFFFFFFFu; // serialized by Runtime.lock
    const auto note=[transport](unsigned status) noexcept {
        const auto key=(transport<<8u)|status;
        if(key==last)return;
        last=key;
        try {
            constexpr const char* names[]={"UNKNOWN_TRANSPORT","MODULE_NOT_FOUND","EXPORT_NOT_FOUND","EXPORT_RESOLVED"};
            REX::INFO("LeanSF compatibility: SAD query transport={} status={}",transport,names[status]);
        } catch (...) {}
    };
    if(!transport){note(0);return 0;}
    const auto mod=GetModuleHandleW(L"StarfieldDualSense.dll");
    if(!mod){note(1);return 0;}
    using Query=std::uint32_t(*)(std::uint32_t) noexcept;
    const auto query=reinterpret_cast<Query>(GetProcAddress(mod,"SAD_GetMappedControllerButtonsV1"));
    if(!query){note(2);return 0;}
    note(3);
    return query(transport);
}
DWORD WINAPI translated(DWORD slot,XINPUT_STATE* state) noexcept {
    auto f=original.load(std::memory_order_acquire);if(!f)return ERROR_DEVICE_NOT_CONNECTED;
    const auto result=f(slot,state);
    if(!state||slot!=0)return result;
    try{
        auto& r=runtime();std::scoped_lock lock(r.lock);
        bool absent=result==ERROR_DEVICE_NOT_CONNECTED;
        if(absent)for(DWORD i=1;i<4;++i){XINPUT_STATE other{};if(f(i,&other)!=ERROR_DEVICE_NOT_CONNECTED){absent=false;break;}}
        if(!leancompat::canSupply(slot,result==ERROR_DEVICE_NOT_CONNECTED,absent)){r.input.reset();r.packet.invalidate();leancompat::menuSample(std::nullopt);return result;}
        auto p=r.input.poll();
        if(!p){leancompat::menuSample(std::nullopt);r.packet.invalidate();r.lastMapped=0;return result;}
        const auto mapped=readSadMappedButtons(r.input.transport());
        if(mapped!=r.lastMapped){
            REX::INFO("LeanSF compatibility: SAD logical mapped controller bits 0x{:04X}",mapped);
            r.lastMapped=mapped;
        }
        p->buttons=leancompat::mergeSadMappedButtons(p->buttons,mapped);
        leancompat::menuSample(p);
        XINPUT_STATE x{};x.dwPacketNumber=r.packet.update(*p);
        x.Gamepad.wButtons=p->buttons;x.Gamepad.bLeftTrigger=p->lt;x.Gamepad.bRightTrigger=p->rt;
        x.Gamepad.sThumbLX=p->lx;x.Gamepad.sThumbLY=p->ly;x.Gamepad.sThumbRX=p->rx;x.Gamepad.sThumbRY=p->ry;
        *state=x;return ERROR_SUCCESS;
    }catch(...){return result;}
}
std::string sha256(const std::vector<std::uint8_t>& data){
    BCRYPT_ALG_HANDLE a=nullptr;std::array<unsigned char,32> hash{};
    if(BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return {};
    auto status=BCryptHash(a,nullptr,0,const_cast<PUCHAR>(data.data()),static_cast<ULONG>(data.size()),hash.data(),static_cast<ULONG>(hash.size()));
    BCryptCloseAlgorithmProvider(a,0);if(status<0)return {};
    constexpr char hex[]="0123456789abcdef";std::string out;for(auto v:hash){out+=hex[v>>4];out+=hex[v&15];}return out;
}
bool region(const void* p,std::size_t n,HMODULE mod){
    MEMORY_BASIC_INFORMATION m{};
    if(!VirtualQuery(p,&m,sizeof(m))||m.AllocationBase!=mod||m.State!=MEM_COMMIT||m.Type!=MEM_IMAGE||(m.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return false;
    auto a=reinterpret_cast<std::uintptr_t>(p),b=reinterpret_cast<std::uintptr_t>(m.BaseAddress);
    return a>=b&&a-b<=m.RegionSize&&n<=m.RegionSize-(a-b);
}
bool install(){
    auto mod=GetModuleHandleW(L"LeanSF.dll");if(!mod){REX::WARN("LeanSF compatibility: original DLL not loaded; inactive");return false;}
    std::array<wchar_t,32768> path{};auto len=GetModuleFileNameW(mod,path.data(),static_cast<DWORD>(path.size()));
    if(!len||len>=path.size())return false;
    std::ifstream f(std::filesystem::path(path.data()),std::ios::binary|std::ios::ate);
    const auto length=static_cast<std::streamoff>(f.tellg());
    if(!f||length<=0||!leancompat::knownSize(static_cast<std::size_t>(length))){REX::WARN("LeanSF compatibility: unreviewed file size; inactive");return false;}
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));f.seekg(0);if(!f.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size())))return false;
    auto hash=sha256(bytes);REX::INFO("LeanSF compatibility: original SHA256 {}",hash);
    const auto* profile=leancompat::identify(bytes.size(),hash);
    if(!profile){REX::WARN("LeanSF compatibility: unreviewed DLL; inactive");return false;}
    REX::INFO("LeanSF compatibility: identified LeanSF {}",profile->version);
    const auto iat=profile->iat, importRva=profile->importRva, thunkRva=profile->thunkRva;
    const auto nameRva=profile->nameRva, stubRva=profile->stubRva, imageSize=profile->imageSize;
    const auto stub=profile->stub();
    auto base=reinterpret_cast<std::uint8_t*>(mod);
    if(!region(base,4096,mod))return false;
    auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<0||static_cast<std::size_t>(dos->e_lfanew)>4096-sizeof(IMAGE_NT_HEADERS64))return false;
    auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC||nt->OptionalHeader.SizeOfImage!=imageSize||nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress!=importRva)return false;
    if(!region(base+importRva,sizeof(IMAGE_IMPORT_DESCRIPTOR),mod)||!region(base+thunkRva,16,mod)||!region(base+nameRva,15,mod)||!region(base+stubRva,stub.size(),mod)||!region(base+iat,sizeof(void*),mod))return false;
    auto desc=reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base+importRva);
    auto thunk=reinterpret_cast<const ULONGLONG*>(base+thunkRva);
    if(desc->OriginalFirstThunk!=thunkRva||desc->FirstThunk!=iat||desc->Name!=nameRva||thunk[0]!=(IMAGE_ORDINAL_FLAG64|2ull)||thunk[1]!=0||std::memcmp(base+nameRva,"XINPUT1_4.dll",14)!=0||std::memcmp(base+stubRva,stub.data(),stub.size())!=0){REX::WARN("LeanSF compatibility: mapped import/stub mismatch; inactive");return false;}
    auto xi=GetModuleHandleW(L"XINPUT1_4.dll");if(!xi)return false;
    auto byName=GetProcAddress(xi,"XInputGetState"),byOrdinal=GetProcAddress(xi,MAKEINTRESOURCEA(2));
    auto slot=reinterpret_cast<void* volatile*>(base+iat);
    if(!byName||byName!=byOrdinal||*slot!=reinterpret_cast<void*>(byName)){REX::WARN("LeanSF compatibility: unexpected original XInput pointer; inactive");return false;}
    original.store(reinterpret_cast<GetState>(byName),std::memory_order_release);
    DWORD old{};if(!VirtualProtect(const_cast<void**>(slot),sizeof(void*),PAGE_READWRITE,&old))return false;
    auto prev=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(&translated),reinterpret_cast<void*>(byName));
    DWORD ignored{};if(!VirtualProtect(const_cast<void**>(slot),sizeof(void*),old,&ignored))REX::WARN("LeanSF compatibility: could not restore IAT protection");
    if(prev!=reinterpret_cast<void*>(byName)){REX::WARN("LeanSF compatibility: IAT changed; inactive");return false;}
    leancompat::prepareMenu(mod,bytes,*profile);
    installed.store(true,std::memory_order_release);REX::INFO("LeanSF compatibility: v1.0.3 verified LeanSF {} | scoped XInput bridge ACTIVE",profile->version);return true;
}
void message(SFSE::MessagingInterface::Message* m){
    if(!m||(m->type!=SFSE::MessagingInterface::kPostLoad&&m->type!=SFSE::MessagingInterface::kPostDataLoad)||installed.load(std::memory_order_acquire))return;
    try{if(!install())REX::WARN("LeanSF compatibility: no bridge installed");}catch(...){REX::WARN("LeanSF compatibility: setup exception; inactive");}
}
}
SFSE_PLUGIN_LOAD(const SFSE::LoadInterface* sfse){
    if(!sfse)return false;SFSE::Init(sfse);
    REX::INFO("LeanSF compatibility: SAD companion query diagnostics ACTIVE");
    if(sfse->RuntimeVersion()!=SFSE::RUNTIME_SF_1_16_244){REX::WARN("LeanSF compatibility: unsupported game runtime; inactive");return true;}
    if(const auto* m=SFSE::GetMessagingInterface();!m||!m->RegisterListener(message))REX::WARN("LeanSF compatibility: messaging unavailable");return true;
}
