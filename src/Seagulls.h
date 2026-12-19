#pragma once

#include <array>
#include <cmath>
#include <filesystem>
#include <iosfwd>

namespace world {

using BirdTransform = std::array<float, 16>;

inline BirdTransform SeagullWing(const BirdTransform& body, float flap, float side)
{
    constexpr float shoulder = 0.047f;
    const float sine = std::sin(flap * side), cosine = std::cos(flap);
    auto wing = body;
    for (std::size_t axis = 0; axis < 3; ++axis) {
        wing[axis] = body[axis] * cosine + body[axis + 4] * sine;
        wing[axis + 4] = body[axis + 4] * cosine - body[axis] * sine;
        wing[axis + 12] += body[axis] * shoulder * side;
    }
    return wing;
}

void ScheduleSeagulls(const std::filesystem::path& game, const std::filesystem::path& ini, std::ostream& log);

/// Switches between 3D seagulls and the native sprites. Takes effect from the next rendered frame.
void SetSeagulls(bool enabled);

}
