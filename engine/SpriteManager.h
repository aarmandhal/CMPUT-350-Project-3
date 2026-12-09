#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

using SpriteID = size_t;

// owns the single sprite atlas and every sprite cut from it; shared by all scenes for the lifetime
// of the engine
class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager() = default;

    // copies sourceRect of the image at texturePath into the shared atlas and returns its id
    // the same path and rect always return the same id (nothing is added twice)
    // the manager owns the atlas, the source images and the sprites; ids are never removed,
    // so an id stays valid for the lifetime of the manager
    // throws std::runtime_error if the file fails to load, the rect is outside the image,
    // or the 2048x2048 atlas is full
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);

    // returns a reference to a sprite stored in this manager
    // the reference is valid until the sprite vector reallocates
    // do not keep the reference when registering more sprites
    // the reference also becomes invalid when the manager is destroyed
    // throws std::out_of_range if the id was not returned by RegisterTexture
    sf::Sprite& GetSprite(SpriteID id);

    // the single atlas texture every sprite is drawn from
    // owned by the manager; the reference is valid for the lifetime of the manager
    // (RegisterTexture updates its pixels but never moves or replaces it)
    sf::Texture& GetTexture() { return mTexture; }

private:
    // keep source images so we only load each file once
    std::unordered_map<std::string, sf::Image> mSourceImages;

    // store sprites that reference the textures
    std::vector<sf::Sprite> mSprites;

    // shared sprite sheet
    sf::Image mAtlasImage;
    sf::Texture mTexture;

    // track sprites already registered
    std::unordered_map<std::string, SpriteID> mSpriteMap;

    // track where the next sprite goes
    int mRowMinY = 0;
    int mRowMaxY = 0;
    int mColMinX = 0;
};

}  // namespace ECSEngine
