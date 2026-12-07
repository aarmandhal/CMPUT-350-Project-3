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

    // still render sprites when game is paused
    bool RunsWhenPaused() const override {
        return true;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {

        auto& entities = scene->GetEntityManager();
        auto& sprites = engine->GetSpriteManager();
        auto& windowManager = scene->GetWindowManager();
        auto window = windowManager.GetWindow();

        // keep sprite data needed for rendering
        struct DrawItem {
            SpriteID spriteID;
            Rect bounds;
            int layer;
            std::string shader;
            sf::Color tint;
            bool flipX;
        };

        std::vector<DrawItem> items;

        // go through entities and check for sprites
        for (const auto& entity : entities) {
            EntityID id = entity.GetID();

            if (!entities.template HasComponent<SpriteComponent>(id) ||
                !entities.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            auto& component = entities.template GetComponent<SpriteComponent>(id);

            auto& location = entities.template GetComponent<LocationComponent>(id);

            SpriteID spriteID = component.textureID;

            // handle frames for animated sprites
            if (!component.frames.empty()) {

                // keep current frame if game is paused
                if (!scene->IsPaused() && component.frameTime > 0.0f) {

                    component.elapsed += engine->GetDeltaTime();

                    if (component.elapsed >= component.frameTime) {
                        component.elapsed -= component.frameTime;

                        if (component.frame + 1 < component.frames.size()) {
                            component.frame++;
                        } 
                        
                        else if (component.loop) {
                            component.frame = 0;
                        }
                    }
                }

                if (component.frame >= component.frames.size()) {
                    component.frame = 0;
                }

                spriteID = component.frames[component.frame];
            }

            // use entity location to position sprite
            Rect bounds = component.bounds;

            bounds.topLeft.x += location.loc.x;
            bounds.topLeft.y += location.loc.y;

            // change screen position based on layer
            if (component.worldSpace) {
                bounds = windowManager.WorldToWindow(bounds, component.layer);
            }

            items.push_back({
                spriteID,
                bounds,
                component.layer,
                component.shader,
                component.tint, 
                component.flipX,
            });
        }

        // sort sprites so back ones render first
        std::stable_sort(
            items.begin(),
            items.end(),
            [](const DrawItem& a, const DrawItem& b) {
                return a.layer < b.layer;
            }
        );

        // store triangles for current group of sprites
        sf::VertexArray vertices(sf::PrimitiveType::Triangles);

        std::string batchShader;
        int batchLayer = 128;

        // send group of sprites to window
        auto drawBatch = [&]() {

            if (vertices.getVertexCount() == 0) {
                return;
            }

            sf::RenderStates states;
            states.texture = &sprites.GetTexture();

            if (!batchShader.empty()) {

                sf::Shader* shader = scene->GetShaderManager().GetShader(batchShader);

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

        // add sprite triangles to vertex array
        for (const auto& item : items) {

            // finish current group before switching layers or shaders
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

            // get corners of sprite on screen
            float x1 = item.bounds.topLeft.x;
            float y1 = item.bounds.topLeft.y;

            float x2 = x1 + item.bounds.width;
            float y2 = y1 + item.bounds.height;

            // find sprite area in atlas texture
            float u1 = static_cast<float>(textureRect.position.x);
            float v1 = static_cast<float>(textureRect.position.y);

            float u2 = u1 + static_cast<float>(textureRect.size.x);
            float v2 = v1 + static_cast<float>(textureRect.size.y);

            // flip texture when player faces left
            if (item.flipX) {
                std::swap(u1, u2);
            }

            // make first half of sprite
            vertices.append({{x1, y1}, item.tint, {u1, v1}});
            vertices.append({{x2, y1}, item.tint, {u2, v1}});
            vertices.append({{x1, y2}, item.tint, {u1, v2}});

            // make other half of sprite
            vertices.append({{x1, y2}, item.tint, {u1, v2}});
            vertices.append({{x2, y1}, item.tint, {u2, v1}});
            vertices.append({{x2, y2}, item.tint, {u2, v2}});
        }

        // draw last batch
        drawBatch();

        return kContinue;
    }
};

}  // namespace ECSEngine