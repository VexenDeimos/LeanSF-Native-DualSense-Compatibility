// Small in-memory test double for the subset of Scaleform used by PromptOverlay.cpp.
#pragma once
#include <algorithm>
#include <map>
#include <memory>
#include <string_view>
namespace RE::Scaleform::GFx {
struct Value {
    struct Display;
    std::shared_ptr<Display> clip;
    enum Kind {empty,object,boolean,number,string} kind=empty;
    double num=0;
    std::string text;
    Value()=default;
    explicit Value(bool b):kind(boolean),num(b){}
    explicit Value(double d):kind(number),num(d){}
    explicit Value(const char* s):kind(string),text(s){}
    static Value make();
    bool IsObject()const{return kind==object;}
    bool IsNumber()const{return kind==number;}
    bool IsBoolean()const{return kind==boolean;}
    bool IsString()const{return kind==string;}
    bool IsInt()const{return false;}
    bool IsUInt()const{return false;}
    double GetNumber()const{return num;}
    bool GetBoolean()const{return num!=0;}
    const char* GetString()const{return text.c_str();}
    int GetInt()const{return 0;}
    unsigned GetUInt()const{return 0;}
    bool SetMember(const char*,const Value&);
    bool GetMember(const char*,Value*)const;
    bool Invoke(std::string_view,Value* out=nullptr,Value* args=nullptr,int count=0);
};
struct Value::Display {
    std::map<std::string,Value> properties;
    std::vector<Value> children;
    int paths=0;
};
inline Value Value::make(){Value v;v.kind=object;v.clip=std::make_shared<Display>();return v;}
inline bool Value::SetMember(const char* name,const Value& v){
    if(!clip)return false;
    clip->properties[name]=v;return true;
}
inline bool Value::GetMember(const char* name,Value* v)const{
    if(!clip)return false;
    if(std::string_view(name)=="numChildren"){*v=Value(double(clip->children.size()));return true;}
    const auto item=clip->properties.find(name);
    if(item==clip->properties.end())return false;
    *v=item->second;return true;
}
inline bool Value::Invoke(std::string_view op,Value* out,Value* args,int count){
    if(!clip)return false;
    auto& children=clip->children;
    if(op=="getBounds")return GetMember("bounds",out);
    if(op=="getChildAt"){*out=children.at(static_cast<std::size_t>(args->num));return true;}
    if(op=="addChild"){children.push_back(*args);return true;}
    if(op=="removeChild"){
        return std::erase_if(children,[args](const Value& v){return v.clip==args->clip;})==1;}
    if(op=="getChildByName"){
        for(auto& v:children){Value name;if(v.GetMember("name",&name)&&name.text==args->text){*out=v;return true;}}
        return false;
    }
    if(op=="clear"){clip->paths=0;return true;}
    if(op=="lineStyle")return count==3;
    if(op=="moveTo"||op=="lineTo"){++clip->paths;return count==2;}
    return false;
}
struct ASMovieRootBase {
    Value root=Value::make();
    bool GetVariable(Value* top,std::string_view key){*top=root;return key=="root";}
    void CreateObject(Value* out,std::string_view){
        *out=Value::make();out->SetMember("graphics",Value::make());
    }
};
}
namespace RE {
struct Movie {std::shared_ptr<Scaleform::GFx::ASMovieRootBase> asMovieRoot=std::make_shared<Scaleform::GFx::ASMovieRootBase>();};
struct Menu {std::shared_ptr<Movie> uiMovie=std::make_shared<Movie>();};
struct UI {
    Menu hud;
    static UI* GetSingleton(){static UI ui;return &ui;}
    Menu* GetMenu(std::string_view name){return name=="HUDMessagesMenu"?&hud:nullptr;}
};
}
