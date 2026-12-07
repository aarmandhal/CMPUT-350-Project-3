#include "MenuScene.h"

#include <memory>

#include "SpriteSystem.h"
#include "systems/MenuSystem.h"

ECSEngine::EntityID AddScreenSprite(Scene& scene, const std::string& name,
                                    ECSEngine::SpriteID sprite, const ECSEngine::Rect& where,
                                    int layer) {
    auto& entities = scene.GetEntityManager();
    ECSEngine::EntityID id = entities.CreateEntity(name);

    ECSEngine::LocationComponent location{};
    location.loc = where.topLeft;
    entities.AddComponent(id, location);

    ECSEngine::SpriteComponent spriteComponent{};
    spriteComponent.textureID = sprite;
    spriteComponent.bounds = {{0, 0}, where.width, where.height};
    spriteComponent.worldSpace = false;
    spriteComponent.layer = layer;
    entities.AddComponent(id, spriteComponent);

    return id;
}

void AddMenuOptions(Scene& scene, MenuComponent::Kind kind,
                    const std::vector<ECSEngine::SpriteID>& normal,
                    const std::vector<ECSEngine::SpriteID>& selected, float centerX, float firstY,
                    float gap, float width, float height, int layer) {
    MenuComponent menu{};
    menu.kind = kind;
    menu.normalSprites = normal;
    menu.selectedSprites = selected;

    // the first option starts out selected
    for (std::size_t i = 0; i < normal.size(); i++) {
        float top = firstY + gap * static_cast<float>(i) - height / 2;
        ECSEngine::SpriteID picture = (i == 0) ? selected[i] : normal[i];
        menu.options.push_back(AddScreenSprite(
            scene, "option", picture, ScreenRect(centerX - width / 2, top, width, height), layer));
    }

    auto& entities = scene.GetEntityManager();
    ECSEngine::EntityID id = entities.CreateEntity("menu");
    entities.AddComponent(id, menu);
}

ScenePtr BuildMenuScene(EngineV& engine) {
    ScenePtr scene = engine.MakeScene();
    scene->SetDrawsWhenCovered(false);

    auto& sprites = engine.GetSpriteManager();
    const std::string temple = gResourcePath + "temple/tile_temple.png";

    // a whole picture from the ui folder
    auto ui = [&](const std::string& file, float w, float h) {
        return sprites.RegisterTexture(gResourcePath + "ui/" + file, ScreenRect(0, 0, w, h));
    };

    ECSEngine::SpriteID stone = sprites.RegisterTexture(temple, ScreenRect(0, 24, 192, 104));
    ECSEngine::SpriteID door = sprites.RegisterTexture(temple, ScreenRect(0, 128, 96, 128));
    ECSEngine::SpriteID torch = sprites.RegisterTexture(temple, ScreenRect(164, 184, 20, 40));
    ECSEngine::SpriteID vine = sprites.RegisterTexture(temple, ScreenRect(400, 144, 48, 80));

    ECSEngine::SpriteID wallTint = ui("wall_tint.png", 8, 8);
    ECSEngine::SpriteID doorShade = ui("door_shade.png", 8, 8);
    ECSEngine::SpriteID doorGlow = ui("door_glow.png", 105, 105);
    ECSEngine::SpriteID torchGlow = ui("torch_glow.png", 45, 45);
    ECSEngine::SpriteID title = ui("title.png", 980, 150);
    ECSEngine::SpriteID subtitle = ui("subtitle.png", 760, 70);
    ECSEngine::SpriteID play = ui("play.png", 360, 84);
    ECSEngine::SpriteID playSelected = ui("play_selected.png", 360, 84);
    ECSEngine::SpriteID quit = ui("quit.png", 360, 84);
    ECSEngine::SpriteID quitSelected = ui("quit_selected.png", 360, 84);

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

    AddScreenSprite(*scene, "wall_tint", wallTint, ScreenRect(0, 0, w, h), 1);
    AddScreenSprite(*scene, "door_glow", doorGlow, ScreenRect(cx - 420, 50, 840, 840), 2);
    AddScreenSprite(*scene, "door", door, ScreenRect(cx - 240, h - 600, 480, 640), 3);
    AddScreenSprite(*scene, "door_shade", doorShade, ScreenRect(cx - 140, 330, 280, h - 330), 4);

    // a torch on each side of the door
    for (float tx : {cx - 330.f, cx + 270.f}) {
        AddScreenSprite(*scene, "torch_glow", torchGlow, ScreenRect(tx - 60, 320, 180, 180), 5);
        AddScreenSprite(*scene, "torch", torch, ScreenRect(tx, 400, 60, 120), 6);
    }

    AddScreenSprite(*scene, "vine", vine, ScreenRect(60, 0, 144, 240), 7);
    AddScreenSprite(*scene, "vine", vine, ScreenRect(w - 204, 0, 144, 240), 7);

    AddScreenSprite(*scene, "title", title, ScreenRect(cx - 490, 45, 980, 150), 8);
    AddScreenSprite(*scene, "subtitle", subtitle, ScreenRect(cx - 380, 177, 760, 70), 8);
    AddMenuOptions(*scene, MenuComponent::Kind::Main, {play, quit}, {playSelected, quitSelected},
                   cx, 470, 70, 360, 84, 8);

    auto& systems = scene->GetSystemManager();
    systems.AddSystem(std::make_unique<MenuSystem>());
    systems.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());  // always last
    return scene;
}