#pragma once

#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "ECSEngine.h"
#include "EmitterComponent.h"
#include "LocationComponent.h"
#include "ParticleComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// updates and removes particles, then spawns new ones from every emitter; particles are ordinary
// entities owned by the scene's EntityManager
template <typename... Components>
class ParticleSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ParticleSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& entities = scene->GetEntityManager();
        float dt = engine->GetDeltaTime();

        std::vector<EntityID> expired;

        // update existing particles
        for (const auto& entity : entities) {
            EntityID id = entity.GetID();

            if (!entities.template HasComponent<ParticleComponent>(id) ||
                !entities.template HasComponent<LocationComponent>(id) ||
                !entities.template HasComponent<SpriteComponent>(id)) {
                continue;
            }

            auto& particle = entities.template GetComponent<ParticleComponent>(id);
            auto& location = entities.template GetComponent<LocationComponent>(id);
            auto& sprite = entities.template GetComponent<SpriteComponent>(id);

            particle.age += dt;

            // remove particles when their time runs out
            if (particle.age >= particle.lifetime) {
                expired.push_back(id);
                continue;
            }

            // move the particle
            location.loc.x += particle.velocity.x * dt;
            location.loc.y += particle.velocity.y * dt;

            // fade out over time
            float fade = 1.0f - particle.age / particle.lifetime;
            sprite.tint.a = static_cast<std::uint8_t>(255.0f * fade);
        }

        // remove particles after the loop
        for (EntityID id : expired) {
            entities.RemoveEntity(id);
        }

        // store particles to create after checking emitters
        struct SpawnInfo {
            Point2D position;
            EmitterComponent emitter;
        };

        std::vector<SpawnInfo> toSpawn;

        // check which emitters should spawn particles
        for (const auto& entity : entities) {
            EntityID id = entity.GetID();

            if (!entities.template HasComponent<EmitterComponent>(id) ||
                !entities.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            auto& emitter = entities.template GetComponent<EmitterComponent>(id);
            auto& location = entities.template GetComponent<LocationComponent>(id);

            if (emitter.interval <= 0.0f || emitter.particleLifetime <= 0.0f) {
                continue;
            }

            emitter.elapsed += dt;

            while (emitter.elapsed >= emitter.interval) {
                emitter.elapsed -= emitter.interval;
                toSpawn.push_back({location.loc, emitter});
            }
        }

        // create the new particles
        for (const auto& info : toSpawn) {
            EntityID id = entities.CreateEntity("particle");

            float drift = static_cast<float>(std::rand() % 21 - 10);

            LocationComponent location{};
            location.loc = {info.position.x + info.emitter.offset.x + drift,
                            info.position.y + info.emitter.offset.y};
            entities.template AddComponent<LocationComponent>(id, location);

            ParticleComponent particle{};
            particle.velocity = info.emitter.velocity;
            particle.velocity.x += drift;
            particle.lifetime = info.emitter.particleLifetime;
            entities.template AddComponent<ParticleComponent>(id, particle);

            SpriteComponent sprite{};
            sprite.textureID = info.emitter.spriteID;
            sprite.bounds = {{0, 0}, info.emitter.size, info.emitter.size};
            sprite.worldSpace = true;
            sprite.layer = info.emitter.layer;
            sprite.tint = info.emitter.tint;
            entities.template AddComponent<SpriteComponent>(id, sprite);
        }

        return kContinue;
    }
};

}  // namespace ECSEngine