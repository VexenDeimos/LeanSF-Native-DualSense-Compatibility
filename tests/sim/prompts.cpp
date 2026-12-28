#define LEAN_SIM_PROMPTS
#include "../../src/PromptOverlay.cpp"
#include <cassert>
#include <iostream>
using namespace leancompat;
using V=RE::Scaleform::GFx::Value;
struct Field {
    V w=V::make(),mc=V::make(),tf=V::make(),bounds=V::make();
    Field(V box,const char* label,double x,double y=990.0){
        bounds.SetMember("x",V(x));bounds.SetMember("y",V(y));bounds.SetMember("width",V(56.0));
        tf.SetMember("bounds",bounds);tf.SetMember("textWidth",V(48.0));tf.SetMember("textHeight",V(16.0));
        tf.SetMember("alpha",V(1.0));tf.SetMember("text",V(label));
        mc.SetMember("LocationText_tf",tf);w.SetMember("LocationText_mc",mc);
        w.SetMember("visible",V(true));box.Invoke("addChild",nullptr,&w,1);
    }
    void check(int mask){
        V alpha;assert(tf.GetMember("alpha",&alpha));
        if(!mask){assert(alpha.num==1.0&&w.clip->children.empty());return;}
        assert(alpha.num<0.001&&w.clip->children.size()==1);
        auto glyphClip=w.clip->children.at(0);
        V binding,graphics;
        assert(glyphClip.GetMember("sadBinding",&binding)&&binding.num==mask);
        assert(glyphClip.GetMember("graphics",&graphics)&&graphics.clip->paths>0);
    }
};
int main(){
    V root=RE::UI::GetSingleton()->hud.uiMovie->asMovieRoot->root;
    V box=V::make();box.SetMember("name",V("LeanSFModUI_mc"));root.Invoke("addChild",nullptr,&box,1);
    // Deliberately scrambled display list, as can happen after changing category.
    Field a(box,"SELECT",500),back(box,"B",800),s(box,"A",600),b(box,"BACK",700),
          d(box,"DONE",900),m(box,"X",1000),l(box,"LAYOUT",1100),k(box,"RB",1200),
          misc(box,"SHOWCASE MODE  /  FREE",350,900);
    Bindings controls;controls.layout=512;
    for(int i=0;i<3;++i){
        updatePrompts(true,controls);
        s.check(4096);back.check(8192);m.check(16384);k.check(512);
        a.check(0);b.check(0);d.check(0);misc.check(0);
    }
    a.tf.SetMember("text",V("PAY"));b.tf.SetMember("text",V("REVERT"));d.tf.SetMember("text",V("KEEP EDITING"));
    updatePrompts(true,controls);s.check(4096);back.check(8192);m.check(16384);
    updatePrompts(false,controls);s.check(0);back.check(0);m.check(0);k.check(0);
    s.tf.SetMember("text",V("LMB"));back.tf.SetMember("text",V("RMB"));
    updatePrompts(true,controls);s.check(4096);back.check(8192);
    controls.select=32768;s.tf.SetMember("text",V("Y"));
    updatePrompts(true,controls);s.check(32768);
    s.tf.SetMember("text",V("A"));back.w.SetMember("visible",V(false));controls.layout=0;
    updatePrompts(true,controls);s.check(0);back.check(0);k.check(0);
    m.bounds.SetMember("y",V(200.0));updatePrompts(true,controls);m.check(0);
    std::cout<<"PASS: simulated prompt placement, reuse, remaps, keyboard restoration and cleanup\n";
}
