#include "KenwallPaint.h"
#include "SteamBuild.h"

#include "JC2GameplayCall.h"
#include "JC2Handlers.h"
#include "JC2Logging.h"
#include "JC2Window.h"

#include <atomic>
#include <cmath>
#include <cstring>
#include <ostream>
#include <random>
#include <string>

namespace {

constexpr DWORD base = 0x400000, loadModel = 0x8CB720;
constexpr DWORD sites[]{0x7C9D88 - base};
constexpr char dynamicPalette[] = "vehicles\\palette\\kenwall.pal";
constexpr unsigned maxLogLines = 200;

using LoadModel = bool(__thiscall*)(void*, BYTE*, void*, void*, void*, void*, int);
using AssignString = void*(__thiscall*)(void*, const char*);
using ClimateAt = BYTE(__thiscall*)(const BYTE*, const float*);

BYTE* image;
std::filesystem::path logPath;
jc2::GameplayCalls hook;
std::atomic<unsigned> logLines;

template<class T>
T At(DWORD address)
{
    return reinterpret_cast<T>(image + (address - base));
}

template<class T>
T Read(const BYTE* address, DWORD offset)
{
    T value;
    std::memcpy(&value, address + offset, sizeof(value));
    return value;
}

bool IsDynamicPalette(const BYTE* text)
{
    // Stock std::string: 16-byte inline buffer at +4, size at +0x14, capacity at +0x18.
    __try {
        if (Read<unsigned>(text, 0x14) != sizeof(dynamicPalette) - 1)
            return false;
        const auto* chars = Read<unsigned>(text, 0x18) >= 0x10 ? Read<const char*>(text, 4) :
            reinterpret_cast<const char*>(text + 4);
        return _strnicmp(chars, dynamicPalette, sizeof(dynamicPalette) - 1) == 0;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
}

world::Climate PlayerClimate()
{
    __try {
        const auto* manager = *At<const BYTE* const*>(0x118FB24);
        const auto* player = manager ? Read<const BYTE*>(manager, 0x3570) : nullptr;
        const auto* actor = player ? Read<const BYTE*>(player, 0x48) : nullptr;
        const auto* climate = *At<const BYTE* const*>(0x1381AF8);
        if (!actor || !climate || Read<const BYTE*>(actor, 0) != At<const BYTE*>(0xEB881C))
            return world::Climate::Other;
        float position[3];
        std::memcpy(position, actor + 0x18C, sizeof(position));
        for (const float axis : position)
            if (!std::isfinite(axis))
                return world::Climate::Other;
        const auto zone = (At<ClimateAt>(0xA5EB50)(climate, position) >> 3) & 7;
        return zone <= 3 ? static_cast<world::Climate>(zone) : world::Climate::Other;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return world::Climate::Other;
    }
}

unsigned Roll()
{
    thread_local std::minstd_rand random(GetTickCount() ^ GetCurrentThreadId());
    return std::uniform_int_distribution<unsigned>(0, 99)(random);
}

void Report(world::Climate climate, const char* palette)
{
    if (logPath.empty() || logLines.fetch_add(1) >= maxLogLines)
        return;
    constexpr const char* names[]{"another", "the arctic", "the desert", "the jungle"};
    const auto line = std::string("Spawned a Dynamic Paint Kenwall in ") + names[static_cast<int>(climate)] +
        " climate. " + (palette ? std::string("Applied ") + palette + "." : "Kept the grey and yellow palette.");
    jc2::logging::Write(logPath.c_str(), line.c_str());
}

bool __fastcall Load(void* loader, void*, BYTE* description, void* a, void* b, void* c, void* d, int e)
{
    const jc2::HandlerScope handler("CutContentWorld::LoadKenwall");
    auto* palette = description ? description + 0x38 : nullptr;
    if (hook.Active() && palette && IsDynamicPalette(palette)) {
        const auto climate = PlayerClimate();
        const auto* replacement = world::KenwallPalette(climate, Roll());
        if (replacement)
            (*At<const AssignString*>(0xD93264))(palette, replacement);
        Report(climate, replacement);
    }
    return At<LoadModel>(loadModel)(loader, description, a, b, c, d, e);
}

bool __cdecl Install()
{
    const auto installed = hook.Resume(image, sites, loadModel - base, &Load);
    jc2::logging::Write(logPath.c_str(), installed ? "Installed the Kenwall climate paint." :
        "Kenwall climate paint skipped. The native vehicle model load call has changed.");
    return installed;
}

}

void world::ScheduleKenwallPaint(const std::filesystem::path& game, const std::filesystem::path& ini, std::ostream& log)
{
    image = SteamImage();
    if (!image) {
        log << "Kenwall climate paint skipped. The executable version is unrecognized.\n";
        return;
    }
    if (jc2::logging::Enabled(ini.c_str(), L"World"))
        logPath = game / L"JC2CutContentWorld.log";
    if (!jc2::ScheduleStartup("CutContentWorld::InstallKenwallPaint", Install))
        log << "Kenwall climate paint skipped. Asset Composition is unavailable.\n";
}
