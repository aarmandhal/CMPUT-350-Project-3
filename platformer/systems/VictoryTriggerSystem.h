#pragma once

#include <string>

#include "GameTypes.h"
#include "scenes/VictoryScene.h"

// shows the victory screen a moment after the treasure chest is opened
class VictoryTriggerSystem : public ECSEngine::System<COMPONENTS> {
public:
    const std::string& GetName() const override {
        static std::string name("VictoryTriggerSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(EngineV* engine, Scene* scene) override {
        // the victory screen is only pushed once per game
        if (mPushed) return ECSEngine::kContinue;

        auto& entities = scene->GetEntityManager();
        for (auto& entity : entities) {
            ECSEngine::EntityID id = entity.GetID();
            if (!entities.HasComponent<ECSEngine::TreasureComponent>(id)) continue;

            // TreasureSystem sets opened when the player reaches the chest with all three keys
            if (!entities.GetComponent<ECSEngine::TreasureComponent>(id).opened) continue;

            // wait so the chest opening animation plays first
            mFrames++;
            if (mFrames >= kDelayFrames) {
                engine->AddScene(BuildVictoryScene(*engine));
                mPushed = true;
            }
            break;
        }
        return ECSEngine::kContinue;
    }

private:
    static constexpr int kDelayFrames = 90;  // 1.5 seconds at 60 fps

    int mFrames = 0;       // frames since the chest opened
    bool mPushed = false;  // true once the victory screen has been pushed
};