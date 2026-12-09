#pragma once

#include <iostream>
#include <string>
#include <vector>

#include "CollisionComponent.h"
#include "LocationComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "SystemManager.h"
#include "components/KeyComponents.h"
#include "components/TreasureComponent.h"

namespace ECSEngine {

// opens the chest (once) when the player touches it holding all three keys, and starts its opening
// animation
template <typename... Components>
class TreasureSystem : public System<Components...> {
public:
    TreasureSystem(EntityID playerID, EntityID progressID, EntityID chestID,
                   std::vector<SpriteID> openFrames)
        : mPlayerID(playerID),
          mProgressID(progressID),
          mChestID(chestID),
          mOpenFrames(openFrames) {}

    const std::string& GetName() const override {
        static std::string name("TreasureSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& entities = scene->GetEntityManager();

        auto& treasure = entities.template GetComponent<TreasureComponent>(mChestID);

        // only open the chest once
        if (treasure.opened) {
            return kContinue;
        }

        auto& progress = entities.template GetComponent<KeyProgressComponent>(mProgressID);

        // require all three keys
        if (progress.collected < 3) {
            return kContinue;
        }

        auto& player = entities.template GetComponent<LocationComponent>(mPlayerID);
        auto& collision = entities.template GetComponent<CollisionComponent>(mPlayerID);

        auto& chest = entities.template GetComponent<LocationComponent>(mChestID);
        auto& sprite = entities.template GetComponent<SpriteComponent>(mChestID);

        // player collision bounds
        float px = player.loc.x + collision.collisionBox.topLeft.x;
        float py = player.loc.y + collision.collisionBox.topLeft.y;
        float pw = collision.collisionBox.width;
        float ph = collision.collisionBox.height;

        // chest bounds
        float cx = chest.loc.x + sprite.bounds.topLeft.x;
        float cy = chest.loc.y + sprite.bounds.topLeft.y;
        float cw = sprite.bounds.width;
        float ch = sprite.bounds.height;

        // check whether the player touches the chest
        bool touching = px < cx + cw && px + pw > cx && py < cy + ch && py + ph > cy;

        if (touching) {
            // open the chest
            treasure.opened = true;

            // play the opening frames once and stay open on the last one
            sprite.frames = mOpenFrames;
            sprite.frame = 0;
            sprite.elapsed = 0.0f;
            sprite.frameTime = 0.1f;
            sprite.loop = false;
            sprite.shader = "key_glow";

            std::cout << "Treasure unlocked! You win!\n";
        }

        return kContinue;
    }

private:
    EntityID mPlayerID;
    EntityID mProgressID;
    EntityID mChestID;
    std::vector<SpriteID> mOpenFrames;
};

}  // namespace ECSEngine