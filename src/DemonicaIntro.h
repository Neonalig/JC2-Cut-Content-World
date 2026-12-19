#pragma once

#include <filesystem>
#include <iosfwd>

namespace world {

void ScheduleDemonicaIntro(const std::filesystem::path& game, const std::filesystem::path& ini, std::ostream& log);

/// Requests a Motor Club mode (0 off, 1 introduction, 2 introduction and trial) and lap key.
/// <remarks>Call on the window thread. A running lap finishes under the previous settings.</remarks>
void SetDemonicaIntro(unsigned mode, unsigned key);

}
