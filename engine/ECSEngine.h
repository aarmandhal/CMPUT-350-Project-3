#pragma once

#include <algorithm>
#include <bitset>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "EntityManager.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "Scene.h"
#include "ScoreComponent.h"
#include "SoundManager.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {

// what systems are given each frame: the engine-wide managers, the scene stack, input and time
// the manager references are valid for the lifetime of the engine (they are members of
// ECSEngine and are never moved or replaced); callers never own or delete them
template <typename... Components>
class EngineView {
public:
    virtual ~EngineView() = default;

    virtual SoundManager& GetSoundManager() = 0;
    virtual SpriteManager& GetSpriteManager() = 0;
    // the root window manager (owns the window); each scene also has its own camera
    virtual WindowManager& GetWindowManager() = 0;

    // scene stack: every push and pop is applied at the START of the next frame, so a scene is
    // never destroyed while its own systems are running
    // MakeScene: creates a scene that is not on the stack; the caller owns the returned
    //   shared_ptr until it passes it to AddScene (dropping it destroys the scene)
    // AddScene: the engine shares ownership and keeps the scene alive until it is popped
    //   or one of its systems returns kExit
    // RequestPopScene: removes the top `count` scenes next frame; references into those
    //   scenes (entities, components, shaders, camera) are invalid after that
    // GetScene: the top scene, or nullptr if the stack is empty; don't store the pointer in a
    //   system or component, because that would keep a popped scene alive
    virtual std::shared_ptr<SceneView<Components...>> MakeScene() = 0;  // creates, doesn't push
    virtual void AddScene(std::shared_ptr<SceneView<Components...>> scene) = 0;
    virtual void RequestPopScene(std::size_t count = 1) = 0;
    virtual std::shared_ptr<SceneView<Components...>> GetScene() = 0;  // top, or nullptr

    // keyboard state for the current frame
    virtual bool IsKeyDown(sf::Keyboard::Scancode key) const = 0;      // held down
    virtual bool WasKeyPressed(sf::Keyboard::Scancode key) const = 0;  // went down this frame

    // seconds since the last frame (at most 0.05) and since the engine started
    virtual float GetDeltaTime() const = 0;
    virtual float GetTime() const = 0;
};

// the engine owns every manager and runs the main game loop
template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);
    ~ECSEngine();

    // runs the game loop until the window closes or the scene stack is empty
    void Run();

    SoundManager& GetSoundManager() override { return mSoundManager; }
    SpriteManager& GetSpriteManager() override { return mSpriteManager; }
    WindowManager& GetWindowManager() override { return mWindowManager; }

    std::shared_ptr<SceneView<Components...>> MakeScene() override {
        // not make_shared: ECSScene's constructor is private (ECSEngine is its friend)
        return std::shared_ptr<ECSScene<Components...>>(
            new ECSScene<Components...>(mWindowManager));
    }
    void AddScene(std::shared_ptr<SceneView<Components...>> scene) override {
        mNewScenes.push_back(std::move(scene));
    }
    void RequestPopScene(std::size_t count = 1) override { mPendingPops += count; }
    std::shared_ptr<SceneView<Components...>> GetScene() override {
        return mScenes.empty() ? nullptr : mScenes.back();
    }

    bool IsKeyDown(sf::Keyboard::Scancode key) const override {
        if (key == sf::Keyboard::Scancode::Unknown) return false;
        return mKeyDown.test(static_cast<std::size_t>(key));
    }
    bool WasKeyPressed(sf::Keyboard::Scancode key) const override {
        if (key == sf::Keyboard::Scancode::Unknown) return false;
        return mKeyPressed.test(static_cast<std::size_t>(key));
    }
    float GetDeltaTime() const override { return mDeltaTime; }
    float GetTime() const override { return mStartClock.getElapsedTime().asSeconds(); }

private:
    // reads SFML events and updates the key state; false means the window closed
    bool ProcessEvents();

    // draws collision boxes of the top scene when debug mode is on (toggled with F1)
    void DebugDraw();

    // applies the pops, then the pushes, queued during the last frame
    void ApplyPendingSceneChanges();

    // declared first so they are destroyed last, after every scene that uses them
    WindowManager mWindowManager;
    SpriteManager mSpriteManager;
    SoundManager mSoundManager;

    // the scene stack: back() is the top scene
    std::vector<std::shared_ptr<SceneView<Components...>>> mScenes;
    // pushes and pops queued this frame, applied at the start of the next one
    std::vector<std::shared_ptr<SceneView<Components...>>> mNewScenes;
    std::size_t mPendingPops = 0;

    // keys held now, and keys that got a press event this frame
    std::bitset<sf::Keyboard::ScancodeCount> mKeyDown, mKeyPressed;

    sf::Clock mStartClock;  // never restarted: GetTime
    sf::Clock mFrameClock;  // restarted every frame: GetDeltaTime
    float mDeltaTime = 0.f;
    static constexpr float kMaxDeltaTime = 0.05f;

    // For debugging - pause and step the engine
    bool mRunning = false;  // true while Run() is looping
    int mDebug = 0;         // 1 = draw collision boxes
};

// create the window and start with the game not running and debug drawing off
template <typename... Components>
ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height,
                                    const std::string& name)
    : mWindowManager(width, height, name) {}

template <typename... Components>
ECSEngine<Components...>::~ECSEngine() {
    mNewScenes.clear();
    mScenes.clear();
}

