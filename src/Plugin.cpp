#include "JC2Settings.h"
#include "JC2Assets.h"
#include "WorldAssets.h"
#include "RoadhogRace.h"
#include "Wildlife.h"
#include "Seagulls.h"
#include "KenwallPaint.h"
#include "HeatResponse.h"
#include "WildlifeCensus.h"
#include "RuntimeLog.h"

#include "JC2Window.h"
#include <Windows.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <stdexcept>

namespace {

namespace fs = std::filesystem;
constexpr auto generatedFolder = L"CutContentWorld-generated";
constexpr char settingsLabel[] = "CutContentWorld::Settings";

// Runtime settings as last applied. The asset settings only take effect at startup.
struct RuntimeSettings {
    bool seagulls{};
    unsigned baseRadius{};
    bool logging{};

    static RuntimeSettings Read(const fs::path& ini)
    {
        return {GetPrivateProfileIntW(L"World", L"Seagulls3D", 1, ini.c_str()) != 0,
            GetPrivateProfileIntW(L"World", L"BaseRadius", 600, ini.c_str()),
            GetPrivateProfileIntW(L"World", L"Logging", 0, ini.c_str()) != 0};
    }

    bool operator==(const RuntimeSettings&) const = default;
};

fs::path settingsFile;
RuntimeSettings applied;
jc2::LiveSettings liveSettings{"jc2.cut-content-world"};

bool __cdecl WatchSettings(const MSG* message)
{
    if (message)
        return true;
    world::TickWildlifeCensus();
    if (!liveSettings.Changed())
        return true;
    const auto next = RuntimeSettings::Read(settingsFile);
    if (next == applied)
        return true;
    char line[224];
    std::snprintf(line, sizeof(line), "Applied saved settings: Seagulls3D=%d, BaseRadius=%u, Logging=%d.",
        next.seagulls ? 1 : 0, next.baseRadius, next.logging ? 1 : 0);
    if (next.logging)
        world::runtimeLog.Enable(true);
    world::runtimeLog.Write(line);
    world::runtimeLog.Enable(next.logging);
    world::SetSeagulls(next.seagulls);
    world::SetBaseRadius(next.baseRadius);
    applied = next;
    return true;
}

struct Feature {
    const wchar_t* setting;
    const char* label;
    std::wstring_view asset;
    int enabled;
    bool (*validate)(world::ByteView);
    world::Bytes (*compose)(const fs::path&);
    /// Composes over another mod's loose override of the asset. Without it the override takes priority.
    world::Bytes (*composeOver)(world::ByteView) = nullptr;
    /// Summarises an asset for the log line written when composing over an override.
    std::string (*describe)(world::ByteView) = nullptr;
};

constexpr std::array features{
    Feature{L"AirportCrew", "Airport Crew", world::airportBundle, 1, world::HasAirportCrew, world::ComposeAirport},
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

void Prepare(const fs::path& game, const Feature& feature, std::ostream& log, const fs::path& composedRegistry = {})
{
    const auto dropzone = game / L"dropzone";
    const auto generated = dropzone / generatedFolder;
    const auto output = generated / feature.asset;
    const auto composedLoose = game / L"AssetComposition" / L"generated-loose" / L"world" / feature.asset;
    const auto staging = game / (L"CutContentWorld-" + std::wstring(feature.asset) + L"-" +
        std::to_wstring(GetCurrentProcessId()) + L".tmp");
    try {
        CheckPath(dropzone);
        CheckPath(generated);
        CheckPath(output);
        CheckPath(staging);
        CheckPath(composedLoose.parent_path());
        CheckPath(composedLoose);
        RemoveGenerated(composedLoose);
        if (!feature.enabled) {
            RemoveGenerated(output);
            log << feature.label << " is disabled.\n";
            return;
        }
        fs::path registry, loose;
        if (fs::is_directory(dropzone)) {
            for (auto it = fs::recursive_directory_iterator(dropzone); it != fs::recursive_directory_iterator(); ++it) {
                if (it.depth() == 0 && Match(it->path(), generatedFolder)) {
                    it.disable_recursion_pending();
                    continue;
                }
                if (!it->is_regular_file())
                    continue;
                if (Match(it->path(), feature.asset)) {
                    if (!feature.composeOver)
                        throw std::runtime_error("An existing loose override takes priority");
                    if (!loose.empty())
                        throw std::runtime_error("Multiple loose overrides are installed");
                    loose = it->path();
                    continue;
                }
                if (feature.validate && Match(it->path(), world::spawnRegistry)) {
                    if (!registry.empty())
                        throw std::runtime_error("Multiple spawn settings overrides are installed");
                    registry = it->path();
                }
            }
        }
        if (!loose.empty()) {
            RemoveGenerated(output);
            CheckPath(loose);
            const auto base = world::ReadFile(loose);
            const auto data = feature.composeOver(base);
            fs::create_directories(composedLoose.parent_path());
            world::WriteFile(composedLoose, data);
            if (!jc2::RedirectLooseAsset(loose, composedLoose))
                throw std::runtime_error("Could not register the composed asset");
            log << feature.label << " composed over the loose override " << fs::relative(loose, game).string() << ".\n";
            if (feature.describe)
                log << feature.label << " limits: " << feature.describe(base) << " in the override, " <<
                    feature.describe(data) << " composed.\n";
            return;
        }
        const auto archives = game / L"archives_win32";
        if (feature.validate) {
            const auto base = !composedRegistry.empty() ? world::ReadFile(composedRegistry) :
                registry.empty() ? (fs::is_regular_file(generated / world::spawnRegistry) ?
                    world::ReadFile(generated / world::spawnRegistry) : world::StockRegistry(archives)) :
                world::ReadFile(registry);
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
            RemoveGenerated(composedLoose);
        } catch (const std::exception& cleanup) {
            log << cleanup.what() << '\n';
        }
        log << feature.label << " skipped. " << error.what() << '\n';
    }
}

world::WildlifePreset wildlifePreset{};
world::WildlifeTuning wildlifeTuning{};

world::Bytes ComposeWildlife(const fs::path& archives)
{
    return world::ComposeWildlife(archives, wildlifeTuning);
}

world::Bytes ComposeWildlifeOver(world::ByteView creatures)
{
    return world::TuneWildlife(creatures, wildlifeTuning);
}

/// Resolves the wildlife preset. Without a saved preset the old Wildlife switch maps to Stock or Lived In.
void ReadWildlife(const fs::path& ini)
{
    using world::WildlifePreset;
    const auto legacy = GetPrivateProfileIntW(L"World", L"Wildlife", 1, ini.c_str()) ? 2 : 0;
    wildlifePreset = static_cast<WildlifePreset>(
        std::clamp<int>(GetPrivateProfileIntW(L"World", L"WildlifePreset", legacy, ini.c_str()), 0, 4));
    if (wildlifePreset != WildlifePreset::Custom) {
        wildlifeTuning = world::PresetTuning(wildlifePreset);
        return;
    }
    const auto lived = world::PresetTuning(WildlifePreset::LivedIn);
    const auto value = [&](const wchar_t* key, int fallback, int low, int high) {
        return std::clamp<int>(GetPrivateProfileIntW(L"World", key, fallback, ini.c_str()), low, high);
    };
    wildlifeTuning = {value(L"WildlifeBirds", lived.birds, 64, world::wildlifeMaxBirds),
        value(L"WildlifeInsects", lived.insects, 32, 192), value(L"WildlifeSpawnSpeed", lived.spawnSpeed, 0, 720),
        value(L"WildlifeRange", lived.range, 100, 200)};
}

bool colonelText{}, roadhogText{};

world::Bytes ComposeText(const fs::path& archives)
{
    return world::ComposeText(archives, colonelText, roadhogText);
}

void PrepareChallenges(const fs::path& game, bool challenge32, bool roadhog, std::ostream& log)
{
    const auto dropzone = game / L"dropzone";
    const auto generated = dropzone / generatedFolder;
    std::vector<std::wstring_view> names(world::challengeFiles.begin(), world::challengeFiles.end());
    names.insert(names.end(), world::roadhogFiles.begin(), world::roadhogFiles.end());
    std::vector<fs::path> targets, staging;
    for (const auto name : names) {
        targets.push_back(generated / name);
        staging.push_back(game / (L"CutContentWorld-" + std::wstring(name) + L"-" +
            std::to_wstring(GetCurrentProcessId()) + L".tmp"));
    }
    const bool enabled = challenge32 || roadhog;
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
                if (it->is_regular_file() && std::ranges::any_of(names,
                    [&](std::wstring_view name) { return Match(it->path(), name); }))
                    throw std::runtime_error("An existing challenge, mission, world or map icon override takes priority");
            }
        }
        const auto assets = world::ComposeChallenges(game / L"archives_win32", challenge32, roadhog);
        fs::create_directories(generated);
        std::vector<bool> published(names.size());
        for (const auto& [name, data] : assets) {
            const auto index = static_cast<std::size_t>(std::ranges::find(names, name) - names.begin());
            CheckPath(staging.at(index));
            world::WriteFile(staging[index], data);
            published[index] = true;
        }
        for (std::size_t index = 0; index < targets.size(); ++index) {
            if (!published[index])
                RemoveGenerated(targets[index]);
            else if (!MoveFileExW(staging[index].c_str(), targets[index].c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
                throw std::runtime_error("Could not publish the challenge assets");
        }
        if (challenge32)
            log << "Challenge 32 published from the installed game.\n";
        if (roadhog)
            log << "Roadhog Race published from the installed game as cch76 with " << world::roadhogRings <<
                " rings, " << world::roadhogStartSeconds << " s start and " << world::roadhogRingSeconds << " s per ring.\n";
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
        log << "Challenge 32 and Roadhog Race skipped. " << error.what() << '\n';
    }
}

void Load(const fs::path& game)
{
    const auto ini = jc2::SettingsFile(game, "jc2.cut-content-world", L"JC2CutContentWorld.ini");
    settingsFile = ini;
    applied = RuntimeSettings::Read(ini);
    std::ofstream log;
    if (applied.logging)
        log.open(game / L"CutContentWorld.log", std::ios::trunc);
    world::runtimeLog.Begin((game / L"CutContentWorld.log").c_str(), false);
    world::runtimeLog.Enable(applied.logging);
    const auto generated = game / L"dropzone" / generatedFolder;
    const auto registryOutput = generated / world::spawnRegistry;
    const auto looseRoot = game / L"AssetComposition" / L"generated-loose";
    const auto looseRegistry = looseRoot / L"world" / world::spawnRegistry;
    fs::path composedRegistry;
    try {
        CheckPath(game / L"dropzone");
        CheckPath(generated);
        CheckPath(registryOutput);
        CheckPath(game / L"AssetComposition");
        CheckPath(looseRoot);
        CheckPath(looseRegistry.parent_path());
        CheckPath(looseRegistry);
        fs::path externalRegistry;
        const auto dropzone = game / L"dropzone";
        if (fs::is_directory(dropzone)) {
            for (auto it = fs::recursive_directory_iterator(dropzone); it != fs::recursive_directory_iterator(); ++it) {
                if (it.depth() == 0 && Match(it->path(), generatedFolder)) {
                    it.disable_recursion_pending();
                    continue;
                }
                if (it->is_regular_file() && Match(it->path(), world::spawnRegistry)) {
                    if (!externalRegistry.empty()) throw std::runtime_error("Multiple spawn settings overrides are installed");
                    externalRegistry = it->path();
                }
            }
        }
        const bool needsRegistry = GetPrivateProfileIntW(L"World", L"AirportCrew", 1, ini.c_str()) ||
            GetPrivateProfileIntW(L"World", L"DemonicaRacer", 1, ini.c_str());
        if (needsRegistry && externalRegistry.empty()) {
            RemoveGenerated(looseRegistry);
            fs::create_directories(generated);
            world::WriteFile(registryOutput, world::RegisterAirportCrew(world::StockRegistry(game / L"archives_win32")));
        } else {
            RemoveGenerated(registryOutput);
            RemoveGenerated(looseRegistry);
            if (needsRegistry && !externalRegistry.empty()) {
                CheckPath(externalRegistry);
                const auto base = world::ReadFile(externalRegistry);
                if (!world::HasAirportCrew(base)) {
                    const auto data = world::RegisterAirportCrew(base);
                    fs::create_directories(looseRegistry.parent_path());
                    world::WriteFile(looseRegistry, data);
                    if (!jc2::RedirectLooseAsset(externalRegistry, looseRegistry))
                        throw std::runtime_error("Could not register the composed spawn settings");
                    composedRegistry = looseRegistry;
                    log << "Spawn settings composed from the existing loose registry.\n";
                }
            }
        }
    } catch (const std::exception& error) {
        log << "Spawn registry skipped. " << error.what() << '\n';
    }
    for (auto feature : features) {
        feature.enabled = GetPrivateProfileIntW(L"World", feature.setting, feature.enabled, ini.c_str()) != 0;
        Prepare(game, feature, log, composedRegistry);
    }
    ReadWildlife(ini);
    Prepare(game, {nullptr, "Wildlife", world::creatureSettings, wildlifePreset != world::WildlifePreset::Stock,
        nullptr, ComposeWildlife, ComposeWildlifeOver, world::DescribeLimits}, log);
    log << world::DescribeWildlife(wildlifePreset, wildlifeTuning) << '\n';
    const bool racer = GetPrivateProfileIntW(L"World", L"DemonicaRacer", 1, ini.c_str()) != 0;
    Feature circuit{nullptr, "Demonica Racer", world::raceBundle, racer, world::HasDemonica, world::ComposeDemonica};
    Prepare(game, circuit, log, composedRegistry);
    const bool roadhog = GetPrivateProfileIntW(L"World", L"RoadhogRace", 1, ini.c_str()) != 0;
    colonelText = GetPrivateProfileIntW(L"World", L"ColonelMerdeka", 1, ini.c_str()) != 0;
    roadhogText = roadhog;
    Prepare(game, {nullptr, "Localised text", world::localisedText, colonelText || roadhogText, nullptr, ComposeText}, log);
    PrepareChallenges(game, GetPrivateProfileIntW(L"World", L"Challenge32", 1, ini.c_str()) != 0, roadhog, log);
    world::ScheduleSeagulls(game, ini, log);
    world::ScheduleKenwallPaint(game, ini, log);
    world::ScheduleHeatResponse(game, ini, log);
    if (!jc2::ScheduleStartup(settingsLabel, [] { return jc2::WatchWindow(settingsLabel, WatchSettings, 250); }))
        log << "Live settings skipped. Asset Composition is unavailable.\n";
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
