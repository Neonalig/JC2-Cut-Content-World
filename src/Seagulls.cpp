#include "Seagulls.h"
#include "RuntimeLog.h"
#include "SteamBuild.h"

#include "JC2GameplayCall.h"
#include "JC2Handlers.h"
#include "JC2Logging.h"
#include "JC2Window.h"

#include <algorithm>
#include <atomic>
#include <ostream>

namespace {

constexpr DWORD base = 0x400000, birdSubmit = 0x6D0BA0;
constexpr DWORD sites[]{0x600EB7 - base};
constexpr unsigned birdStride = 0x6C, maxBirds = 128;
constexpr const char* meshes[]{
    "Models\\Animals\\critter_birds\\Seagull_LOD1-Body.rbm",
    "Models\\Animals\\critter_birds\\Seagull_LOD1-Leftwing.rbm",
    "Models\\Animals\\critter_birds\\Seagull_LOD1-Rightwing.rbm",
};

using SubmitBird = void(__thiscall*)(const BYTE*, void*, void*, int*);
using Cull = bool(__thiscall*)(void*, const float*, const float*);
using LegacyString = void(__thiscall*)(void*, const char*);
using DestroyString = void(__thiscall*)(void*);
using CreateModel = BYTE*(__thiscall*)(BYTE*, const void*, int);
using ReleaseModel = void(__thiscall*)(BYTE*, BYTE*);
using ToMatrix = void(__thiscall*)(const BYTE*, world::BirdTransform*);
using PlaceModel = void(__thiscall*)(BYTE*, const world::BirdTransform*);
using SubmitModel = void(__thiscall*)(BYTE*, void*, void*, int, int, int, int);

BYTE* image;
std::atomic<bool> enabled;
jc2::GameplayCalls hook;
BYTE* modelManager;
bool modelFailure, reportedDraw;
std::array<std::array<BYTE*, std::size(meshes)>, maxBirds> birds{};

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

bool PrepareModels(std::array<BYTE*, std::size(meshes)>& models)
{
    const auto makeString = *At<const LegacyString*>(0xD93254);
    const auto freeString = *At<const DestroyString*>(0xD93244);
    const auto make = At<CreateModel>(0xA50A50);
    for (std::size_t index = 0; index < models.size(); ++index) {
        alignas(DWORD) BYTE path[0x1C]{};
        makeString(path, meshes[index]);
        models[index] = make(modelManager, path, 0);
        freeString(path);
        const auto* asset = models[index] ? Read<const BYTE*>(models[index], 0xC4) : nullptr;
        if (!asset || asset == Read<const BYTE*>(modelManager, 0x34)) {
            for (auto* model : models) {
                if (model)
                    At<ReleaseModel>(0xA4E010)(modelManager, model);
            }
            models = {};
            modelFailure = true;
            world::runtimeLog.Write("The stock 3D seagull model could not load. Kept native sprites.");
            return false;
        }
    }
    return true;
}

bool DrawGull(const BYTE* bird, void* view)
{
    const auto* type = Read<const BYTE*>(bird, 0x58);
    if (!type || Read<const BYTE*>(type, 0) != At<const BYTE*>(0xEBE870) || Read<unsigned>(type, 0x14) != 0)
        return false;

    const auto* flock = *At<const BYTE* const*>(0x11904F0);
    auto* manager = *At<BYTE* const*>(0x1190228);
    auto* render = *At<void* const*>(0x11FB020);
    auto* lighting = *At<void* const*>(0x11FB024);
    if (!flock || !manager || !render || !lighting || !view)
        return false;

    const auto pool = Read<std::uintptr_t>(flock, 0x4C);
    const auto count = Read<unsigned>(flock, 0x3C);
    const auto address = reinterpret_cast<std::uintptr_t>(bird);
    if (!pool || address < pool || count > maxBirds || address - pool >= count * birdStride ||
        (address - pool) % birdStride != 0)
        return false;

    const auto* camera = static_cast<const BYTE*>(view);
    std::array<float, 3> min, max;
    float distanceSquared = 0;
    for (unsigned axis = 0; axis < min.size(); ++axis) {
        const auto position = Read<float>(bird, 0x14 + axis * 4);
        const auto delta = position - Read<float>(camera, 0x54 + axis * 4);
        distanceSquared += delta * delta;
        min[axis] = position - 0.65f;
        max[axis] = position + 0.65f;
    }
    if (!(distanceSquared <= 90.0f * 90.0f) || !At<Cull>(0x9694E0)(view, min.data(), max.data()))
        return false;

    alignas(16) world::BirdTransform body{};
    At<ToMatrix>(0x4DB9D0)(bird + 4, &body);
    const auto phase = Read<float>(bird, 0x50);
    if (!std::isfinite(phase) || !std::ranges::all_of(body, [](float field) { return std::isfinite(field); }))
        return false;
    if (modelManager != manager) {
        birds = {};
        modelManager = manager;
        modelFailure = false;
    }
    auto& models = birds[(address - pool) / birdStride];
    if (!models.front() && (modelFailure || !PrepareModels(models)))
        return false;

    const auto flap = 0.85f * std::sin(phase);
    alignas(16) const std::array frames{body, world::SeagullWing(body, flap, 1.0f), world::SeagullWing(body, flap, -1.0f)};
    for (std::size_t part = 0; part < models.size(); ++part) {
        At<PlaceModel>(0xA42A60)(models[part], &frames[part]);
        *reinterpret_cast<DWORD*>(models[part] + 0xC) |= 1;
        At<SubmitModel>(0xA42740)(models[part], render, lighting, 1, 0, 1, 0);
    }
    if (!reportedDraw) {
        reportedDraw = true;
        world::runtimeLog.Write("Submitted the stock 3D seagull body and wings through the creature renderer.");
    }
    return true;
}

void __fastcall Submit(const BYTE* bird, void*, void* view, void* sprites, int* spriteCount)
{
    const jc2::HandlerScope handler("CutContentWorld::SubmitSeagull");
    if (!hook.Active() || !enabled.load(std::memory_order_relaxed) || !DrawGull(bird, view))
        At<SubmitBird>(birdSubmit)(bird, view, sprites, spriteCount);
}

bool __cdecl Install()
{
    const auto installed = hook.Resume(image, sites, birdSubmit - base, &Submit);
    world::runtimeLog.Write(installed ? "Installed the 3D seagull renderer." :
        "3D seagulls skipped. The native bird submit call has changed.");
    return installed;
}

}

void world::SetSeagulls(bool value)
{
    enabled = value;
}

void world::ScheduleSeagulls(const std::filesystem::path&, const std::filesystem::path& ini, std::ostream& log)
{
    enabled = GetPrivateProfileIntW(L"World", L"Seagulls3D", 1, ini.c_str()) != 0;
    image = SteamImage();
    if (!image) {
        log << "3D seagulls skipped. The executable version is unrecognized.\n";
        return;
    }
    if (!jc2::ScheduleStartup("CutContentWorld::InstallSeagulls", Install))
        log << "3D seagulls skipped. Asset Composition is unavailable.\n";
}
