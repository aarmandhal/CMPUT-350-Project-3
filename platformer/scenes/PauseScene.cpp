#include "PauseScene.h"

#include <memory>

#include "MenuScene.h"
#include "SpriteSystem.h"
#include "systems/MenuSystem.h"

ScenePtr BuildPauseScene(EngineV& engine) {
    ScenePtr scene = engine.MakeScene();
    scene->SetDrawsWhenCovered(false);

    auto& sprites = engine.GetSpriteManager();

    // a whole picture from the ui folder
    auto ui = [&](const std::string& file, float w, float h) {
        return sprites.RegisterTexture(gResourcePath + "ui/" + file, ScreenRect(0, 0, w, h));
    };

    ECSEngine::SpriteID door = sprites.RegisterTexture(gResourcePath + "temple/tile_temple.png",
                                                       ScreenRect(0, 128, 96, 128));
    ECSEngine::SpriteID dim = ui("dim.png", 8, 8);
    ECSEngine::SpriteID doorShade = ui("door_shade.png", 8, 8);
    ECSEngine::SpriteID doorGlow = ui("door_glow.png", 105, 105);
    ECSEngine::SpriteID paused = ui("paused.png", 480, 150);
    ECSEngine::SpriteID resume = ui("resume.png", 320, 76);
    ECSEngine::SpriteID resumeSelected = ui("resume_selected.png", 320, 76);
    ECSEngine::SpriteID menu = ui("menu.png", 320, 76);
    ECSEngine::SpriteID menuSelected = ui("menu_selected.png", 320, 76);

    auto size = engine.GetWindowManager().GetWindow()->getSize();
    float w = static_cast<float>(size.x);
    float h = static_cast<float>(size.y);
    float cx = w / 2;

    AddScreenSprite(*scene, "dim", dim, ScreenRect(0, 0, w, h), 0);
    AddScreenSprite(*scene, "door_glow", doorGlow, ScreenRect(cx - 300, 160, 600, 600), 1);
    AddScreenSprite(*scene, "door", door, ScreenRect(cx - 192, 260, 384, 512), 2);
    AddScreenSprite(*scene, "door_shade", doorShade, ScreenRect(cx - 112, 340, 224, 392), 3);
    AddScreenSprite(*scene, "paused", paused, ScreenRect(cx - 240, 75, 480, 150), 4);
    AddMenuOptions(*scene, MenuComponent::Kind::Pause, {resume, menu},
                   {resumeSelected, menuSelected}, cx, 460, 64, 320, 76, 4);

    auto& systems = scene->GetSystemManager();
    systems.AddSystem(std::make_unique<MenuSystem>());
    systems.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());  // always last
    return scene;
}