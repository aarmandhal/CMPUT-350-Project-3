#pragma once

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Color.hpp>

namespace ECSEngine {

// makes its entity spawn one particle every interval seconds; needs a LocationComponent
struct EmitterComponent {
    SpriteID spriteID = 0;

    float interval = 0.15f;
    float elapsed = 0.0f;
    float particleLifetime = 1.0f;

    Point2D velocity = {0.0f, -40.0f};
    Point2D offset = {0.0f, 0.0f};

    float size = 8.0f;
    int layer = 127;

    sf::Color tint = sf::Color::White;
};

}  // namespace ECSEngine