#pragma once
#include <cstdint>
#include <string_view>
#include <bit>
namespace leancompat {
constexpr int nativeButton(int v) noexcept {
    switch(v){
    case 0x10:return 1;case 0x40:return 2;case 0x80:return 4;case 0x20:return 8;
    case 8:return 0x10;case 2:return 0x40;case 4:return 0x80;
    case 0x400:return 0x100;case 0x800:return 0x200;
    case 0x4000:return 0x1000;case 0x2000:return 0x2000;case 0x8000:return 0x4000;case 0x1000:return 0x8000;
    default:return 0;
    }
}
constexpr bool shouldBlock(int mask,int left,int right,bool adsOnly,bool aiming,bool inspect,bool modify,bool enabled) noexcept {
    if(!enabled||!mask)return false;
    if(modify&&(mask&15))return true;
    if(inspect)return false;
    return (mask==left||mask==right)&&(!adsOnly||aiming);
}
// Preserve the fate of a press until release; never turn a forwarded held event into a swallowed release.
struct Capture {
    enum State {idle,forwarded,blocked}; State state=idle;
    constexpr bool handle(bool down,bool wants) noexcept {
        if(!down){bool b=state==blocked;state=idle;return b;}
        if(state==idle)state=wants?blocked:forwarded;
        return state==blocked;
    }
};
// Track menu-owned Back presses before LeanSF processes them. Its menu can
// close in the same frame as the game's SneakHandler receives the button.
struct BackGesture {
    int prev=0,owned=0;
    std::uint32_t generation=0;
    constexpr void update(int buttons,int binding,bool menu,bool enabled) noexcept {
        const int edges=buttons&~prev;
        owned &= buttons;
        if((prev&~buttons)&binding)++generation;
        if(enabled&&menu)owned|=edges&binding;
        prev=buttons;
    }
    constexpr void disconnect() noexcept {prev=owned=0; ++generation;}
};
// Separate from the Favorites capture: a Back release must not reach crouch
// after modification has closed. A new physical press can recover if the
// game did not deliver the prior release.
struct BackCapture {
    Capture capture;
    std::uint32_t seen=0;
    constexpr bool handle(bool down,bool wants,std::uint32_t generation,bool owned,bool physicalDown) noexcept {
        // Generation advances at physical release, not press: a game event
        // may arrive before the HID poll sees that same press.
        if(down&&physicalDown&&generation!=seen){
            if(!owned&&!wants)capture={};
            seen=generation;
        }
        return capture.handle(down,wants||owned);
    }
};
// The original Tick() already clamps the requested offset and updates the cursor.
// Do not use directions reserved for custom Select/Back/Modify/Layout assignments.
constexpr int step(int dirs,int cols,int reserved) noexcept {
    dirs &= 15 & ~reserved;
    int h=!!(dirs&8)-!!(dirs&4), v=!!(dirs&2)-!!(dirs&1);
    if(h)return h;
    return v*(cols>0?cols:1);
}
struct NavEdges {
    int prev=0; bool active=false;
    constexpr int update(int buttons,bool menu,int cols,int reserved) noexcept {
        int dirs=buttons&15; int edge=active&&menu ? dirs&~prev : 0;
        prev=dirs;active=menu;
        return step(edge,cols,reserved);
    }
};
// A genuine PC key/button edge can take over immediately. Cursor movement
// alone cannot take over while controller input was recently meaningful.
struct PromptMode {
    bool controller=false;
    std::uint64_t lastNative=0;
    constexpr bool update(std::uint64_t now,bool connected,bool nativeEdge,bool pcEdge,bool cursorMoved) noexcept {
        if(!connected){controller=false;lastNative=0;return controller;}
        if(nativeEdge){controller=true;lastNative=now;}
        else if(pcEdge||(cursorMoved&&(!controller||now-lastNative>=350)))controller=false;
        return controller;
    }
};
struct Bindings {int modify=0x4000,select=0x1000,back=0x2000,layout=0;};
// Native pad text from LeanSF 2.9.0. Match the current single-button mask
// before replacing a label. Leave composite or unknown prompts on screen.
constexpr std::string_view padLabel(int bit) noexcept {
    switch(bit){
    case 0x1000:return "A"; case 0x2000:return "B";
    case 0x4000:return "X"; case 0x8000:return "Y";
    case 0x100:return "LB"; case 0x200:return "RB";
    case 0x40:return "LS"; case 0x80:return "RS";
    case 1:return "UP"; case 2:return "DOWN";
    case 4:return "LEFT"; case 8:return "RIGHT";
    case 16:return "START"; case 32:return "VIEW";
    default:return {};
    }
}
constexpr int prompt(std::string_view action,std::string_view key,Bindings b) noexcept {
    if(key.empty())return 0;
    if(action=="SELECT"||action=="PAY")
        return key=="LMB"||key==padLabel(b.select)?b.select:0;
    if(action=="BACK"||action=="REVERT")
        return key=="RMB"||key==padLabel(b.back)?b.back:0;
    // Modify and layout also have user-configurable keyboard keys. Exclude
    // adjacent actions when a key disappears or a field gets recycled.
    if(key=="SELECT"||key=="PAY"||key=="BACK"||key=="REVERT"||key=="MODIFY"||
       key=="DONE"||key=="KEEP EDITING"||key=="LAYOUT")return 0;
    if(action=="MODIFY"||action=="DONE"||action=="KEEP EDITING")return b.modify;
    if(action=="LAYOUT")return b.layout;
    return 0;
}
constexpr bool glyphSupported(int b) noexcept {
    return b>0&&std::has_single_bit(static_cast<unsigned>(b))&&(b&0xf3ff)!=0;
}
}
