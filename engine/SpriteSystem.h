#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include <SFML/Graphics/RenderStates.hpp>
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

    // keeps drawing while the scene is paused, so a paused game stays visible under a pause menu
    bool RunsWhenPaused() const override { return true; }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& entities = scene->GetEntityManager();
        auto& sprites = engine->GetSpriteManager();
        auto& windowManager = scene->GetWindowManager();
        auto window = windowManager.GetWindow();

        // Store the information needed to draw each sprite.
        struct DrawItem {
            SpriteID spriteID;
            Rect bounds;
            int layer;
        };

        std::vector<DrawItem> items;

        for (const auto& entity : entities) {
            EntityID id = entity.GetID();

            if (!entities.template HasComponent<SpriteComponent>(id) ||
                !entities.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            auto& component = entities.template GetComponent<SpriteComponent>(id);
            auto& location = entities.template GetComponent<LocationComponent>(id);

            SpriteID spriteID = component.textureID;

            // Update animated sprites.
            if (!component.frames.empty()) {
                if (component.frameTime > 0.0f) {
                    component.elapsed += 1.0f / 60.0f;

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

            // Calculate the position of the sprite.
            Rect bounds = component.bounds;
            bounds.topLeft.x += location.loc.x;
            bounds.topLeft.y += location.loc.y;

            if (component.worldSpace) {
                bounds = windowManager.WorldToWindow(bounds);
            }

            items.push_back({spriteID, bounds, component.layer});
        }

        // Lower layers are drawn first.
        std::stable_sort(
            items.begin(), items.end(),
            [](const DrawItem& a, const DrawItem& b) {
                return a.layer < b.layer;
            }
        );

        // All sprites use the same texture atlas.
        sf::VertexArray vertices(sf::PrimitiveType::Triangles);

        for (const auto& item : items) {
            const auto& sprite = sprites.GetSprite(item.spriteID);
            const auto& textureRect = sprite.getTextureRect();

            // Position on the screen.
            float x1 = item.bounds.topLeft.x;
            float y1 = item.bounds.topLeft.y;
            float x2 = x1 + item.bounds.width;
            float y2 = y1 + item.bounds.height;

            // Position inside the texture atlas.
            float u1 = static_cast<float>(textureRect.position.x);
            float v1 = static_cast<float>(textureRect.position.y);
            float u2 = u1 + static_cast<float>(textureRect.size.x);
            float v2 = v1 + static_cast<float>(textureRect.size.y);

            // First triangle.
            vertices.append({{x1, y1}, sf::Color::White, {u1, v1}});
            vertices.append({{x2, y1}, sf::Color::White, {u2, v1}});
            vertices.append({{x1, y2}, sf::Color::White, {u1, v2}});

            // Second triangle.
            vertices.append({{x1, y2}, sf::Color::White, {u1, v2}});
            vertices.append({{x2, y1}, sf::Color::White, {u2, v1}});
            vertices.append({{x2, y2}, sf::Color::White, {u2, v2}});
        }

        // Draw the entire vertex array using one texture.
        sf::RenderStates states;
        states.texture = &sprites.GetTexture();

        if (vertices.getVertexCount() > 0) {
            window->draw(vertices, states);
        }

        return kContinue;
    }
};

}  // namespace ECSEngine