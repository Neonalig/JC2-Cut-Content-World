#pragma once

#include "JC2Logging.h"

namespace world {

/// The in-game log shared by the runtime features. Diagnostic Logging toggles it during a session.
inline jc2::logging::Live runtimeLog;

}
