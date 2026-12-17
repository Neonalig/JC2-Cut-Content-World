#pragma once

#include <cstdint>
#include <array>
#include <filesystem>
#include <span>
#include <string_view>
#include <vector>

namespace world {

using Bytes = std::vector<std::uint8_t>;
using ByteView = std::span<const std::uint8_t>;

inline constexpr std::wstring_view airportBundle = L"f1m03.interiors.nlz";
inline constexpr std::wstring_view raceBundle = L"18x22.nlz";
inline constexpr std::wstring_view localisedText = L"ms15text.csv";
inline constexpr std::wstring_view spawnRegistry = L"spawnsettings.bin";
inline constexpr std::array<std::wstring_view, 4> challengeFiles{
    L"cch32emp.nlz", L"cch32emp.flz", L"icons_global.bin", L"world.bin",
};

Bytes ReadFile(const std::filesystem::path& path);
void WriteFile(const std::filesystem::path& path, ByteView data);
Bytes StockRegistry(const std::filesystem::path& archives);
bool HasAirportCrew(ByteView registry);
bool HasDemonica(ByteView registry);
Bytes RegisterAirportCrew(ByteView input);
Bytes ComposeAirport(const std::filesystem::path& archives);
Bytes ComposeDemonica(const std::filesystem::path& archives);
Bytes ComposeTaxiTest(const std::filesystem::path& archives, bool demonicaRacer);
Bytes ComposeColonel(const std::filesystem::path& archives);
std::array<Bytes, challengeFiles.size()> ComposeChallenge32(const std::filesystem::path& archives);

}
