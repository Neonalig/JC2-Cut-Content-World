#include "HeatResponse.h"
#include "PlayerPosition.h"
#include "RuntimeLog.h"
#include "SteamBuild.h"

#include "JC2Handlers.h"
#include "JC2Logging.h"
#include "JC2Startup.h"

#include <atomic>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <ostream>

namespace {

struct MilitaryBase {
    float x, z;
    const char* name;
};

#include "MilitaryBases.inc"

// Heat spawner update, called once per frame from 0x738E3D on the game thread.
// It picks each faction's heat level from a 16-byte vector slot per heatspawn.bin group, indexed
// government, roaches, reapers, ularboys, custom1, custom2, custom3, and stores the picked level.
constexpr DWORD base = 0x400000, updateSpawner = 0x71D060, heatState = 0x1191710;
constexpr BYTE stockEntry[8]{0x55, 0x8B, 0xEC, 0x81, 0xEC, 0x88, 0x00, 0x00};
constexpr size_t stolen = 9;
constexpr DWORD governmentSlot = 0x104, custom1Slot = 0x144, governmentLevel = 0xE98, governmentHeat = 0x30;
constexpr unsigned maxLogLines = 200;

using UpdateSpawner = void(__thiscall*)(void*, float);

BYTE* image;
BYTE* trampoline;
std::atomic<bool> active;
std::atomic<unsigned> radius{600};
std::atomic<unsigned> logLines;

// Game thread only.
struct State {
    BYTE* spawner{};
    bool swapped{}, pursuing{};
    int filled{-1};
    DWORD swappedFirst{};
} state;

void Log(const char* line)
{
    if (world::runtimeLog.Enabled() && logLines.fetch_add(1) < maxLogLines)
        world::runtimeLog.Write(line);
}

template<class T>
T Read(const BYTE* address, DWORD offset)
{
    T value;
    std::memcpy(&value, address + offset, sizeof(value));
    return value;
}

// Swaps the first, last and end pointers of two vector slots. The +0 iterator proxy stays with its slot.
void SwapGroups(BYTE* spawner)
{
    BYTE government[12], custom[12];
    std::memcpy(government, spawner + governmentSlot + 4, sizeof(government));
    std::memcpy(custom, spawner + custom1Slot + 4, sizeof(custom));
    std::memcpy(spawner + governmentSlot + 4, custom, sizeof(custom));
    std::memcpy(spawner + custom1Slot + 4, government, sizeof(government));
    state.swapped = !state.swapped;
    state.swappedFirst = state.swapped ? Read<DWORD>(spawner, governmentSlot + 4) : 0;
}

const MilitaryBase& NearestBase(const float (&position)[3], float& distance)
{
    const MilitaryBase* nearest = militaryBases;
    float best = FLT_MAX;
    for (const auto& candidate : militaryBases) {
        const float dx = candidate.x - position[0], dz = candidate.z - position[2];
        const float squared = dx * dx + dz * dz;
        if (squared < best) {
            best = squared;
            nearest = &candidate;
        }
    }
    distance = std::sqrt(best);
    return *nearest;
}

void StartPursuit(BYTE* spawner)
{
    char line[256];
    float position[3];
    if (!world::PlayerPosition(image, position)) {
        Log("Government heat started without a player position. Using the government group.");
        return;
    }
    float distance{};
    const auto& nearest = NearestBase(position, distance);
    const auto limit = radius.load();
    const bool inside = distance <= static_cast<float>(limit);
    if (inside != state.swapped)
        SwapGroups(spawner);
    std::snprintf(line, sizeof(line), "Government heat started at (%.0f, %.0f), %.0f m from %s (radius %u m). %s",
        position[0], position[2], distance, nearest.name, limit,
        inside ? "Swapped in the custom1 group with military responders." : "Kept the police government group.");
    Log(line);
}

void BeforeUpdate(BYTE* spawner)
{
    if (spawner != state.spawner) {
        state = {};
        state.spawner = spawner;
    }
    if (state.swapped && Read<DWORD>(spawner, governmentSlot + 4) != state.swappedFirst) {
        state.swapped = false;
        state.pursuing = false;
        Log("The heat table reloaded while custom1 was swapped in. Treating the groups as restored.");
    }
    const auto* customSlot = spawner + (state.swapped ? governmentSlot : custom1Slot);
    const int filled = Read<DWORD>(customSlot, 4) != Read<DWORD>(customSlot, 8);
    if (filled != state.filled) {
        state.filled = filled;
        Log(filled ? "The heat table fills custom1. Government pursuits near military bases will use it." :
            "The heat table leaves custom1 empty. Government pursuits keep their own group.");
    }
    const auto* heat = *reinterpret_cast<const BYTE* const*>(image + (heatState - base));
    if (!heat)
        return;
    // The zero-heat level spans (-1, 0], so any rise from zero changes level this update.
    const bool heated = Read<float>(heat, governmentHeat) > 0;
    const auto* level = Read<const BYTE*>(spawner, governmentLevel);
    const bool pursuing = level && Read<float>(level, 4) > 0;
    if (!pursuing && heated && !state.pursuing && filled) {
        state.pursuing = true;
        StartPursuit(spawner);
    } else if (!heated && (state.pursuing || state.swapped)) {
        state.pursuing = false;
        if (state.swapped) {
            SwapGroups(spawner);
            Log("Government heat ended. Restored the police government group.");
        }
    }
}

bool CheckedBeforeUpdate(BYTE* spawner)
{
    __try {
        BeforeUpdate(spawner);
        return true;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
}

void __fastcall Update(BYTE* spawner, void*, float elapsed)
{
    const jc2::HandlerScope handler("CutContentWorld::HeatResponse");
    if (active.load() && !CheckedBeforeUpdate(spawner))
        Log("Skipped a heat response check after an access violation.");
    reinterpret_cast<UpdateSpawner>(trampoline)(spawner, elapsed);
}

LONG64 EntryWord(bool hooked)
{
    LONG64 word;
    std::memcpy(&word, stockEntry, sizeof(word));
    if (hooked) {
        auto* bytes = reinterpret_cast<BYTE*>(&word);
        const auto entry = reinterpret_cast<DWORD>(image + (updateSpawner - base));
        const auto jump = reinterpret_cast<DWORD>(&Update) - (entry + 5);
        bytes[0] = 0xE9;
        std::memcpy(bytes + 1, &jump, sizeof(jump));
    }
    return word;
}

// Swap the first 8 bytes of the 16-byte aligned entry in one write.
bool SetEntry(bool hooked)
{
    auto* entry = image + (updateSpawner - base);
    DWORD old{};
    if (!VirtualProtect(entry, sizeof(LONG64), PAGE_EXECUTE_READWRITE, &old))
        return false;
    const auto from = EntryWord(!hooked), to = EntryWord(hooked);
    const bool changed = InterlockedCompareExchange64(reinterpret_cast<volatile LONG64*>(entry), to, from) == from;
    FlushInstructionCache(GetCurrentProcess(), entry, sizeof(LONG64));
    DWORD ignored{};
    VirtualProtect(entry, sizeof(LONG64), old, &ignored);
    return changed;
}

bool __cdecl Resume()
{
    if (active.load() || !SetEntry(true))
        return false;
    active.store(true);
    return true;
}

// The swapped groups stay as they are. The next update after Resume restores them when heat is zero.
bool __cdecl Suspend()
{
    if (!active.exchange(false))
        return false;
    const bool restored = SetEntry(false);
    if (!restored)
        world::runtimeLog.Write("Could not restore the stock heat spawner update entry.");
    return restored;
}

bool CreateTrampoline()
{
    auto* entry = image + (updateSpawner - base);
    if (std::memcmp(entry, stockEntry, sizeof(stockEntry)) != 0 || entry[8] != 0x00)
        return false;
    trampoline = static_cast<BYTE*>(VirtualAlloc(nullptr, 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!trampoline)
        return false;
    std::memcpy(trampoline, entry, stolen);
    trampoline[stolen] = 0xE9;
    const auto back = reinterpret_cast<DWORD>(entry + stolen) - reinterpret_cast<DWORD>(trampoline + stolen + 5);
    std::memcpy(trampoline + stolen + 1, &back, sizeof(back));
    FlushInstructionCache(GetCurrentProcess(), trampoline, 16);
    return true;
}

bool __cdecl Install()
{
    if (!trampoline && !CreateTrampoline()) {
        world::runtimeLog.Write("Military base heat response skipped. The native heat spawner update entry has changed.");
        return false;
    }
    if (!Resume())
        return false;
    if (!jc2::WatchGameplay("CutContentWorld::HeatResponse", Suspend, Resume,
        world::runtimeLog.Enabled() ? world::runtimeLog.Path() : nullptr)) {
        Suspend();
        return false;
    }
    char line[128];
    std::snprintf(line, sizeof(line), "Installed the military base heat response for %zu bases at %u m.",
        std::size(militaryBases), radius.load());
    world::runtimeLog.Write(line);
    return true;
}

}

void world::SetBaseRadius(unsigned metres)
{
    radius.store(metres);
}

void world::ScheduleHeatResponse(const std::filesystem::path&, const std::filesystem::path& ini, std::ostream& log)
{
    radius.store(GetPrivateProfileIntW(L"World", L"BaseRadius", 600, ini.c_str()));
    image = SteamImage();
    if (!image) {
        log << "Military base heat response skipped. The executable version is unrecognized.\n";
        return;
    }
    if (!jc2::ScheduleStartup("CutContentWorld::InstallHeatResponse", Install))
        log << "Military base heat response skipped. Asset Composition is unavailable.\n";
}
