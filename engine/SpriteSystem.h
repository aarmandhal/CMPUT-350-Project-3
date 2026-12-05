#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include "EntityManager.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"

namespace ECSEngine {

template <typename... Components>
class SpriteSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }

    // Keep drawing the game while paused.
    bool RunsWhenPaused() const override {
        return true;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {

        auto& entities = scene->GetEntityManager();
        auto& sprites = engine->GetSpriteManager();
        auto& windowManager = scene->GetWindowManager();
        auto window = windowManager.GetWindow();

        // Information needed to draw each sprite.
        struct DrawItem {
            SpriteID spriteID;
            Rect bounds;
            int layer;
            std::string shader;
            sf::Color tint;
        };

        std::vector<DrawItem> items;

        // Find all entities with sprites.
        for (const auto& entity : entities) {
            EntityID id = entity.GetID();

            if (!entities.template HasComponent<SpriteComponent>(id) ||
                !entities.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            auto& component =
                entities.template GetComponent<SpriteComponent>(id);

            auto& location =
                entities.template GetComponent<LocationComponent>(id);

            SpriteID spriteID = component.textureID;

            // Update animated sprites.
            if (!component.frames.empty()) {

                // Do not advance animation while paused.
                if (!scene->IsPaused() && component.frameTime > 0.0f) {

                    component.elapsed += engine->GetDeltaTime();

                    if (component.elapsed >= component.frameTime) {
                        component.elapsed -= component.frameTime;

                        if (component.frame + 1 < component.frames.size()) {
                            component.frame++;
                        } else if (component.loop) {
                            component.frame = 0;
                        }
                    }
                }

                if (component.frame >= component.frames.size()) {
                    component.frame = 0;
                }

                spriteID = component.frames[component.frame];
            }

            // Calculate the sprite position.
            Rect bounds = component.bounds;

            bounds.topLeft.x += location.loc.x;
            bounds.topLeft.y += location.loc.y;

            // Apply parallax based on the drawing layer.
            if (component.worldSpace) {
                bounds = windowManager.WorldToWindow(
                    bounds, component.layer
                );
            }

            items.push_back({
                spriteID,
                bounds,
                component.layer,
                component.shader,
                component.tint
            });
        }

        // Draw lower layers first.
        std::stable_sort(
            items.begin(),
            items.end(),
            [](const DrawItem& a, const DrawItem& b) {
                return a.layer < b.layer;
            }
        );

        // Vertex array for the current batch.
        sf::VertexArray vertices(sf::PrimitiveType::Triangles);

        std::string batchShader;
        int batchLayer = 128;

        // Draw one batch with its texture and shader.
        auto drawBatch = [&]() {

            if (vertices.getVertexCount() == 0) {
                return;
            }

            sf::RenderStates states;
            states.texture = &sprites.GetTexture();

            if (!batchShader.empty()) {

                sf::Shader* shader =
                    scene->GetShaderManager().GetShader(batchShader);

                if (shader != nullptr) {
                    shader->setUniform(
                        "texture",
                        sf::Shader::CurrentTexture
                    );

                    shader->setUniform(
                        "time",
                        engine->GetTime()
                    );

                    states.shader = shader;
                }
            }

            window->draw(vertices, states);
        };

        // Build the vertex arrays.
        for (const auto& item : items) {

            // Draw the previous batch if layer or shader changes.
            if (vertices.getVertexCount() > 0 &&
                (item.layer != batchLayer ||
                 item.shader != batchShader)) {

                drawBatch();
                vertices.clear();
            }

            batchLayer = item.layer;
            batchShader = item.shader;

            const auto& sprite = sprites.GetSprite(item.spriteID);
            const auto& textureRect = sprite.getTextureRect();

            // Sprite position on screen.
            float x1 = item.bounds.topLeft.x;
            float y1 = item.bounds.topLeft.y;

            float x2 = x1 + item.bounds.width;
            float y2 = y1 + item.bounds.height;

            // Sprite coordinates inside the shared texture atlas.
            float u1 = static_cast<float>(textureRect.position.x);
            float v1 = static_cast<float>(textureRect.position.y);

            float u2 = u1 + static_cast<float>(textureRect.size.x);
            float v2 = v1 + static_cast<float>(textureRect.size.y);

            // First triangle.
            vertices.append({{x1, y1}, item.tint, {u1, v1}});
            vertices.append({{x2, y1}, item.tint, {u2, v1}});
            vertices.append({{x1, y2}, item.tint, {u1, v2}});

            // Second triangle.
            vertices.append({{x1, y2}, item.tint, {u1, v2}});
            vertices.append({{x2, y1}, item.tint, {u2, v1}});
            vertices.append({{x2, y2}, item.tint, {u2, v2}});
        }

        // Draw the last batch.
        drawBatch();

        return kContinue;
    }
};

}  // namespace ECSEngine