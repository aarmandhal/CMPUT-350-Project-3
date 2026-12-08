#include <iostream>
#include <string>

#include "GameTypes.h"
#include "scenes/MenuScene.h"

std::string gResourcePath = "../assets/";

int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    Engine engine(1024, 768, "The Lost Relic");

    // register sounds for player actions
    auto& sounds = engine.GetSoundManager();
    sounds.RegisterSound(gResourcePath + "sfx_jump.ogg", "jump");
    sounds.RegisterSound(gResourcePath + "footstep_snow_001.ogg", "wall");
    sounds.RegisterSound(gResourcePath + "footstep_grass_003.ogg", "land");
    sounds.RegisterSound(gResourcePath + "sfx_gem.ogg", "collect");

    // start on the main menu, play pushes the game on top of it
    engine.AddScene(BuildMenuScene(engine));
    engine.Run();
    return 0;
}
