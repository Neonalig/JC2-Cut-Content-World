#include "PropertyTree.h"
#include "Formats.h"

#include <algorithm>
#include <bit>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace world::tree {
namespace {

using jc2::Require;

std::size_t ValueSize(std::uint8_t type, ByteView data, std::size_t at)
{
    switch (type) {
    case 1: case 2: return 4;
    case 3: return 2 + jc2::U16(data, at);
    case 4: return 8;
    case 5: return 12;
    case 6: return 16;
    case 7: return 36;
    case 8: return 48;
    case 9: case 10: {
        const auto count = jc2::U32(data, at);
        Require(count <= data.size() / 4, "Oversized property array");
        return 4 + std::size_t{count} * 4;
    }
    default:
        throw std::runtime_error("Unexpected property value type");
    }
}

Node ParseNode(ByteView data, std::size_t& at, unsigned depth)
{
    Require(depth < 64, "Property tree is too deep");
    Node node;
    const auto count = jc2::Slice(data, at, 1)[0];
    ++at;
    for (unsigned index = 0; index < count; ++index) {
        auto& section = node.sections.emplace_back();
        section.kind = jc2::U16(data, at);
        const auto entries = jc2::U16(data, at + 2);
        at += 4;
        Require(section.kind >= 1 && section.kind <= 5, "Unexpected property section");
        if (section.kind == 3) {
            const auto tag = jc2::Slice(data, at, entries);
            section.tag.assign(tag.begin(), tag.end());
            at += entries;
            continue;
        }
        for (unsigned item = 0; item < entries; ++item) {
            auto& entry = section.entries.emplace_back();
            if (section.kind <= 2) {
                const auto length = jc2::U32(data, at);
                const auto name = jc2::Slice(data, at + 4, length);
                entry.name.assign(name.begin(), name.end());
                at += 4 + length;
            } else {
                entry.key = jc2::U32(data, at);
                at += 4;
            }
            if (section.kind == 1 || section.kind == 4) {
                entry.child.push_back(ParseNode(data, at, depth + 1));
                continue;
            }
            entry.type = jc2::Slice(data, at, 1)[0];
            ++at;
            const auto size = ValueSize(entry.type, data, at);
            const auto skip = entry.type == 3 ? 2u : 0u;
            const auto value = jc2::Slice(data, at + skip, size - skip);
            entry.value.assign(value.begin(), value.end());
            at += size;
        }
    }
    return node;
}

void Write(Bytes& out, const Node& node)
{
    out.push_back(static_cast<std::uint8_t>(node.sections.size()));
    for (const auto& section : node.sections) {
        jc2::Append16(out, section.kind);
        if (section.kind == 3) {
            jc2::Append16(out, static_cast<std::uint16_t>(section.tag.size()));
            jc2::Append(out, section.tag);
            continue;
        }
        Require(section.entries.size() <= std::numeric_limits<std::uint16_t>::max(), "Too many properties");
        jc2::Append16(out, static_cast<std::uint16_t>(section.entries.size()));
        for (const auto& entry : section.entries) {
            if (section.kind <= 2) {
                jc2::Append32(out, static_cast<std::uint32_t>(entry.name.size()));
                jc2::Append(out, entry.name);
            } else {
                jc2::Append32(out, entry.key);
            }
            if (section.kind == 1 || section.kind == 4) {
                Write(out, entry.child.at(0));
                continue;
            }
            out.push_back(entry.type);
            if (entry.type == 3) {
                Require(entry.value.size() <= std::numeric_limits<std::uint16_t>::max(), "Property text is too long");
                jc2::Append16(out, static_cast<std::uint16_t>(entry.value.size()));
            }
            jc2::Append(out, entry.value);
        }
    }
}

const Entry& Value(const Node& node, std::uint32_t key, std::uint8_t type)
{
    const auto* entry = node.Find(key);
    Require(entry && entry->child.empty() && entry->type == type, "Missing or mistyped property");
    return *entry;
}

Entry& Value(Node& node, std::uint32_t key, std::uint8_t type)
{
    return const_cast<Entry&>(Value(std::as_const(node), key, type));
}

}

