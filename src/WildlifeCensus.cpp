#include "WildlifeCensus.h"
#include "PlayerPosition.h"
#include "RuntimeLog.h"

#include <cstdio>
#include <cstring>

namespace {

constexpr DWORD base = 0x400000, creatureManager = 0x11904F0;
constexpr ULONGLONG interval = 60000;
constexpr float nearBird = 100, nearInsect = 30;

/// One creature pool of CCreatureManager: slot count, free count, slot array, stride and free state.
struct Pool {
    const char* name;
    DWORD count, free, slots, stride, state;
    int freeState;
    bool byteState;
};

// The update loop tests the fish active byte; the other kinds hold a free state value.
constexpr Pool birds{"birds", 0x3C, 0x1C, 0x4C, 0x6C, 0x60, 6, false};
constexpr Pool insects{"insects", 0x40, 0x20, 0x50, 0x64, 0x58, 2, false};
constexpr Pool fish{"fish", 0x38, 0x18, 0x48, 0x5C, 0x20, 0, true};
constexpr Pool scorpions{"scorpions", 0x34, 0x14, 0x44, 0x3AC, 0x60, 3, false};
constexpr DWORD positionOffset = 0x14, birdType = 0x58, typeSprite = 0x14;
constexpr int gullSprite = 0;

ULONGLONG next;

template<class T>
T Read(const BYTE* address, DWORD offset)
{
    T value;
    std::memcpy(&value, address + offset, sizeof(value));
    return value;
}

struct Tally {
    int live{}, slots{}, nearby{}, gulls{};
};

bool Live(const BYTE* slot, const Pool& pool)
{
    return pool.byteState ? Read<BYTE>(slot, pool.state) != 0 : Read<int>(slot, pool.state) != pool.freeState;
}

Tally Count(const BYTE* manager, const Pool& pool, const float (&player)[3], float radius)
{
    Tally tally;
    tally.slots = Read<int>(manager, pool.count);
    tally.live = tally.slots - Read<int>(manager, pool.free);
    if (radius <= 0)
        return tally;
    const auto* slots = Read<const BYTE*>(manager, pool.slots);
    for (int index = 0; slots && index < tally.slots; ++index) {
        const auto* slot = slots + index * pool.stride;
        if (!Live(slot, pool))
            continue;
        float distance = 0;
        for (int axis = 0; axis < 3; ++axis) {
            const auto delta = Read<float>(slot, positionOffset + axis * 4) - player[axis];
            distance += delta * delta;
        }
        if (distance > radius * radius)
            continue;
        ++tally.nearby;
        if (&pool == &birds) {
            const auto* type = Read<const BYTE*>(slot, birdType);
            tally.gulls += type && Read<int>(type, typeSprite) == gullSprite;
        }
    }
    return tally;
}

bool Census(const BYTE* image, char (&line)[384])
{
    float player[3];
    if (!world::PlayerPosition(image, player))
        return false;
    __try {
        const auto* manager = *reinterpret_cast<const BYTE* const*>(image + (creatureManager - base));
        if (!manager)
            return false;
        const auto bird = Count(manager, birds, player, nearBird);
        const auto insect = Count(manager, insects, player, nearInsect);
        const auto school = Count(manager, fish, player, 0);
        const auto nest = Count(manager, scorpions, player, 0);
        std::snprintf(line, sizeof(line),
            "Wildlife census at %.0f, %.0f, altitude %.0f m (sea at 200), climate zone %d: birds %d of %d live, %d within %.0f m "
            "(%d gulls); insects %d of %d live, %d within %.0f m; fish %d of %d; scorpions %d of %d.",
            player[0], player[2], player[1], world::ClimateZone(image, player), bird.live, bird.slots, bird.nearby,
            nearBird, bird.gulls, insect.live, insect.slots, insect.nearby, nearInsect, school.live, school.slots,
            nest.live, nest.slots);
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
    return true;
}

}

void world::TickWildlifeCensus()
{
    const auto now = GetTickCount64();
    if (!runtimeLog.Enabled() || now < next)
        return;
    char line[384];
    if (Census(reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr)), line)) {
        runtimeLog.Write(line);
        next = now + interval;
    }
}
