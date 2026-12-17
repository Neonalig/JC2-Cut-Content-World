#include "WorldAssets.h"
#include "DemonicaIntro.h"
#include "Seagulls.h"

#include <Windows.h>

#include <algorithm>
#include <array>
#include <fstream>
#include <mutex>
#include <stdexcept>

namespace {

namespace fs = std::filesystem;
constexpr auto generatedFolder = L"JC2CutContentWorld-generated";

struct Feature {
    const wchar_t* setting;
    const char* label;
    std::wstring_view asset;
    int enabled;
    bool (*validate)(world::ByteView);
    world::Bytes (*compose)(const fs::path&);
};

constexpr std::array features{
    Feature{L"AirportCrew", "Airport Crew", world::airportBundle, 1, world::HasAirportCrew, world::ComposeAirport},
    Feature{L"ColonelMerdeka", "Colonel Merdeka", world::localisedText, 0, nullptr, world::ComposeColonel},
};

bool Match(const fs::path& file, std::wstring_view name)
{
    return _wcsicmp(file.filename().c_str(), name.data()) == 0;
}

void CheckPath(const fs::path& path)
{
    const auto attributes = GetFileAttributesW(path.c_str());
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
        throw std::runtime_error("Generated asset path redirects to another location");
}

void RemoveGenerated(const fs::path& file)
{
    CheckPath(file);
    if (fs::is_regular_file(file))
        fs::remove(file);
}

void Prepare(const fs::path& game, const Feature& feature, std::ostream& log)
{
    const auto dropzone = game / L"dropzone";
    const auto generated = dropzone / generatedFolder;
    const auto output = generated / feature.asset;
    const auto staging = game / (L"JC2CutContentWorld-" + std::wstring(feature.asset) + L"-" +
        std::to_wstring(GetCurrentProcessId()) + L".tmp");
    try {
        CheckPath(dropzone);
        CheckPath(generated);
        CheckPath(output);
        CheckPath(staging);
        if (!feature.enabled) {
            RemoveGenerated(output);
            log << feature.label << " is disabled.\n";
            return;
        }
        fs::path registry;
        if (fs::is_directory(dropzone)) {
            for (auto it = fs::recursive_directory_iterator(dropzone); it != fs::recursive_directory_iterator(); ++it) {
                if (it.depth() == 0 && Match(it->path(), generatedFolder)) {
                    it.disable_recursion_pending();
                    continue;
                }
                if (!it->is_regular_file())
                    continue;
                if (Match(it->path(), feature.asset))
                    throw std::runtime_error("An existing loose override takes priority");
                if (feature.validate && Match(it->path(), world::spawnRegistry)) {
                    if (!registry.empty())
                        throw std::runtime_error("Multiple spawn settings overrides are installed");
                    registry = it->path();
                }
            }
        }
        const auto archives = game / L"archives_win32";
        if (feature.validate) {
            const auto base = registry.empty() ? world::StockRegistry(archives) : world::ReadFile(registry);
            if (!feature.validate(base))
                throw std::runtime_error("The active spawn settings are missing the required paperdolls");
        }
        const auto bundle = feature.compose(archives);
        fs::create_directories(generated);
        world::WriteFile(staging, bundle);
        if (!MoveFileExW(staging.c_str(), output.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Could not publish the generated asset");
        log << feature.label << " published from the installed game.\n";
    } catch (const std::exception& error) {
        try {
            CheckPath(dropzone);
            CheckPath(generated);
            RemoveGenerated(output);
            RemoveGenerated(staging);
        } catch (const std::exception& cleanup) {
            log << cleanup.what() << '\n';
        }
        log << feature.label << " skipped. " << error.what() << '\n';
    }
}

void PrepareChallenge32(const fs::path& game, bool enabled, std::ostream& log)
{
    const auto dropzone = game / L"dropzone";
    const auto generated = dropzone / generatedFolder;
    std::array<fs::path, world::challengeFiles.size()> targets, staging;
    for (std::size_t index = 0; index < targets.size(); ++index) {
        const auto name = world::challengeFiles[index];
        targets[index] = generated / name;
        staging[index] = game / (L"JC2CutContentWorld-" + std::wstring(name) + L"-" +
            std::to_wstring(GetCurrentProcessId()) + L".tmp");
    }
    try {
        CheckPath(dropzone);
        CheckPath(generated);
        for (const auto& target : targets)
            CheckPath(target);
        if (!enabled) {
            for (const auto& target : targets)
                RemoveGenerated(target);
            return;
        }
        if (fs::is_directory(dropzone)) {
            for (auto it = fs::recursive_directory_iterator(dropzone); it != fs::recursive_directory_iterator(); ++it) {
                if (it.depth() == 0 && Match(it->path(), generatedFolder)) {
                    it.disable_recursion_pending();
                    continue;
                }
                if (it->is_regular_file() && std::ranges::any_of(world::challengeFiles,
                    [&](std::wstring_view name) { return Match(it->path(), name); }))
                    throw std::runtime_error("An existing challenge, world or map icon override takes priority");
            }
        }
        const auto assets = world::ComposeChallenge32(game / L"archives_win32");
        fs::create_directories(generated);
        for (std::size_t index = 0; index < staging.size(); ++index) {
            CheckPath(staging[index]);
            world::WriteFile(staging[index], assets[index]);
        }
        for (std::size_t index = 0; index < targets.size(); ++index) {
            if (!MoveFileExW(staging[index].c_str(), targets[index].c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
                throw std::runtime_error("Could not publish the Challenge 32 assets");
        }
        log << "Challenge 32 published from the installed game.\n";
    } catch (const std::exception& error) {
        try {
            CheckPath(dropzone);
            CheckPath(generated);
            for (const auto& target : targets)
                RemoveGenerated(target);
            for (const auto& source : staging)
                RemoveGenerated(source);
        } catch (const std::exception& cleanup) {
            log << cleanup.what() << '\n';
        }
        log << "Challenge 32 skipped. " << error.what() << '\n';
    }
}

void Load(const fs::path& game)
{
    const auto ini = game / L"JC2CutContentWorld.ini";
    std::ofstream log;
    if (GetPrivateProfileIntW(L"World", L"Logging", 1, ini.c_str()))
        log.open(game / L"JC2CutContentWorld.log", std::ios::trunc);
    for (auto feature : features) {
        feature.enabled = GetPrivateProfileIntW(L"World", feature.setting, feature.enabled, ini.c_str()) != 0;
        Prepare(game, feature, log);
    }
    const bool racer = GetPrivateProfileIntW(L"World", L"DemonicaRacer", 1, ini.c_str()) != 0;
    const bool taxi = GetPrivateProfileIntW(L"World", L"TaxiTest", 0, ini.c_str()) != 0;
    Feature circuit{nullptr, "Demonica Racer", world::raceBundle, racer, world::HasDemonica, world::ComposeDemonica};
    if (taxi) {
        circuit.label = racer ? "Demonica Racer and Taxi Test" : "Taxi Test";
        circuit.enabled = true;
        circuit.validate = racer ? world::HasDemonica : nullptr;
        circuit.compose = racer ? +[](const fs::path& archives) { return world::ComposeTaxiTest(archives, true); }
                                : +[](const fs::path& archives) { return world::ComposeTaxiTest(archives, false); };
    }
    Prepare(game, circuit, log);
    PrepareChallenge32(game, GetPrivateProfileIntW(L"World", L"Challenge32", 0, ini.c_str()) != 0, log);
    world::ScheduleDemonicaIntro(game, ini, log);
    world::ScheduleSeagulls(game, ini, log);
}

}

extern "C" __declspec(dllexport) void __cdecl InitializeASI()
{
    static std::once_flag once;
    std::call_once(once, [] {
        std::array<wchar_t, 32768> path{};
        const auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length && length < path.size() && Match(fs::path(path.data()), L"JustCause2.exe"))
            Load(fs::path(path.data()).parent_path());
    });
}
