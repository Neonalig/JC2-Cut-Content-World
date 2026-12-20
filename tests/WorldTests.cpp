#include "PropertyTree.h"
#include "RoadhogRace.h"

#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void Check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

void Hashes()
{
    using world::tree::Hash;
    Check(Hash("cch48") == 0x42B6E9E4, "cch48 hash");
    Check(Hash("cch76") == 0xB36EA2A5, "cch76 hash");
    Check(Hash("km01") == 0x8053A4D5, "km01 hash");
    Check(Hash("cch48.blz") == 0x275671D4, "cch48.blz hash");
    Check(Hash("employers\\challengeemp\\cch76emp") == 0xDAB5E7AD, "cch76emp region hash");
    Check(Hash("cch76Emp") == 0x4DAD8C50, "cch76Emp icon hash");
    Check(Hash("creatures.bin") == 0x0E4FFCD3, "creatures.bin hash");
}

world::Bytes Sample()
{
    using namespace world::tree;
    Node object;
    auto& values = object.sections.emplace_back();
    values.kind = 5;
    Entry name{.key = nameKey, .type = 3};
    name.value.assign({'r', 'i', 'n', 'g'});
    Entry count{.key = 0x1063FF74, .type = 1};
    count.value.assign({19, 0, 0, 0});
    Entry transform{.key = transformKey, .type = 8};
    transform.value.resize(48);
    values.entries = {name, count, transform};
    Node top;
    auto& children = top.sections.emplace_back();
    children.kind = 4;
    children.entries.push_back({.key = 0x1234, .child = {object}});
    Node tag;
    tag.sections.push_back({.kind = 3, .tag = {'i', 'n', 's', 't'}});
    return Serialize({top, tag});
}

void Trees()
{
    using namespace world::tree;
    const auto bytes = Sample();
    auto nodes = Parse(bytes);
    Check(nodes.size() == 2 && Serialize(nodes) == bytes, "Property tree round trip");
    auto& object = nodes[0].Children()->at(0).child.at(0);
    Check(object.Text(nameKey) == "ring" && object.Integer(0x1063FF74) == 19, "Property reads");
    object.SetText(nameKey, "checkpoint ring");
    auto at = object.Floats(transformKey);
    at[9] = 12.5f;
    object.SetFloats(transformKey, at);
    const auto edited = Parse(Serialize(nodes));
    const auto& copy = const_cast<Node&>(edited[0]).Children()->at(0).child.at(0);
    Check(copy.Text(nameKey) == "checkpoint ring" && copy.Floats(transformKey)[9] == 12.5f, "Property writes");
    bool threw{};
    try {
        Parse(world::ByteView(bytes).first(bytes.size() - 2));
    } catch (const std::exception&) {
        threw = true;
    }
    Check(threw, "Truncated tree must fail");
}

void Inserts()
{
    using namespace world::tree;
    Node object;
    auto& values = object.sections.emplace_back();
    values.kind = 5;
    values.entries = {{.key = 0x10, .type = 1, .value = {1, 0, 0, 0}}, {.key = 0x30, .type = 2, .value = {0, 0, 0, 0}}};
    object.PutFloat(0x20, 2.5f);
    object.PutInteger(0x10, 7);
    Node top;
    top.sections.emplace_back().kind = 4;
    top.AddChild(0x40, object);
    top.AddChild(0x05, object);
    auto edited = Parse(Serialize({top}));
    auto& children = *edited[0].Children();
    const auto& copy = children.at(1).child.at(0);
    Check(children.size() == 2 && children[0].key == 0x05 && children[1].key == 0x40, "Children stay in key order");
    Check(copy.sections.at(0).entries.size() == 3 && copy.sections[0].entries[1].key == 0x20, "Values stay in key order");
    Check(copy.Floats(0x20).at(0) == 2.5f && copy.Integer(0x10) == 7, "Inserted and replaced values");
}

void Layout()
{
    world::Circuit circuit{};
    for (std::size_t gate = 0; gate < circuit.size(); ++gate) {
        const float angle = -static_cast<float>(gate) * 6.2831853f / circuit.size();
        circuit[gate] = {400 * std::cos(angle), 221, 400 * std::sin(angle)};
    }
    const auto layout = world::PlanRoadhogRace(circuit);
    const auto same = [](world::Point a, world::Point b) {
        return std::abs(a.x - b.x) < 0.01f && std::abs(a.z - b.z) < 0.01f;
    };
    Check(same(layout.rings.front(), circuit[2]) && same(layout.rings.back(), circuit[2]), "Lap closes on the start ring");
    for (std::size_t ring = 1; ring + 1 < layout.rings.size(); ++ring)
        Check(!same(layout.rings[ring], layout.rings[ring - 1]), "Rings are distinct");
    const float back = std::hypot(layout.car.x - circuit[2].x, layout.car.z - circuit[2].z);
    Check(back > 40 && back < 46, "Car parks behind the start ring");
    const float toward = layout.headingX * (circuit[2].x - layout.car.x) + layout.headingZ * (circuit[2].z - layout.car.z);
    Check(toward > 40 && std::abs(std::hypot(layout.headingX, layout.headingZ) - 1) < 1e-4f, "Car faces the start ring");
    Check(std::hypot(layout.flag.x, layout.flag.z) < std::hypot(layout.car.x, layout.car.z), "Flag stands on the infield");
}

void Title()
{
    const std::string text = "\n#D#cch47_name_txt#D#,#D#A#D#,#D#B#D#\r\n#D#cch48_name_txt#D#,#D#Pulau#D#,#D#Kait#D#\r\n#D#x#D#";
    const auto output = world::AddRoadhogTitle(world::ByteView(reinterpret_cast<const std::uint8_t*>(text.data()), text.size()));
    const std::string result(output.begin(), output.end());
    Check(result.find("#D#Kait#D#\r\n#D#cch76_name_txt#D#,#D#Bandar Selekeh Circuit#D#,#D#Bandar Selekeh Circuit#D#\r\n#D#x") !=
        std::string::npos, "Race title row");
}

}

int main()
{
    try {
        Hashes();
        Trees();
        Inserts();
        Layout();
        Title();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "World tests passed.\n";
    return 0;
}
