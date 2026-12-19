#include "DemonicaIntro.h"
#include "RuntimeLog.h"
#include "SteamBuild.h"
#include "JC2Audio.h"
#include "JC2Gameplay.h"
#include "JC2Logging.h"
#include "JC2Window.h"
#include "VoiceBank.h"
#include "WorldAssets.h"
#include <algorithm>
#include <cstdio>

#include <fstream>
#include <string>

namespace {

constexpr char introLabel[] = "CutContentWorld::DemonicaIntro";
const BYTE* image;
std::filesystem::path banks;
unsigned mode{}, wantedMode{};
unsigned hotkey{}, wantedKey{};
std::string hotkeyLabel;
bool atCircuit;
void* bankMixer;
std::array<void*, 18> voiceBanks{};
world::Circuit course{};
bool trial{};
world::Lap lap{};
const BYTE* raceCar{};
unsigned wins{}, attempts{};
ULONGLONG lastTick{};
unsigned pending{};
ULONGLONG pendingUntil{};

template<class T>
T Routine(const wchar_t* library, const char* name)
{
    return reinterpret_cast<T>(GetProcAddress(GetModuleHandleW(library), name));
}

struct Fmod {
    using Named = int (WINAPI*)(void*, const char*, void**);
    using Group = int (WINAPI*)(void*, void**);
    using Count = int (WINAPI*)(void*, int*);
    using Channel = int (WINAPI*)(void*, int, void**);
    using Route = int (WINAPI*)(void*, void*);
    Named project = Routine<Named>(L"fmod_event.dll", "_FMOD_EventSystem_GetProject@12");
    Named category = Routine<Named>(L"fmod_event.dll", "_FMOD_EventSystem_GetCategory@12");
    Group group = Routine<Group>(L"fmod_event.dll", "_FMOD_EventCategory_GetChannelGroup@8");
    Count count = Routine<Count>(L"fmodex.dll", "FMOD_ChannelGroup_GetNumChannels");
    Channel channel = Routine<Channel>(L"fmodex.dll", "FMOD_ChannelGroup_GetChannel");
    Route route = Routine<Route>(L"fmodex.dll", "FMOD_Channel_SetChannelGroup");
};

bool OnFootAtCircuit()
{
    __try {
        const auto* manager = *reinterpret_cast<const BYTE* const*>(image + 0xD8FB24);
        const auto* player = manager ? *reinterpret_cast<const BYTE* const*>(manager + 0x3570) : nullptr;
        const auto* actor = player ? *reinterpret_cast<const BYTE* const*>(player + 0x48) : nullptr;
        const auto* mission = *reinterpret_cast<const BYTE* const*>(image + 0xD919FC);
        const auto* heat = *reinterpret_cast<const BYTE* const*>(image + 0xD91710);
        if (!actor || *reinterpret_cast<const BYTE* const*>(actor) != image + 0xAB881C ||
            !actor[0x728] || !(*reinterpret_cast<const float*>(actor + 0xE8) > 0.0f) ||
            !mission || *reinterpret_cast<const BYTE* const*>(mission + 0xD8) || !heat)
            return false;
        enum class Phase : DWORD { None, Undetected, Search, Combat };
        const auto phase = *reinterpret_cast<const Phase*>(heat + 0x84);
        if (phase == Phase::Combat || (phase == Phase::Search && *reinterpret_cast<const float*>(heat + 0x30) > 0))
            return false;
        using Vehicle = const BYTE*(__thiscall*)(const BYTE*);
        return !reinterpret_cast<Vehicle>(image + 0x2962E0)(actor) &&
            world::NearestGate(course, *reinterpret_cast<const world::Point*>(actor + 0x18C)) >= 0;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ||
                GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
}

void* SoundEvents()
{
    __try {
        const auto* sound = *reinterpret_cast<const BYTE* const*>(image + 0xEA2B38);
        return sound && *reinterpret_cast<const BYTE* const*>(sound) == image + 0xB09E1C
            ? *reinterpret_cast<void* const*>(sound + 0xD0) : nullptr;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ||
                GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return nullptr;
    }
}

const char* Language(const Fmod& fmod, void* events)
{
    constexpr const char* projects[]{"Dialog_eng", "Dialog_fre", "Dialog_ger", "Dialog_ita", "Dialog_rus", "Dialog_spa"};
    for (const auto* name : projects) {
        void* project{};
        if (!fmod.project(events, name, &project) && project)
            return name + sizeof("Dialog_") - 1;
    }
    return nullptr;
}

enum class Result { Played, Busy, Failed };

Result Failed(const char* detail)
{
    world::runtimeLog.Write(detail);
    return Result::Failed;
}

Result Play(unsigned sampleId = 1403)
{
    const auto* audio = jc2::GetAudio();
    auto* events = SoundEvents();
    auto* mixer = jc2::EventMixer(events);
    static const Fmod fmod;
    if (!audio || !mixer || !fmod.project || !fmod.category || !fmod.group ||
        !fmod.count || !fmod.channel || !fmod.route)
        return Failed("Demonica's intro could not play. The FMOD mixer or Asset Composition audio API is unavailable.");

    void* category{};
    void* bus{};
    int count{};
    if (fmod.category(events, "dialog/mission_specific", &category) || !category ||
        fmod.group(category, &bus) || !bus || fmod.count(bus, &count) || count < 0 || count > 512)
        return Failed("Demonica's intro could not play. The mission dialogue channel group is unavailable.");
    for (int index = 0; index < count; ++index) {
        void* channel{};
        int playing{};
        if (!fmod.channel(bus, index, &channel) && channel && !audio->isPlaying(channel, &playing) && playing)
            return Result::Busy;
    }

    if (bankMixer != mixer) {
        voiceBanks.fill(nullptr);
        bankMixer = mixer;
    }
    const auto slot = sampleId >= 5178 ? 10 + sampleId - 5178 : sampleId - 1403;
    if (slot >= voiceBanks.size())
        return Result::Failed;
    auto& introBank = voiceBanks[slot];
    if (!introBank) {
        const auto* language = Language(fmod, events);
        if (!language)
            return Failed("Demonica's intro could not play. No supported dialogue language is active.");
        const auto name = std::string("Dialog_Mission Specific_") + language + ".fsb";
        std::ifstream file(banks / name, std::ios::binary);
        const auto bytes = world::ReadDemonicaIntro(file, sampleId);
        if (bytes.empty())
            return Failed("Demonica's intro could not play. The installed dialogue bank is missing or unrecognized.");
        void* bank{};
        if (audio->openMemory(mixer, bytes.data(), static_cast<unsigned>(bytes.size()), false, &bank) || !bank)
            return Failed("Demonica's intro could not play. FMOD rejected the stock sample.");
        introBank = bank;
        world::runtimeLog.Write(("Opened Demonica's intro from " + name + ".").c_str());
    }

    void* sample{};
    void* channel{};
    if (audio->subSound(introBank, 0, &sample) || !sample ||
        audio->playDry(mixer, sample, 1.0f, &channel) || !channel)
        return Failed("Demonica's intro could not play. FMOD could not start the stock sample.");
    if (fmod.route(channel, bus) || audio->setPaused(channel, 0)) {
        audio->stop(channel);
        return Failed("Demonica's intro could not play. FMOD could not route the stock sample.");
    }
    world::runtimeLog.Write(("Played Demonica sample " + std::to_string(sampleId) + ".").c_str());
    return Result::Played;
}

std::string KeyLabel(unsigned key)
{
    auto scan = static_cast<LONG>(MapVirtualKeyW(key, MAPVK_VK_TO_VSC)) << 16;
    switch (key) {
    case VK_PRIOR: case VK_NEXT: case VK_END: case VK_HOME: case VK_LEFT: case VK_UP: case VK_RIGHT: case VK_DOWN:
    case VK_INSERT: case VK_DELETE: case VK_DIVIDE: case VK_NUMLOCK: case VK_RCONTROL: case VK_RMENU:
        scan |= 1 << 24;
        break;
    default:
        break;
    }
    char name[64]{};
    return "Ctrl+" + (GetKeyNameTextA(scan, name, sizeof(name)) > 0 ? std::string(name) : "Key " + std::to_string(key));
}

const BYTE* CircuitCar(world::Point& position)
{
    __try {
        const auto* missions = *reinterpret_cast<const BYTE* const*>(image + 0xD919FC);
        if (!missions || *reinterpret_cast<const void* const*>(missions + 0xD8))
            return nullptr;
        const auto* manager = *reinterpret_cast<const BYTE* const*>(image + 0xD8FB24);
        const auto* player = manager ? *reinterpret_cast<const BYTE* const*>(manager + 0x3570) : nullptr;
        const auto* actor = player ? *reinterpret_cast<const BYTE* const*>(player + 0x48) : nullptr;
        if (!actor || *reinterpret_cast<const BYTE* const*>(actor) != image + 0xAB881C ||
            !actor[0x728] || !(*reinterpret_cast<const float*>(actor + 0xE8) > 0))
            return nullptr;
        using Vehicle = const BYTE*(__thiscall*)(const BYTE*);
        const auto* car = reinterpret_cast<Vehicle>(image + 0x2962E0)(actor);
        if (!car)
            return nullptr;
        const auto* type = *reinterpret_cast<const BYTE* const*>(car);
        if (type != image + 0xABFF64 && type != image + 0xABFB04)
            return nullptr;
        const auto* seat = *reinterpret_cast<const BYTE* const*>(car + 0x180);
        if (!seat || *reinterpret_cast<const BYTE* const*>(seat + 0xC0) != actor + 0xF0)
            return nullptr;
        position = *reinterpret_cast<const world::Point*>(car + 0x318);
        return car;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

unsigned LapKey(unsigned key)
{
    return key > 0 && key < 0xFF && key != VK_CONTROL && key != VK_LCONTROL && key != VK_RCONTROL ? key : VK_F8;
}

// Applies the requested mode and key between laps.
void Configure()
{
    if (raceCar || (mode == wantedMode && hotkey == wantedKey))
        return;
    mode = wantedMode;
    trial = mode == 2;
    if (hotkey != wantedKey) {
        hotkey = wantedKey;
        hotkeyLabel = KeyLabel(hotkey);
    }
    atCircuit = false;
    pending = 0;
    world::runtimeLog.Write(("Motor Club mode " + std::to_string(mode) + " with key " + hotkeyLabel + ".").c_str());
}

unsigned Limit()
{
    return 180000 - std::min(wins, 4u) * 15000;
}

void TrialTick(bool pressed)
{
    const auto now = GetTickCount64();
    world::Point position{};
    const auto* car = CircuitCar(position);
    const int gate = car ? world::NearestGate(course, position) : -1;
    if (pending && (now > pendingUntil || !car || Play(pending) != Result::Busy))
        pending = 0;
    if (!raceCar) {
        if (gate >= 0 && !atCircuit)
            jc2::ShowToast(("Time Trial  " + hotkeyLabel).c_str());
        atCircuit = gate >= 0;
        if (!pressed || gate < 0)
            return;
        raceCar = car;
        lap = {gate};
        lastTick = now;
        pending = 1404 + std::min(wins, 4u);
        pendingUntil = now + 5000;
        jc2::ShowToast(("Beat " + std::to_string(Limit() / 1000) + " s").c_str());
        world::runtimeLog.Write("Motor Club time trial started.");
        return;
    }
    if (pressed || car != raceCar) {
        raceCar = nullptr;
        pending = 0;
        jc2::ShowToast("Trial Cancelled");
        return;
    }
    const auto before = std::abs(lap.progress);
    const auto result = lap.Update(gate, static_cast<unsigned>(now - lastTick), Limit());
    lastTick = now;
    if (result == world::Lap::Running) {
        const auto progress = std::abs(lap.progress);
        if (progress / 10 > before / 10)
            jc2::ShowToast((std::to_string(progress * 2) + "%   " +
                std::to_string((Limit() - lap.elapsed) / 1000) + " s left").c_str());
        return;
    }
    raceCar = nullptr;
    if (result == world::Lap::Finished) {
        char text[64];
        std::snprintf(text, sizeof(text), "Lap Complete  %.2f s", lap.elapsed / 1000.0);
        jc2::ShowToast(text);
        world::runtimeLog.Write(text);
        pending = wins < 5 ? 5178 + wins : 1412;
        ++wins;
    } else {
        jc2::ShowToast(result == world::Lap::Expired ? "Time Up" : "Off Course", false);
        pending = 5183 + attempts++ % 3;
    }
    pendingUntil = now + 6000;
}

bool __cdecl Watch(const MSG* message)
{
    static bool introduced{};
    static ULONGLONG retryAt{};
    if (!message)
        Configure();
    if (message && (!trial || message->message != WM_KEYDOWN || message->wParam != hotkey ||
        (message->lParam & (1L << 30)) || !(GetKeyState(VK_CONTROL) & 0x8000)))
        return true;
    if (!jc2::ReadGameplayState(image).Active()) {
        lastTick = GetTickCount64();
        return true;
    }
    if (trial)
        TrialTick(message != nullptr);
    if (!message && mode && !introduced && !raceCar && GetTickCount64() >= retryAt && OnFootAtCircuit()) {
        const auto result = Play();
        introduced = result == Result::Played;
        retryAt = GetTickCount64() + (result == Result::Failed ? 10000 : 500);
    }
    return true;
}

}

void world::ScheduleDemonicaIntro(const std::filesystem::path& game, const std::filesystem::path& ini, std::ostream& log)
{
    SetDemonicaIntro(GetPrivateProfileIntW(L"World", L"DemonicaIntro", 2, ini.c_str()),
        GetPrivateProfileIntW(L"World", L"MotorClubKey", VK_F8, ini.c_str()));
    mode = wantedMode;
    trial = mode == 2;
    hotkey = wantedKey;
    hotkeyLabel = KeyLabel(hotkey);
    image = SteamImage();
    if (!image) {
        log << "Demonica Intro skipped. The executable version is unrecognized.\n";
        return;
    }
    try {
        course = ReadCircuit(game / L"archives_win32");
    } catch (const std::exception& error) {
        log << "Motor Club skipped. " << error.what() << '\n';
        return;
    }
    banks = game / L"sound" / L"fmod";
    log << "Motor Club mode is " << mode << ". Motor Club key is " << hotkeyLabel << ".\n";
    if (!jc2::ScheduleStartup(introLabel, [] { return jc2::WatchWindow(introLabel, Watch, 250); }))
        log << "Demonica Intro skipped. Asset Composition is unavailable.\n";
}

void world::SetDemonicaIntro(unsigned value, unsigned key)
{
    wantedMode = value;
    wantedKey = LapKey(key);
}
