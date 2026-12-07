#pragma once

#include <bitset>
#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <string>
#include <vector>

namespace ECSEngine {

// The sprite rectangle is relative to the entity location in the world
// This is only defined if an entity also has a LocationComponent.
class SpriteComponent {
public:
    SpriteID textureID;
    Rect bounds;
    bool worldSpace;

    // drawing layer
    int layer = 128;

    // flip sprite when facing left
    bool flipX = false;

    // sprite color (white means no tint)
    sf::Color tint = sf::Color::White;

    // shader name, empty means no shader
    std::string shader;

    // animation frames
    std::vector<SpriteID> frames;

    // animation timing
    float frameTime = 0.1f;
    float elapsed = 0.0f;
    size_t frame = 0;
    bool loop = true;
};

}  // namespace ECSEngine
