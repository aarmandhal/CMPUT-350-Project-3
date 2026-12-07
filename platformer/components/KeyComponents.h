#pragma once

#include "MathUtil.h"

namespace ECSEngine {

struct KeyComponent {
    int number = 0;
    Point2D checkpoint = {0.0f, 0.0f};
};

struct KeyProgressComponent {
    int collected = 0;
    int highestCheckpoint = 0;
};

}