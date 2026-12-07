#pragma once

#include <string>

#include "GameTypes.h"
#include "scenes/PauseScene.h"

// opens the pause menu on top of the game
class PauseTriggerSystem : public ECSEngine::System<COMPONENTS> {
public:
    const std::string& GetName() const override {
        static std::string name("PauseTriggerSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(EngineV* engine, Scene* /*scene*/) override {
        using Scan = sf::Keyboard::Scancode;
        if (engine->WasKeyPressed(Scan::Escape) || engine->WasKeyPressed(Scan::P)) {
            engine->AddScene(BuildPauseScene(*engine));
        }
        return ECSEngine::kContinue;
    }
};