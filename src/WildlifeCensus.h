#pragma once

namespace world {

/// Logs the live creatures around the player once a minute while Diagnostic Logging is on.
/// <remarks>Call from the game window thread. Reads the creature manager without changing it.</remarks>
void TickWildlifeCensus();

}
