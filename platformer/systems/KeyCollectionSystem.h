#pragma once

#include <string>
#include <vector>

#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "LocationComponent.h"
#include "RespawnComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "SystemManager.h"
#include "components/KeyComponents.h"

namespace ECSEngine {

// removes keys the player touches, updates the key counter and moves the respawn point to that
// key's checkpoint
template <typename... Components>
class KeyCollectionSystem : public System<Components...> {
public:
    KeyCollectionSystem(EntityID playerID, EntityID progressID, const SpriteID* digits)
        : mPlayerID(playerID), mProgressID(progressID) {
        for (int i = 0; i < 4; i++) {
            mDigits[i] = digits[i];
        }
    }

    const std::string& GetName() const override {
        static std::string name("KeyCollectionSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& entities = scene->GetEntityManager();

        auto& player = entities.template GetComponent<LocationComponent>(mPlayerID);
        auto& collision = entities.template GetComponent<CollisionComponent>(mPlayerID);
        auto& respawn = entities.template GetComponent<RespawnComponent>(mPlayerID);
        auto& progress = entities.template GetComponent<KeyProgressComponent>(mProgressID);

        // calculate player collision bounds
        float px = player.loc.x + collision.collisionBox.topLeft.x;
        float py = player.loc.y + collision.collisionBox.topLeft.y;
        float pw = collision.collisionBox.width;
        float ph = collision.collisionBox.height;

        std::vector<EntityID> collectedKeys;

        // check all keys
        for (const auto& entity : entities) {
            EntityID id = entity.GetID();

            if (!entities.template HasComponent<KeyComponent>(id) ||
                !entities.template HasComponent<LocationComponent>(id) ||
                !entities.template HasComponent<SpriteComponent>(id)) {
                continue;
            }

            auto& key = entities.template GetComponent<KeyComponent>(id);
            auto& location = entities.template GetComponent<LocationComponent>(id);
            auto& sprite = entities.template GetComponent<SpriteComponent>(id);

            float kx = location.loc.x + sprite.bounds.topLeft.x;
            float ky = location.loc.y + sprite.bounds.topLeft.y;

            // check whether the player touches this key
            bool touching = px < kx + sprite.bounds.width && px + pw > kx &&
                            py < ky + sprite.bounds.height && py + ph > ky;

            if (!touching) {
                continue;
            }

            // play the same sound used for collecting stars
            engine->GetSoundManager().GetSound("collect").play();

            collectedKeys.push_back(id);

            // increase the key counter
            if (progress.collected < 3) {
                progress.collected++;
            }

            // activate the checkpoint after this key
            if (key.number > progress.highestCheckpoint) {
                progress.highestCheckpoint = key.number;
                respawn.loc = key.checkpoint;
            }
        }

        // remove collected keys after iteration
        for (EntityID id : collectedKeys) {
            entities.RemoveEntity(id);
        }

        // update the displayed key count
        auto& counter = entities.template GetComponent<SpriteComponent>(mProgressID);
        counter.textureID = mDigits[progress.collected];

        return kContinue;
    }

private:
    EntityID mPlayerID;
    EntityID mProgressID;
    SpriteID mDigits[4];
};

}  // namespace ECSEngine