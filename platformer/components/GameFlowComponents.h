#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "Entity.h"
#include "SpriteManager.h"

// a list of options the player moves through with the keyboard
struct MenuComponent {
    enum class Kind { Main, Pause, Victory };
    Kind kind = Kind::Main;

    std::vector<ECSEngine::EntityID> options;          // option entities, top to bottom
    std::vector<ECSEngine::SpriteID> normalSprites;    // sand picture per option
    std::vector<ECSEngine::SpriteID> selectedSprites;  // yellow + arrow picture per option
    std::size_t selected = 0;                          // index into options
};