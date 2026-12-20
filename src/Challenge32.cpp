#include "Challenge32.h"
#include "Formats.h"

#include <algorithm>
#include <bit>
#include <stdexcept>

namespace world {
namespace {

using jc2::Require;
using jc2::Slice;
using jc2::U16;
using jc2::U32;

constexpr std::size_t sourceFlag = 0x12C3 + 36;
constexpr std::uint32_t challengeScope = 0x5D8DDFF2;
constexpr std::array<float, 3> flagPosition{7610.7421875f, 1034.3272705078125f, -2910.271240234375f};
constexpr std::string_view employerMember = "cch31emp.nl.blo";
constexpr std::string_view challengeMember = "cch32emp.nl.blo";

ByteView View(std::string_view chars)
{
    return {reinterpret_cast<const std::uint8_t*>(chars.data()), chars.size()};
}

std::size_t Find(ByteView data, ByteView marker)
{
    const auto match = std::ranges::search(data, marker);
    Require(!match.empty(), "Missing Challenge 32 template field");
    return static_cast<std::size_t>(match.begin() - data.begin());
}

void Rename(Bytes& data, std::string_view oldName, std::string_view newName)
{
    std::size_t start = 0;
    while (start < data.size()) {
        const auto match = std::ranges::search(ByteView(data).subspan(start), View(oldName));
        if (match.empty())
            break;
        const auto at = static_cast<std::size_t>(match.begin() - ByteView(data).begin());
        std::ranges::copy(View(newName), data.begin() + at);
        start = at + newName.size();
    }
}

void Place(Bytes& bytes, std::size_t offset, ByteView original)
{
    const auto source = Slice(original, sourceFlag, 12);
    for (std::size_t axis = 0; axis < 3; ++axis) {
        const auto at = offset + axis * 4;
        const auto delta = std::bit_cast<float>(U32(bytes, at)) - std::bit_cast<float>(U32(source, axis * 4));
        jc2::Set32(bytes, at, std::bit_cast<std::uint32_t>(flagPosition[axis] + delta));
    }
}

std::size_t AfterProperties(ByteView bytes, std::size_t position)
{
    const auto count = U16(bytes, position + 3);
    auto field = position + 5;
    for (unsigned i = 0; i < count; ++i) {
        const auto type = Slice(bytes, field + 4, 1)[0];
        field += 5;
        switch (type) {
        case 1:
        case 2:
            field += 4;
            break;
        case 3:
            field += 2 + U16(bytes, field);
            break;
        case 5:
            field += 12;
            break;
        default:
            throw std::runtime_error("Unexpected Challenge 32 registry value type");
        }
    }
    return field;
}

struct RegistryLocation {
    std::size_t start{}, end{}, insert{};
};

RegistryLocation Locate(ByteView source, std::size_t countOffset, std::uint32_t oldKey, std::uint32_t newKey)
{
    const auto count = U16(source, countOffset);
    std::size_t position = countOffset + 2;
    RegistryLocation target;
    for (unsigned index = 0; index < count; ++index) {
        const auto key = U32(source, position);
        const auto end = AfterProperties(source, position + 4);
        if (key == oldKey) {
            target.start = position;
            target.end = end;
        }
        if (key > newKey && !target.insert)
            target.insert = position;
        position = end;
    }
    Require(target.start, "Missing the Challenge 31 registry record");
    if (!target.insert)
        target.insert = position;
    return target;
}

Bytes Insert(ByteView source, std::size_t countOffset, std::size_t position, ByteView record)
{
    Bytes result(source.begin(), source.begin() + countOffset);
    jc2::Append16(result, U16(source, countOffset) + 1);
    jc2::Append(result, source.subspan(countOffset + 2, position - countOffset - 2));
    jc2::Append(result, record);
    jc2::Append(result, source.subspan(position));
    return result;
}

Bytes BuildEmployer(ByteView data)
{
    constexpr std::array positions{0x206u, 0x3BAu, 0x569u, 0x881u, 0x960u,
        0xB6Fu, 0xE26u, 0x1149u, 0x12C3u};
    constexpr std::array scopeFields{0x114u, 0x27Au, 0x413u, 0x5DDu, 0x7C8u, 0xA54u, 0xBE3u, 0xD2Au, 0x1222u};
    Bytes result(data.begin(), data.end());
    for (const auto position : positions)
        Place(result, position + 36, data);
    for (const auto position : scopeFields)
        jc2::Set32(result, position, challengeScope);
    Rename(result, "7B408036-B24C-462E-AF4D-083E854DE96B", "1CB890FB-770C-4BB0-A4E3-00ADE0046B12");
    Rename(result, "cch31", "cch32");
    return result;
}

}

Bytes ComposeChallenge32Employer(ByteView bundle, ByteView world, ByteView icons,
    Bytes& registeredWorld, Bytes& registeredIcons)
{
    auto edited = jc2::EditMembers(jc2::Inflate(bundle), [&](std::string_view name, ByteView data) {
        if (name != employerMember)
            return Bytes{};
        registeredWorld = AddChallenge32Region(world, data);
        registeredIcons = AddChallenge32Icon(icons, data);
        return BuildEmployer(data);
    });
    Require(!edited.empty(), "Missing Challenge 31 employer");
    const auto at = Find(edited, View(employerMember));
    std::ranges::copy(View(challengeMember), edited.begin() + at);
    return jc2::Deflate(edited);
}

Bytes AddChallenge32Region(ByteView world, ByteView employer)
{
    constexpr std::size_t count = 3;
    constexpr std::uint32_t oldKey = 0x673DE4AB, newKey = 0xC684A5E5;
    const auto entry = Locate(world, count, oldKey, newKey);
    Bytes clone(world.begin() + entry.start, world.begin() + entry.end);
    jc2::Set32(clone, 0, newKey);
    Place(clone, 14, employer);
    Place(clone, clone.size() - 12, employer);
    Rename(clone, "cch31emp", "cch32emp");
    return Insert(world, count, entry.insert, clone);
}

Bytes AddChallenge32Icon(ByteView icons, ByteView employer)
{
    constexpr std::size_t count = 12;
    constexpr std::uint32_t oldKey = 0xDDC1C3AB, newKey = 0x34C72AE3;
    const auto entry = Locate(icons, count, oldKey, newKey);
    Bytes clone(icons.begin() + entry.start, icons.begin() + entry.end);
    jc2::Set32(clone, 0, newKey);
    Place(clone, 14, employer);
    Rename(clone, "cch31Emp", "cch32Emp");
    return Insert(icons, count, entry.insert, clone);
}

}
