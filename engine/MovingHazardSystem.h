#pragma once

#include <string>

#include "ECSEngine.h"
#include "LocationComponent.h"
#include "MovingHazardComponent.h"
#include "Scene.h"
#include "SystemManager.h"

namespace ECSEngine {

template <typename... Components>
class MovingHazardSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("MovingHazardSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {

        auto& entities = scene->GetEntityManager();
        float dt = engine->GetDeltaTime();

        // move each hazard between its limits
        for (const auto& entity : entities) {
            EntityID id = entity.GetID();

            if (!entities.template HasComponent<MovingHazardComponent>(id) ||
                !entities.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            auto& hazard = entities.template GetComponent<MovingHazardComponent>(id);
            auto& location = entities.template GetComponent<LocationComponent>(id);

            float movement = hazard.speed * hazard.direction * dt;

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
            }
        }

        return kContinue;
    }
};

}