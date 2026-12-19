#pragma once

#include <array>

namespace world {
struct Point { float x, y, z; };
using Circuit = std::array<Point, 50>;
}
