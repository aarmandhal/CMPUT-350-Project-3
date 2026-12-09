#pragma once

#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace ECSEngine {

// what a system returns each frame: kContinue keeps its scene running; kExit ends the scene
// (the engine removes it after the frame, and the game ends when no scenes are left)
enum tSystemReturn { kContinue, kExit };

template <typename... Components>
class EngineView;  // defined in ECSEngine.h

template <typename... Components>
class SceneView;  // defined in Scene.h

// base class for every system
// a system gets the engine view each frame and uses it to read / change entities
template <typename... Components>
class System {
public:
    virtual ~System() = default;

    // called once per frame while the scene is not paused
    // return kExit to end this scene; its remaining systems are skipped for this frame
    virtual tSystemReturn Run(EngineView<Components...>* engine,
                              SceneView<Components...>* scene) = 0;

    // name used when printing which system asked to exit
    virtual const std::string& GetName() const = 0;

    // systems that still run while their scene is paused (SpriteSystem returns true)
    virtual bool RunsWhenPaused() const { return false; }
};

// holds every system and runs them once per frame
// - systems run in the order they were added with AddSystem
// - the manager owns the systems (unique_ptr), so they are destroyed with the manager
//   or when ClearSystems is called
template <typename... Components>
class SystemManager {
public:
    // runs every system in order, skipping those that don't run while paused
    // if one returns kExit, the remaining systems are skipped and kExit is returned
    // (the scene is then removed); otherwise returns kContinue
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene,
                      bool paused) {
        for (auto& system : mSystems) {
            if (paused && !system->RunsWhenPaused()) continue;
            if (system->Run(engine, scene) == kExit) {
                std::cout << system->GetName() << " requested exit from system manager\n";
                return kExit;
            }
        }
        return kContinue;
    }

    // adds a system to the end of the run order; the manager takes ownership of it
    void AddSystem(std::unique_ptr<System<Components...>>&& system) {
        mSystems.push_back(std::move(system));
    }

    // removes and destroys every system
    void ClearSystems() { mSystems.clear(); }

private:
    // systems in the order they run
    std::vector<std::unique_ptr<System<Components...>>> mSystems;
};

}  // namespace ECSEngine
