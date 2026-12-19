#pragma once

#include <filesystem>
#include <iosfwd>

namespace world {

/// Sends the custom1 heat group to government pursuits that start near a military base.
/// <remarks>Acts only when the loaded heat table fills custom1, as Military Near Bases in Cut Content Vehicles does.</remarks>
void ScheduleHeatResponse(const std::filesystem::path& game, const std::filesystem::path& ini, std::ostream& log);

/// Sets the distance in metres from a military base centre that counts as near.
void SetBaseRadius(unsigned metres);

}
