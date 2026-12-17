#include "WorldAssets.h"
#include "Challenge32.h"
#include "Formats.h"

#include <algorithm>
#include <array>
#include <bit>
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
constexpr CrewModel demonica{"pd_ms_racechallengegirl", 0x8F1F2A87, 0xD08DCEE5};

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

Bytes RaceDriver(ByteView data)
{
    constexpr std::size_t countOffset = 0xC6AB4;
    constexpr std::size_t insertOffset = 0xC6C30;
    constexpr std::size_t existingName = 0xC6B7B;
    constexpr std::size_t pathName = 0xC6C7B;
    constexpr std::uint16_t originalCount = 42;
    constexpr std::uint32_t driverPaperdoll = 0xE47C51FC;
    jc2::Require(jc2::U32(data, countOffset - 7) == 0x150019C4 &&
        jc2::U16(data, countOffset) == originalCount &&
        jc2::U32(data, insertOffset - 9) == 0xD419BD0A &&
        jc2::U32(data, insertOffset) == 0xED448262 &&
        TextAt(data, existingName) == "Tommy" &&
        TextAt(data, pathName) == "aipath_mantorp",
        "Bandar Selekeh racer differs from Steam 1.0.0.2");

    Bytes result(data.begin(), data.begin() + countOffset);
    jc2::Append16(result, originalCount + 1);
    jc2::Append(result, data.subspan(countOffset + 2, insertOffset - countOffset - 2));
    jc2::Append32(result, driverPaperdoll);
    result.push_back(3);
    AppendText(result, Paperdoll(demonica));
    jc2::Append(result, data.subspan(insertOffset));
    return result;
}

Bytes TaxiDriver(ByteView data)
{
    constexpr std::size_t pathStart = 0xC5857, spawnStart = 0xC5D20, spawnEnd = 0xC633D;
    constexpr std::size_t points = 0xC58C4, afterPoints = 0xC5C18;
    constexpr std::size_t pathName = 0xC5C2F, pathTransform = 0xC5C68;
    constexpr std::size_t spawnRoute = 0xC6041, vehicle = 0xC61E2, transform = 0xC625F;
    constexpr std::string_view original = "vehicles\\lave\\lave.v025_sportcar.ee";
    jc2::Require(jc2::U32(data, pathStart + 5) == 0x087EC57B &&
        jc2::U32(data, spawnStart + 5) == 0xF139BA85 &&
        jc2::U32(data, spawnEnd + 5) == 0xF139BA85 &&
        jc2::U32(data, points - 5) == 0x4070CCC1 && jc2::U32(data, points) == 212 &&
        TextAt(data, pathName) == "aipath_mantorp" && TextAt(data, spawnRoute) == "aipath_mantorp" &&
        jc2::U32(data, vehicle - 5) == 0xFA726895 && TextAt(data, vehicle) == original &&
        TextAt(data, 0xC60ED) == "vfspasx1.aiteam" &&
        jc2::U32(data, transform - 5) == 0x6CA6D4B9,
        "Bandar Selekeh test records differ from Steam 1.0.0.2");

    const auto writeFloats = [](Bytes& out, const auto& values) {
        for (float value : values)
            jc2::Append32(out, std::bit_cast<std::uint32_t>(value));
    };
    constexpr float x = -6886.0f, y = 221.036f, z = -4659.0f;
    constexpr std::array pathPoints{
        -58.0f, 0.0f, -2.2f, 0.5f, -29.0f, 0.0f, -1.1f, 0.5f,
        0.0f, 0.0f, 0.0f, 0.5f, 48.0f, 0.0f, 1.8f, 0.5f,
        96.0f, 0.0f, 3.6f, 0.5f, 130.0f, 0.0f, 4.9f, 0.5f,
        149.0f, 0.0f, 5.6f, 0.5f,
    };
    Bytes result(data.begin(), data.begin() + spawnEnd);
    struct Fixture {
        std::string_view route, label, vehicle;
        std::uint32_t id;
        float forward, lateral;
    };
    constexpr std::array fixtures{
        Fixture{"aipath_taxicab", "TaxiRoadPath", "vehicles\\lave\\lave.v005_tuktuk_taxi.ee", 0x3D26EE69, 0, 0},
        Fixture{"aipath_taxisak", "SedanCabPath", "vehicles\\lave\\lave.v002_sedan_taxi.ee", 0x3D26EE6B, 96, 3.6f},
    };
    for (const auto& fixture : fixtures)
    {
        jc2::Append(result, data.subspan(pathStart, points - pathStart));
        jc2::Append32(result, static_cast<std::uint32_t>(pathPoints.size()));
        writeFloats(result, pathPoints);
        jc2::Append(result, data.subspan(afterPoints, pathName - afterPoints));
        AppendText(result, fixture.route);
        jc2::Append(result, data.subspan(pathName + 16, pathTransform + 36 - pathName - 16));
        writeFloats(result, std::array{x, y, z});
        jc2::Append(result, data.subspan(pathTransform + 48, 0xC5CDC - pathTransform - 48));
        jc2::Append32(result, fixture.id);
        jc2::Append(result, data.subspan(0xC5CE0, 0xC5CEE - 0xC5CE0));
        AppendText(result, fixture.label);
        jc2::Append(result, data.subspan(0xC5CFC, spawnStart - 0xC5CFC));

        jc2::Append(result, data.subspan(spawnStart, spawnRoute - spawnStart));
        AppendText(result, fixture.route);
        jc2::Append(result, data.subspan(spawnRoute + 16, vehicle - spawnRoute - 16));
        AppendText(result, fixture.vehicle);
        const auto afterVehicle = vehicle + 2 + original.size();
        jc2::Append(result, data.subspan(afterVehicle, transform - afterVehicle));
        writeFloats(result, std::array{0.038f, 0.0f, -0.99928f, 0.0f, 1.0f, 0.0f,
            0.99928f, 0.0f, 0.038f, x + fixture.forward, y + 0.2f, z + fixture.lateral});
        jc2::Append(result, data.subspan(transform + 48, 0xC62E0 - transform - 48));
        jc2::Append32(result, fixture.id + 1);
        jc2::Append(result, data.subspan(0xC62E4, spawnEnd - 0xC62E4));
    }
    jc2::Append(result, data.subspan(spawnEnd));
    return result;
}

