#pragma once
#include "Windows.h"
namespace REL {
template<class T> struct Relocation {
    T base;
    T address()const{return base;}
};
}
namespace RE::VTABLE { inline const std::uintptr_t PlayerControls__SneakHandler[]{reinterpret_cast<std::uintptr_t>(&sim::windows)}; }
#ifdef LEAN_SIM_PROMPTS
#include "gfx.h"
#endif
