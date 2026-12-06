#pragma once

#include <SFML/Graphics/Color.hpp>

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {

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

}