Bytes ComposeLocation(const std::filesystem::path& archives, const wchar_t* table, std::uint32_t hash,
    std::string_view objectFile, Bytes (*edit)(ByteView))
{
    const auto packed = StockAsset(archives, table, hash);
    const auto expanded = jc2::Inflate(packed);
    const auto edited = jc2::EditMembers(expanded, [&](std::string_view member, ByteView data) {
        return member == objectFile ? edit(data) : Bytes{};
    });
    jc2::Require(!edited.empty(), "Missing location spawn data");
    return jc2::Deflate(edited);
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

bool HasDemonica(ByteView bytes)
{
    return Registered(ReadRegistry(bytes), demonica);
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
    return ComposeLocation(archives, L"pc1.tab", 0xEE974579, "f1m03.interiors.nl.blo", CrewSpawns);
}

Bytes ComposeDemonica(const std::filesystem::path& archives)
{
    StockAsset(archives, L"pc0.tab", demonica.bundleHash);
    return ComposeLocation(archives, L"pc2.tab", 0x982B2FB9, "18x22.nl.blo", RaceDriver);
}

Bytes ComposeTaxiTest(const std::filesystem::path& archives, bool demonicaRacer)
{
    StockAsset(archives, L"pc1.tab", 0xCCF130E5);
    if (!demonicaRacer)
        return ComposeLocation(archives, L"pc2.tab", 0x982B2FB9, "18x22.nl.blo", TaxiDriver);
    StockAsset(archives, L"pc0.tab", demonica.bundleHash);
    return ComposeLocation(archives, L"pc2.tab", 0x982B2FB9, "18x22.nl.blo",
        [](ByteView cell) { return TaxiDriver(RaceDriver(cell)); });
}

Bytes ComposeColonel(const std::filesystem::path& archives)
{
    const auto stock = StockAsset(archives, L"pc4.tab", 0xB14CA1A8);
    std::string text(stock.begin(), stock.end());
    constexpr std::string_view oldName = "Colonel Relutzu";
    constexpr std::string_view name = "Colonel Ken Merdeka";
    constexpr std::array fields{"age28_desc_txt_01", "age28_msg_01", "age28_tin_txt_01"};
    for (const std::string_view field : fields) {
        const auto header = "\n#D#" + std::string(field) + "#D#,#D#";
        const auto found = text.find(header);
        jc2::Require(found != std::string::npos && text.find(header, found + header.size()) == std::string::npos,
            "Missing or ambiguous Colonel Relutzu text entry");
        const auto start = found + header.size();
        const auto end = text.find("#D#", start);
        const auto match = text.find(oldName, start);
        jc2::Require(end != std::string::npos && match < end && text.find(oldName, match + oldName.size()) >= end,
            "Expected one English Colonel Relutzu name in the text entry");
        text.replace(match, oldName.size(), name);
    }
    return {text.begin(), text.end()};
}

std::array<Bytes, challengeFiles.size()> ComposeChallenge32(const std::filesystem::path& archives)
{
    const auto race = StockAsset(archives, L"pc2.tab", 0x4A5B7DC3);
    const auto missions = StockAsset(archives, L"pc0.tab", 0x868FB80F);
    constexpr std::size_t record = 4860;
    constexpr std::array<std::uint8_t, 6> raceId{'c', 'c', 'h', '3', '2', 0};
    jc2::Require(std::ranges::equal(jc2::Slice(missions, record, raceId.size()), raceId) &&
        jc2::U32(missions, record + 52) == 300000 && !race.empty(),
        "Missing the Steam Challenge 32 mission");

    const auto world = StockAsset(archives, L"pc0.tab", 0xEED7F12F);
    const auto icons = StockAsset(archives, L"pc0.tab", 0xE523EC44);
    const auto nearBundle = StockAsset(archives, L"pc1.tab", 0x91411D16);
    std::array<Bytes, challengeFiles.size()> assets;
    assets[0] = ComposeChallenge32Employer(nearBundle, world, icons, assets[3], assets[2]);
    assets[1] = StockAsset(archives, L"pc1.tab", 0xD75BB4FD);
    return assets;
}

}
