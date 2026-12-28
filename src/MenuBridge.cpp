#include "RE/Starfield.h"
#include "SFSE/SFSE.h"
#include "MenuBridge.h"
#include "LeanBuilds.h"
#include "MenuPolicy.h"
#include "PromptOverlay.h"
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <intrin.h>
#undef ERROR
namespace leancompat {
namespace {
// The immutable reviewed profile is published with mod's release store.
const LeanBuild* layoutRef=nullptr;
constexpr DWORD gameSlot=0x4d095a8,gameThunk=0x1ebeff0;
using Handler=void(*)(void*,const void*);
std::atomic<std::uint8_t*> mod{nullptr};
std::atomic<Handler> chain{nullptr},game{nullptr},sneakOriginal{nullptr};
std::atomic<bool> sneakActive{false};
// Exact, version-pinned MSVC std::function target for ModUI::Frame's
// [in] { Tick(in); } task only. Slot 2 is its void(void) invocation.
using TickCall=void(*)(void*);
std::atomic<TickCall> originalTick{nullptr};
std::atomic<bool> tickActive{false};
bool uiHadInspect=false; // main task thread only
// One packed publication keeps generation and owned-mask coherent across threads.
std::atomic<std::uint64_t> backSnapshot{0};
BackGesture backGesture;
std::array<BackCapture,16> sneakCaptures{}; // SneakHandler input dispatch thread only.
ULONGLONG nextSneakHook=0;
int lastLayoutBinding=-1,lastLayoutMode=-1;
bool uiHadModify=false,uiGrid=false; // SFSE main/task thread only.
std::atomic<bool> hookActive{false},taskPending{false},padMode{false};
std::atomic<ULONGLONG> stamp{0};std::atomic<unsigned> lt{0};
std::array<Capture,16> captures{}; // Favorites handler is called on game input dispatch thread.
NavEdges edges;
std::optional<Pad> lastPad;
ULONGLONG nextHook=0,nextUI=0,nextPC=0;
bool hadInspect=false;POINT lastCursor{};bool haveCursor=false, haveKeys=false;
std::array<bool,256> lastKeys{};
PromptMode promptMode;
bool region(const void* p,std::size_t n,HMODULE h,bool write=false,bool exec=false){
    MEMORY_BASIC_INFORMATION m{};if(!VirtualQuery(p,&m,sizeof(m))||m.AllocationBase!=h||m.State!=MEM_COMMIT||m.Type!=MEM_IMAGE||(m.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return false;
    auto a=reinterpret_cast<std::uintptr_t>(p),b=reinterpret_cast<std::uintptr_t>(m.BaseAddress);auto prot=m.Protect&0xff;
    if(a<b||a-b>m.RegionSize||n>m.RegionSize-(a-b))return false;
    if(write&&prot!=PAGE_READWRITE&&prot!=PAGE_WRITECOPY)return false;
    if(exec&&prot!=PAGE_EXECUTE&&prot!=PAGE_EXECUTE_READ&&prot!=PAGE_EXECUTE_READWRITE&&prot!=PAGE_EXECUTE_WRITECOPY)return false;
    return true;
}
template<class T>T read(const void* p){T x{};std::memcpy(&x,p,sizeof x);return x;}
// Aligned 32-bit and byte reads in a verified writable data section, matching the
// original atomic objects' ABI. Interlocked operations are used for shared atomic state.
bool flag(std::uint8_t* b,DWORD r){return _InterlockedCompareExchange8(reinterpret_cast<volatile char*>(b+r),0,0)!=0;}
LONG atom32(std::uint8_t* b,DWORD r){return InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(b+r),0,0);}
float atomicFloat(std::uint8_t* b,DWORD r){auto bits=atom32(b,r);float f;std::memcpy(&f,&bits,4);return f;}
Bindings binds(std::uint8_t* b){return {read<int>(b+layoutRef->modify),read<int>(b+layoutRef->select),read<int>(b+layoutRef->back),read<int>(b+layoutRef->layout)};}
bool foreground(){DWORD pid{};GetWindowThreadProcessId(GetForegroundWindow(),&pid);return pid==GetCurrentProcessId();}
bool recent(){auto s=stamp.load(std::memory_order_acquire);return s&&GetTickCount64()-s<=300;}
void favorites(void* self,const void* ev){
    const auto upstream=chain.load(std::memory_order_acquire), original=game.load(std::memory_order_acquire);
    auto* b=mod.load(std::memory_order_acquire);
    if(!upstream||!original)return; // published before slot exchange
    if(!b||!ev||read<std::uint32_t>(static_cast<const std::byte*>(ev)+8)!=2||read<std::uint32_t>(static_cast<const std::byte*>(ev)+0x10)!=0){upstream(self,ev);return;}
    const auto mask=nativeButton(read<int>(static_cast<const std::byte*>(ev)+0x30));
    // When the native bridge isn't supplying input, keep LeanSF's exact original behavior.
    if(!recent()){
        for(auto& c:captures)c={};
        upstream(self,ev);return;
    }
    if(!mask){original(self,ev);return;}
    const bool down=read<float>(static_cast<const std::byte*>(ev)+0x48)>0;
    const bool enabled=read<unsigned char>(b+layoutRef->padEnabled)!=0;
    const bool inInspect=flag(b,layoutRef->inspect), modifying=flag(b,layoutRef->modOn)||flag(b,layoutRef->boxOn);
    const float threshold=read<float>(b+layoutRef->adsAt);
    const bool aiming=std::isfinite(threshold)&&lt.load(std::memory_order_relaxed)/255.f>=threshold;
    const bool wants=foreground()&&shouldBlock(mask,read<int>(b+layoutRef->left),read<int>(b+layoutRef->right),read<unsigned char>(b+layoutRef->adsOnly)!=0,aiming,inInspect,modifying,enabled);
    auto& capture=captures[std::countr_zero(static_cast<unsigned>(mask))];
    if(capture.handle(down,wants)){
        static unsigned logs=0;if(down&&logs++<8)REX::INFO("LeanSF compatibility: Favorites swallowed (mask {:#x}, modify {})",mask,modifying);
        return;
    }
    // Do not invoke the old Xbox-ID comparison for native events: e.g. native Options
    // has the same numeric ID as Xbox D-pad Right. Forward unchanged to the verified game handler.
    original(self,ev);
}
// Only the game's crouch/sneak handler is filtered; LeanSF receives its
// original translated HID state and other game/menu handlers are untouched.
void sneak(void* self,const void* ev){
    auto original=sneakOriginal.load(std::memory_order_acquire);
    if(!original)return;
    auto* b=mod.load(std::memory_order_acquire);
    if(!b||!ev||read<std::uint32_t>(static_cast<const std::byte*>(ev)+8)!=2||read<std::uint32_t>(static_cast<const std::byte*>(ev)+0x10)!=0){original(self,ev);return;}
    const auto mask=nativeButton(read<int>(static_cast<const std::byte*>(ev)+0x30));
    if(!mask){original(self,ev);return;}
    const bool down=read<float>(static_cast<const std::byte*>(ev)+0x48)>0;
    auto& capture=sneakCaptures[std::countr_zero(static_cast<unsigned>(mask))];
    const auto snap=backSnapshot.load(std::memory_order_acquire);
    const auto generation=static_cast<std::uint32_t>(snap>>32);
    const bool native=recent()&&foreground()&&read<unsigned char>(b+layoutRef->padEnabled)!=0;
    const bool owned=native&&(static_cast<unsigned>(snap)&static_cast<unsigned>(mask))!=0;
    const bool physicalDown=(static_cast<unsigned>(snap>>16)&static_cast<unsigned>(mask))!=0;
    const bool modifying=flag(b,layoutRef->modOn)||flag(b,layoutRef->boxOn);
    const bool wants=native&&modifying&&(binds(b).back&mask)!=0;
    if(!native&&down){capture={};original(self,ev);return;}
    if(capture.handle(down,wants,generation,owned,physicalDown)){
        static unsigned logs=0;if(down&&logs++<16)REX::INFO("LeanSF compatibility: Back crouch event swallowed (mask {:#x}, modify {})",mask,modifying);
        return;
    }
    original(self,ev);
}
void trySneakHook(){
    if(sneakActive.load(std::memory_order_acquire))return;
    const auto now=GetTickCount64();if(now<nextSneakHook)return;nextSneakHook=now+1000;
    auto h=GetModuleHandleW(nullptr);
    // CommonLibSF pinned revision identifies this vtable, using the game's
    // established BSInputEventUser OnButtonEvent slot 8. Only an original
    // executable-owned function is eligible; do not overwrite another DLL's hook.
    REL::Relocation<std::uintptr_t> vtbl{RE::VTABLE::PlayerControls__SneakHandler[0]};
    auto* p=reinterpret_cast<std::uint8_t*>(vtbl.address())+8*sizeof(void*);
    if(!region(p,sizeof(void*),h))return;
    auto slot=reinterpret_cast<void* volatile*>(p);auto current=*slot;
    if(!current||!region(current,1,h,false,true)){
        static bool warned=false;if(!warned){warned=true;REX::WARN("LeanSF compatibility: Sneak handler not executable-owned; crouch guard inactive");}return;
    }
    DWORD old{};if(!VirtualProtect(p,sizeof(void*),PAGE_READWRITE,&old))return;
    sneakOriginal.store(reinterpret_cast<Handler>(current),std::memory_order_release);
    auto previous=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(&sneak),current);
    DWORD ignored{};if(!VirtualProtect(p,sizeof(void*),old,&ignored))REX::WARN("LeanSF compatibility: failed to restore Sneak slot protection");
    if(previous==current){sneakActive.store(true,std::memory_order_release);REX::INFO("LeanSF compatibility: native Back crouch guard ACTIVE (game SneakHandler)");}
}
void tryHook(std::uint8_t* b){
    auto now=GetTickCount64();if(now<nextHook)return;nextHook=now+250;
    auto h=GetModuleHandleW(nullptr);auto* exe=reinterpret_cast<std::uint8_t*>(h);
    auto* p=exe+gameSlot;
    if(!region(p,8,h)||!region(exe+gameThunk,1,h,false,true))return;
    auto slot=reinterpret_cast<void* volatile*>(p);
    auto expect=static_cast<void*>(b+layoutRef->leanThunk), actual=*slot;
    if(hookActive.load(std::memory_order_acquire)){
        if(actual==reinterpret_cast<void*>(&favorites))return;
        hookActive.store(false,std::memory_order_release);
        REX::WARN("LeanSF compatibility: Favorites slot changed after install; D-pad navigation disabled until reviewed handler is available");
    }
    if(actual!=expect){
        if(actual!=exe+gameThunk){static bool warned=false;if(!warned){warned=true;REX::WARN("LeanSF compatibility: Favorites slot owned by an unreviewed handler; leaving it untouched");}}
        return;
    }
    auto vanilla=read<void*>(b+layoutRef->leanOrig);
    if(vanilla!=exe+gameThunk){REX::WARN("LeanSF compatibility: LeanSF original Favorites pointer not the reviewed game handler; inactive");return;}
    DWORD old{};if(!VirtualProtect(p,8,PAGE_READWRITE,&old))return;
    chain.store(reinterpret_cast<Handler>(expect),std::memory_order_release);game.store(reinterpret_cast<Handler>(vanilla),std::memory_order_release);
    auto previous=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(&favorites),expect);
    DWORD ignored{};if(!VirtualProtect(p,8,old,&ignored))REX::WARN("LeanSF compatibility: failed to restore Favorites slot protection");
    if(previous==expect){hookActive.store(true,std::memory_order_release);REX::INFO("LeanSF compatibility: native Favorites handler ACTIVE; original game handler preserved");}
}
bool meaningful(const Pad& p,const std::optional<Pad>& last){
    const Pad zero{};auto& q=last?*last:zero;
    auto changed=[](int a,int b){return (std::abs(a)>8192||std::abs(b)>8192)&&std::abs(a-b)>3000;};
    return p.buttons!=q.buttons||std::abs(int(p.lt)-int(q.lt))>12||std::abs(int(p.rt)-int(q.rt))>12||changed(p.lx,q.lx)||changed(p.ly,q.ly)||changed(p.rx,q.rx)||changed(p.ry,q.ry);
}
struct PCActivity {bool edge=false,moved=false;};
PCActivity pcActivity(){
    // Look for new physical PC key/button presses, not held keys. Mouse
    // movement may be a cursor warp or noise; apply hysteresis in PromptMode.
    if(!foreground()){haveCursor=false;haveKeys=false;return {};}
    PCActivity out;
    for(int key=1;key<255;++key){
        if(key>=0xc3&&key<=0xda)continue;
        const bool down=(GetAsyncKeyState(key)&0x8000)!=0;
        if(haveKeys&&down&&!lastKeys[key])out.edge=true;
        lastKeys[key]=down;
    }
    haveKeys=true;
    POINT p{};if(GetCursorPos(&p)){
        if(haveCursor&&(std::abs(p.x-lastCursor.x)>2||std::abs(p.y-lastCursor.y)>2))out.moved=true;
        lastCursor=p;haveCursor=true;
    }
    return out;
}
// Run immediately after the original menu task has finished drawing. Label
// indices change when selecting/backing out of a category; a later task can
// otherwise let newly repurposed text fields render a keyboard frame.
void reconcileUI(std::uint8_t* b){
    const bool inInspect=flag(b,layoutRef->inspect);
    const bool modifying=flag(b,layoutRef->modOn);
    if(modifying){const bool current=read<unsigned char>(b+layoutRef->grid)!=0;
        if(uiHadModify&&current!=uiGrid)REX::INFO("LeanSF compatibility: actual layout changed to {}",current?"grid":"one row");
        uiGrid=current;
    }
    uiHadModify=modifying;
    if(inInspect||uiHadInspect){
        updatePrompts(inInspect&&recent()&&padMode.load()&&foreground()&&
            read<unsigned char>(b+layoutRef->padEnabled)!=0,binds(b));
    }
    uiHadInspect=inInspect;
}
void afterTick(void* self){
    // Never swallow an exception from the original callback or change its
    // lifetime. The std::function's copy/move/destruction slots are untouched.
    originalTick.load(std::memory_order_acquire)(self);
    try{if(auto* b=mod.load(std::memory_order_acquire))reconcileUI(b);}
    catch(...){static bool warned=false;if(!warned){warned=true;REX::WARN("LeanSF compatibility: post-menu prompt reconciliation failed");}}
}
bool installTickHook(std::uint8_t* b,std::span<const std::uint8_t> file){
    auto h=reinterpret_cast<HMODULE>(b);
    // Frame constructs this exact callable, passes it to AddTask, and the
    // callable's invocation thunk tail-jumps to Tick. Verify the live code
    // against the already SHA256-verified image; no instructions are written.
    for(auto [start,end]:layoutRef->tickChecks){auto off=start-0x1000+0x400;
        if(start<0x1000||end<=start||end>layoutRef->imageSize||off+end-start>file.size()||
           !region(b+start,end-start,h,false,true)||std::memcmp(b+start,file.data()+off,end-start)!=0)return false;}
    auto* table=b+layoutRef->tickVtable;
    const auto& methods=layoutRef->methods;
    const auto tickInvoke=methods[2];
    if(!region(table,methods.size()*sizeof(void*),h))return false;
    for(std::size_t i=0;i<methods.size();++i)
        if(read<void*>(table+i*sizeof(void*))!=b+methods[i]||!region(b+methods[i],1,h,false,true))return false;
    auto* p=table+2*sizeof(void*);
    MEMORY_BASIC_INFORMATION mbi{};
    if(!VirtualQuery(p,&mbi,sizeof(mbi))||(mbi.Protect&0xff)!=PAGE_READONLY)return false;
    auto slot=reinterpret_cast<void* volatile*>(p);DWORD old{};
    if(!VirtualProtect(p,sizeof(void*),PAGE_READWRITE,&old))return false;
    originalTick.store(reinterpret_cast<TickCall>(b+tickInvoke),std::memory_order_release);
    const auto previous=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(&afterTick),b+tickInvoke);
    DWORD ignored{};if(!VirtualProtect(p,sizeof(void*),old,&ignored))REX::WARN("LeanSF compatibility: failed to restore menu callable slot protection");
    if(previous!=b+tickInvoke)return false;
    tickActive.store(true,std::memory_order_release);
    REX::INFO("LeanSF compatibility: synchronous post-menu prompt reconciliation ACTIVE (reviewed task callable)");
    return true;
}
void scheduleUI(std::uint8_t* b,ULONGLONG now,bool inInspect){
    // Only use the old periodic fallback if the verified task slot was not
    // eligible. Never run a second asynchronous correction on the active path.
    if(tickActive.load(std::memory_order_acquire)){hadInspect=inInspect;return;}
    if(now<nextUI)return;nextUI=now+16;
    if(!inInspect&&!hadInspect)return;
    if(taskPending.exchange(true))return;
    auto tasks=SFSE::GetTaskInterface();if(!tasks){taskPending.store(false);return;}
    try{
        tasks->AddTask([b](){
            try{reconcileUI(b);}catch(...){REX::WARN("LeanSF compatibility: prompt update failed");}
            taskPending.store(false,std::memory_order_release);
        });
        hadInspect=inInspect;
    }catch(...){taskPending.store(false);}
}
}
void prepareMenu(HMODULE module,std::span<const std::uint8_t> file,const LeanBuild& build) noexcept {
    auto* b=reinterpret_cast<std::uint8_t*>(module);
    // These reviewed instructions have RIP-relative references, no absolute relocations.
    // Compare the live spans that establish handler, state, cursor and wheel semantics.
    for(auto [start,end]:build.menuChecks){
        const auto off=start-0x1000+0x400;
        if(start<0x1000||end<=start||end>build.imageSize||off+end-start>file.size()||
           !region(b+start,end-start,module,false,true)||std::memcmp(b+start,file.data()+off,end-start)!=0){
            REX::WARN("LeanSF compatibility: menu reference code mismatch at {:#x}, extra features inactive",start);
            return;
        }
    }
    const auto valid=[&](Rva r,std::size_t n){
        return r && r<=build.imageSize-n && region(b+r,n,module,true);
    };
    for(auto r:{build.padEnabled,build.adsOnly,build.inspect,build.modOn,build.boxOn,build.confirm,build.grid}){
        if(!valid(r,1)){REX::WARN("LeanSF compatibility: invalid menu flag {:#x}",r);return;}
    }
    for(auto r:{build.left,build.right,build.adsAt,build.modify,build.select,build.back,build.layout,
                build.layoutMode,build.rowStep,build.wheel}){
        if(r%4||!valid(r,4)){REX::WARN("LeanSF compatibility: invalid menu field {:#x}",r);return;}
    }
    if(!valid(build.leanOrig,8)||!region(b+build.leanThunk,1,module,false,true)){
        REX::WARN("LeanSF compatibility: original Favorites callback unavailable");return;}
    layoutRef=&build;
    mod.store(b,std::memory_order_release);
    REX::INFO("LeanSF compatibility: reviewed menu state adapter ready (Favorites hook waits for LeanSF initialization)");
    if(!installTickHook(b,file))REX::WARN("LeanSF compatibility: synchronous prompt callback unavailable; using previous periodic fallback");
}
void menuSample(const std::optional<Pad>& p) noexcept {
    auto* b=mod.load(std::memory_order_acquire);if(!b)return;
    try{
        const auto now=GetTickCount64();
        const bool changed=p&&meaningful(*p,lastPad);
        if(p){lt.store(p->lt,std::memory_order_relaxed);stamp.store(now,std::memory_order_release);}
        else stamp.store(0,std::memory_order_release);
        // Sample PC transitions at UI cadence, but record native edges on every
        // HID sample (including those between UI updates).
        PCActivity pc;
        const bool inInspect=flag(b,layoutRef->inspect);
        if(inInspect||hadInspect){if(now>=nextPC){nextPC=now+16;pc=pcActivity();}}
        else {haveKeys=false;haveCursor=false;}
        const bool controllerPrompts=promptMode.update(now,p.has_value(),changed,pc.edge,pc.moved);
        const bool wasController=padMode.exchange(controllerPrompts,std::memory_order_relaxed);
        if(inInspect&&wasController!=controllerPrompts)
            REX::INFO("LeanSF compatibility: prompt input source {} (native edge {}, PC edge {}, cursor movement {})",controllerPrompts?"DualSense":"keyboard/mouse",changed,pc.edge,pc.moved);
        const auto binding=binds(b);
        const bool menuActive=flag(b,layoutRef->modOn)||flag(b,layoutRef->boxOn);
        const bool enabled=read<unsigned char>(b+layoutRef->padEnabled)!=0&&foreground();
        if(p){
            backGesture.update(p->buttons,binding.back,menuActive,enabled);
            const int mode=read<int>(b+layoutRef->layoutMode);
            if(inInspect&&(binding.layout!=lastLayoutBinding||mode!=lastLayoutMode)){
                lastLayoutBinding=binding.layout;lastLayoutMode=mode;
                REX::INFO("LeanSF compatibility: loaded Layout binding {:#x}, Inspect layout mode {}",binding.layout,mode);
            }
            const unsigned pressed=p->buttons&~(lastPad?lastPad->buttons:0);
            if(menuActive&&(pressed&(0x200|binding.layout)))REX::INFO("LeanSF compatibility: Layout input edge {:#x}; configured {:#x}; mode {} (original LeanSF handles toggle)",pressed,binding.layout,mode);
        }else if(lastPad)backGesture.disconnect();
        backSnapshot.store((static_cast<std::uint64_t>(backGesture.generation)<<32)|(static_cast<std::uint64_t>(backGesture.prev&0xffff)<<16)|static_cast<unsigned>(backGesture.owned&0xffff),std::memory_order_release);
        lastPad=p;
        if(p){tryHook(b);try{trySneakHook();}catch(...){static bool warned=false;if(!warned){warned=true;REX::WARN("LeanSF compatibility: Sneak relocation unavailable; crouch guard inactive");}}}
        const bool modifying=inInspect&&flag(b,layoutRef->modOn)&&!flag(b,layoutRef->boxOn)&&!read<unsigned char>(b+layoutRef->confirm);
        int reserved=binding.modify|binding.select|binding.back|binding.layout;
        const float row=atomicFloat(b,layoutRef->rowStep);int cols=std::isfinite(row)&&row>=1&&row<=128?static_cast<int>(row):0;
        const int n=edges.update(p?p->buttons:0,p&&hookActive.load()&&modifying&&foreground()&&read<unsigned char>(b+layoutRef->padEnabled),cols,reserved);
        if(n){InterlockedExchangeAdd(reinterpret_cast<volatile LONG*>(b+layoutRef->wheel),n);static unsigned logs=0;if(logs++<8)REX::INFO("LeanSF compatibility: modify D-pad step {} (grid stride {})",n,cols);}
        scheduleUI(b,now,inInspect);
    }catch(...){REX::WARN("LeanSF compatibility: menu sample failed; original input preserved");}
}
}
