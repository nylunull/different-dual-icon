#pragma once
#include <Geode/Geode.hpp>
#include <utility>

namespace sdi {
    using namespace geode::prelude;

    // Iconic can change the frame in the PlayerObject hook chain. Keep the
    // selected frame available until GD constructs the actual animated sprite.
    struct AnimatedIconRequest {
        inline static thread_local AnimatedIconRequest const *current = nullptr;
        AnimatedIconRequest const *previous;
        IconType type;
        int frame;

        AnimatedIconRequest(IconType type, int frame) : previous(std::exchange(current, this)), type(type), frame(frame) {}

        ~AnimatedIconRequest() {
            current = previous;
        }
    };

    inline void rememberAnimatedFrame(GJRobotSprite *sprite, int frame) {
        auto value = frame > 0 ? CCInteger::create(frame) : nullptr;
        sprite -> setUserObject("nylunull.different_dual_icon/native-animated-frame", value);
    }

    inline bool hasAnimatedIcon(GJRobotSprite *sprite, CCSpriteBatchNode *batch, IconType type, int frame) {
        if (!sprite || !batch || sprite -> m_iconType != type || batch -> getTexture() != sprite -> getTexture()) {
            return false;
        }

        // More Icons also changes the textures in the animation batch. The
        // native frame can stay the same while the original atlas is released.
        if (auto recorded = typeinfo_cast<CCInteger *>(sprite -> getUserObject("nylunull.different_dual_icon/native-animated-frame"))) {
            return recorded -> getValue() == frame;
        }

        auto const &requests = GameManager::get() -> m_iconRequests;
        auto request = requests.find(sprite -> m_iconRequestID);

        if (request == requests.end()) {
            return false;
        }

        auto icon = request -> second.find(static_cast<int>(type));

        return icon != request -> second.end() && icon -> second == frame;
    }

    template <class Sprite, class Create>
    void applyAnimatedIcon(PlayerObject *player, Sprite *&sprite, CCSpriteBatchNode *batch, IconType type, int frame, bool active, Create create) {
        if (hasAnimatedIcon(sprite, batch, type, frame)) {
            return;
        }

        AnimatedIconRequest request(type, frame);

        if (!sprite || !active) {
            create(frame);

            return;
        }

        Ref<Sprite> previousSprite = sprite;

        const auto position = sprite -> getPosition();
        const auto scaleX = sprite -> getScaleX();
        const auto scaleY = sprite -> getScaleY();
        const auto rotation = sprite -> getRotation();
        const auto flipX = sprite -> isFlipX();
        const auto flipY = sprite -> isFlipY();
        const auto visible = sprite -> isVisible();

        auto manager = sprite -> m_animationManager;

        const auto animation = manager ? manager -> m_currentAnimation : std::string{};
        const auto speed = manager ? manager -> m_speed : 1.f;

        bool restoreGhost = false;

        if (player -> m_ghostType == GhostType::Enabled && player -> m_ghostTrail) {
            for (CCNode *target = player -> m_ghostTrail -> m_iconSprite; target; target = target -> getParent()) {
                if (target != sprite) {
                    continue;
                }

                player -> toggleGhostEffect(GhostType::Disabled);

                restoreGhost = true;
                break;
            }
        }

        // The native method rebuilds both the parts and their texture batch.
        create(frame);

        if (sprite) {
            sprite -> setPosition(position);
            // GD animates the Spider sprite's local scale during teleports.
            // Rebuilding the sprite discards that action, so restoring the old
            // scale would freeze it mid-animation. GD applies mini size to the player.
            if (type != IconType::Spider) {
                sprite -> setScaleX(scaleX);
                sprite -> setScaleY(scaleY);
            }

            sprite -> setRotation(rotation);
            sprite -> setFlipX(flipX);
            sprite -> setFlipY(flipY);
            sprite -> setVisible(visible);

            if (auto newManager = sprite -> m_animationManager) {
                // A new sprite can carry the same animation name before it
                // actually has a running action.
                if (sprite != previousSprite.data() && !animation.empty()) {
                    sprite -> runAnimationForced(animation);
                }

                if (speed > 0.f && sprite != previousSprite.data()) {
                    newManager -> updateAnimationSpeed(speed);
                }
            }

            if (restoreGhost) {
                player -> toggleGhostEffect(GhostType::Enabled);
            }
        }
    }
}
