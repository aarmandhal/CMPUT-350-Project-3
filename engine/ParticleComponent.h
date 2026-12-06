#pragma once

#include "MathUtil.h"

namespace ECSEngine {

struct ParticleComponent {
    Point2D velocity = {0.0f, 0.0f};
    float age = 0.0f;
    float lifetime = 1.0f;
};

}