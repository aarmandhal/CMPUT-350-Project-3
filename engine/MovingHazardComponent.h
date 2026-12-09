#pragma once

namespace ECSEngine {

// a hazard that moves back and forth between minPosition and maxPosition along one axis
struct MovingHazardComponent {
    bool vertical = true;
    float minPosition = 0.0f;
    float maxPosition = 0.0f;
    float speed = 60.0f;
    int direction = 1;

    // how high the hazard bobs up and down while moving sideways
    float waveHeight = 0.0f;
    float baseY = 0.0f;
    float time = 0.0f;
};

}  // namespace ECSEngine