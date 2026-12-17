#include "WorldAssets.h"
#include "Formats.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <limits>
#include <string>

namespace world {
namespace {

constexpr std::size_t assetLimit = 64 * 1024 * 1024;
constexpr std::array<std::uint8_t, 5> registryEntryHeader{1, 5, 0, 2, 0};
constexpr std::uint32_t modelKey = 0x1973DA22;
constexpr std::uint32_t entityKey = 0x399ED0ED;

struct CrewModel {
    std::string_view stem;
    std::uint32_t bundleHash;
    std::uint32_t registryId;
};

constexpr std::array crew{
    CrewModel{"pd_ms_airport_female1", 0x6D51816C, 0x29E97E40},
    CrewModel{"pd_ms_airport_female2", 0x55BD9794, 0xEE654FB1},
    CrewModel{"pd_ms_airport_male1", 0x7FDDDF8B, 0x0E276FF3},
    CrewModel{"pd_ms_airport_male2", 0x409A0212, 0xAD697BCA},
};

std::string Paperdoll(const CrewModel& model)
{
    return "missionspecific\\" + std::string(model.stem) + ".cdoll";
}

std::string ModelPath(const CrewModel& model)
{
    return "models\\characters\\paperdolls\\cdoll\\" + Paperdoll(model);
}

std::string Entity(const CrewModel& model)
{
    return "Exported\\CDoll\\" + std::string(model.stem) + ".ee";
}

std::string TextAt(ByteView bytes, std::size_t offset)
{
    const auto value = jc2::Slice(bytes, offset + 2, jc2::U16(bytes, offset));
    return {value.begin(), value.end()};
}

void AppendText(Bytes& result, std::string_view text)
{
    jc2::Require(text.size() <= std::numeric_limits<std::uint16_t>::max(), "Paperdoll path is too long");
    jc2::Append16(result, static_cast<std::uint16_t>(text.size()));
    jc2::Append(result, text);
}

Bytes StockAsset(const std::filesystem::path& archives, const wchar_t* tableName, std::uint32_t key)
{
    auto path = archives / tableName;
    const auto table = ReadFile(path);
    jc2::Require(table.size() >= 4 && (table.size() - 4) % 12 == 0 && jc2::U32(table, 0) == 0x800,
        "Invalid JC2 archive table");
    for (std::size_t entry = 4; entry < table.size(); entry += 12) {
        if (jc2::U32(table, entry) != key)
            continue;
        const auto offset = jc2::U32(table, entry + 4);
        const auto size = jc2::U32(table, entry + 8);
        path.replace_extension(L".arc");
        std::ifstream stream(path, std::ios::binary);
        jc2::Require(stream.good() && size && size <= assetLimit, "Invalid JC2 archive member");
        Bytes bytes(size);
        stream.seekg(offset);
        stream.read(reinterpret_cast<char*>(bytes.data()), size);
        jc2::Require(stream.good(), "Truncated JC2 archive member");
        return bytes;
    }
    throw std::runtime_error("Missing installed JC2 asset");
}

struct RegistryEntry {
    std::size_t offset;
    std::uint32_t id;
    std::string model;
    std::string entity;
};

struct Registry {
    std::size_t countOffset;
    std::size_t end;
    std::vector<RegistryEntry> entries;
};

Registry ReadRegistry(ByteView bytes)
{
    constexpr std::array<std::uint8_t, 7> marker{0x87, 0x76, 0x1F, 0xEE, 1, 4, 0};
    const auto match = std::ranges::search(bytes, marker);
    jc2::Require(!match.empty(), "Missing JC2 paperdoll registry");
    const auto countOffset = static_cast<std::size_t>(match.end() - bytes.begin());
    jc2::Require(std::ranges::search(bytes.subspan(countOffset), marker).empty(), "Ambiguous JC2 paperdoll registry");
    const auto count = jc2::U16(bytes, countOffset);
    Registry result{countOffset, countOffset + 2, {}};
    for (unsigned i = 0; i < count; ++i) {
        auto& entry = result.entries.emplace_back();
        entry.offset = result.end;
        entry.id = jc2::U32(bytes, result.end);
        result.end += 4;
        jc2::Require(std::ranges::equal(jc2::Slice(bytes, result.end, registryEntryHeader.size()), registryEntryHeader),
            "Unexpected JC2 paperdoll record");
        result.end += registryEntryHeader.size();
        for (int property = 0; property < 2; ++property) {
            const auto key = jc2::U32(bytes, result.end);
            result.end += 4;
            jc2::Require(jc2::Slice(bytes, result.end, 1)[0] == 3 && (key == modelKey || key == entityKey),
                "Unexpected JC2 paperdoll property");
            ++result.end;
            auto value = TextAt(bytes, result.end);
            result.end += 2 + value.size();
            (key == modelKey ? entry.model : entry.entity) = std::move(value);
        }
        jc2::Require(!entry.entity.empty(), "Missing JC2 paperdoll entity");
    }
    return result;
}

bool Registered(const Registry& registry, const CrewModel& model)
{
    const auto modelPath = ModelPath(model);
    const auto entity = Entity(model);
    return std::ranges::any_of(registry.entries, [&](const RegistryEntry& entry) {
        return _stricmp(entry.model.c_str(), modelPath.c_str()) == 0 &&
            _stricmp(entry.entity.c_str(), entity.c_str()) == 0;
    });
}

Bytes CrewSpawns(ByteView data)
{
    struct Spawn {
        std::size_t modelOffset;
        std::string_view previous;
        std::size_t crewIndex;
    };
    constexpr std::array assignments{
        Spawn{0x704A, "generic\\pd_generic_female_1.cdoll", 0},
        Spawn{0x788C, "generic\\pd_generic_female_2.cdoll", 1},
        Spawn{0x80D0, "generic\\pd_generic_male_1.cdoll", 2},
        Spawn{0xAA5A, "generic\\pd_generic_male_1.cdoll", 3},
    };
    Bytes result;
    std::size_t begin = 0;
    for (const auto& spawn : assignments) {
        jc2::Require(jc2::U32(data, spawn.modelOffset - 5) == 0xE47C51FC &&
            jc2::Slice(data, spawn.modelOffset - 1, 1)[0] == 3 &&
            TextAt(data, spawn.modelOffset) == spawn.previous,
            "Panau International Airport spawn assignments differ from Steam 1.0.0.2");
        jc2::Append(result, jc2::Slice(data, begin, spawn.modelOffset - begin));
        AppendText(result, Paperdoll(crew[spawn.crewIndex]));
        begin = spawn.modelOffset + 2 + spawn.previous.size();
    }
    jc2::Append(result, data.subspan(begin));
    return result;
}

}

Bytes ReadFile(const std::filesystem::path& path)
{
    const auto size = std::filesystem::file_size(path);
    jc2::Require(size && size <= assetLimit, "Invalid input file size");
    Bytes bytes(static_cast<std::size_t>(size));
    std::ifstream stream(path, std::ios::binary);
    stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    jc2::Require(stream.good(), "Could not read input file");
    return bytes;
}

void WriteFile(const std::filesystem::path& path, ByteView data)
{
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    output.close();
    jc2::Require(output.good(), "Could not write output file");
}

Bytes StockRegistry(const std::filesystem::path& archives)
{
    return StockAsset(archives, L"pc0.tab", 0x79244688);
}

bool HasAirportCrew(ByteView bytes)
{
    const auto registry = ReadRegistry(bytes);
    return std::ranges::all_of(crew, [&](const CrewModel& model) { return Registered(registry, model); });
}

Bytes RegisterAirportCrew(ByteView input)
{
    const auto registry = ReadRegistry(input);
    struct Insertion {
        std::uint32_t id;
        std::size_t offset;
        Bytes data;
    };
    std::vector<Insertion> additions;
    jc2::Require(std::ranges::is_sorted(registry.entries, {}, &RegistryEntry::id),
        "Expected paperdoll records in key order");
    for (const auto& model : crew) {
        if (Registered(registry, model))
            continue;
        const auto next = std::ranges::lower_bound(registry.entries, model.registryId, {}, &RegistryEntry::id);
        jc2::Require(next == registry.entries.end() || next->id != model.registryId,
            "Airport crew paperdoll identifier is already in use");
        auto& insertion = additions.emplace_back(model.registryId,
            next == registry.entries.end() ? registry.end : next->offset, Bytes{});
        jc2::Append32(insertion.data, model.registryId);
        jc2::Append(insertion.data, registryEntryHeader);
        jc2::Append32(insertion.data, modelKey);
        insertion.data.push_back(3);
        AppendText(insertion.data, ModelPath(model));
        jc2::Append32(insertion.data, entityKey);
        insertion.data.push_back(3);
        AppendText(insertion.data, Entity(model));
    }
    const auto count = registry.entries.size() + additions.size();
    jc2::Require(count <= std::numeric_limits<std::uint16_t>::max(), "Too many JC2 paperdolls");
    std::ranges::sort(additions, {}, &Insertion::id);
    Bytes result(input.begin(), input.begin() + registry.countOffset);
    jc2::Append16(result, static_cast<std::uint16_t>(count));
    auto start = registry.countOffset + 2;
    for (const auto& insertion : additions) {
        jc2::Append(result, jc2::Slice(input, start, insertion.offset - start));
        jc2::Append(result, insertion.data);
        start = insertion.offset;
    }
    jc2::Append(result, input.subspan(start));
    jc2::Require(HasAirportCrew(result), "Airport crew registration could not be verified");
    return result;
}

Bytes ComposeAirport(const std::filesystem::path& archives)
{
    for (const auto& model : crew)
        StockAsset(archives, L"pc0.tab", model.bundleHash);
    const auto airport = StockAsset(archives, L"pc1.tab", 0xEE974579);
    const auto expanded = jc2::Inflate(airport);
    const auto edited = jc2::EditMembers(expanded, [](std::string_view member, ByteView data) {
        return member == "f1m03.interiors.nl.blo" ? CrewSpawns(data) : Bytes{};
    });
    jc2::Require(!edited.empty(), "Missing airport interior spawn data");
    return jc2::Deflate(edited);
}

}
