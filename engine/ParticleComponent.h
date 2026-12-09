#pragma once

#include "MathUtil.h"

namespace ECSEngine {

// a short-lived sprite: ParticleSystem moves it by velocity, fades it out and removes its entity
// when age reaches lifetime
struct ParticleComponent {
    Point2D velocity = {0.0f, 0.0f};
    float age = 0.0f;
    float lifetime = 1.0f;
};

}  // namespace ECSEngine