std::uint32_t Hash(std::string_view text)
{
    const auto rot = [](std::uint32_t x, int k) { return (x << k) | (x >> (32 - k)); };
    std::uint32_t a, b, c;
    a = b = c = 0xDEADBEEF + static_cast<std::uint32_t>(text.size());
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(text.data());
    auto length = text.size();
    const auto word = [&](std::size_t at, std::size_t available) {
        std::uint32_t value{};
        for (std::size_t i = 0; i < 4 && at + i < available; ++i)
            value |= std::uint32_t{bytes[at + i]} << (8 * i);
        return value;
    };
    std::size_t at = 0;
    while (length > 12) {
        a += word(at, text.size()); b += word(at + 4, text.size()); c += word(at + 8, text.size());
        a -= c; a ^= rot(c, 4); c += b;
        b -= a; b ^= rot(a, 6); a += c;
        c -= b; c ^= rot(b, 8); b += a;
        a -= c; a ^= rot(c, 16); c += b;
        b -= a; b ^= rot(a, 19); a += c;
        c -= b; c ^= rot(b, 4); b += a;
        length -= 12;
        at += 12;
    }
    if (!length)
        return c;
    a += word(at, text.size()); b += word(at + 4, text.size()); c += word(at + 8, text.size());
    c ^= b; c -= rot(b, 14);
    a ^= c; a -= rot(c, 11);
    b ^= a; b -= rot(a, 25);
    c ^= b; c -= rot(b, 16);
    a ^= c; a -= rot(c, 4);
    b ^= a; b -= rot(a, 14);
    c ^= b; c -= rot(b, 24);
    return c;
}

Entry* Node::Find(std::uint32_t key)
{
    return const_cast<Entry*>(std::as_const(*this).Find(key));
}

const Entry* Node::Find(std::uint32_t key) const
{
    for (const auto& section : sections) {
        if (section.kind != 4 && section.kind != 5)
            continue;
        for (const auto& entry : section.entries) {
            if (entry.key == key)
                return &entry;
        }
    }
    return nullptr;
}

std::vector<Entry>* Node::Children()
{
    for (auto& section : sections) {
        if (section.kind == 4)
            return &section.entries;
    }
    return nullptr;
}

std::string Node::Text(std::uint32_t key) const
{
    const auto& entry = Value(*this, key, 3);
    return {entry.value.begin(), entry.value.end()};
}

void Node::SetText(std::uint32_t key, std::string_view text)
{
    Value(*this, key, 3).value.assign(text.begin(), text.end());
}

std::int32_t Node::Integer(std::uint32_t key) const
{
    return static_cast<std::int32_t>(jc2::U32(Value(*this, key, 1).value, 0));
}

void Node::SetInteger(std::uint32_t key, std::int32_t value)
{
    auto& entry = Value(*this, key, 1);
    jc2::Set32(entry.value, 0, static_cast<std::uint32_t>(value));
}

std::vector<float> Node::Floats(std::uint32_t key) const
{
    const auto* entry = Find(key);
    Require(entry && entry->child.empty() && (entry->type == 2 || (entry->type >= 4 && entry->type <= 8)),
        "Missing or mistyped float property");
    std::vector<float> result(entry->value.size() / 4);
    std::memcpy(result.data(), entry->value.data(), result.size() * 4);
    return result;
}

void Node::SetFloats(std::uint32_t key, const std::vector<float>& value)
{
    auto* entry = Find(key);
    Require(entry && entry->child.empty() && entry->value.size() == value.size() * 4 &&
        (entry->type == 2 || (entry->type >= 4 && entry->type <= 8)), "Missing or mistyped float property");
    std::memcpy(entry->value.data(), value.data(), entry->value.size());
}

namespace {

Entry& Insert(std::vector<Entry>& entries, std::uint32_t key)
{
    const auto at = std::ranges::find_if(entries, [key](const Entry& entry) { return entry.key > key; });
    auto& entry = *entries.insert(at, Entry{});
    entry.key = key;
    return entry;
}

void Put(Node& node, std::uint32_t key, std::uint8_t type, const void* value)
{
    auto* entry = node.Find(key);
    if (!entry) {
        const auto section = std::ranges::find(node.sections, std::uint16_t{5}, &Section::kind);
        Require(section != node.sections.end(), "Missing a property value section");
        entry = &Insert(section->entries, key);
        entry->type = type;
        entry->value.resize(4);
    }
    Require(entry->child.empty() && entry->type == type && entry->value.size() == 4, "Mistyped property");
    std::memcpy(entry->value.data(), value, 4);
}

}

void Node::PutFloat(std::uint32_t key, float value)
{
    Put(*this, key, 2, &value);
}

void Node::PutInteger(std::uint32_t key, std::int32_t value)
{
    Put(*this, key, 1, &value);
}

Node& Node::AddChild(std::uint32_t key, Node child)
{
    auto* children = Children();
    Require(children && !Find(key), "Cannot add the property child");
    auto& entry = Insert(*children, key);
    entry.child.push_back(std::move(child));
    return entry.child.front();
}

std::vector<Node> Parse(ByteView data)
{
    std::vector<Node> nodes;
    std::size_t at = 0;
    while (at < data.size())
        nodes.push_back(ParseNode(data, at, 0));
    return nodes;
}

Bytes Serialize(const std::vector<Node>& nodes)
{
    Bytes out;
    for (const auto& node : nodes)
        Write(out, node);
    return out;
}

}
