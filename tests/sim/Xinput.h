#pragma once
#include "Windows.h"
struct XINPUT_GAMEPAD {
    std::uint16_t wButtons;
    std::uint8_t bLeftTrigger,bRightTrigger;
    std::int16_t sThumbLX,sThumbLY,sThumbRX,sThumbRY;
};
struct XINPUT_STATE {DWORD dwPacketNumber; XINPUT_GAMEPAD Gamepad;};
