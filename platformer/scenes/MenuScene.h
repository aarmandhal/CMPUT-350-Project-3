#pragma once

#include <string>
#include <vector>

#include "GameTypes.h"

// builds the main menu scene (temple backdrop, title, Play / Quit); does not push it
ScenePtr BuildMenuScene(EngineV& engine);

// a rectangle in window pixels
inline ECSEngine::Rect ScreenRect(float x, float y, float w, float h) {
    return ECSEngine::Rect{ECSEngine::Point2D(x, y), w, h};
}

// adds one screen-space sprite to the scene and returns its entity
ECSEngine::EntityID AddScreenSprite(Scene& scene, const std::string& name,
                                    ECSEngine::SpriteID sprite, const ECSEngine::Rect& where,
                                    int layer);

// adds one sprite per option plus the entity holding the MenuComponent
void AddMenuOptions(Scene& scene, MenuComponent::Kind kind,
                    const std::vector<ECSEngine::SpriteID>& normal,
                    const std::vector<ECSEngine::SpriteID>& selected, float centerX, float firstY,
                    float gap, float width, float height, int layer);