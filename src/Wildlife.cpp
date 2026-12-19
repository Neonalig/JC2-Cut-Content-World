#include "Wildlife.h"
#include "Formats.h"
#include "PropertyTree.h"

namespace world {
namespace {

using jc2::Require;

constexpr std::uint32_t birds = 0xF7E18108, insects = 0xCFEF8DE2, scorpions = 0xDBEFFE2C, limitKey = 0xD7F292C6,
    flockKey = 0xCD975C56, heightKey = 0xE8EBF51B, weightKey = 0x47CC234B, speedKey = 0x4399375B,
    turnKey = 0x6376A4F5, wanderKey = 0x8E087C3B;

// Field names are recovered from behaviour, not symbols: flock size, cruise height above ground, spawn
// weight, top speed, turn rate and wander rate.
struct BirdTune {
    std::uint32_t type;
    float flock, height, weight, speed, turn, wander;
};

constexpr BirdTune birdTunes[]{
    {0x3C8ACCA2, 4, 60, 4, 5, 0.6f, 0.45f},
    {0x2C3F59F5, 5, 45, 6, 6, 0.5f, 0.4f},
    {0x597718D8, 4, 15, 6, 5, 0.6f, 0.6f},
    {0xFEDD395E, 5, 30, 6, 6, 0.5f, 0.45f},
    {0xCF7C1F4F, 2, 120, 20, 10, 0.8f, 0.8f},
};

tree::Node& Group(tree::Node& root, std::uint32_t key)
{
    auto* entry = root.Find(key);
    Require(entry && entry->child.size() == 1, "Unexpected creatures.bin group");
    return entry->child[0];
}

void SetLimit(tree::Node& group, int stock, int value)
{
    Require(group.Integer(limitKey) == stock, "creatures.bin differs from Steam 1.0.0.2");
    group.SetInteger(limitKey, value);
}

}

Bytes TuneWildlife(ByteView creatures)
{
    auto nodes = tree::Parse(creatures);
    Require(nodes.size() == 1 && tree::Serialize(nodes) == Bytes(creatures.begin(), creatures.end()),
        "Unrecognized creatures.bin");
    auto& root = nodes[0];
    auto& flock = Group(root, birds);
    SetLimit(flock, 64, wildlifeBirds);
    for (const auto& tune : birdTunes) {
        auto& bird = Group(flock, tune.type);
        bird.SetFloats(flockKey, {tune.flock});
        bird.SetFloats(heightKey, {tune.height});
        bird.SetFloats(weightKey, {tune.weight});
        bird.SetFloats(speedKey, {tune.speed});
        bird.SetFloats(turnKey, {tune.turn});
        bird.SetFloats(wanderKey, {tune.wander});
    }
    auto& swarm = Group(root, insects);
    SetLimit(swarm, 32, wildlifeInsects);
    for (auto& entry : *swarm.Children())
        entry.child.at(0).SetFloats(weightKey, {4});
    SetLimit(Group(root, scorpions), 2, wildlifeScorpions);
    return tree::Serialize(nodes);
}

Bytes ComposeWildlife(const std::filesystem::path& archives)
{
    return TuneWildlife(StockAsset(archives, L"pc0.tab", 0x0E4FFCD3));
}

}
