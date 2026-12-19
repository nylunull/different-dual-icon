#include "../SDIHelper.hpp"
#include "../compatibility/MoreIcons.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/GhostTrailEffect.hpp>

using namespace geode::prelude;

class $modify(SDIAnimatedGhostTrail, GhostTrailEffect) {
    void trailSnapshot(float dt) {
        auto player = m_playerObject;
        auto target = m_iconSprite;

        if (!player || player -> m_ghostTrail != this || !player -> isVanillaPlayer() || (!player -> m_isRobot && !player -> m_isSpider) || !target) {
            return GhostTrailEffect::trailSnapshot(dt);
        }

        bool spider = player -> m_isSpider;

        auto type = spider ? IconType::Spider : IconType::Robot;

        auto helper = SDIHelper::get();

        if (sdi::compatibility::hasCustomIcon(player)) {
            return GhostTrailEffect::trailSnapshot(dt);
        }

        int id = std::clamp(helper -> iconFrame(type, player -> isPlayer2()), 1, spider ? 69 : 68);

        auto name = fmt::format("{}_{:02}_01_001.png", spider ? "spider" : "robot", id);

        auto frame = CCSpriteFrameCache::sharedSpriteFrameCache() -> spriteFrameByName(name.c_str());

        if (!frame || frame -> isUsingFallback()) {
            return GhostTrailEffect::trailSnapshot(dt);
        }

        // GD's hidden icon can reference the atlas of the globally selected icon.
        // Supply the kit's frame on a standalone sprite without changing the live target.
        auto source = CCSprite::createWithSpriteFrame(frame);

        if (!source) {
            return GhostTrailEffect::trailSnapshot(dt);
        }

        source -> setScaleX(target -> getScaleX());

        // GD also applies the player's sprite flip and the sign of its Y scale.
        // Account for both so the final ghost follows either player's gravity.
        bool nativeFlip = player -> isFlipY() != (player -> getScaleY() < 0.f);
        source -> setScaleY(std::copysign(target -> getScaleY(), player -> m_isUpsideDown != nativeFlip ? -1.f : 1.f));

        if (source -> getScaleX() && source -> getScaleY()) {
            // The native snapshot reads scale separately and transforms its position offset.
            source -> setAdditionalTransform(CCAffineTransformConcat(
                CCAffineTransformInvert(source -> nodeToParentTransform()),
                target -> nodeToWorldTransform()
            ));
        }

        m_iconSprite = source;
        GhostTrailEffect::trailSnapshot(dt);
        m_iconSprite = target;
    }
};
