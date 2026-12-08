#pragma once

#include <string>

#include "GameTypes.h"
#include "scenes/GameScene.h"

// moves the selection in a menu and acts on the chosen option
class MenuSystem : public ECSEngine::System<COMPONENTS> {
public:
    const std::string& GetName() const override {
        static std::string name("MenuSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(EngineV* engine, Scene* scene) override {
        using Scan = sf::Keyboard::Scancode;
        auto& entities = scene->GetEntityManager();

        for (auto& entity : entities) {
            ECSEngine::EntityID id = entity.GetID();
            if (!entities.HasComponent<MenuComponent>(id)) continue;

            auto& menu = entities.GetComponent<MenuComponent>(id);
            std::size_t n = menu.options.size();
            if (n == 0) continue;

            // move the selection, wrapping around at both ends
            if (engine->WasKeyPressed(Scan::Up) || engine->WasKeyPressed(Scan::W)) {
                menu.selected = (menu.selected + n - 1) % n;
            }
            if (engine->WasKeyPressed(Scan::Down) || engine->WasKeyPressed(Scan::S)) {
                menu.selected = (menu.selected + 1) % n;
            }

            // show the highlighted picture on the selected option only
            for (std::size_t i = 0; i < n; i++) {
                entities.GetComponent<ECSEngine::SpriteComponent>(menu.options[i]).textureID =
                    (i == menu.selected) ? menu.selectedSprites[i] : menu.normalSprites[i];
            }

            // Escape closes the pause menu
            if (menu.kind == MenuComponent::Kind::Pause && engine->WasKeyPressed(Scan::Escape)) {
                return ECSEngine::kExit;
            }

            if (!engine->WasKeyPressed(Scan::Enter) && !engine->WasKeyPressed(Scan::Space)) {
                continue;
            }

            if (menu.kind == MenuComponent::Kind::Main) {
                if (menu.selected == 0) {  // Play
                    engine->AddScene(BuildGameScene(*engine));
                    return ECSEngine::kContinue;
                }
                return ECSEngine::kExit;  // Quit
            }

            if (menu.kind == MenuComponent::Kind::Victory) {
                // remove the victory screen and the finished game underneath it
                engine->RequestPopScene(2);
                if (menu.selected == 0) {  // Play Again: pops happen first, then this push
                    engine->AddScene(BuildGameScene(*engine));
                }
                return ECSEngine::kContinue;  // Menu: only the pop
            }

            // pause menu
            if (menu.selected == 0) return ECSEngine::kExit;  // Resume
            engine->RequestPopScene(2);                       // Menu: pop pause + game
            return ECSEngine::kContinue;
        }
        return ECSEngine::kContinue;
    }
};