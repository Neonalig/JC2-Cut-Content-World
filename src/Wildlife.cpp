#include "Wildlife.h"
#include "Formats.h"
#include "PropertyTree.h"

#include <algorithm>
#include <cstdio>

namespace world {
namespace {

using jc2::Require;

constexpr std::uint32_t birds = 0xF7E18108, insects = 0xCFEF8DE2, fish = 0x61D635B2, scorpions = 0xDBEFFE2C,
    limitKey = 0xD7F292C6;

// Bird and insect type fields, as read by CCreatureTypeBird and CCreatureTypeInsect. Spawn rate is
// absent from the retail file and defaults to 1. Once the camera moves over 0.1 m a frame a spawn roll passes
// with chance 1 - speed / rate, speed in m/s, so stock birds and insects stop appearing above about 22 km/h at 60 fps.
constexpr std::uint32_t rangeKey = 0x6376A4F5, rateKey = 0x865A6AB7, spriteKey = 0x207377C3,
    minAltitudeKey = 0xB2613603, maxAltitudeKey = 0x7F1B27FC, minHeightKey = 0x1480580D, maxHeightKey = 0xE8EBF51B;
// Fish spawn distance in metres. Scorpion spawn interval in milliseconds.
constexpr std::uint32_t fishRangeKey = 0x9607BB41, scorpionIntervalKey = 0x0ECAF1F1;
constexpr int scorpionInterval = 20000;

/// Height band of a bird type. Range is a fraction of 300 m: birds spawn at 90% of it and despawn beyond it.
struct BirdBand {
    std::uint32_t type;
    float range, minHeight, maxHeight, maxAltitude;
};

// Heights above ground in metres. Altitude is absolute: the sea sits at 200 m, so gulls stay below 250 m
// above the sea, along coasts, rivers and lowland.
constexpr BirdBand birdBands[]{
    {0x3C8ACCA2, 0.4f, 3, 80, 450},
    {0x2C3F59F5, 0.4f, 4, 60, 5000},
    {0x597718D8, 0.4f, 2, 25, 5000},
    {0xFEDD395E, 0.4f, 4, 45, 5000},
    {0xCF7C1F4F, 0.8f, 20, 180, 5000},
};

struct InsectType {
    std::uint32_t type;
    float range;
};

constexpr InsectType insectTypes[]{{0x38C0157E, 0.06f}, {0x8EDD7471, 0.04f}, {0xDF85D907, 0.04f}};
// Retail insects stop at 500 m altitude, 300 m above the sea, which leaves the jungle hills empty.
constexpr float insectMinHeight = 0.5f, insectMaxHeight = 12, insectMaxAltitude = 1200;

/// An atlas sprite no retail insect type uses, added as a copy of a similar insect.
struct AddedInsect {
    const char* name;
    std::uint32_t source;
    int sprite;
};

constexpr AddedInsect addedInsects[]{{"CraneFly", 0xDF85D907, 3}, {"Brimstone", 0x8EDD7471, 4}};

// Climate map zones: 1 is arctic, 2 desert and 3 jungle. Retail insects use 2, 3, 6 and 7.
constexpr int insectZones[]{2, 3, 4, 5, 6, 7};

tree::Node& Group(tree::Node& root, std::uint32_t key)
{
    auto* entry = root.Find(key);
    Require(entry && !entry->child.empty(), "Missing a creatures.bin group");
    return entry->child.front();
}

float Scaled(float value, int percent)
{
    return value * static_cast<float>(percent) / 100;
}

/// Raises a group's creature limit to at least limit, keeping a higher limit from the base file.
void Raise(tree::Node& group, int limit)
{
    group.SetInteger(limitKey, std::max(group.Integer(limitKey), limit));
}

/// Raises a type's range to at least range, keeping a longer range from the base file.
void Widen(tree::Node& type, std::uint32_t key, float range)
{
    type.SetFloats(key, {std::max(type.Floats(key).at(0), range)});
}

void SetZones(tree::Node& insect)
{
    for (std::size_t slot = 0; slot < std::size(insectZones); ++slot)
        insect.PutInteger(tree::Hash("GameZone_" + std::to_string(slot)), insectZones[slot]);
}

}

int WildlifeTuning::Scorpions() const
{
    return std::max(4, insects / 16);
}

int WildlifeTuning::Fish() const
{
    return std::clamp(birds, 128, 256);
}

WildlifeTuning PresetTuning(WildlifePreset preset)
{
    switch (preset) {
    case WildlifePreset::Quiet: return {96, 48, 140, 100};
    case WildlifePreset::Busy: return {256, 160, 720, 160};
    case WildlifePreset::Stock: return {64, 32, 0, 100};
    default: return {160, 96, 360, 130};
    }
}

const char* PresetName(WildlifePreset preset)
{
    constexpr const char* names[]{"Stock", "Quiet", "Lived In", "Busy", "Custom"};
    return names[static_cast<int>(preset)];
}

Bytes TuneWildlife(ByteView creatures, const WildlifeTuning& tuning)
{
    auto nodes = tree::Parse(creatures);
    auto& root = nodes.at(0);
    const auto rate = static_cast<float>(tuning.spawnSpeed) / 3.6f;

    auto& flock = Group(root, birds);
    Raise(flock, tuning.birds);
    for (const auto& band : birdBands) {
        auto& bird = Group(flock, band.type);
        Widen(bird, rangeKey, Scaled(band.range, tuning.range));
        bird.SetFloats(minHeightKey, {band.minHeight});
        bird.SetFloats(maxHeightKey, {band.maxHeight});
        bird.SetFloats(minAltitudeKey, {0});
        bird.SetFloats(maxAltitudeKey, {band.maxAltitude});
        if (rate > 0)
            bird.PutFloat(rateKey, rate);
    }

    auto& swarm = Group(root, insects);
    Raise(swarm, tuning.insects);
    for (const auto& added : addedInsects) {
        if (swarm.Find(tree::Hash(added.name)))
            continue;
        auto copy = Group(swarm, added.source);
        copy.SetInteger(spriteKey, added.sprite);
        swarm.AddChild(tree::Hash(added.name), std::move(copy));
    }
    for (auto& entry : *swarm.Children()) {
        auto& insect = entry.child.front();
        const auto source = std::ranges::find(addedInsects, entry.key,
            [](const AddedInsect& added) { return tree::Hash(added.name); });
        const auto type = source == std::end(addedInsects) ? entry.key : source->source;
        const auto stock = std::ranges::find(insectTypes, type, &InsectType::type);
        Require(stock != std::end(insectTypes), "Unrecognized creatures.bin insect type");
        Widen(insect, rangeKey, Scaled(stock->range, tuning.range));
        insect.SetFloats(minHeightKey, {insectMinHeight});
        insect.SetFloats(maxHeightKey, {insectMaxHeight});
        insect.SetFloats(maxAltitudeKey, {insectMaxAltitude});
        SetZones(insect);
        if (rate > 0)
            insect.PutFloat(rateKey, rate);
    }

    auto& school = Group(root, fish);
    Raise(school, tuning.Fish());
    for (auto& entry : *school.Children()) {
        auto& type = entry.child.front();
        type.SetFloats(fishRangeKey, {Scaled(type.Floats(fishRangeKey).at(0), tuning.range)});
    }

    auto& nest = Group(root, scorpions);
    Raise(nest, tuning.Scorpions());
    for (auto& entry : *nest.Children())
        entry.child.front().SetInteger(scorpionIntervalKey, scorpionInterval);
    return tree::Serialize(nodes);
}

std::string DescribeLimits(ByteView creatures)
{
    auto nodes = tree::Parse(creatures);
    auto& root = nodes.at(0);
    char line[160];
    std::snprintf(line, sizeof(line), "%d birds, %d insects, %d fish, %d scorpions",
        Group(root, birds).Integer(limitKey), Group(root, insects).Integer(limitKey), Group(root, fish).Integer(limitKey),
        Group(root, scorpions).Integer(limitKey));
    return line;
}

Bytes ComposeWildlife(const std::filesystem::path& archives, const WildlifeTuning& tuning)
{
    return TuneWildlife(StockAsset(archives, L"pc0.tab", 0x0E4FFCD3), tuning);
}

std::string DescribeWildlife(WildlifePreset preset, const WildlifeTuning& tuning)
{
    char line[640];
    if (preset == WildlifePreset::Stock) {
        std::snprintf(line, sizeof(line), "Wildlife preset Stock keeps the retail creatures.bin.");
        return line;
    }
    const auto metres = [&](float fraction) { return static_cast<int>(Scaled(fraction * 300, tuning.range)); };
    char speed[64] = "about 22 km/h at 60 fps";
    if (tuning.spawnSpeed > 0)
        std::snprintf(speed, sizeof(speed), "%d km/h", tuning.spawnSpeed);
    std::snprintf(line, sizeof(line),
        "Wildlife preset %s: %d birds, %d insects, %d fish, %d scorpions. New birds and insects appear up to "
        "%s. Despawn ranges: birds %d m, soaring birds %d m, insects %d-%d m. Floors: bird height bands "
        "widened, insects in every climate but arctic and up to 1000 m above the sea, crane flies and brimstone butterflies added, a scorpion "
        "every %d s.",
        PresetName(preset), tuning.birds, tuning.insects, tuning.Fish(), tuning.Scorpions(), speed,
        metres(0.4f), metres(0.8f), metres(0.04f), metres(0.06f), scorpionInterval / 1000);
    return line;
}

}
