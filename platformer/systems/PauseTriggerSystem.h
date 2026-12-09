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

    ECSEngine::tSystemReturn Run(EngineV* engine, Scene* scene) override {
        using Scan = sf::Keyboard::Scancode;
        if (!engine->WasKeyPressed(Scan::Escape) && !engine->WasKeyPressed(Scan::P)) {
            return ECSEngine::kContinue;
        }

        // no pausing once the chest is open: the victory screen is about to be pushed, and
        // queuing both in the same frame would stack them in the wrong order
        auto& entities = scene->GetEntityManager();
        for (auto& entity : entities) {
            ECSEngine::EntityID id = entity.GetID();
            if (entities.HasComponent<ECSEngine::TreasureComponent>(id) &&
                entities.GetComponent<ECSEngine::TreasureComponent>(id).opened) {
                return ECSEngine::kContinue;
            }
        }

        engine->AddScene(BuildPauseScene(*engine));
        return ECSEngine::kContinue;
    }
};