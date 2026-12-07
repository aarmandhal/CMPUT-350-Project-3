#pragma once

#include <memory>
#include <string>

#include "CameraComponent.h"
#include "CameraFollowerComponent.h"
#include "CameraShakeComponent.h"
#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "EmitterComponent.h"
#include "GravityComponent.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "MovingHazardComponent.h"
#include "ParticleComponent.h"
#include "RespawnComponent.h"
#include "ScoreComponent.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "components/GameFlowComponents.h"
#include "components/KeyComponents.h"
#include "components/TreasureComponent.h"

// every component type the game uses, one per line
// clang-format off
#define COMPONENTS                    \
    ECSEngine::LocationComponent,     \
    ECSEngine::MovementComponent,     \
    ECSEngine::CollisionComponent,    \
    ECSEngine::SpriteComponent,       \
    ECSEngine::SpawnComponent,        \
    ECSEngine::CameraComponent,       \
    ECSEngine::CameraFollower,        \
    ECSEngine::InputComponent,        \
    ECSEngine::GravityComponent,      \
    ECSEngine::CameraShake,           \
    ECSEngine::ScoreComponent,        \
    ECSEngine::RespawnComponent,      \
    ECSEngine::MenuComponent          \
    ECSEngine::RespawnComponent,      \
    ECSEngine::ParticleComponent,     \
    ECSEngine::EmitterComponent,      \
    ECSEngine::MovingHazardComponent, \
    ECSEngine::KeyComponent,          \
    ECSEngine::KeyProgressComponent,  \
    ECSEngine::TreasureComponent
// clang-format on

using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using EngineV = ECSEngine::EngineView<COMPONENTS>;
using Scene = ECSEngine::SceneView<COMPONENTS>;
using ScenePtr = std::shared_ptr<Scene>;

// folder the assets are loaded from (set in main.cpp from -path)
extern std::string gResourcePath;