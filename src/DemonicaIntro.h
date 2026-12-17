#pragma once

#include <filesystem>
#include <iosfwd>

namespace world {

void ScheduleDemonicaIntro(const std::filesystem::path& game, const std::filesystem::path& ini, std::ostream& log);

}
