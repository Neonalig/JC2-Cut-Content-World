#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string_view>
#include <vector>

namespace world {

using Bytes = std::vector<std::uint8_t>;
using ByteView = std::span<const std::uint8_t>;

inline constexpr std::wstring_view airportBundle = L"f1m03.interiors.nlz";
inline constexpr std::wstring_view spawnRegistry = L"spawnsettings.bin";

Bytes ReadFile(const std::filesystem::path& path);
void WriteFile(const std::filesystem::path& path, ByteView data);
Bytes StockRegistry(const std::filesystem::path& archives);
bool HasAirportCrew(ByteView registry);
Bytes RegisterAirportCrew(ByteView input);
Bytes ComposeAirport(const std::filesystem::path& archives);

}
