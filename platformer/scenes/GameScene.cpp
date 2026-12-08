#include "GameScene.h"

#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "CameraSystem.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "GravitySystem.h"
#include "InputSystem.h"
#include "MathUtil.h"
#include "MovementSystem.h"
#include "MovingHazardSystem.h"
#include "ParticleSystem.h"
#include "SpawnSystem.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"
#include "systems/KeyCollectionSystem.h"
#include "systems/PauseTriggerSystem.h"
#include "systems/PlayerAnimationSystem.h"
#include "systems/TreasureSystem.h"
#include "systems/VictoryTriggerSystem.h"

void LoadMap(Scene& scene, ECSEngine::SpriteManager& sprites, const std::string& path,
             const std::string& file, int layer) {
    std::ifstream mapFile(path + file);

    if (!mapFile.is_open()) {
        throw std::runtime_error("Failed to open map: " + path + file);
    }

    auto& entities = scene.GetEntityManager();

    // store the sprite and collision data for each tile type
    struct TileInfo {
        ECSEngine::SpriteID spriteID;
        ECSEngine::Rect collisionBounds;
        bool hasCollision;
    };

    std::unordered_map<char, TileInfo> dictionary;

    std::string line;
    std::string word;
    int dictionaryType;

    std::getline(mapFile, line);
    std::istringstream firstLine(line);

    // read the first line of the map file to determine the dictionary type
    firstLine >> word >> dictionaryType;

    // only the two supported map formats are valid
    if (word != "dictionary" || (dictionaryType != 1 && dictionaryType != 2)) {
        throw std::runtime_error("Invalid map dictionary");
    }

    // read tile dictionary until the map header is reached
    while (std::getline(mapFile, line)) {
        if (line.empty()) {
            continue;
        }

        // map header marks the end of the tile dictionary
        if (line.find("map origin") == 0) {
            break;
        }

        // parse title dictionary line
        std::istringstream tileLine(line);

        char symbol;
        std::string textureFile;
        float x, y, width, height;

        // read tile symbol, texture file and source rectangle from dictionay line
        tileLine >> symbol >> textureFile >> x >> y >> width >> height;

        ECSEngine::Rect sourceRect = {{x, y}, width, height};

        // register tile texture with the sprite manager and get the ID
        auto spriteID = sprites.RegisterTexture(path + textureFile, sourceRect);

        TileInfo tile{};
        tile.spriteID = spriteID;
        tile.hasCollision = (dictionaryType == 2);

        // only gameplay tiles include collision bounds
        if (tile.hasCollision) {
            float boxX, boxY, boxWidth, boxHeight;

            tileLine >> boxX >> boxY >> boxWidth >> boxHeight;

            tile.collisionBounds = {{boxX, boxY}, boxWidth, boxHeight};
        }

        dictionary[symbol] = tile;
    }

    std::istringstream mapSettings(line);

    std::string mapWord, originWord, tileWord, sizeWord;
    float originX, originY, tileWidth, tileHeight;
    int gridWidth, gridHeight;

    // read map settings from the map header line
    mapSettings >> mapWord >> originWord >> originX >> originY >> tileWord >> tileWidth >>
        tileHeight >> sizeWord >> gridWidth >> gridHeight;

    // validate map settings
    // check whether the map settings from world and sky are valid before creating the map entities
    if (mapWord != "map" || originWord != "origin" || tileWord != "tile" || sizeWord != "size" ||
        tileWidth <= 0 || tileHeight <= 0 || gridWidth <= 0 || gridHeight <= 0) {
        throw std::runtime_error("Invalid map settings");
    }

    // loop responsible for converting the map file into entities with components
    for (int row = 0; row < gridHeight; row++) {
        // read each row of the map and check its length
        if (!std::getline(mapFile, line) || line.size() != static_cast<size_t>(gridWidth)) {
            throw std::runtime_error("Invalid map row");
        }

        // loop through each column of the map
        // processes each char in the current row
        for (int col = 0; col < gridWidth; col++) {
            char symbol = line[col];

            // empty tiles do not need entities
            if (symbol == '.') {
                continue;
            }

            // find the tile info for the current symbol
            auto tile = dictionary.find(symbol);
            if (tile == dictionary.end()) {
                throw std::runtime_error("Unknown map tile");
            }

            // convert grid coordinates to world coordinates
            float tileX = originX + col * tileWidth;
            float tileY = originY + row * tileHeight;

            // create an ECS for the tile
            ECSEngine::EntityID id = entities.CreateEntity(std::string(1, symbol));

            // give the tile a location component
            ECSEngine::LocationComponent location;
            location.loc = {tileX, tileY};
            entities.AddComponent(id, location);

            // give the tile a sprite component
            ECSEngine::SpriteComponent sprite;
            sprite.textureID = tile->second.spriteID;
            sprite.bounds = {{0, 0}, tileWidth, tileHeight};
            sprite.worldSpace = true;
            sprite.layer = layer;

            // add the sprite component to the entity
            entities.AddComponent(id, sprite);

            // background tiles have no collision components
            // add collision component to the entity only if the tile has collision bounds
            if (tile->second.hasCollision) {
                ECSEngine::CollisionComponent collision{};

                collision.staticEntity = true;
                collision.doesDamage = (symbol == 'x');
                collision.collisionBox = tile->second.collisionBounds;

                // initialize the previous collision box in world coordinates for collision
                // detection
                collision.previousCollisionBox = {{tileX + collision.collisionBox.topLeft.x,
                                                   tileY + collision.collisionBox.topLeft.y},
                                                  collision.collisionBox.width,
                                                  collision.collisionBox.height};

                entities.AddComponent(id, collision);
            }

            // spawner behavior is added if the tile symbole is S
            if (symbol == 'S') {
                ECSEngine::SpawnComponent spawn{};

                spawn.entityID = id;
                spawn.spawnType = "star";
                spawn.totalSpawns = 0;

                entities.AddComponent(id, spawn);
            }
        }
    }
}

