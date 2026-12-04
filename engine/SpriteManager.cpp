#include "SpriteManager.h"
#include <stdexcept>

namespace ECSEngine {

// create an empty sprite sheet
SpriteManager::SpriteManager() {
    mAtlasImage.resize({2048, 2048}, sf::Color::Transparent);

    if (!mTexture.loadFromImage(mAtlasImage)) {
        throw std::runtime_error("Failed to create sprite atlas");
    }
}

SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    // make a unique key for each sprite
    std::string key = texturePath + ":" +
        std::to_string(sourceRect.topLeft.x) + "," +
        std::to_string(sourceRect.topLeft.y) + "," +
        std::to_string(sourceRect.width) + "," +
        std::to_string(sourceRect.height);

    // return the existing id if this sprite was already registered
    if (mSpriteMap.find(key) != mSpriteMap.end()) {
        return mSpriteMap[key];
    }

    // load each source image only once
    if (mSourceImages.find(texturePath) == mSourceImages.end()) {
        if (!mSourceImages[texturePath].loadFromFile(texturePath)) {
            mSourceImages.erase(texturePath);
            throw std::runtime_error("Failed to load image: " + texturePath);
        }
    }

    // use the image we already loaded
    const sf::Image& image = mSourceImages.at(texturePath);

    int x = static_cast<int>(sourceRect.topLeft.x);
    int y = static_cast<int>(sourceRect.topLeft.y);
    int width = static_cast<int>(sourceRect.width);
    int height = static_cast<int>(sourceRect.height);

    // check the source rectangle
    if (x < 0 || y < 0 || width <= 0 || height <= 0 ||
        x + width > static_cast<int>(image.getSize().x) ||
        y + height > static_cast<int>(image.getSize().y)) {
        throw std::runtime_error("Invalid sprite rectangle");
    }

    // start a new row if the sprite does not fit
    if (mColMinX + width > static_cast<int>(mAtlasImage.getSize().x)) {
        mColMinX = 0;
        mRowMinY = mRowMaxY;
    }

    // check if the atlas has enough space
    if (mRowMinY + height > static_cast<int>(mAtlasImage.getSize().y)) {
        throw std::runtime_error("Sprite atlas is full");
    }

    // copy the sprite into the atlas
    sf::IntRect source({x, y}, {width, height});

    if (!mAtlasImage.copy(
            image,
            {static_cast<unsigned int>(mColMinX),
             static_cast<unsigned int>(mRowMinY)},
            source)) {
        throw std::runtime_error("Failed to copy sprite");
    }

    // copy only the new sprite into the texture
    sf::Image spriteImage;
    spriteImage.resize(
        {static_cast<unsigned int>(width),
         static_cast<unsigned int>(height)},
        sf::Color::Transparent
    );

    if (!spriteImage.copy(image, {0u, 0u}, source)) {
        throw std::runtime_error("Failed to copy sprite");
    }

    mTexture.update(
        spriteImage,
        {static_cast<unsigned int>(mColMinX),
         static_cast<unsigned int>(mRowMinY)}
    );

    // create a sprite using its new atlas coordinates
    sf::IntRect atlasRect({mColMinX, mRowMinY}, {width, height});
    mSprites.emplace_back(mTexture, atlasRect);

    SpriteID id = mSprites.size() - 1;
    mSpriteMap[key] = id;

    // move to the next available position
    mColMinX += width;

    if (mRowMinY + height > mRowMaxY) {
        mRowMaxY = mRowMinY + height;
    }

    return id;
}

sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    return mSprites.at(id);
}

}  // namespace ECSEngine