#include "VoiceBank.h"

#include <Windows.h>

#include <filesystem>
#include <fstream>
#include <iostream>

namespace {

struct SoundInfo {
    unsigned size = sizeof(SoundInfo);
    unsigned length{};
    unsigned options[25]{};
};
static_assert(sizeof(SoundInfo) == 108);

template<class T>
T Get(HMODULE module, const char* name)
{
    return reinterpret_cast<T>(GetProcAddress(module, name));
}

bool Check(int result, const char* operation)
{
    if (result)
        std::cerr << operation << " returned FMOD error " << result << '\n';
    return result == 0;
}

}

int CheckSample(int argc, const wchar_t* const* argv, unsigned index)
{
    if (argc != 3) {
        std::cerr << "Use IntroProbe <fmodex.dll> <dialogue bank>.\n";
        return 2;
    }
    const std::filesystem::path path(argv[2]);
    std::ifstream file(path, std::ios::binary);
    auto bytes = world::ReadDemonicaIntro(file, index);
    if (bytes.empty()) {
        std::wcerr << L"Unrecognized sample in " << path.filename().c_str() << L".\n";
        return 1;
    }

    const auto module = LoadLibraryW(argv[1]);
    if (!module)
        return 1;
    using Object = int(WINAPI*)(void*);
    using Length = int(WINAPI*)(void*, unsigned*, unsigned);
    const auto create = Get<int(WINAPI*)(void**)>(module, "FMOD_System_Create");
    const auto output = Get<int(WINAPI*)(void*, int)>(module, "FMOD_System_SetOutput");
    const auto init = Get<int(WINAPI*)(void*, int, unsigned, void*)>(module, "FMOD_System_Init");
    const auto open = Get<int(WINAPI*)(void*, const char*, unsigned, SoundInfo*, void**)>(module, "FMOD_System_CreateSound");
    const auto sub = Get<int(WINAPI*)(void*, int, void**)>(module, "FMOD_Sound_GetSubSound");
    const auto play = Get<int(WINAPI*)(void*, int, void*, int, void**)>(module, "FMOD_System_PlaySound");
    const auto length = Get<Length>(module, "FMOD_Sound_GetLength");
    const auto position = Get<Length>(module, "FMOD_Channel_GetPosition");
    const auto update = Get<Object>(module, "FMOD_System_Update");
    const auto release = Get<Object>(module, "FMOD_System_Release");
    if (!create || !output || !init || !open || !sub || !play || !length || !position || !update || !release)
        return 1;

    SoundInfo info;
    info.length = static_cast<unsigned>(bytes.size());
    void* system{};
    void* bank{};
    void* sample{};
    void* channel{};
    unsigned duration{}, played{};
    constexpr int noSound = 2;
    constexpr unsigned memorySoftware2D = 0x849, milliseconds = 1;
    if (!Check(create(&system), "Create system"))
        return 1;
    bool ready = Check(output(system, noSound), "Select silent output") &&
        Check(init(system, 8, 0, nullptr), "Initialize system") &&
        Check(open(system, bytes.data(), memorySoftware2D, &info, &bank), "Open bank") &&
        Check(sub(bank, 0, &sample), "Get sample") &&
        Check(length(sample, &duration, milliseconds), "Read duration") &&
        Check(play(system, -1, sample, 0, &channel), "Play sample");
    for (int attempt = 0; ready && !played && attempt < 30; ++attempt) {
        Sleep(20);
        ready = Check(update(system), "Update system") &&
            Check(position(channel, &played, milliseconds), "Read playback position");
    }
    release(system);
    if (!ready || !played || duration < (index == 1403 ? 10000u : 300u) || duration > 60000) {
        std::wcerr << L"Could not verify the introduction in " << path.filename().c_str() << L".\n";
        return 1;
    }
    std::wcout << path.filename().c_str() << L" played sample " << index <<
        L" (" << duration << L" ms).\n";
    return 0;
}

int wmain(int argc, const wchar_t* const* argv)
{
    for (unsigned id : {1403u, 1404u, 1405u, 1406u, 1407u, 1408u, 1412u,
                        5178u, 5179u, 5180u, 5181u, 5182u, 5183u, 5184u, 5185u})
        if (CheckSample(argc, argv, id))
            return 1;
    return 0;
}
