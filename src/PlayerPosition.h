#pragma once

#include <Windows.h>

#include <cmath>
#include <cstring>

namespace world {

/// Reads the local player's world position from the Steam executable.
/// <returns>False while no player character is loaded or the position is not finite.</returns>
inline bool PlayerPosition(const BYTE* image, float (&position)[3])
{
    constexpr DWORD base = 0x400000;
    const auto at = [image](DWORD address) { return image + (address - base); };
    __try {
        const auto* manager = *reinterpret_cast<const BYTE* const*>(at(0x118FB24));
        const auto* player = manager ? *reinterpret_cast<const BYTE* const*>(manager + 0x3570) : nullptr;
        const auto* actor = player ? *reinterpret_cast<const BYTE* const*>(player + 0x48) : nullptr;
        if (!actor || *reinterpret_cast<const BYTE* const*>(actor) != at(0xEB881C))
            return false;
        std::memcpy(position, actor + 0x18C, sizeof(position));
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
    return std::isfinite(position[0]) && std::isfinite(position[1]) && std::isfinite(position[2]);
}

/// Reads the stock climate map zone at a world position: 1 arctic, 2 desert, 3 jungle, 0 and 4-7 other.
/// <returns>-1 while the climate map is not loaded.</returns>
inline int ClimateZone(const BYTE* image, const float (&position)[3])
{
    using ClimateAt = BYTE(__thiscall*)(const BYTE*, const float*);
    constexpr DWORD base = 0x400000;
    __try {
        const auto* climate = *reinterpret_cast<const BYTE* const*>(image + (0x1381AF8 - base));
        if (!climate)
            return -1;
        return (reinterpret_cast<ClimateAt>(image + (0xA5EB50 - base))(climate, position) >> 3) & 7;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return -1;
    }
}

}
