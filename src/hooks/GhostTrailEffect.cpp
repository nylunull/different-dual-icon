#include <Geode/Geode.hpp>
#include <Geode/modify/GhostTrailEffect.hpp>

using namespace geode::prelude;

namespace {
    void copySprite(CCSprite *source, CCNode *snapshot, CCAffineTransform const &worldToLayer) {
        auto frame = source -> getTexture() ? source -> displayFrame() : nullptr;
        auto copy = frame ? CCSprite::createWithSpriteFrame(frame) : nullptr;

        if (!copy) {
            return;
        }

        copy -> setAnchorPoint({0.f, 0.f});
        copy -> setAdditionalTransform(CCAffineTransformConcat(source -> nodeToWorldTransform(), worldToLayer));
        copy -> setFlipX(source -> isFlipX());
        copy -> setFlipY(source -> isFlipY());
        copy -> setColor(source -> getColor());
        copy -> setBlendFunc(source -> getBlendFunc());
        snapshot -> addChild(copy);
    }

    void copyParts(CCNode *node, CCNode *snapshot, CCAffineTransform const &worldToLayer, bool isRoot = false) {
        if (!isRoot && !node -> isVisible()) {
            return;
        }
        node -> sortAllChildren();
        auto children = node -> getChildren();

        if (children) {
            for (auto child : CCArrayExt<CCNode *>(children)) {
                if (child -> getZOrder() >= 0) {
                    break;
                }
                copyParts(child, snapshot, worldToLayer);
            }
        }
        // The animation containers carry transforms. Their children render the parts.
        if (!isRoot && !typeinfo_cast<CCPartAnimSprite *>(node)) {
            if (auto sprite = typeinfo_cast<CCSprite *>(node)) {
                copySprite(sprite, snapshot, worldToLayer);
            }
        }
        if (children) {
            for (auto child : CCArrayExt<CCNode *>(children)) {
                if (child -> getZOrder() >= 0) {
                    copyParts(child, snapshot, worldToLayer);
                }
            }
        }
    }
}

class $modify(SDIAnimatedGhostTrail, GhostTrailEffect) {
    void trailSnapshot(float dt) {
        auto player = m_playerObject;

        if (!player || player -> m_ghostTrail != this || !player -> isVanillaPlayer() || (!player -> m_isSpider && !player -> m_isRobot)) {
            return GhostTrailEffect::trailSnapshot(dt);
        }

        GJRobotSprite *animatedIcon = player -> m_isSpider ? player -> m_spiderSprite : player -> m_robotSprite;
        CCNode *layer = m_objectLayer ? static_cast<CCNode *>(m_objectLayer) : player -> getParent();

        if (!animatedIcon || !layer) {
            return;
        }

        auto snapshot = CCNodeRGBA::create();

        if (!snapshot) {
            return;
        }
        copyParts(animatedIcon, snapshot, layer -> worldToNodeTransform(), true);

        if (!snapshot -> getChildrenCount()) {
            return;
        }

        snapshot -> setCascadeOpacityEnabled(true);
        snapshot -> setOpacity(static_cast<GLubyte>(std::clamp(m_opacity, 0.f, 255.f)));
        layer -> addChild(snapshot, player -> getZOrder() - 1);
        snapshot -> runAction(CCSequence::create(CCFadeTo::create(std::max(m_fadeInterval, 0.f), 0), CCRemoveSelf::create(), nullptr));
    }
};
