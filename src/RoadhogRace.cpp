#include "RoadhogRace.h"
#include "Formats.h"
#include "PropertyTree.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>

namespace world {
namespace {

using jc2::Require;
using tree::Node;

constexpr std::string_view templateId = "cch48", raceId = "cch76";
constexpr std::string_view employerGuids[][2]{
    {"719DF6C5-5DA1-499B-BFE0-7D31D79A5597", "D3A1C76E-2F4B-4A87-9E1C-5B07A2F4C176"},
    {"576499E7-EEC0-40CF-B2D3-9D96C58DAE43", "8E54B0D2-61C9-4F3A-A7D5-0C3E9B76D276"},
};
constexpr unsigned startGate = 2;
constexpr float carSetback = 45.0f, flagOffset = 8.0f;
constexpr Point templateFlag{7863.1318359375f, 209.5102081298828f, -12574.548828125f};
constexpr Point templateCar{7850.4208984375f, 208.45945739746094f, -12590.091796875f};
constexpr std::uint32_t ringKey = 0x8702C6A2, ringSecondsKey = 0x8EF1C5E3, startSecondsKey = 0x420FF89E,
    ringCountKey = 0x1063FF74, startEventKey = 0x342BEE23, completeEventKey = 0xE5627030,
    failEventKey = 0xA1759A2E, cueKey = 0xA6A74F5E, cueTriggerKey = 0xBD8853CA, cueDoneKey = 0xE472E3C3,
    regionNameKey = 0x6F57DC91, regionMinKey = 0x7DF7F859, regionMaxKey = 0x2B5EF194,
    iconListKey = 0xABF381BA, iconNameKey = 0x0A1B210D, iconPositionKey = 0x01DFC541;

ByteView Chars(std::string_view text)
{
    return {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()};
}

Node* Object(Node& top)
{
    auto* children = top.Children();
    return children && children->size() == 1 && children->front().child.size() == 1 ? &children->front().child[0] : nullptr;
}

bool Is(const Node& node, std::string_view type)
{
    const auto* entry = node.Find(tree::classKey);
    return entry && entry->type == 3 && std::ranges::equal(entry->value, Chars(type));
}

void Replace(std::string& text, std::string_view from, std::string_view to, unsigned& count)
{
    for (auto at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) {
        text.replace(at, from.size(), to);
        ++count;
    }
}

std::string Guid(std::string_view seed)
{
    const auto a = tree::Hash(std::string(seed) + ":a"), b = tree::Hash(std::string(seed) + ":b"),
        c = tree::Hash(std::string(seed) + ":c"), d = tree::Hash(std::string(seed) + ":d");
    char text[40];
    std::snprintf(text, sizeof(text), "%08X-%04X-%04X-%04X-%04X%08X", a, b >> 16, b & 0xFFFF, c >> 16, c & 0xFFFF, d);
    return text;
}

// Gives every object scope a new value so the copied race and flag never share scopes with the template.
void RemapScopes(Node& node)
{
    for (auto& section : node.sections) {
        for (auto& entry : section.entries) {
            for (auto& child : entry.child)
                RemapScopes(child);
            if (entry.child.empty() && entry.key == tree::scopeKey && entry.type == 1 && jc2::U32(entry.value, 0)) {
                const auto seed = std::string(raceId) + " scope " + std::to_string(jc2::U32(entry.value, 0));
                jc2::Set32(entry.value, 0, tree::Hash(seed) | 1);
            }
        }
    }
}

std::optional<std::string> CheckpointGuid(Node& object)
{
    std::optional<std::string> found;
    tree::EachText(object, [&](std::string& text) {
        constexpr std::string_view marker = "cchchklandnormal({";
        const auto at = text.find(marker);
        if (at != std::string::npos && !found)
            found = text.substr(at + marker.size(), 36);
    });
    return found;
}

std::vector<float> Rotation(float x, float z)
{
    return {-z, 0, x, 0, 1, 0, -x, 0, -z};
}

void Rotate(std::vector<float>& transform, float cosine, float sine)
{
    for (std::size_t row = 0; row < 3; ++row) {
        const auto x = transform[row * 3], z = transform[row * 3 + 2];
        transform[row * 3] = x * cosine - z * sine;
        transform[row * 3 + 2] = x * sine + z * cosine;
    }
}

Point Along(const Circuit& circuit, unsigned gate, float back)
{
    for (unsigned step = 0; step < circuit.size(); ++step) {
        const auto& from = circuit[(gate + circuit.size() - step) % circuit.size()];
        const auto& to = circuit[(gate + circuit.size() - step - 1) % circuit.size()];
        const float length = std::hypot(to.x - from.x, to.z - from.z);
        if (back <= length) {
            const float t = back / length;
            return {from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t, from.z + (to.z - from.z) * t};
        }
        back -= length;
    }
    throw std::runtime_error("The circuit is shorter than the start grid");
}

struct RaceTemplate {
    Point ring{};
    Point car{};
    float headingX{}, headingZ{};
};

Bytes BuildRace(ByteView bundle, ByteView story, const RoadhogLayout& layout, RaceTemplate& start)
{
    const auto source = jc2::BundleMember(bundle, std::string(templateId) + ".bl.bl");
    auto nodes = tree::Parse(source);
    Require(tree::Serialize(nodes) == Bytes(source.begin(), source.end()), "The Challenge 48 race did not round-trip");

    std::map<std::string, Point> markers;
    std::map<std::string, unsigned> numbers;
    Node* challenge{};
    Node* spawn{};
    for (auto& top : nodes) {
        auto* object = Object(top);
        if (!object)
            continue;
        if (Is(*object, "CChallengeObject"))
            challenge = object;
        if (Is(*object, "CSpawnSet")) {
            Require(!spawn, "Challenge 48 has more than one vehicle spawn");
            spawn = object;
        }
        if (Is(*object, "CCheckpointMarker")) {
            const auto guid = CheckpointGuid(*object);
            const auto number = object->Integer(ringKey);
            const auto at = object->Floats(tree::transformKey);
            Require(guid && number >= 1 && number <= static_cast<int>(roadhogRings) && !markers.contains(*guid),
                "Unexpected Challenge 48 checkpoint marker");
            markers[*guid] = {at[9], at[10], at[11]};
            numbers[*guid] = static_cast<unsigned>(number - 1);
        }
    }
    Require(challenge && spawn && markers.size() == roadhogRings, "Challenge 48 differs from Steam 1.0.0.2");
    for (const auto& [guid, number] : numbers) {
        if (number == 0)
            start.ring = markers[guid];
    }
    const auto car = spawn->Floats(tree::transformKey);
    start.car = {car[9], car[10], car[11]};
    Require(std::abs(start.car.x - templateCar.x) < 0.01f && std::abs(start.car.y - templateCar.y) < 0.01f &&
        std::abs(start.car.z - templateCar.z) < 0.01f, "The Challenge 48 vehicle moved");
    start.headingX = -car[6];
    start.headingZ = -car[8];

    unsigned moved{};
    for (auto& top : nodes) {
        auto* object = Object(top);
        if (!object || !object->Find(tree::transformKey) || object == spawn)
            continue;
        auto at = object->Floats(tree::transformKey);
        Point from = start.ring, to = layout.rings[0];
        if (const auto guid = CheckpointGuid(*object)) {
            Require(markers.contains(*guid), "Unexpected Challenge 48 checkpoint object");
            from = markers[*guid];
            to = layout.rings[numbers[*guid]];
        } else {
            Require(std::abs(at[9] - from.x) < 0.01f && std::abs(at[11] - from.z) < 0.01f,
                "Unexpected Challenge 48 start object");
        }
        at[9] += to.x - from.x;
        at[10] += to.y - from.y;
        at[11] += to.z - from.z;
        object->SetFloats(tree::transformKey, at);
        ++moved;
    }
    Require(moved == roadhogRings * 5 + 4, "Unexpected Challenge 48 object count");
    auto parked = Rotation(layout.headingX, layout.headingZ);
    parked.insert(parked.end(), {layout.car.x, layout.car.y, layout.car.z});
    spawn->SetFloats(tree::transformKey, parked);

    Require(challenge->Integer(ringCountKey) == static_cast<int>(roadhogRings), "Unexpected Challenge 48 ring count");
    challenge->SetFloats(startSecondsKey, {roadhogStartSeconds});
    unsigned timed{};
    for (auto& slot : *challenge->Children()) {
        auto& ring = slot.child.at(0);
        const auto name = ring.Text(tree::nameKey);
        int number{};
        if (sscanf_s(name.c_str(), "Checkpoint%d", &number) == 1 && number >= 1 && number <= static_cast<int>(roadhogRings)) {
            ring.SetFloats(ringSecondsKey, {roadhogRingSeconds});
            ++timed;
        }
    }
    Require(timed == roadhogRings, "Unexpected Challenge 48 ring timers");

    unsigned renamed{};
    for (auto& node : nodes) {
        tree::EachText(node, [&](std::string& text) {
            Replace(text, templateId, raceId, renamed);
            for (const auto& [guid, number] : numbers)
                Replace(text, guid, Guid(std::string(raceId) + " ring " + std::to_string(number)), renamed);
        });
        RemapScopes(node);
    }
    Require(renamed > 2 * roadhogRings, "Challenge 48 names were not found");

    auto storyNodes = tree::Parse(jc2::BundleMember(story, "f1m03.bl.bl"));
    std::size_t line = storyNodes.size();
    for (std::size_t index = 0; index + 1 < storyNodes.size(); ++index) {
        auto* object = Object(storyNodes[index]);
        if (object && Is(*object, "CDialogue") && object->Text(tree::nameKey) == "f1m03_cut03_deporte_m_01")
            line = index;
    }
    Require(line < storyNodes.size() && !Object(storyNodes[line + 1]), "Missing the f1m03 dialogue template");
    const struct {
        const char* cue;
        std::uint32_t trigger;
    } lines[]{
        {"race_demonica_f_01", startEventKey},
        {"race_demonica_f_10", completeEventKey},
        {"race_demonica_f_xx_12", failEventKey},
    };
    const auto scope = challenge->Integer(tree::scopeKey);
    const auto events = [&] {
        std::map<std::uint32_t, std::string> names;
        for (const auto& entry : lines)
            names[entry.trigger] = challenge->Text(entry.trigger);
        return names;
    }();
    for (const auto& entry : lines) {
        auto speech = storyNodes[line];
        auto& object = *Object(speech);
        object.SetText(tree::nameKey, std::string("dia.") + entry.cue);
        object.SetText(cueKey, entry.cue);
        object.SetText(cueTriggerKey, events.at(entry.trigger));
        object.SetText(cueDoneKey, std::string("dia.") + entry.cue + ".done");
        object.SetInteger(tree::scopeKey, scope);
        auto at = object.Floats(tree::transformKey);
        at[9] = layout.rings[0].x;
        at[10] = layout.rings[0].y;
        at[11] = layout.rings[0].z;
        object.SetFloats(tree::transformKey, at);
        nodes.push_back(std::move(speech));
        nodes.push_back(storyNodes[line + 1]);
    }

    auto output = jc2::EditMembers(bundle, [&](std::string_view name, ByteView) {
        return name == std::string(templateId) + ".bl.bl" ? tree::Serialize(nodes) : Bytes{};
    });
    const std::string member = std::string(templateId) + ".bl.bl", memberName = std::string(raceId) + ".bl.bl";
    const auto found = std::ranges::search(output, Chars(member));
    Require(!found.empty(), "Missing the Challenge 48 race member");
    std::ranges::copy(Chars(memberName), found.begin());
    return output;
}

Bytes BuildEmployer(ByteView packed, const RoadhogLayout& layout, const RaceTemplate& start)
{
    const std::string member = std::string(templateId) + "emp.nl.blo";
    const float turn = std::atan2(layout.headingZ, layout.headingX) - std::atan2(start.headingZ, start.headingX);
    const float cosine = std::cos(turn), sine = std::sin(turn);
    const auto pivot = layout.flag;
    auto edited = jc2::EditMembers(jc2::Inflate(packed), [&](std::string_view name, ByteView data) {
        if (name != member)
            return Bytes{};
        auto nodes = tree::Parse(data);
        Require(tree::Serialize(nodes) == Bytes(data.begin(), data.end()), "The Challenge 48 flag did not round-trip");
        bool flag{};
        for (auto& top : nodes) {
            auto* object = Object(top);
            if (!object || !object->Find(tree::transformKey))
                continue;
            auto at = object->Floats(tree::transformKey);
            if (Is(*object, "CClothObject")) {
                Require(std::abs(at[9] - templateFlag.x) < 0.01f && std::abs(at[10] - templateFlag.y) < 0.01f &&
                    std::abs(at[11] - templateFlag.z) < 0.01f, "The Challenge 48 flag moved");
                flag = true;
            }
            Rotate(at, cosine, sine);
            const float x = at[9] - templateFlag.x, z = at[11] - templateFlag.z;
            at[9] = pivot.x + x * cosine - z * sine;
            at[10] += pivot.y - templateFlag.y;
            at[11] = pivot.z + x * sine + z * cosine;
            object->SetFloats(tree::transformKey, at);
        }
        Require(flag, "Missing the Challenge 48 flag");
        unsigned renamed{};
        for (auto& node : nodes) {
            tree::EachText(node, [&](std::string& text) {
                Replace(text, templateId, raceId, renamed);
                for (const auto& guid : employerGuids)
                    Replace(text, guid[0], guid[1], renamed);
            });
            RemapScopes(node);
        }
        Require(renamed == 7 + 12 + 3, "Unexpected Challenge 48 flag events");
        return tree::Serialize(nodes);
    });
    const auto renamed = std::string(raceId) + "emp.nl.blo";
    const auto found = std::ranges::search(edited, Chars(member));
    Require(!found.empty(), "Missing the Challenge 48 flag member");
    std::ranges::copy(Chars(renamed), found.begin());
    return jc2::Deflate(edited);
}

Bytes RegisterMission(ByteView registry)
{
    constexpr std::size_t record = 60, hashAt = 32, prerequisiteAt = 16, recordTimeAt = 52;
    Require(registry.size() % record == 0, "Unrecognized mission registry");
    std::optional<std::size_t> source;
    for (std::size_t at = 0; at < registry.size(); at += record) {
        const auto id = jc2::Slice(registry, at, 6);
        Require(!std::ranges::equal(id.first(raceId.size()), Chars(raceId)) || id[raceId.size()] != 0,
            "The mission registry already lists the Roadhog race");
        if (std::ranges::equal(id.first(templateId.size()), Chars(templateId)) && id[templateId.size()] == 0)
            source = at;
    }
    Require(source && jc2::U32(registry, *source + hashAt) == tree::Hash(templateId), "Missing the Challenge 48 mission");
    Bytes result(registry.begin(), registry.end());
    Bytes entry(registry.begin() + *source, registry.begin() + *source + record);
    std::ranges::fill(entry.begin(), entry.begin() + 6, 0);
    std::ranges::copy(Chars(raceId), entry.begin());
    std::ranges::fill(entry.begin() + prerequisiteAt, entry.begin() + prerequisiteAt + 6, 0);
    std::ranges::copy(Chars("km01"), entry.begin() + prerequisiteAt);
    jc2::Set32(entry, hashAt, tree::Hash(raceId));
    jc2::Set32(entry, recordTimeAt, roadhogRecordMs);
    jc2::Append(result, entry);
    return result;
}

std::vector<tree::Entry>::iterator SortedSlot(std::vector<tree::Entry>& entries, std::uint32_t key)
{
    Require(std::ranges::none_of(entries, [&](const tree::Entry& entry) { return entry.key == key; }),
        "The Roadhog race is already registered");
    return std::ranges::find_if(entries, [&](const tree::Entry& entry) { return entry.key > key; });
}

}

RoadhogLayout PlanRoadhogRace(const Circuit& circuit)
{
    RoadhogLayout layout{};
    for (unsigned ring = 0; ring < roadhogRings; ++ring) {
        const auto gate = startGate + static_cast<unsigned>(std::lround(ring * 50.0 / (roadhogRings - 1)));
        layout.rings[ring] = circuit[gate % circuit.size()];
    }
    const auto& start = circuit[startGate];
    layout.car = Along(circuit, startGate, carSetback);
    const float x = start.x - layout.car.x, z = start.z - layout.car.z, length = std::hypot(x, z);
    layout.headingX = x / length;
    layout.headingZ = z / length;

    Point centre{};
    for (const auto& gate : circuit) {
        centre.x += gate.x / circuit.size();
        centre.z += gate.z / circuit.size();
    }
    float sideX = -layout.headingZ, sideZ = layout.headingX;
    if (sideX * (centre.x - layout.car.x) + sideZ * (centre.z - layout.car.z) < 0) {
        sideX = -sideX;
        sideZ = -sideZ;
    }
    layout.flag = {layout.car.x + sideX * flagOffset, layout.car.y + (templateFlag.y - templateCar.y),
        layout.car.z + sideZ * flagOffset};
    return layout;
}

std::array<Bytes, roadhogFiles.size()> ComposeRoadhogRace(const std::filesystem::path& archives)
{
    const auto layout = PlanRoadhogRace(ReadCircuit(archives));
    RaceTemplate start;
    std::array<Bytes, roadhogFiles.size()> assets;
    assets[0] = jc2::Deflate(BuildRace(jc2::Inflate(StockAsset(archives, L"pc2.tab", 0x275671D4)),
        jc2::Inflate(StockAsset(archives, L"pc2.tab", 0x4679254E)), layout, start));
    assets[1] = BuildEmployer(StockAsset(archives, L"pc1.tab", 0x92B03CCB), layout, start);
    assets[2] = StockAsset(archives, L"pc1.tab", 0x4E3D9128);
    assets[3] = RegisterMission(StockAsset(archives, L"pc0.tab", 0x868FB80F));
    return assets;
}

Bytes AddRoadhogRegion(ByteView world, const RoadhogLayout& layout)
{
    auto nodes = tree::Parse(world);
    auto* regions = nodes.size() == 1 ? nodes[0].Children() : nullptr;
    Require(regions, "Unrecognized world.bin");
    const auto source = std::ranges::find_if(*regions, [](const tree::Entry& entry) {
        return entry.key == tree::Hash("employers\\challengeemp\\cch48emp");
    });
    Require(source != regions->end(), "Missing the Challenge 48 flag region");
    auto entry = *source;
    entry.key = tree::Hash("employers\\challengeemp\\cch76emp");
    auto& region = entry.child.at(0);
    region.SetText(regionNameKey, "employers\\challengeemp\\cch76emp");
    for (const auto key : {regionMinKey, regionMaxKey}) {
        auto corner = region.Floats(key);
        corner[0] += layout.flag.x - templateFlag.x;
        corner[1] += layout.flag.y - templateFlag.y;
        corner[2] += layout.flag.z - templateFlag.z;
        region.SetFloats(key, corner);
    }
    regions->insert(SortedSlot(*regions, entry.key), std::move(entry));
    return tree::Serialize(nodes);
}

Bytes AddRoadhogIcon(ByteView icons, const RoadhogLayout& layout)
{
    auto nodes = tree::Parse(icons);
    auto* root = nodes.size() == 1 ? nodes[0].Children() : nullptr;
    Require(root && root->size() == 1 && root->front().key == iconListKey, "Unrecognized icons_global.bin");
    auto* list = root->front().child.at(0).Children();
    Require(list, "Unrecognized icons_global.bin");
    const auto source = std::ranges::find_if(*list, [](const tree::Entry& entry) {
        const auto* name = entry.child.empty() ? nullptr : entry.child[0].Find(iconNameKey);
        return name && name->type == 3 && std::ranges::equal(name->value, Chars("cch48Emp"));
    });
    Require(source != list->end(), "Missing the Challenge 48 map icon");
    auto entry = *source;
    entry.key = tree::Hash("cch76Emp");
    auto& icon = entry.child.at(0);
    icon.SetText(iconNameKey, "cch76Emp");
    auto at = icon.Floats(iconPositionKey);
    at[0] += layout.flag.x - templateFlag.x;
    at[1] += layout.flag.y - templateFlag.y;
    at[2] += layout.flag.z - templateFlag.z;
    icon.SetFloats(iconPositionKey, at);
    list->insert(SortedSlot(*list, entry.key), std::move(entry));
    return tree::Serialize(nodes);
}

Bytes AddRoadhogTitle(ByteView text)
{
    constexpr std::string_view header = "\n#D#cch48_name_txt#D#,#D#", separator = "#D#,#D#";
    const std::string_view table(reinterpret_cast<const char*>(text.data()), text.size());
    const auto start = table.find(header);
    Require(start != std::string_view::npos && table.find(header, start + 1) == std::string_view::npos &&
        table.find("\n#D#cch76_name_txt#D#") == std::string_view::npos, "Missing or ambiguous Challenge 48 title");
    const auto end = table.find('\n', start + 1);
    Require(end != std::string_view::npos, "Unterminated Challenge 48 title");
    const auto row = table.substr(start, end - start);
    std::string title = "\n#D#cch76_name_txt#D#";
    for (auto at = row.find(separator); at != std::string_view::npos; at = row.find(separator, at + 1))
        title += ",#D#Bandar Selekeh Circuit#D#";
    title += row.ends_with('\r') ? "\r" : "";
    Bytes result(text.begin(), text.begin() + static_cast<std::ptrdiff_t>(end));
    jc2::Append(result, title);
    jc2::Append(result, text.subspan(end));
    return result;
}

}
