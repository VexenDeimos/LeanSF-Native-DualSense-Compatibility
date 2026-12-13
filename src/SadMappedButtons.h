#pragma once
#include <cstdint>
namespace leancompat {
// V1 uses XInput wButtons notation; preserve physical D-pad precedence.
constexpr std::uint16_t mergeSadMappedButtons(std::uint16_t physical,
                                               std::uint32_t mapped) noexcept {
    auto buttons=static_cast<std::uint16_t>(mapped & 0xF3FFu);
    if(physical & 0x000Fu) buttons=static_cast<std::uint16_t>(buttons & ~0x000Fu);
    return static_cast<std::uint16_t>(physical | buttons);
}
}
