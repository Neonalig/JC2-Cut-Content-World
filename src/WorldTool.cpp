#include "WorldAssets.h"

#include <iostream>
#include <stdexcept>

void CheckCircuit(const world::Circuit& path)
{
    for (int direction : {1, -1}) {
        world::Lap lap{17};
        for (int i = 1; i <= 50; ++i) {
            const int gate = (67 + i * direction) % 50;
            const int found = world::NearestGate(path, path[gate]);
            if (gate != found || lap.Update(found, 2000, 180000) !=
                (i == 50 ? world::Lap::Finished : world::Lap::Running))
                throw std::runtime_error("Circuit lap failed");
        }
    }
    world::Lap lap{};
    if (lap.Update(1, 250, 180000) != world::Lap::Running ||
        lap.Update(0, 250, 180000) != world::Lap::Running || lap.progress ||
        lap.Update(-1, 3500, 180000) != world::Lap::OffCourse ||
        world::Lap{}.Update(5, 250, 180000) != world::Lap::OffCourse ||
        world::Lap{}.Update(0, 180001, 180000) != world::Lap::Expired)
        throw std::runtime_error("Circuit rules failed");
    std::cout << "Verified both lap directions, reversals, shortcuts and timeout.\n";
}

int wmain(int argc, const wchar_t* const* argv)
{
    if (argc != 4) {
        std::cerr << "Use WorldTool <stock-registry|patch-registry|airport|demonica|colonel|challenge32> <input> <output>.\n";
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
        else if (command == L"demonica") {
            CheckCircuit(world::ReadCircuit(input));
            world::WriteFile(output, world::ComposeDemonica(input));
        }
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
