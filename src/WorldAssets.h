#pragma once
#include "Circuit.h"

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
/// Reads one member of the installed archives by table name and archive key.
Bytes StockAsset(const std::filesystem::path& archives, const wchar_t* tableName, std::uint32_t key);
void WriteFile(const std::filesystem::path& path, ByteView data);
Bytes StockRegistry(const std::filesystem::path& archives);
bool HasAirportCrew(ByteView registry);
bool HasDemonica(ByteView registry);
Bytes RegisterAirportCrew(ByteView input);
Bytes ComposeAirport(const std::filesystem::path& archives);
Circuit ReadCircuit(const std::filesystem::path& archives);
Bytes ComposeDemonica(const std::filesystem::path& archives);
Bytes ComposeColonel(const std::filesystem::path& archives);
/// Builds ms15text.csv with the Colonel Merdeka names, the Roadhog race title, or both.
Bytes ComposeText(const std::filesystem::path& archives, bool colonel, bool roadhog);
std::array<Bytes, challengeFiles.size()> ComposeChallenge32(const std::filesystem::path& archives);
/// Builds the dropzone files for Challenge 32 and the Roadhog race, sharing one world.bin and icons_global.bin.
std::vector<std::pair<std::wstring_view, Bytes>> ComposeChallenges(const std::filesystem::path& archives,
    bool challenge32, bool roadhog);

}
