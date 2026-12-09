#pragma once

#include <memory>

#include "EntityManager.h"
#include "ShaderManager.h"
#include "SystemManager.h"
#include "WindowManager.h"

namespace ECSEngine {

// what a scene returns each frame: kSceneDone removes it from the stack after the frame
enum tSceneReturn { kSceneContinue, kSceneDone };

template <typename... Components>
class EngineView;  // defined in ECSEngine.h; a scene only passes the pointer on

template <typename... Components>
class ECSEngine;  // so ECSScene can make the engine a friend

// what systems and scene builders see of a scene
// references returned here are valid until the scene is removed: don't keep them across frames
template <typename... Components>
class SceneView {
public:
    virtual ~SceneView() = default;

    virtual EntityManager<Components...>& GetEntityManager() = 0;
    virtual SystemManager<Components...>& GetSystemManager() = 0;
    virtual ShaderManager& GetShaderManager() = 0;
    // this scene's camera; it draws into the engine's single window
    virtual WindowManager& GetWindowManager() = 0;

    // runs this scene's systems once
    virtual tSceneReturn DoOneFrame(EngineView<Components...>* engine) = 0;

    // layering: set by the scene builder, read by the engine
    virtual void SetPausesWhenCovered(bool pauses) = 0;
    virtual bool PausesWhenCovered() const = 0;
    virtual void SetDrawsWhenCovered(bool draws) = 0;
    virtual bool DrawsWhenCovered() const = 0;

    // set by the engine every frame; systems can read it
    virtual void SetPaused(bool paused) = 0;
    virtual bool IsPaused() const = 0;
};

// the scene the engine creates with MakeScene
template <typename... Components>
class ECSScene : public SceneView<Components...> {
public:
    EntityManager<Components...>& GetEntityManager() override { return mEntityManager; }
    SystemManager<Components...>& GetSystemManager() override { return mSystemManager; }
    ShaderManager& GetShaderManager() override { return mShaderManager; }
    WindowManager& GetWindowManager() override { return mWindowManager; }

    tSceneReturn DoOneFrame(EngineView<Components...>* engine) override {
        return mSystemManager.Run(engine, this, mPaused) == kExit ? kSceneDone : kSceneContinue;
    }

    void SetPausesWhenCovered(bool pauses) override { mPausesWhenCovered = pauses; }
    bool PausesWhenCovered() const override { return mPausesWhenCovered; }
    void SetDrawsWhenCovered(bool draws) override { mDrawsWhenCovered = draws; }
    bool DrawsWhenCovered() const override { return mDrawsWhenCovered; }
    void SetPaused(bool paused) override { mPaused = paused; }
    bool IsPaused() const override { return mPaused; }

private:
    // only the engine creates scenes (ECSEngine::MakeScene)
    template <typename... T>
    friend class ECSEngine;

    // shares the engine's window but gets its own camera
    explicit ECSScene(const WindowManager& rootWindow) : mWindowManager(rootWindow.GetWindow()) {}

    EntityManager<Components...> mEntityManager;
    SystemManager<Components...> mSystemManager;
    ShaderManager mShaderManager;
    WindowManager mWindowManager;
    bool mPausesWhenCovered = true;
    bool mDrawsWhenCovered = false;
    bool mPaused = false;
};

}  // namespace ECSEngine