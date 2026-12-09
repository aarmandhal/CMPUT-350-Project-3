#pragma once

#include <cmath>
#include <string>

#include "ECSEngine.h"
#include "LocationComponent.h"
#include "MovingHazardComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "SystemManager.h"
#include "components/KeyComponents.h"

namespace ECSEngine {

// moves every MovingHazardComponent each frame; hazards get faster and redder with each key
// collected
template <typename... Components>
class MovingHazardSystem : public System<Components...> {
public:
    MovingHazardSystem(EntityID progressID) : mProgressID(progressID) {}

    const std::string& GetName() const override {
        static std::string name("MovingHazardSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& entities = scene->GetEntityManager();
        float dt = engine->GetDeltaTime();

        // hazards get faster every time a key is collected
        int keys = entities.template GetComponent<KeyProgressComponent>(mProgressID).collected;
        float speedBoost = 1.0f + 0.35f * keys;

        // move each hazard between its limits
        for (const auto& entity : entities) {
            EntityID id = entity.GetID();

            if (!entities.template HasComponent<MovingHazardComponent>(id) ||
                !entities.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            auto& hazard = entities.template GetComponent<MovingHazardComponent>(id);
            auto& location = entities.template GetComponent<LocationComponent>(id);

            float movement = hazard.speed * speedBoost * hazard.direction * dt;

            if (hazard.vertical) {
                location.loc.y += movement;

                if (location.loc.y >= hazard.maxPosition) {
                    location.loc.y = hazard.maxPosition;
                    hazard.direction = -1;
                }

                else if (location.loc.y <= hazard.minPosition) {
                    location.loc.y = hazard.minPosition;
                    hazard.direction = 1;
                }
            }

            else {
                location.loc.x += movement;

                if (location.loc.x >= hazard.maxPosition) {
                    location.loc.x = hazard.maxPosition;
                    hazard.direction = -1;
                }

                else if (location.loc.x <= hazard.minPosition) {
                    location.loc.x = hazard.minPosition;
                    hazard.direction = 1;
                }

                // some sideways hazards also bob up and down
                if (hazard.waveHeight > 0.0f) {
                    hazard.time += dt * speedBoost;
                    location.loc.y =
                        hazard.baseY + std::sin(hazard.time * 3.0f) * hazard.waveHeight;
                }
            }

            // hazards turn more red with every key so the player can tell its harder
            if (entities.template HasComponent<SpriteComponent>(id)) {
                auto& sprite = entities.template GetComponent<SpriteComponent>(id);
                sprite.tint = sf::Color(255, 255 - keys * 60, 255 - keys * 60);
            }
        }

        return kContinue;
    }

private:
    EntityID mProgressID;
};

}  // namespace ECSEngine