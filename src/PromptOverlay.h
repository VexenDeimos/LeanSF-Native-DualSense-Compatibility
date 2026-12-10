#pragma once
#include "MenuPolicy.h"
namespace leancompat {
// SFSE task/main thread only; no retained GFx objects across frames.
void updatePrompts(bool show,Bindings bindings);
}
