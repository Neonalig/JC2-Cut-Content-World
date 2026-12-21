#pragma once

#include "WorldAssets.h"

#include <string>

namespace world {

inline constexpr std::wstring_view creatureSettings = L"creatures.bin";
inline constexpr int wildlifeMaxBirds = 320;

/// Wildlife presets in settings order.
enum class WildlifePreset { Stock, Quiet, LivedIn, Busy, Custom };

/// The creature limits and ranges a wildlife preset resolves to.
struct WildlifeTuning {
    int birds{}, insects{};
    /// Camera speed in km/h at which new birds and insects stop appearing. 0 keeps the stock roll.
    int spawnSpeed{};
    /// Bird, insect and fish ranges in percent of stock.
    int range{};

    int Scorpions() const;
    int Fish() const;
};

/// Values of the Stock, Quiet, Lived In and Busy presets.
WildlifeTuning PresetTuning(WildlifePreset preset);
const char* PresetName(WildlifePreset preset);

/// Applies a non-stock tuning to creatures.bin.
/// <remarks>Limits and ranges already higher in the base file are kept. Every non-stock tuning also widens the bird height bands, lets insects into every climate but
/// arctic and onto higher ground, adds the two unused insect sprites and shortens the scorpion spawn interval.</remarks>
Bytes TuneWildlife(ByteView creatures, const WildlifeTuning& tuning);
Bytes ComposeWildlife(const std::filesystem::path& archives, const WildlifeTuning& tuning);

/// Describes the creature limits of a creatures.bin for the log, as "N birds, N insects, N fish, N scorpions".
std::string DescribeLimits(ByteView creatures);

/// Describes the composed limits, ranges and floors for the log.
std::string DescribeWildlife(WildlifePreset preset, const WildlifeTuning& tuning);

}
