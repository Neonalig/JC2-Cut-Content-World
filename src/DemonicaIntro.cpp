#include "DemonicaIntro.h"
#include "JC2Audio.h"
#include "JC2Gameplay.h"
#include "JC2Logging.h"
#include "JC2Window.h"
#include "VoiceBank.h"

#include <fstream>
#include <string>

namespace {

constexpr char introLabel[] = "CutContentWorld::DemonicaIntro";
const BYTE* image;
std::filesystem::path banks, logPath;
unsigned hotkey;
bool atCircuit;
void* bankMixer;
void* introBank;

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

bool AtCircuit(float radius)
{
    __try {
        const auto* manager = *reinterpret_cast<const BYTE* const*>(image + 0xD8FB24);
        const auto* player = manager ? *reinterpret_cast<const BYTE* const*>(manager + 0x3570) : nullptr;
        const auto* actor = player ? *reinterpret_cast<const BYTE* const*>(player + 0x48) : nullptr;
        const auto* world = *reinterpret_cast<const BYTE* const*>(image + 0xD919F4);
        const auto* camera = world ? *reinterpret_cast<const BYTE* const*>(world + 0x10) : nullptr;
        if (!actor || *reinterpret_cast<const BYTE* const*>(actor) != image + 0xAB881C ||
            !actor[0x728] || !(*reinterpret_cast<const float*>(actor + 0xE8) > 0.0f) || !camera)
            return false;

        // The extraction camera uses world coordinates. The PDA adds 16384 on X and Z.
        const auto* position = reinterpret_cast<const float*>(camera + 0x54);
        const auto x = position[0] - (9170.0f - 16384.0f);
        const auto z = position[2] - (11410.0f - 16384.0f);
        return position[1] > 175.0f && position[1] < 275.0f && x * x + z * z <= radius * radius;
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
    jc2::logging::Write(logPath.c_str(), detail);
    return Result::Failed;
}

Result Play()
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
        const auto* language = Language(fmod, events);
        if (!language)
            return Failed("Demonica's intro could not play. No supported dialogue language is active.");
        const auto name = std::string("Dialog_Mission Specific_") + language + ".fsb";
        std::ifstream file(banks / name, std::ios::binary);
        const auto bytes = world::ReadDemonicaIntro(file);
        if (bytes.empty())
            return Failed("Demonica's intro could not play. The installed dialogue bank is missing or unrecognized.");
        void* bank{};
        if (audio->openMemory(mixer, bytes.data(), static_cast<unsigned>(bytes.size()), false, &bank) || !bank)
            return Failed("Demonica's intro could not play. FMOD rejected the stock sample.");
        bankMixer = mixer;
        introBank = bank;
        jc2::logging::Write(logPath.c_str(), ("Opened Demonica's intro from " + name + ".").c_str());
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
    jc2::logging::Write(logPath.c_str(), "Played race_demonica_f_01 at Bandar Selekeh.");
    return Result::Played;
}

bool __cdecl Watch(const MSG* message)
{
    if (!message) {
        if (jc2::ReadGameplayState(image).Active()) {
            const bool inside = AtCircuit(atCircuit ? 500.0f : 400.0f);
            if (inside && !atCircuit)
                jc2::ShowToast(("Race Intro  Ctrl+F" + std::to_string(hotkey - VK_F1 + 1)).c_str());
            atCircuit = inside;
        }
        return true;
    }
    constexpr LPARAM previousKeyState = 1L << 30;
    if (message->message == WM_KEYDOWN && message->wParam == hotkey && !(message->lParam & previousKeyState) &&
        (GetKeyState(VK_CONTROL) & 0x8000) && jc2::ReadGameplayState(image).Active() && AtCircuit(500.0f)) {
        switch (Play()) {
        case Result::Played:
            break;
        case Result::Busy:
            jc2::ShowToast("Dialogue Playing");
            break;
        case Result::Failed:
            jc2::ShowToast("Race Intro Unavailable", false);
            break;
        }
    }
    return true;
}

}

void world::ScheduleDemonicaIntro(const std::filesystem::path& game, const std::filesystem::path& ini, std::ostream& log)
{
    if (!GetPrivateProfileIntW(L"World", L"DemonicaIntro", 1, ini.c_str()))
        return;

    image = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < static_cast<LONG>(sizeof(*dos)) ||
        dos->e_lfanew > 0x1000 - static_cast<LONG>(sizeof(IMAGE_NT_HEADERS32))) {
        log << "Demonica Intro skipped. The executable header is unrecognized.\n";
        return;
    }
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(image + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
        nt->FileHeader.TimeDateStamp != 0x4C1B5791 || nt->OptionalHeader.SizeOfImage != 0x10D2000) {
        log << "Demonica Intro skipped. The executable version is unrecognized.\n";
        return;
    }
    if (log)
        logPath = game / L"JC2CutContentWorld.log";
    banks = game / L"sound" / L"fmod";
    const auto number = GetPrivateProfileIntW(L"World", L"IntroKey", 8, ini.c_str());
    hotkey = VK_F1 + (number >= 1 && number <= 12 ? number : 8) - 1;
    if (!jc2::ScheduleStartup(introLabel, [] { return jc2::WatchWindow(introLabel, Watch, 250); }))
        log << "Demonica Intro skipped. Asset Composition is unavailable.\n";
}