template <typename... Components>
void ECSEngine<Components...>::ApplyPendingSceneChanges() {
    // pops first, so "pop the pause menu and push game over" works in one frame
    while (mPendingPops > 0 && !mScenes.empty()) {
        mScenes.pop_back();
        mPendingPops--;
    }
    mPendingPops = 0;

    for (auto& scene : mNewScenes) mScenes.push_back(scene);
    mNewScenes.clear();
}

template <typename... Components>
void ECSEngine<Components...>::Run() {
    auto window = mWindowManager.GetWindow();
    mRunning = true;

    // one loop = one frame (capped at 60 fps by the WindowManager)
    while (mRunning && window->isOpen()) {
        // scene changes requested last frame take effect now
        ApplyPendingSceneChanges();
        if (mScenes.empty()) break;

        // handle keyboard / window events first, stop if the window was closed
        if (!ProcessEvents()) break;

        mDeltaTime = std::min(mFrameClock.restart().asSeconds(), kMaxDeltaTime);
        window->clear(sf::Color::Black);

        // find the lowest scene that is still visible under the ones above it
        std::size_t first = mScenes.size() - 1;
        while (first > 0 && mScenes[first - 1]->DrawsWhenCovered()) {
            first--;
        }

        // hidden scenes don't run at all
        for (std::size_t i = 0; i < first; i++) {
            mScenes[i]->SetPaused(true);
        }

        // copy the visible scenes: the shared_ptrs keep each one alive while its systems run
        std::vector<std::shared_ptr<SceneView<Components...>>> visible(
            mScenes.begin() + static_cast<std::ptrdiff_t>(first), mScenes.end());
        std::vector<std::shared_ptr<SceneView<Components...>>> finished;

        // run bottom to top, so the top scene is drawn last
        for (std::size_t i = 0; i < visible.size(); i++) {
            bool isTop = (i + 1 == visible.size());
            visible[i]->SetPaused(!isTop && visible[i]->PausesWhenCovered());
            if (visible[i]->DoOneFrame(this) == kSceneDone) {
                finished.push_back(visible[i]);
            }
        }

        // draw debug boxes on top of the game, then show the finished frame
        DebugDraw();
        window->display();

        // a scene that is done is removed after the frame, never during it
        for (auto& scene : finished) {
            mScenes.erase(std::remove(mScenes.begin(), mScenes.end(), scene), mScenes.end());
        }
    }
}

template <typename... Components>
bool ECSEngine<Components...>::ProcessEvents() {
    // only the top scene gets input, so a paused game underneath ignores keys
    auto& entities = mScenes.back()->GetEntityManager();
    mKeyPressed.reset();

    for (auto& entity : entities) {
        EntityID id = entity.GetID();
        if (entities.template HasComponent<InputComponent>(id)) {
            auto& input = entities.template GetComponent<InputComponent>(id);
            input.lastKeydown = input.keydown;
        }
    }

    // handle every event SFML has queued since last frame
    auto window = mWindowManager.GetWindow();
    while (const std::optional<sf::Event> event = window->pollEvent()) {
        // window closed -> stop the game
        if (event->is<sf::Event::Closed>()) {
            window->close();
            return false;
        }

        if (event->is<sf::Event::FocusLost>()) {
            mKeyDown.reset();
            continue;
        }

        // work out which key changed and whether it went down or up
        // anything other than a key press / release is ignored
        bool isDown;
        sf::Keyboard::Scancode code;
        if (const auto* pressed = event->getIf<sf::Event::KeyPressed>()) {
            isDown = true;
            code = pressed->scancode;
        } else if (const auto* released = event->getIf<sf::Event::KeyReleased>()) {
            isDown = false;
            code = released->scancode;
        } else {
            continue;
        }

        // unknown keys have no slot in the bitset
        if (code == sf::Keyboard::Scancode::Unknown) continue;

        // F1 turns debug drawing on / off (!debug flips 0 to 1 and 1 to 0)
        if (isDown && code == sf::Keyboard::Scancode::F1) mDebug = !mDebug;

        // engine-level key state (IsKeyDown / WasKeyPressed)
        auto index = static_cast<std::size_t>(code);
        mKeyDown[index] = isDown;
        if (isDown) {
            mKeyPressed.set(index);
        }
    }

    // give every entity that takes input the whole key state at once
    for (auto& entity : entities) {
        EntityID id = entity.GetID();
        if (entities.template HasComponent<InputComponent>(id)) {
            entities.template GetComponent<InputComponent>(id).keydown = mKeyDown;
        }
    }
    return true;
}

template <typename... Components>
void ECSEngine<Components...>::DebugDraw() {
    // debug drawing is off
    if (mDebug <= 0 || mScenes.empty()) return;

    // boxes come from the top scene and are drawn with its camera
    auto& entities = mScenes.back()->GetEntityManager();
    auto& windowManager = mScenes.back()->GetWindowManager();

    // draw a red outline around every collision box
    for (auto& entity : entities) {
        EntityID id = entity.GetID();
        if (entities.template HasComponent<CollisionComponent>(id) &&
            entities.template HasComponent<LocationComponent>(id)) {
            // collisionBox is relative to the entity, so add the location for world coordinates
            Rect box = entities.template GetComponent<CollisionComponent>(id).collisionBox;
            const auto& loc = entities.template GetComponent<LocationComponent>(id).loc;
            box.topLeft.x += loc.x;
            box.topLeft.y += loc.y;
            windowManager.DebugFrameRect(box, 255, 0, 0);
        }
    }
}

}  // namespace ECSEngine
