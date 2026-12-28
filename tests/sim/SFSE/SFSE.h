#pragma once
#include "Windows.h"
namespace REX {
template<class... Args> void INFO(const char*,Args&&...){}
template<class... Args> void WARN(const char*,Args&&...){}
}
namespace REL { struct Version { unsigned a,b,c,d; bool operator==(const Version&) const = default; }; }
namespace REX { template<class... Args> void ERROR(const char*,Args&&...){} }
#define SFSE_PLUGIN_LOAD bool load
namespace SFSE {
struct LoadInterface {
    REL::Version RuntimeVersion()const{return {1,16,244,0};}
};
struct MessagingInterface {
    enum {kPostLoad,kPostPostLoad,kPostDataLoad,kPostPostDataLoad};
    struct Message{unsigned type;};
    using Fn=void(*)(Message*);
    inline static Fn callback{};
    bool RegisterListener(Fn f)const{callback=f;return true;}
};
inline void Init(const LoadInterface*){}
inline MessagingInterface* GetMessagingInterface(){static MessagingInterface m;return &m;}
}
namespace SFSE {
inline constexpr REL::Version RUNTIME_SF_1_16_244{1,16,244,0};
struct TaskInterface {template<class Fn> void AddTask(Fn f){f();}};
inline TaskInterface* GetTaskInterface(){static TaskInterface t;return &t;}
}
