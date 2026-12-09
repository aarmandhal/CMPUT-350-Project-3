#pragma once

#include <string>
#include <vector>

#include "CollisionComponent.h"
#include "MovementComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// picks the player's idle, run, jump or fall frames from its movement and flips the sprite to face
// its direction
template <typename... Components>
class PlayerAnimationSystem : public System<Components...> {
public:
    PlayerAnimationSystem(EntityID playerID, const std::vector<SpriteID>& idle,
                          const std::vector<SpriteID>& run, const std::vector<SpriteID>& jump,
                          const std::vector<SpriteID>& fall)
        : mPlayerID(playerID),
          mIdle(idle),

          mRun(run),
          mJump(jump),
          mFall(fall) {}

    const std::string& GetName() const override {
        static std::string name("PlayerAnimationSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& entities = scene->GetEntityManager();

        if (!entities.template HasComponent<SpriteComponent>(mPlayerID) ||

            !entities.template HasComponent<MovementComponent>(mPlayerID) ||
            !entities.template HasComponent<CollisionComponent>(mPlayerID)) {
            return kContinue;
        }

        auto& sprite = entities.template GetComponent<SpriteComponent>(mPlayerID);

        auto& movement = entities.template GetComponent<MovementComponent>(mPlayerID);

        auto& collision = entities.template GetComponent<CollisionComponent>(mPlayerID);

        // face player in movement direction
        if (movement.velocity.x > 0.5f) {
            sprite.flipX = false;
        }

        if (movement.velocity.x < -0.5f) {
            sprite.flipX = true;
        }

        // pick animation based on movement
        int state = 0;

        if (!collision.onGround) {
            if (movement.velocity.y < 0.0f) {
                state = 2;
            }

            else {
                state = 3;
            }
        }

        else if (movement.velocity.x > 0.5f || movement.velocity.x < -0.5f) {
            state = 1;
        }

        // change frames only when state changes
        if (state != mState) {
            if (state == 0) {
                sprite.frames = mIdle;
            }

            if (state == 1) {
                sprite.frames = mRun;
            }

            if (state == 2) {
                sprite.frames = mJump;
            }

            if (state == 3) {
                sprite.frames = mFall;
            }

            // restart new animation
            sprite.frame = 0;
            sprite.elapsed = 0.0f;
            sprite.frameTime = state == 1 ? 0.08f : 0.12f;
            sprite.loop = state < 2;

            mState = state;
        }

        return kContinue;
    }

private:
    EntityID mPlayerID;

    std::vector<SpriteID> mIdle;
    std::vector<SpriteID> mRun;
    std::vector<SpriteID> mJump;
    std::vector<SpriteID> mFall;

    int mState = -1;
};

}  // namespace ECSEngine