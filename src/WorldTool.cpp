#include "WorldAssets.h"

#include <iostream>

int wmain(int argc, const wchar_t* const* argv)
{
    if (argc != 4) {
        std::cerr << "Use WorldTool <stock-registry|patch-registry|airport|demonica|taxi|demonica-taxi|colonel|challenge32> <input> <output>.\n";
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
        else if (command == L"taxi" || command == L"demonica-taxi")
            world::WriteFile(output, world::ComposeTaxiTest(input, command == L"demonica-taxi"));
        else if (command == L"colonel")
            world::WriteFile(output, world::ComposeColonel(input));
        else if (command == L"challenge32") {
            const auto assets = world::ComposeChallenge32(input);
            std::filesystem::create_directories(output);
            for (std::size_t index = 0; index < assets.size(); ++index)
                world::WriteFile(output / world::challengeFiles[index], assets[index]);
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
