#include "WorldAssets.h"
#include "PropertyTree.h"
#include "RoadhogRace.h"
#include "Wildlife.h"
#include "Formats.h"

#include <iostream>
#include <stdexcept>

namespace {

void Check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

std::size_t Count(world::ByteView data, std::string_view text)
{
    std::size_t count{};
    const std::string_view view(reinterpret_cast<const char*>(data.data()), data.size());
    for (auto at = view.find(text); at != std::string_view::npos; at = view.find(text, at + 1))
        ++count;
    return count;
}

void WriteChallenges(const std::filesystem::path& archives, const std::filesystem::path& output, bool challenge32)
{
    const auto assets = world::ComposeChallenges(archives, challenge32, true);
    std::filesystem::create_directories(output);
    for (const auto& [name, data] : assets) {
        world::WriteFile(output / name, data);
        if (name.ends_with(L".bin"))
            Check(world::tree::Serialize(world::tree::Parse(data)) == data, "World or icon table did not round-trip");
    }
    const auto bundle = jc2::Inflate(world::ReadFile(output / L"cch76.blz"));
    const auto race = jc2::BundleMember(bundle, "cch76.bl.bl");
    Check(!Count(race, "cch48") && Count(race, "race_demonica_f_01") == 3 && Count(race, "cchchklandnormal") >= 19,
        "Roadhog race contents");
    const auto flag = jc2::Inflate(world::ReadFile(output / L"cch76emp.nlz"));
    const auto employer = jc2::BundleMember(flag, "cch76emp.nl.blo");
    Check(!Count(employer, "cch48") && Count(employer, "cch76") >= 7, "Roadhog flag contents");
    const auto missions = world::ReadFile(output / L"missions.bmf");
    Check(missions.size() % 60 == 0 && Count(missions, "cch76") == 1, "Roadhog mission record");
    std::cout << "Composed " << assets.size() << " challenge files with the Roadhog race.\n";
}

}

int wmain(int argc, const wchar_t* const* argv)
{
    if (argc != 4) {
        std::cerr << "Use WorldTool <stock-registry|patch-registry|airport|demonica|colonel|challenge32|roadhog|challenges|wildlife|wildlife-over> <input> <output>.\n";
        return 2;
    }
    const std::wstring_view command = argv[1];
    const std::filesystem::path input = argv[2];
    const std::filesystem::path output = argv[3];
    try {
        if (command == L"stock-registry")
            world::WriteFile(output, world::RegisterAirportCrew(world::StockRegistry(input)));
        else if (command == L"patch-registry")
            world::WriteFile(output, world::RegisterAirportCrew(world::ReadFile(input)));
        else if (command == L"airport")
            world::WriteFile(output, world::ComposeAirport(input));
        else if (command == L"demonica")
            world::WriteFile(output, world::ComposeDemonica(input));
        else if (command == L"colonel")
            world::WriteFile(output, world::ComposeText(input, true, true));
        else if (command == L"challenge32") {
            const auto assets = world::ComposeChallenge32(input);
            std::filesystem::create_directories(output);
            for (std::size_t index = 0; index < assets.size(); ++index)
                world::WriteFile(output / world::challengeFiles[index], assets[index]);
        }
        else if (command == L"roadhog")
            WriteChallenges(input, output, false);
        else if (command == L"challenges")
            WriteChallenges(input, output, true);
        else if (command == L"wildlife") {
            const auto preset = world::WildlifePreset::LivedIn;
            const auto tuning = world::PresetTuning(preset);
            const auto data = world::ComposeWildlife(input, tuning);
            auto nodes = world::tree::Parse(data);
            Check(world::tree::Serialize(nodes) == data, "Wildlife did not round-trip");
            auto& insects = nodes.at(0).Find(0xCFEF8DE2)->child.at(0);
            Check(insects.Integer(0xD7F292C6) == tuning.insects && insects.Children()->size() == 5,
                "Wildlife insect types");
            for (const auto& entry : *nodes.at(0).Find(0xF7E18108)->child.at(0).Children())
                Check(entry.child.at(0).Floats(0x865A6AB7).at(0) > 99, "Wildlife bird spawn rate");
            nodes.at(0).Find(0xF7E18108)->child.at(0).SetInteger(0xD7F292C6, 300);
            const auto over = world::TuneWildlife(world::tree::Serialize(nodes), tuning);
            Check(world::tree::Parse(over).at(0).Find(0xF7E18108)->child.at(0).Integer(0xD7F292C6) == 300 &&
                world::DescribeLimits(over) == "300 birds, 96 insects, 160 fish, 6 scorpions",
                "Wildlife over an override keeps its higher limits");
            world::WriteFile(output, data);
            std::cout << world::DescribeWildlife(preset, tuning) << '\n';
        }
        else if (command == L"wildlife-over") {
            const auto tuning = world::PresetTuning(world::WildlifePreset::LivedIn);
            const auto base = world::ReadFile(input);
            const auto data = world::TuneWildlife(base, tuning);
            world::WriteFile(output, data);
            std::cout << world::DescribeLimits(base) << " -> " << world::DescribeLimits(data) << '\n';
        }
        else {
            std::cerr << "Unrecognized WorldTool command.\n";
            return 2;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
