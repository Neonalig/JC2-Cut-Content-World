#include "Seagulls.h"

#include <iostream>

int main()
{
    const world::BirdTransform body{
        0.0f, 0.0f, -1.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f, 0.0f,
        924.0f, 217.0f, -320.0f, 1.0f,
    };
    const auto left = world::SeagullWing(body, 0.8f, 1.0f);
    const auto right = world::SeagullWing(body, 0.8f, -1.0f);
    const auto neutral = world::SeagullWing(body, 0.0f, 1.0f);
    if (!(left[1] > 0.0f && right[1] < 0.0f && left[14] < body[14] && right[14] > body[14] &&
        left[12] == body[12] && left[13] == body[13] && left[15] == 1.0f &&
        neutral[1] == 0.0f && neutral[2] == -1.0f && neutral[9] == 0.0f && neutral[10] == 0.0f))
        return 1;
    std::cout << "Verified mirrored seagull wing motion in world coordinates.\n";
    return 0;
}
