#pragma once

#include "WorldAssets.h"

namespace world {

inline constexpr std::wstring_view creatureSettings = L"creatures.bin";
inline constexpr int wildlifeBirds = 96, wildlifeInsects = 48, wildlifeScorpions = 4;

/// Raises bird, insect and scorpion counts in creatures.bin and gives each bird type its own flock size,
/// cruise height and turn rate.
Bytes TuneWildlife(ByteView creatures);
Bytes ComposeWildlife(const std::filesystem::path& archives);

}
