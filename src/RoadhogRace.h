#pragma once

#include "WorldAssets.h"

#include <array>
#include <string>

namespace world {

inline constexpr std::array<std::wstring_view, 4> roadhogFiles{
    L"cch76.blz", L"cch76emp.nlz", L"cch76emp.flz", L"missions.bmf",
};
inline constexpr unsigned roadhogRings = 19;
inline constexpr float roadhogStartSeconds = 50.0f, roadhogRingSeconds = 7.0f;
inline constexpr std::uint32_t roadhogRecordMs = 80000;

/// Placement of the Roadhog race on the Bandar Selekeh circuit.
struct RoadhogLayout {
    std::array<Point, roadhogRings> rings;
    Point car, flag;
    /// Unit driving direction of the parked car on the ground plane, as x and z.
    float headingX, headingZ;
};

/// Lays one lap out over the circuit: rings evenly spread with the last on the first, the car parked
/// behind the start ring and the start flag beside the car on the infield side.
RoadhogLayout PlanRoadhogRace(const Circuit& circuit);

/// Builds the race, start flag, far flag and mission registry from the Pulau Kait Speedrun (Challenge 48).
std::array<Bytes, roadhogFiles.size()> ComposeRoadhogRace(const std::filesystem::path& archives);

/// Registers the Roadhog start flag location in world.bin.
Bytes AddRoadhogRegion(ByteView world, const RoadhogLayout& layout);
/// Registers the Roadhog start flag icon in icons_global.bin.
Bytes AddRoadhogIcon(ByteView icons, const RoadhogLayout& layout);
/// Adds the race title row to ms15text.csv.
Bytes AddRoadhogTitle(ByteView text);

}
