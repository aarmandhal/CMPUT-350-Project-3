#include "VictoryScene.h"

#include <memory>

#include "MenuScene.h"
#include "SpriteSystem.h"
#include "systems/MenuSystem.h"

ScenePtr BuildVictoryScene(EngineV& engine) {
    ScenePtr scene = engine.MakeScene();
    scene->SetDrawsWhenCovered(false);

    auto& sprites = engine.GetSpriteManager();
    const std::string temple = gResourcePath + "temple/tile_temple.png";

    // a whole picture from the ui folder
    auto ui = [&](const std::string& file, float w, float h) {
        return sprites.RegisterTexture(gResourcePath + "ui/" + file, ScreenRect(0, 0, w, h));
    };

    ECSEngine::SpriteID stone = sprites.RegisterTexture(temple, ScreenRect(0, 24, 192, 104));
    ECSEngine::SpriteID pedestal = sprites.RegisterTexture(temple, ScreenRect(0, 24, 96, 32));
    ECSEngine::SpriteID torch = sprites.RegisterTexture(temple, ScreenRect(164, 184, 20, 40));
    ECSEngine::SpriteID vine = sprites.RegisterTexture(temple, ScreenRect(400, 144, 48, 80));

    // the last chest frame: fully open
    ECSEngine::SpriteID chest = sprites.RegisterTexture(gResourcePath + "temple/chest/chest_04.png",
                                                        ScreenRect(0, 0, 48, 32));

    ECSEngine::SpriteID vaultTint = ui("vault_tint.png", 8, 8);
    ECSEngine::SpriteID rays = ui("rays.png", 225, 225);
    ECSEngine::SpriteID halo = ui("halo.png", 160, 160);
    ECSEngine::SpriteID doorGlow = ui("door_glow.png", 105, 105);
    ECSEngine::SpriteID torchGlow = ui("torch_glow.png", 45, 45);
    ECSEngine::SpriteID goldMound = ui("gold_mound.png", 48, 32);
    ECSEngine::SpriteID sparkle = ui("sparkle.png", 16, 16);
    ECSEngine::SpriteID relicFound = ui("relic_found.png", 760, 150);
    ECSEngine::SpriteID subtitle = ui("victory_subtitle.png", 760, 64);
    ECSEngine::SpriteID playAgain = ui("play_again.png", 360, 76);
    ECSEngine::SpriteID playAgainSelected = ui("play_again_selected.png", 360, 76);
    ECSEngine::SpriteID menuWide = ui("menu_wide.png", 360, 76);
    ECSEngine::SpriteID menuWideSelected = ui("menu_wide_selected.png", 360, 76);

    auto size = engine.GetWindowManager().GetWindow()->getSize();
    float w = static_cast<float>(size.x);
    float h = static_cast<float>(size.y);
    float cx = w / 2;

    // stone wall tiled over the whole window
    for (float y = -40.f; y < h; y += 208.f) {
        for (float x = -60.f; x < w; x += 384.f) {
            AddScreenSprite(*scene, "stone", stone, ScreenRect(x, y, 384, 208), 0);
        }
    }

    // light spreading out from behind the chest
    AddScreenSprite(*scene, "vault_tint", vaultTint, ScreenRect(0, 0, w, h), 1);
    AddScreenSprite(*scene, "rays", rays, ScreenRect(cx - 700, 390 - 700, 1400, 1400), 2);
    AddScreenSprite(*scene, "door_glow", doorGlow, ScreenRect(cx - 300, 100, 600, 600), 3);
    AddScreenSprite(*scene, "halo", halo, ScreenRect(cx - 320, 80, 640, 640), 4);

    // a torch near each edge of the window
    for (float x : {110.f, w - 170}) {
        AddScreenSprite(*scene, "torch_glow", torchGlow, ScreenRect(x - 60, 220, 180, 180), 5);
        AddScreenSprite(*scene, "torch", torch, ScreenRect(x, 300, 60, 120), 6);
    }

    AddScreenSprite(*scene, "vine", vine, ScreenRect(40, 0, 144, 240), 6);
    AddScreenSprite(*scene, "vine", vine, ScreenRect(w - 184, 0, 144, 240), 6);

    // the open chest on its pedestal, with the gold drawn over it
    AddScreenSprite(*scene, "pedestal", pedestal, ScreenRect(cx - 144, 470, 288, 96), 7);
    AddScreenSprite(*scene, "chest", chest, ScreenRect(cx - 144, 282, 288, 192), 8);
    AddScreenSprite(*scene, "gold_mound", goldMound, ScreenRect(cx - 144, 282, 288, 192), 9);

    // sparkles around the chest: offset from the center, then y
    const float sparkleSpots[10][2] = {{-190, 270}, {160, 250}, {-120, 330}, {210, 360},
                                       {-230, 420}, {120, 300}, {-60, 250},  {60, 410},
                                       {240, 440},  {-170, 460}};
    for (const auto& spot : sparkleSpots) {
        AddScreenSprite(*scene, "sparkle", sparkle, ScreenRect(cx + spot[0], spot[1], 32, 32), 9);
    }

    AddScreenSprite(*scene, "relic_found", relicFound, ScreenRect(cx - 380, 40, 760, 150), 10);
    AddScreenSprite(*scene, "subtitle", subtitle, ScreenRect(cx - 380, 170, 760, 64), 10);
    AddMenuOptions(*scene, MenuComponent::Kind::Victory, {playAgain, menuWide},
                   {playAgainSelected, menuWideSelected}, cx, 610, 64, 360, 76, 10);

    auto& systems = scene->GetSystemManager();
    systems.AddSystem(std::make_unique<MenuSystem>());
    systems.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());  // always last
    return scene;
}