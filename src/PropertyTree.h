#pragma once

#include "WorldAssets.h"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace world::tree {

/// Jenkins lookup3 hash JC2 uses for archive names and property keys.
std::uint32_t Hash(std::string_view text);

struct Node;

/// One keyed member of a section: a child node for kinds 1 and 4, a typed value for kinds 2 and 5.
struct Entry {
    std::uint32_t key{};
    std::string name;
    std::vector<Node> child;
    std::uint8_t type{};
    Bytes value;
};

/// A section of a node. Kinds 1 and 2 use string names, 4 and 5 hashed keys, and 3 holds a tag.
struct Section {
    std::uint16_t kind{};
    std::vector<Entry> entries;
    Bytes tag;
};

/// A property container node as stored in JC2 .bl, .blo and settings .bin files.
/// <remarks>Serializing an unmodified tree reproduces the source bytes.</remarks>
struct Node {
    std::vector<Section> sections;

    Entry* Find(std::uint32_t key);
    const Entry* Find(std::uint32_t key) const;
    /// Children of the first hashed child section, or null when the node has none.
    std::vector<Entry>* Children();
    std::string Text(std::uint32_t key) const;
    void SetText(std::uint32_t key, std::string_view text);
    std::int32_t Integer(std::uint32_t key) const;
    void SetInteger(std::uint32_t key, std::int32_t value);
    /// Reads a float, vector or matrix value. Transforms hold three rows and a translation.
    std::vector<float> Floats(std::uint32_t key) const;
    void SetFloats(std::uint32_t key, const std::vector<float>& value);
    /// Sets a float, adding it to the first hashed value section in key order when absent.
    void PutFloat(std::uint32_t key, float value);
    /// Sets an integer, adding it to the first hashed value section in key order when absent.
    void PutInteger(std::uint32_t key, std::int32_t value);
    /// Adds a child to the first hashed child section in key order.
    /// <remarks>The key must not already name a child.</remarks>
    Node& AddChild(std::uint32_t key, Node child);
};

/// Parses a file made of consecutive top-level nodes.
std::vector<Node> Parse(ByteView data);
Bytes Serialize(const std::vector<Node>& nodes);

/// Calls visit on every string value in the tree, letting it rewrite the text.
template<class Visit>
void EachText(Node& node, Visit&& visit)
{
    for (auto& section : node.sections) {
        for (auto& entry : section.entries) {
            for (auto& child : entry.child)
                EachText(child, visit);
            if (entry.child.empty() && entry.type == 3) {
                std::string text(entry.value.begin(), entry.value.end());
                visit(text);
                entry.value.assign(text.begin(), text.end());
            }
        }
    }
}

inline constexpr std::uint32_t classKey = 0x1473B179, nameKey = 0xD31AB684, transformKey = 0x6CA6D4B9,
    scopeKey = 0xCE458D96;

}
