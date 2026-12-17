#pragma once

#include <array>
#include <cmath>
#include <cstdint>

namespace world {
struct Point { float x, y, z; };
using Circuit = std::array<Point, 50>;

inline int NearestGate(const Circuit& path, Point car)
{
    int nearest = -1;
    float best = 46 * 46;
    for (int i = 0; i < 50; ++i) {
        const auto& gate = path[i];
        const float x = gate.x - car.x, z = gate.z - car.z;
        const float distance = x * x + z * z;
        if (std::abs(gate.y - car.y) < 8 && distance < best) {
            nearest = i;
            best = distance;
        }
    }
    return nearest;
}

struct Lap {
    int last{}, progress{};
    unsigned elapsed{}, outside{};
    enum Result { Running, Finished, OffCourse, Expired };

    Result Update(int gate, unsigned delta, unsigned limit)
    {
        elapsed += delta;
        if (elapsed > limit)
            return Expired;
        if (gate < 0) {
            outside += delta;
            return outside >= 3500 ? OffCourse : Running;
        }
        outside = 0;
        const int step = (gate - last + 75) % 50 - 25;
        if (std::abs(step) > 2)
            return OffCourse;
        progress += step;
        last = gate;
        return std::abs(progress) >= 50 ? Finished : Running;
    }
};
}
