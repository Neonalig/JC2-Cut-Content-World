#include "WorldAssets.h"

#include <Windows.h>

#include <array>
#include <fstream>
#include <mutex>
#include <stdexcept>

namespace {

namespace fs = std::filesystem;
constexpr auto generatedFolder = L"JC2CutContentWorld-generated";

bool Match(const fs::path& file, std::wstring_view name)
{
    return _wcsicmp(file.filename().c_str(), name.data()) == 0;
}

void CheckPath(const fs::path& path)
{
    const auto attributes = GetFileAttributesW(path.c_str());
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
        throw std::runtime_error("Generated airport path redirects to another location");
}

void RemoveGenerated(const fs::path& file)
{
    CheckPath(file);
    if (fs::is_regular_file(file))
        fs::remove(file);
}

void Load(const fs::path& game)
{
    const auto ini = game / L"JC2CutContentWorld.ini";
    std::ofstream log;
    if (GetPrivateProfileIntW(L"World", L"Logging", 1, ini.c_str()))
        log.open(game / L"JC2CutContentWorld.log", std::ios::trunc);

    const auto dropzone = game / L"dropzone";
    const auto generated = dropzone / generatedFolder;
    const auto output = generated / world::airportBundle;
    const auto staging = game / (L"JC2CutContentWorld-airport-" + std::to_wstring(GetCurrentProcessId()) + L".tmp");
    try {
        CheckPath(dropzone);
        CheckPath(generated);
        CheckPath(output);
        CheckPath(staging);
        if (!GetPrivateProfileIntW(L"World", L"AirportCrew", 1, ini.c_str())) {
            RemoveGenerated(output);
            log << "Airport Crew is disabled.\n";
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
                if (Match(it->path(), world::airportBundle))
                    throw std::runtime_error("An existing airport interior override takes priority");
                if (Match(it->path(), world::spawnRegistry)) {
                    if (!registry.empty())
                        throw std::runtime_error("Multiple spawn settings overrides are installed");
                    registry = it->path();
                }
            }
        }
        if (registry.empty() || !world::HasAirportCrew(world::ReadFile(registry)))
            throw std::runtime_error("The deployed spawn settings are missing the Airport Crew registrations");

        const auto airport = world::ComposeAirport(game / L"archives_win32");
        fs::create_directories(generated);
        world::WriteFile(staging, airport);
        if (!MoveFileExW(staging.c_str(), output.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Could not publish the generated airport interior");
        log << "Published four Airport Crew spawn assignments from the installed game.\n";
    } catch (const std::exception& error) {
        try {
            CheckPath(dropzone);
            CheckPath(generated);
            RemoveGenerated(output);
            RemoveGenerated(staging);
        } catch (const std::exception& cleanup) {
            log << cleanup.what() << '\n';
        }
        log << "Airport Crew skipped. " << error.what() << '\n';
    }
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
