#include "RE/Starfield.h"
#include "SFSE/SFSE.h"
#include "PromptOverlay.h"
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#undef ERROR
namespace leancompat {
namespace {
using Value=RE::Scaleform::GFx::Value;
constexpr char clipName[]="SADLeanSFPadGlyphs_mc";
constexpr double hiddenAlpha=0.0001; // mark only text fields we changed; Place resets the outer clip, not this field
constexpr double pi=3.141592653589793;
double num(const Value& v,double fallback=0){return v.IsNumber()?v.GetNumber():v.IsInt()?v.GetInt():v.IsUInt()?v.GetUInt():fallback;}
double prop(Value& v,const char* key,double fallback=0){Value t;return v.GetMember(key,&t)?num(t,fallback):fallback;}
bool visible(Value& v){Value t;return v.GetMember("visible",&t)&&t.IsBoolean()&&t.GetBoolean();}
bool child(Value& parent,const char* name,Value& out){Value arg(name);return parent.Invoke("getChildByName",&out,&arg,1)&&out.IsObject();}
bool pt(Value& g,const char* name,double x,double y){Value a[2]={Value(x),Value(y)};return g.Invoke(name,nullptr,a,2);}
bool line(Value& g,double x1,double y1,double x2,double y2){return pt(g,"moveTo",x1,y1)&&pt(g,"lineTo",x2,y2);}
bool circle(Value& g,double x,double y,double r){for(int i=0;i<=24;++i){const auto a=2*pi*i/24;if(!pt(g,i?"lineTo":"moveTo",x+r*std::cos(a),y+r*std::sin(a)))return false;}return true;}
bool glyph(Value& g,int bit,double x,double y){
    Value style[3]={Value(1.65),Value(16777215.0),Value(1.0)};bool ok=g.Invoke("lineStyle",nullptr,style,3);
    constexpr double r=7;
    auto l=[&](double a,double b,double c,double d){ok=line(g,x+a,y+b,x+c,y+d)&&ok;};
    switch(bit){
    case 0x1000:l(-r,-r,r,r);l(-r,r,r,-r);break;
    case 0x2000:ok=circle(g,x,y,r+0.5)&&ok;break;
    case 0x4000:l(-r,-r,r,-r);l(r,-r,r,r);l(r,r,-r,r);l(-r,r,-r,-r);break;
    case 0x8000:l(0,-r-1,-r,r);l(-r,r,r,r);l(r,r,0,-r-1);break;
    case 1:case 2:case 4:case 8:{
        // D-pad directional chevron, not a keyboard character.
        double dx=bit==4?-1:bit==8?1:0,dy=bit==1?-1:bit==2?1:0;
        l(dx*7,dy*7,-dx*3-dy*5,-dy*3+dx*5);l(dx*7,dy*7,-dx*3+dy*5,-dy*3-dx*5);break;
    }
    case 0x10:for(int i=-1;i<=1;++i)l(-7,i*4,7,i*4);break; // Options
    case 0x20:l(0,-7,0,-2);l(-7,-4,-3,0);l(7,-4,3,0);break; // Create
    case 0x40:case 0x80:case 0x100:case 0x200:{
        // Vector L/R + 1/3 for custom bindings. No font dependency.
        if(bit==0x40||bit==0x100){l(-8,-6,-8,6);l(-8,6,-2,6);}
        else {l(-8,6,-8,-6);l(-8,-6,-3,-6);l(-3,-6,-2,0);l(-2,0,-8,0);l(-7,0,-2,6);}
        if(bit==0x100||bit==0x200){l(2,-3,5,-6);l(5,-6,5,6);}
        else {l(1,-6,7,-6);l(7,-6,7,6);l(2,0,7,0);l(1,6,7,6);}
        break;
    }
    default:return false;
    }
    return ok;
}
struct Label{Value w,tf;std::string text;double x,y;};
// Own child attached to the key label, not a separate screen-space drawing.
// When Place moves the label on a redraw, the glyph moves with it.
void restore(Value& w,Value& tf){
    Value old;if(child(w,clipName,old)){
        if(std::abs(prop(tf,"alpha",1)-hiddenAlpha)<0.00001)tf.SetMember("alpha",Value(1.0));
        w.Invoke("removeChild",nullptr,&old,1);
    }
}
bool drawKey(RE::Scaleform::GFx::ASMovieRootBase* root,Label& k,int bit){
    Value bounds;if(!k.tf.Invoke("getBounds",&bounds,&k.w,1)||!bounds.IsObject())return false;
    const auto tw=prop(k.tf,"textWidth"),th=prop(k.tf,"textHeight");
    const auto scale=prop(bounds,"width")/(tw+8.0);
    if(!std::isfinite(scale)||scale<=0||scale>8||tw<=0||th<=0)return false;
    const double x=prop(bounds,"x")+(2+tw/2)*scale,y=prop(bounds,"y")+(2+th/2)*scale;
    if(!std::isfinite(x)||!std::isfinite(y))return false;
    Value overlay,g;const bool exists=child(k.w,clipName,overlay);
    if(!exists){
        root->CreateObject(&overlay,"flash.display.MovieClip");if(!overlay.IsObject())return false;
        overlay.SetMember("name",Value(clipName));overlay.SetMember("mouseEnabled",Value(false));overlay.SetMember("mouseChildren",Value(false));
        if(!k.w.Invoke("addChild",nullptr,&overlay,1))return false;
    }
    // Reuse the glyph if the local center and binding are unchanged. The clip
    // itself inherits the outer label's position, visibility and opacity.
    const bool same=exists&&prop(overlay,"sadBinding",-1)==bit&&std::abs(prop(overlay,"sadX",-99999)-x)<0.01&&std::abs(prop(overlay,"sadY",-99999)-y)<0.01;
    if(!same){
        if(!overlay.GetMember("graphics",&g)||!g.IsObject()||!g.Invoke("clear")||!glyph(g,bit,x,y)){restore(k.w,k.tf);return false;}
        overlay.SetMember("sadBinding",Value(static_cast<double>(bit)));
        overlay.SetMember("sadX",Value(x));overlay.SetMember("sadY",Value(y));
    }
    if(!k.tf.SetMember("alpha",Value(hiddenAlpha))){restore(k.w,k.tf);return false;}
    return true;
}
}
void updatePrompts(bool show,Bindings bindings){
    auto* ui=RE::UI::GetSingleton();auto menu=ui?ui->GetMenu("HUDMessagesMenu"):nullptr;
    if(!menu||!menu->uiMovie||!menu->uiMovie->asMovieRoot)return;
    auto* root=menu->uiMovie->asMovieRoot.get();Value top,box;
    if(!root->GetVariable(&top,"root")||!top.IsObject()||!child(top,"LeanSFModUI_mc",box))return;
    // Remove the old screen-space overlay if present (normally only after a hot reload).
    Value old;if(child(box,clipName,old))box.Invoke("removeChild",nullptr,&old,1);
    const double n=prop(box,"numChildren");if(!std::isfinite(n)||n<0||n>512)return;
    std::vector<Label> labels;labels.reserve(static_cast<std::size_t>(n));
    for(int i=0;i<static_cast<int>(n);++i){
        Value w,mc,tf,t,idx(static_cast<double>(i));
        if(!box.Invoke("getChildAt",&w,&idx,1)||!w.IsObject()||!w.GetMember("LocationText_mc",&mc)||!mc.IsObject()||!mc.GetMember("LocationText_tf",&tf)||!tf.IsObject())continue;
        if(std::abs(prop(w,"alpha",1)-hiddenAlpha)<0.00001)w.SetMember("alpha",Value(1.0));
        if(!show||!visible(w)||!tf.GetMember("text",&t)||!t.IsString()||!t.GetString()){restore(w,tf);continue;}
        Value bounds;if(!tf.Invoke("getBounds",&bounds,&box,1)||!bounds.IsObject()){restore(w,tf);continue;}
        const double tw=prop(tf,"textWidth"),th=prop(tf,"textHeight");
        const double sc=prop(bounds,"width")/(tw+8.0);
        if(tw<=0||th<=0||!std::isfinite(sc)||sc<=0||sc>8){restore(w,tf);continue;}
        double x=prop(bounds,"x")+(2+tw/2)*sc,y=prop(bounds,"y")+(2+th/2)*sc;
        if(!std::isfinite(x)||!std::isfinite(y)||std::abs(y-1000)>28||x<0||x>1920){restore(w,tf);continue;}
        labels.push_back({w,tf,t.GetString(),x,y});
    }
    if(!show)return;
    unsigned drawn=0;
    bool sawNativeKey=false;
    // The source reuses labels by index, so sort by actual on-screen position.
    std::stable_sort(labels.begin(),labels.end(),[](const Label& a,const Label& b){return a.x<b.x;});
    std::vector<bool> keep(labels.size(),false);
    for(std::size_t i=0;i+1<labels.size();++i){
        auto& a=labels[i];auto& k=labels[i+1];
        if(k.x<=a.x||std::abs(a.y-k.y)>20)continue;
        int bit=prompt(a.text,k.text,bindings);
        if(!glyphSupported(bit))continue;
        if(drawKey(root,k,bit)){
            if((a.text=="SELECT"||a.text=="PAY"||a.text=="BACK"||a.text=="REVERT")&&
               k.text==padLabel(bit))sawNativeKey=true;
            keep[i+1]=true;++drawn;++i;
        }
    }
    // Labels can be recycled for a different action, menu level, or regular text.
    // Restore only the fields with our own child; never change unrelated alpha.
    for(std::size_t i=0;i<labels.size();++i)if(!keep[i])restore(labels[i].w,labels[i].tf);
    static bool reportedNative=false;
    if(sawNativeKey&&!reportedNative){
        reportedNative=true;REX::INFO("LeanSF compatibility: native controller menu labels translated to PlayStation glyphs");
    }
    static bool logged=false;if(drawn&&!logged){logged=true;REX::INFO("LeanSF compatibility: persistent native PlayStation prompt glyphs ACTIVE ({} prompts)",drawn);}
}
}
