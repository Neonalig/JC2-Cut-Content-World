#pragma once

#include <filesystem>
#include <iosfwd>

namespace world {

/// Climate zones reported by the stock climate map.
enum class Climate { Other, Arctic, Desert, Jungle };

/// Returns the military palette that matches a Kenwall spawn, or nullptr to keep its own palette.
/// <remarks>roll is uniform in [0, 100). Rolls below 15 swap grey and yellow.</remarks>
inline const char* KenwallPalette(Climate climate, unsigned roll)
{
    const bool swap = roll < 15;
    switch (climate) {
    case Climate::Arctic: return swap ? "Mil_Desert.pal" : "Mil_Arctic.pal";
    case Climate::Desert: return swap ? "Mil_Arctic.pal" : "Mil_Desert.pal";
    default: return nullptr;
    }
}

/// Matches Dynamic Paint Kenwalls from Cut Content Vehicles to the climate around the player.
void ScheduleKenwallPaint(const std::filesystem::path& game, const std::filesystem::path& ini, std::ostream& log);

}
