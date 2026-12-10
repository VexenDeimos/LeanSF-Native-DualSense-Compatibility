#pragma once
#include "Input.h"
#include <Windows.h>
#include <span>
namespace leancompat {
// Called only after the original on-disk DLL was verified and its IAT bridge was installed.
void prepareMenu(HMODULE module,std::span<const std::uint8_t> file) noexcept;
// Called under the existing input bridge lock after its scoped HID poll.
void menuSample(const std::optional<Pad>& pad) noexcept;
}