ScenePtr BuildGameScene(EngineV& engine) {
    ScenePtr scene = engine.MakeScene();
    scene->SetDrawsWhenCovered(true);

    // load temple shaders
    scene->GetShaderManager().RegisterShader(gResourcePath + "temple/key_glow.frag", "key_glow");

    scene->GetShaderManager().RegisterShader(gResourcePath + "temple/torch_flicker.frag",
                                             "torch_flicker");

    // Load maps
    // get sprite and entity managers
    auto& sprites = engine.GetSpriteManager();
    auto& entities = scene->GetEntityManager();

    // register player, star and digit sprites
    ECSEngine::SpriteID playerSprite =
        sprites.RegisterTexture(gResourcePath + "temple/explorer_animations.png", {{0, 0}, 64, 64});
    ECSEngine::SpriteID starSprite = sprites.RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png", {{640, 320}, 64, 64});
    ECSEngine::SpriteID digitSprites[10];

    // load the digit sprites
    for (int i = 0; i < 10; i++) {
        digitSprites[i] = sprites.RegisterTexture(gResourcePath + "spritesheet-tiles-default.png",
                                                  {{832.0f, 832.0f - i * 64.0f}, 64.0f, 64.0f});
    }

    // sky background
    LoadMap(*scene, sprites, gResourcePath, "temple_sky.map", 96);

    // far trees
    LoadMap(*scene, sprites, gResourcePath, "temple_far_trees.map", 104);

    // middle trees
    LoadMap(*scene, sprites, gResourcePath, "temple_mid_trees.map", 110);

    // vines hanging between the closer trees
    LoadMap(*scene, sprites, gResourcePath, "temple_vines.map", 116);

    // closer trees
    LoadMap(*scene, sprites, gResourcePath, "temple_scenery.map", 116);

    // dark shadow inside the pits so they look deep
    LoadMap(*scene, sprites, gResourcePath, "temple_pits.map", 128);

    // platforms and hazards
    LoadMap(*scene, sprites, gResourcePath, "temple_world.map", 128);

    // grass sits right on the ground so it never floats over pits
    LoadMap(*scene, sprites, gResourcePath, "temple_grass.map", 128);

    // ivy hanging under the temple blocks
    LoadMap(*scene, sprites, gResourcePath, "temple_ivy.map", 128);

    // TODO: test spawner setup once EntityManager iteration is implemented by other group member
    // find the spawner created by the map
    for (const auto& entity : entities) {
        ECSEngine::EntityID id = entity.GetID();

        // only process entities with a spawn component
        if (!entities.HasComponent<ECSEngine::SpawnComponent>(id)) {
            continue;
        }

        // spawner settings
        auto& spawn = entities.GetComponent<ECSEngine::SpawnComponent>(id);

        // set star sprite and spawn timer
        spawn.spawnTextureID = starSprite;
        spawn.timeToNextSpawn = 120;
        spawn.timeBetweenSpawns = 120;
        spawn.totalSpawns = 10;
    }

    // register torch sprite
    ECSEngine::SpriteID torchSprite = sprites.RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png", {{0, 384}, 64, 64});

    // positions for torches across the level
    float torchPositions[] = {448.0f,   4608.0f,  8832.0f,  9280.0f,  12864.0f, 14528.0f, 16768.0f,
                              19072.0f, 20544.0f, 22912.0f, 26240.0f, 26944.0f, 29568.0f, 29824.0f,
                              31296.0f, 34048.0f, 34752.0f, 35840.0f, 36992.0f};

    // create torches
    for (float x : torchPositions) {
        ECSEngine::EntityID torchID = entities.CreateEntity("torch");

        // set torch position
        ECSEngine::LocationComponent torchLocation{};
        torchLocation.loc = {x, 596.0f};
        entities.AddComponent(torchID, torchLocation);

        // set torch sprite and shader
        ECSEngine::SpriteComponent torchComponent{};
        torchComponent.textureID = torchSprite;
        torchComponent.bounds = {{0, 0}, 48, 72};
        torchComponent.worldSpace = true;
        torchComponent.layer = 128;
        torchComponent.shader = "torch_flicker";

        entities.AddComponent(torchID, torchComponent);

        // make the torch release embers
        ECSEngine::EmitterComponent torchEmitter{};

        torchEmitter.spriteID = torchSprite;
        torchEmitter.interval = 0.15f;
        torchEmitter.particleLifetime = 0.8f;

        torchEmitter.velocity = {0.0f, -45.0f};
        torchEmitter.offset = {24.0f, 8.0f};

        torchEmitter.size = 10.0f;
        torchEmitter.layer = 127;
        torchEmitter.tint = sf::Color(255, 165, 60);

        entities.AddComponent(torchID, torchEmitter);
    }

    // register key sprite
    ECSEngine::SpriteID keySprite = sprites.RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png", {{768, 64}, 64, 64});

    // register the chest frames from closed to open
    std::vector<ECSEngine::SpriteID> chestFrames;

    for (int i = 0; i < 5; i++) {
        chestFrames.push_back(sprites.RegisterTexture(
            gResourcePath + "temple/chest/chest_0" + std::to_string(i) + ".png", {{0, 0}, 48, 32}));
    }

    // key and checkpoint positions
    struct KeySpot {
        float x;
        float y;
        float checkpointX;
        float checkpointY;
    };

    KeySpot keySpots[] = {// key 1 sits on top of the jungle staircase
                          {8064.0f, 176.0f, 8704.0f, 560.0f},

                          // key 2 is at the top of the temple climb
                          {18688.0f, 112.0f, 19200.0f, 560.0f},

                          // key 3 is on a high ledge you reach with a wall hop
                          {33632.0f, 48.0f, 33984.0f, 560.0f}};

    // create the three keys
    for (int i = 0; i < 3; i++) {
        ECSEngine::EntityID keyID = entities.CreateEntity("treasure_key");

        // set key position
        ECSEngine::LocationComponent keyLocation{};
        keyLocation.loc = {keySpots[i].x, keySpots[i].y};
        entities.AddComponent(keyID, keyLocation);

        // set key sprite and glow
        ECSEngine::SpriteComponent keyComponent{};
        keyComponent.textureID = keySprite;
        keyComponent.bounds = {{0, 0}, 64, 64};
        keyComponent.worldSpace = true;
        keyComponent.layer = 128;
        keyComponent.shader = "key_glow";

        entities.AddComponent(keyID, keyComponent);

        // set the checkpoint for this key
        ECSEngine::KeyComponent key{};
        key.number = i + 1;
        key.checkpoint = {keySpots[i].checkpointX, keySpots[i].checkpointY};
        entities.AddComponent(keyID, key);

        // make the key release sparkles
        ECSEngine::EmitterComponent keyEmitter{};

        keyEmitter.spriteID = starSprite;
        keyEmitter.interval = 0.07f;
        keyEmitter.particleLifetime = 1.4f;

        keyEmitter.velocity = {0.0f, -45.0f};
        keyEmitter.offset = {32.0f, 12.0f};

        keyEmitter.size = 16.0f;
        keyEmitter.layer = 127;
        keyEmitter.tint = sf::Color(255, 235, 100);

        entities.AddComponent(keyID, keyEmitter);
    }

    // create treasure chest
    ECSEngine::EntityID chestID = entities.CreateEntity("treasure_chest");

    // set chest position
    ECSEngine::LocationComponent chestLocation{};
    chestLocation.loc = {37248.0f, 560.0f};
    entities.AddComponent(chestID, chestLocation);

    // set chest sprite
    ECSEngine::SpriteComponent chestSprite{};
    chestSprite.textureID = chestFrames[0];
    chestSprite.bounds = {{0, 0}, 120, 80};
    chestSprite.worldSpace = true;
    chestSprite.layer = 128;
    entities.AddComponent(chestID, chestSprite);

    // remember whether the treasure is opened
    ECSEngine::TreasureComponent treasure{};
    entities.AddComponent(chestID, treasure);

    // Place player
    ECSEngine::EntityID playerID = entities.CreateEntity("player");

    // set players initial world position
    ECSEngine::LocationComponent playerLocation{};
    playerLocation.loc = {736.0f, 480.0f};
    entities.AddComponent(playerID, playerLocation);

    // set players sprite and bounds
    ECSEngine::SpriteComponent playerSpriteComponent{};
    playerSpriteComponent.textureID = playerSprite;
    playerSpriteComponent.bounds = {{-24, -24}, 96, 96};
    playerSpriteComponent.worldSpace = true;
    playerSpriteComponent.layer = 128;

    // store frames for each animation
    std::vector<ECSEngine::SpriteID> idleFrames;
    std::vector<ECSEngine::SpriteID> runFrames;
    std::vector<ECSEngine::SpriteID> jumpFrames;
    std::vector<ECSEngine::SpriteID> fallFrames;

    // load all explorer frames
    for (int i = 0; i < 20; i++) {
        auto frameID = sprites.RegisterTexture(gResourcePath + "temple/explorer_animations.png",
                                               {{static_cast<float>(i * 64), 0.0f}, 64.0f, 64.0f});

        if (i < 8) {
            idleFrames.push_back(frameID);
        }

        else if (i < 14) {
            runFrames.push_back(frameID);
        }

        else if (i < 18) {
            jumpFrames.push_back(frameID);
        }

        else {
            fallFrames.push_back(frameID);
        }
    }

    // start with idle animation
    playerSpriteComponent.frames = idleFrames;
    playerSpriteComponent.frameTime = 0.12f;

    entities.AddComponent(playerID, playerSpriteComponent);

    // store players velocity so movement system can update the player
    ECSEngine::MovementComponent playerMovement{};
    playerMovement.velocity = {0, 0};
    entities.AddComponent(playerID, playerMovement);

    // apply downward gravity to the player
    ECSEngine::GravityComponent playerGravity{ECSEngine::Point2D(0.0f, 1.0f)};
    entities.AddComponent(playerID, playerGravity);

    ECSEngine::InputComponent playerInput{playerID};
    entities.AddComponent(playerID, playerInput);

    // collision bounds define players physical area in the world
    // players collision behavior
    ECSEngine::CollisionComponent playerCollision{};
    playerCollision.staticEntity = false;
    playerCollision.doesDamage = false;
    playerCollision.collisionBox = {{0, 0}, 48, 48};

    // previous bounds help detect collisions between movement updates
    playerCollision.previousCollisionBox = {playerLocation.loc, 48, 48};

    entities.AddComponent(playerID, playerCollision);

    // save starting location so player can respawn there
    ECSEngine::RespawnComponent playerRespawn{};
    playerRespawn.loc = playerLocation.loc;
    entities.AddComponent(playerID, playerRespawn);

    // display a small key icon on screen
    ECSEngine::EntityID keyIconID = entities.CreateEntity("key_icon");

    ECSEngine::LocationComponent iconLocation{};
    iconLocation.loc = {20.0f, 72.0f};
    entities.AddComponent(keyIconID, iconLocation);

    ECSEngine::SpriteComponent iconSprite{};
    iconSprite.textureID = keySprite;
    iconSprite.bounds = {{0, 0}, 32, 32};
    iconSprite.worldSpace = false;
    iconSprite.layer = 255;
    entities.AddComponent(keyIconID, iconSprite);

    // create the key count digit
    ECSEngine::EntityID keyCounterID = entities.CreateEntity("key_counter");

    ECSEngine::LocationComponent counterLocation{};
    counterLocation.loc = {60.0f, 72.0f};
    entities.AddComponent(keyCounterID, counterLocation);

    ECSEngine::SpriteComponent counterSprite{};
    counterSprite.textureID = digitSprites[0];
    counterSprite.bounds = {{0, 0}, 32, 32};
    counterSprite.worldSpace = false;
    counterSprite.layer = 255;
    entities.AddComponent(keyCounterID, counterSprite);

    ECSEngine::KeyProgressComponent progress{};
    entities.AddComponent(keyCounterID, progress);

    // Setup Camera
    // keep camera settings in a separate entity
    ECSEngine::EntityID cameraID = entities.CreateEntity("camera");
    ECSEngine::CameraComponent camera{};

    // initialize camera at the players starting position
    camera.position = playerLocation.loc;
    camera.worldUnitsPerPixel = 1.25f;

    // allow player to move within the center region before following
    camera.softExclusion = {{220.0f, 0.0f}, 220.0f, 768.0f};

    // keep player within the outer screen boundaries
    camera.hardExclusion = {{102.4f, 0.0f}, 819.2f, 768.0f};

    // smooth camera movement
    camera.speed = 0.1f;

    entities.AddComponent(cameraID, camera);

    // identify which entity the camera should follow
    ECSEngine::CameraFollower follower{};
    follower.entityID = playerID;
    entities.AddComponent(cameraID, follower);

    // disable camera shake until a gameplay event activates it
    ECSEngine::CameraShake shake{};
    shake.frameLimit = 0;
    shake.offset = {0, 0};
    entities.AddComponent(cameraID, shake);

    // synchronize the initial window view with the camera
    scene->GetWindowManager().SetWorldScale(camera.worldUnitsPerPixel);
    scene->GetWindowManager().SetWorldCenter(camera.position);

    // Place test star
    // separate star so wall jumping can be tested
    ECSEngine::EntityID starID = entities.CreateEntity("star");

    ECSEngine::LocationComponent starLocation{};

    // place the test star outside the first wall
    starLocation.loc = {576.0f, 256.0f};

    entities.AddComponent(starID, starLocation);

    // the star graphic registered earlier
    ECSEngine::SpriteComponent starSpriteComponent{};
    starSpriteComponent.textureID = starSprite;

    starSpriteComponent.bounds = {{0, 0}, 32, 32};
    starSpriteComponent.worldSpace = true;
    starSpriteComponent.shader = "key_glow";

    entities.AddComponent(starID, starSpriteComponent);

    // allow the player to collide with the test star
    ECSEngine::CollisionComponent starCollision{};
    starCollision.staticEntity = false;
    starCollision.doesDamage = false;

    // keep collision bounds consistent with the sprite
    starCollision.collisionBox = {{0, 0}, 32, 32};
    starCollision.previousCollisionBox = {starLocation.loc, 32, 32};

    entities.AddComponent(starID, starCollision);

    // allow the movement system to update the star
    ECSEngine::MovementComponent starMovement{};
    entities.AddComponent(starID, starMovement);

    // register the moving spike sprite
    ECSEngine::SpriteID hazardSprite = sprites.RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png", {{1024, 960}, 64, 64});

    // positions and speeds for the moving obstacles
    struct HazardSpot {
        float x;
        float y;
        bool vertical;
        float distance;
        float speed;
        float wave;
    };

    HazardSpot hazardSpots[] = {
        // easy section before the first key
        {1984.0f, 480.0f, true, 100.0f, 50.0f, 0.0f},
        {3456.0f, 570.0f, false, 300.0f, 70.0f, 0.0f},
        {5408.0f, 300.0f, true, 120.0f, 50.0f, 0.0f},
        {7104.0f, 560.0f, false, 200.0f, 80.0f, 30.0f},

        // medium section in the temple
        {10240.0f, 420.0f, false, 350.0f, 80.0f, 40.0f},
        {11176.0f, 320.0f, true, 120.0f, 60.0f, 0.0f},
        {11496.0f, 300.0f, true, 140.0f, 70.0f, 0.0f},
        {12672.0f, 570.0f, false, 200.0f, 100.0f, 0.0f},
        {13120.0f, 560.0f, false, 200.0f, 90.0f, 30.0f},
        {15296.0f, 404.0f, false, 208.0f, 70.0f, 0.0f},
        {16192.0f, 404.0f, false, 208.0f, 80.0f, 0.0f},
        {15144.0f, 250.0f, true, 130.0f, 70.0f, 0.0f},
        {16040.0f, 250.0f, true, 130.0f, 80.0f, 0.0f},
        {18112.0f, 120.0f, true, 120.0f, 80.0f, 0.0f},

        // hard section with tunnel wall shaft dash pillars dash gaps and the last climb
        {22272.0f, 420.0f, false, 350.0f, 110.0f, 40.0f},
        {23304.0f, 200.0f, true, 200.0f, 50.0f, 0.0f},
        {24864.0f, 20.0f, true, 200.0f, 90.0f, 0.0f},
        {25408.0f, 120.0f, false, 200.0f, 100.0f, 60.0f},
        {28416.0f, 380.0f, true, 140.0f, 90.0f, 0.0f},
        {27456.0f, 360.0f, true, 140.0f, 80.0f, 0.0f},
        {31744.0f, 570.0f, false, 300.0f, 110.0f, 0.0f},
        {32192.0f, 540.0f, false, 250.0f, 120.0f, 40.0f},
        {32896.0f, 330.0f, false, 336.0f, 100.0f, 40.0f},

        // calmer treasure room after the third key
        {34944.0f, 570.0f, false, 250.0f, 90.0f, 0.0f},
        {35784.0f, 540.0f, false, 250.0f, 90.0f, 40.0f}};

    // create the moving obstacles
    for (const auto& spot : hazardSpots) {
        ECSEngine::EntityID id = entities.CreateEntity("moving_hazard");

        // set starting position
        ECSEngine::LocationComponent location{};
        location.loc = {spot.x, spot.y};
        entities.AddComponent(id, location);

        // set sprite
        ECSEngine::SpriteComponent sprite{};
        sprite.textureID = hazardSprite;
        sprite.bounds = {{0, 0}, 48, 48};
        sprite.worldSpace = true;
        sprite.layer = 128;
        entities.AddComponent(id, sprite);

        // set movement limits
        ECSEngine::MovingHazardComponent hazard{};
        hazard.vertical = spot.vertical;
        hazard.speed = spot.speed;

        if (spot.vertical) {
            hazard.minPosition = spot.y;
            hazard.maxPosition = spot.y + spot.distance;
        }

        else {
            hazard.minPosition = spot.x;
            hazard.maxPosition = spot.x + spot.distance;
            hazard.waveHeight = spot.wave;
            hazard.baseY = spot.y;
        }

        entities.AddComponent(id, hazard);

        // make the obstacle damage the player
        ECSEngine::CollisionComponent collision{};
        collision.staticEntity = true;
        collision.doesDamage = true;
        collision.collisionBox = {{8, 8}, 32, 32};
        collision.previousCollisionBox = {{spot.x + 8, spot.y + 8}, 32, 32};

        entities.AddComponent(id, collision);
    }

    // Add all systems
    auto& sm = scene->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<PauseTriggerSystem>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovingHazardSystem<COMPONENTS>>(keyCounterID));
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::KeyCollectionSystem<COMPONENTS>>(
        playerID, keyCounterID, digitSprites));

    // check whether the player opens the treasure
    sm.AddSystem(std::make_unique<ECSEngine::TreasureSystem<COMPONENTS>>(playerID, keyCounterID,
                                                                         chestID, chestFrames));
    sm.AddSystem(std::make_unique<VictoryTriggerSystem>());
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>());

    // update player animation before drawing
    sm.AddSystem(std::make_unique<ECSEngine::PlayerAnimationSystem<COMPONENTS>>(
        playerID, idleFrames, runFrames, jumpFrames, fallFrames));

    // draw sprites after other systems
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());

    return scene;
}
