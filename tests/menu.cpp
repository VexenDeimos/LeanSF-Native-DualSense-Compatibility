// Keep runtime checks enabled in releasedbg and release builds.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "MenuPolicy.h"
#include <cassert>
#include <iostream>
using namespace leancompat;
int main(){
    assert(nativeButton(0x80)==4&&nativeButton(0x20)==8&&nativeButton(0x10)==1&&nativeButton(0x40)==2);
    assert(nativeButton(8)==0x10&&nativeButton(4)==0x80&&nativeButton(0)==0);
    assert(shouldBlock(4,4,8,true,true,false,false,true));
    assert(!shouldBlock(4,4,8,true,false,false,false,true));
    assert(!shouldBlock(4,4,8,true,true,true,false,true));
    assert(shouldBlock(1,4,8,true,false,true,true,true));
    assert(shouldBlock(2,4,8,true,false,true,true,true));
    assert(!shouldBlock(4,4,8,true,true,true,true,false));
    assert(!shouldBlock(0x10,4,8,true,true,false,false,true));
    Capture c;assert(c.handle(true,true));assert(c.handle(true,false));assert(c.handle(false,false));assert(!c.handle(true,false));assert(!c.handle(true,true));assert(!c.handle(false,true));
    // Back held across menu exit; do not leak its release into gameplay.
    BackGesture bg; BackCapture bc;
    bg.update(0,0x2000,true,true);
    bg.update(0x2000,0x2000,true,true);
    assert(bg.owned==0x2000);
    assert(bc.handle(true,false,bg.generation,bg.owned!=0,bg.prev!=0)); // menu already closed
    bg.update(0x2000,0x2000,false,true);
    assert(bc.handle(true,false,bg.generation,bg.owned!=0,bg.prev!=0));
    bg.update(0,0x2000,false,true);
    assert(bc.handle(false,false,bg.generation,false,bg.prev!=0));
    bg.update(0x2000,0x2000,false,true);
    assert(!bc.handle(true,false,bg.generation,false,bg.prev!=0));
    assert(!bc.handle(false,false,bg.generation,false,bg.prev!=0));
    // A missing game release must not swallow the next normal crouch press.
    bg.update(0,0x2000,true,true);bg.update(0x2000,0x2000,true,true);
    assert(bc.handle(true,true,bg.generation,true,bg.prev!=0));
    bg.update(0,0x2000,false,true);bg.update(0x2000,0x2000,false,true);
    assert(!bc.handle(true,false,bg.generation,false,bg.prev!=0));
    assert(!bc.handle(false,false,bg.generation,false,bg.prev!=0));
    // A pre-existing normal press remains forwarded as the menu opens.
    bg.update(0,0x2000,false,true);bg.update(0x2000,0x2000,false,true);
    assert(!bc.handle(true,false,bg.generation,false,bg.prev!=0));
    bg.update(0x2000,0x2000,true,true);
    assert(!bc.handle(true,true,bg.generation,false,bg.prev!=0));
    assert(!bc.handle(false,true,bg.generation,false,bg.prev!=0));
    bg.disconnect();assert(bg.owned==0&&bg.prev==0);
    // Game event arrives before the first HID sample of the same press.
    BackGesture early;BackCapture ec;
    assert(ec.handle(true,true,early.generation,false,false));
    early.update(0x2000,0x2000,false,true);
    assert(ec.handle(true,false,early.generation,false,true));
    early.update(0,0x2000,false,true);
    assert(ec.handle(false,false,early.generation,false,false));
    early.update(0x2000,0x2000,false,true);
    assert(!ec.handle(true,false,early.generation,false,true));
    NavEdges e;assert(e.update(0,true,4,0)==0);assert(e.update(8,true,4,0)==1);assert(e.update(8,true,4,0)==0);
    assert(e.update(0,true,4,0)==0);assert(e.update(2,true,4,0)==4);assert(e.update(0,true,4,0)==0);assert(e.update(1,true,4,0)==-4);
    assert(e.update(4,false,0,0)==0);assert(e.update(4,true,0,0)==0);assert(e.update(0,true,0,0)==0);assert(e.update(4,true,0,4)==0);
    assert(step(2,0,0)==1&&step(1,0,0)==-1&&step(4,0,0)==-1&&step(4|8,0,0)==0);
    Bindings b;assert(prompt("MODIFY","R",b)==0x4000&&prompt("SELECT","LMB",b)==0x1000&&prompt("BACK","RMB",b)==0x2000&&prompt("LAYOUT","MMB",b)==0);
    b.modify=0x8000;b.layout=0x100;assert(prompt("DONE","R",b)==0x8000&&prompt("LAYOUT","MMB",b)==0x100);
    assert(glyphSupported(0x4000)&&glyphSupported(0x40)&&glyphSupported(8)&&!glyphSupported(0)&&!glyphSupported(0x4001));
    assert(prompt("SELECT","NOT LMB",b)==0);
    // 2.9.0 can draw native pad labels in place of mouse labels on any redraw.
    const Bindings defaults;
    assert(prompt("SELECT","A",defaults)==0x1000);
    assert(prompt("BACK","B",defaults)==0x2000);
    assert(prompt("PAY","A",defaults)==0x1000);
    assert(prompt("REVERT","B",defaults)==0x2000);
    assert(prompt("DONE","X",defaults)==0x4000);
    assert(prompt("KEEP EDITING","X",defaults)==0x4000);
    assert(prompt("MODIFY","X",defaults)==0x4000);
    assert(prompt("LAYOUT","RB",defaults)==0);
    assert(prompt("SELECT","B",defaults)==0);
    assert(prompt("REVERT","A",defaults)==0);
    assert(prompt("SELECT","A+X",defaults)==0);
    assert(prompt("PAY","",defaults)==0);
    assert(prompt("SHOWCASE MODE  /  FREE","A",defaults)==0);
    assert(prompt("BACK","DONE",defaults)==0);
    assert(prompt("MODIFY","SELECT",defaults)==0);
    assert(prompt("DONE","",defaults)==0);
    assert(prompt("LAYOUT","BACK",Bindings{0x4000,0x1000,0x2000,0x0200})==0);
    constexpr struct {int id;const char* label;} buttonNames[]{
        {0x1000,"A"},{0x2000,"B"},{0x4000,"X"},{0x8000,"Y"},{0x100,"LB"},{0x200,"RB"},
        {0x40,"LS"},{0x80,"RS"},{1,"UP"},{2,"DOWN"},{4,"LEFT"},{8,"RIGHT"},{16,"START"},{32,"VIEW"}};
    for(auto [mask,key]:buttonNames){
        Bindings controls{mask,mask,mask,mask};
        for(auto action:{"SELECT","BACK","PAY","REVERT","MODIFY","DONE","KEEP EDITING","LAYOUT"})
            assert(prompt(action,key,controls)==mask);
        assert(prompt("SELECT","LMB",controls)==mask);
        assert(prompt("REVERT","RMB",controls)==mask);
    }
    // LeanSF 2.7.2 inline payment prompts use the original Select, Back and Modify edges.
    Bindings confirm;
    assert(prompt("PAY","LMB",confirm)==0x1000);
    assert(prompt("REVERT","RMB",confirm)==0x2000);
    assert(prompt("KEEP EDITING","R",confirm)==0x4000);
    confirm.select=0x8000;confirm.back=0x100;confirm.modify=0x200;
    assert(prompt("PAY","LMB",confirm)==0x8000);
    assert(prompt("REVERT","RMB",confirm)==0x100);
    assert(prompt("KEEP EDITING","R",confirm)==0x200);
    // D-pad activity wins over incidental PC movement, held state cannot
    // cause an input-mode change, a new PC key can take over immediately.
    PromptMode mode;
    assert(!mode.update(100,true,false,false,false));
    assert(mode.update(101,true,true,false,true));
    assert(mode.update(200,true,false,false,true));
    assert(mode.update(450,true,false,false,true));
    assert(!mode.update(451,true,false,false,true));
    assert(mode.update(452,true,true,true,true));
    assert(!mode.update(453,true,false,true,false));
    assert(mode.update(454,true,true,false,false));
    assert(!mode.update(455,false,false,false,false));
    Bindings layout;layout.layout=0x200;
    assert(prompt("LAYOUT","MMB",layout)==0x200&&glyphSupported(0x200));
    layout.layout=0x8000;assert(prompt("LAYOUT","MMB",layout)==0x8000&&glyphSupported(0x8000));
    std::cout<<"native mapping, contextual capture, release, D-pad steps, reserved bindings, prompt policy and input-source hysteresis passed\n";
}
