#pragma once

#include "MathUtil.h"

namespace ECSEngine {

// a collectable key; checkpoint is where the player respawns after collecting it
struct KeyComponent {
    int number = 0;
    Point2D checkpoint = {0.0f, 0.0f};
};

// how many keys the player holds and the highest checkpoint reached; one per game scene
struct KeyProgressComponent {
    int collected = 0;
    int highestCheckpoint = 0;
};

}  // namespace ECSEngine