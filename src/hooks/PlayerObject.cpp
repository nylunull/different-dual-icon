#include "Macros.hpp"
#include "../SDIHelper.hpp"
#include "../core/KitStorage.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/GJRobotSprite.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <optional>

using namespace geode::prelude;

namespace {
// Iconic can change the frame in the PlayerObject hook chain. Keep the
// selected frame available until GD constructs the actual animated sprite.
struct AnimatedIconRequest {
    static thread_local AnimatedIconRequest const *current;
    AnimatedIconRequest const *previous;
    IconType type;
    int frame;

    AnimatedIconRequest(IconType type, int frame) : previous(std::exchange(current, this)), type(type), frame(frame) {}

    ~AnimatedIconRequest() {
        current = previous;
    }
};

thread_local AnimatedIconRequest const *AnimatedIconRequest::current = nullptr;
} // namespace

class $modify(SDIAnimatedSprite, GJRobotSprite) {
    bool init(int frame, std::string animationName) {
        if (auto request = AnimatedIconRequest::current) {
            if ((request->type == IconType::Robot && animationName == "Robot") ||
                (request->type == IconType::Spider && animationName == "Spider")) {
                frame = request->frame;
            }
        }
        return GJRobotSprite::init(frame, std::move(animationName));
    }
};

class $modify(MyPlayerObject, PlayerObject) {
    struct Fields {
        std::optional<bool> initializingP2;
    };

    static void onModify(auto &self) {
        // Resolve the frame close to the native constructor. Check the result
        // of mode changes after the other hooks have finished.
        (void)self.setHookPriority("PlayerObject::createRobot", Priority::LatePre);
        (void)self.setHookPriority("PlayerObject::createSpider", Priority::LatePre);
        (void)self.setHookPriority("PlayerObject::toggleRobotMode", Priority::LatePost);
        (void)self.setHookPriority("PlayerObject::toggleSpiderMode", Priority::LatePost);
        (void)self.setHookPriority("PlayerObject::copyAttributes", Priority::LatePost);
        (void)self.setHookPriority("PlayerObject::switchedToMode", Priority::LatePost);
        (void)self.setHookPriority("PlayerObject::updateGlowColor", Priority::LatePost);
        (void)self.setHookPriority("PlayerObject::update", Priority::LatePost);
    }

    bool isPlayer2SDI() {
        return isPlayer2SDI(m_gameLayer);
    }

    bool isPlayer2SDI(GJBaseGameLayer *gameLayer) {
        return gameLayer && ((gameLayer->m_player1 && !gameLayer->m_player2 && this != gameLayer->m_player1) ||
                             this == gameLayer->m_player2);
    }

    std::optional<bool> localKitSlot() {
        if (auto slot = m_fields->initializingP2)
            return slot;
        if (isVanillaPlayer())
            return isPlayer2();
        return std::nullopt;
    }

    void setupStreak() {
        auto slot = localKitSlot();
        if (!slot)
            return PlayerObject::setupStreak();
        auto GM = GameManager::get();
        auto SDI = SDIHelper::get();

        int orgStreak = GM->getPlayerStreak();
        int orgShipFire = GM->getPlayerShipFire();
        GM->m_playerStreak = SDI->getTrail(*slot);
        GM->m_playerShipFire = SDI->getShipTrail(*slot);

        PlayerObject::setupStreak();

        GM->m_playerStreak = orgStreak;
        GM->m_playerShipFire = orgShipFire;

        SDI->updateNormalStreakColor(this, *slot);
        if (SDI->dualState.kitFor(*slot) == sdi::KitSlot::P2) {
            SDI->m_p2ShipFire = this->m_shipStreak;
        } else {
            SDI->m_p1ShipFire = this->m_shipStreak;
        }
    }

    void resetPlayerIcon() {
        PlayerObject::resetPlayerIcon();
        if (auto slot = localKitSlot())
            SDIHelper::get()->updateNormalStreakColor(this, *slot);
    }

    void copyAttributes(PlayerObject *source) {
        PlayerObject::copyAttributes(source);
        if (!isVanillaPlayer())
            return;
        auto sdi = SDIHelper::get();
        if (m_isRobot || m_isSpider)
            sdi->setPlayerAppearance(this, isPlayer2());
        else
            sdi->setPlayerColors(this, isPlayer2());
    }

    void switchedToMode(GameObjectType type) {
        PlayerObject::switchedToMode(type);
        auto sdi = SDIHelper::get();
        if (auto slot = localKitSlot()) {
            if (sdi::kits::modeColorsEnabled()) {
                sdi->setPlayerColors(this, *slot);
                sdi->updateNormalStreakColor(this, *slot);
            }
            if (*slot || sdi->dualState.kitsSwapped() || sdi::kits::modeColorsEnabled()) {
                sdi->setPlayerGlow(this, *slot);
            }
        }
        SDIHelper::repairGhostTrail(this);
    }

    void playSpawnEffect() {
        if (isVanillaPlayer())
            SDIHelper::get()->setPlayerAppearance(this, isPlayer2());
        PlayerObject::playSpawnEffect();
    }

    void createFadeOutDartStreak() {
        // The game copies the color to a detached trail before drawing the fade.
        SDIHelper::get()->updateWaveTrailColor(this);
        PlayerObject::createFadeOutDartStreak();
    }

    void playDeathEffect() {
        if (!PlayerObject::isVanillaPlayer())
            return PlayerObject::playDeathEffect();
        auto GM = GameManager::get();
        auto SDI = SDIHelper::get();

        int orgDeathEffect = GM->getPlayerDeathEffect();
        bool orgDeathExplode = GM->getGameVariable("0153");
        GM->m_playerDeathEffect = SDI->getDeathEffect(this->isPlayer2SDI());
        GM->setGameVariable("0153", SDI->getDeathExplode(this->isPlayer2SDI()));

        PlayerObject::playDeathEffect();

        GM->m_playerDeathEffect = orgDeathEffect;
        GM->setGameVariable("0153", orgDeathExplode);
    }

    void update(float delta) {
        if (!isVanillaPlayer())
            return PlayerObject::update(delta);
        auto sdi = SDIHelper::get();
        bool secondPlayer = isPlayer2();
        auto originalShipStreak = m_shipStreakType;
        m_shipStreakType = static_cast<ShipStreak>(sdi->getShipTrail(secondPlayer));

        bool wasDashing = m_isDashing;
        PlayerObject::update(delta);

        if (sdi::kits::modeColorsEnabled() && wasDashing && !m_isDashing) {
            sdi->setPlayerColors(this, secondPlayer);
            sdi->setPlayerGlow(this, secondPlayer);
        }
        m_shipStreakType = originalShipStreak;
        bool modeColors = sdi::kits::modeColorsEnabled();
        if (modeColors ? !m_isDashing : secondPlayer || sdi->dualState.kitsSwapped()) {
            // Other update hooks can recolor the outline after GD resolves its palette.
            auto color = GameManager::get()->colorForIdx(sdi->playerPalette(this, secondPlayer).glowColor);
            for (auto glow : {m_iconGlow, m_vehicleGlow}) {
                if (glow && glow->isVisible() && glow->getColor() != color)
                    glow->setColor(color);
            }
        }
    }

    bool init(int player, int ship, GJBaseGameLayer *gameLayer, CCLayer *layer, bool playLayer) {
        auto SDI = SDIHelper::get();
        if (!SDI->dualState.creatingPlayers)
            return PlayerObject::init(player, ship, gameLayer, layer, playLayer);
        bool isP2 = isPlayer2SDI(gameLayer);
        m_fields->initializingP2 = isP2;
        bool initialized = PlayerObject::init(isP2 ? SDI->getCube(true) : player, isP2 ? SDI->getShip(true) : ship,
                                              gameLayer, layer, playLayer);
        m_fields->initializingP2.reset();
        return initialized;
    }

    void setColor(ccColor3B const &color) {
        if (!PlayerObject::isVanillaPlayer() || (sdi::kits::modeColorsEnabled() && m_isDashing))
            return PlayerObject::setColor(color);
        auto sdi = SDIHelper::get();
        auto primary = GameManager::get()->colorForIdx(sdi->playerPalette(this, isPlayer2()).primary);
        m_originalMainColor = m_playerColor1 = primary;
        PlayerObject::setColor(primary);
    }

    void setSecondColor(ccColor3B const &color) {
        if (!PlayerObject::isVanillaPlayer() || (sdi::kits::modeColorsEnabled() && m_isDashing))
            return PlayerObject::setSecondColor(color);
        auto sdi = SDIHelper::get();
        auto secondary = GameManager::get()->colorForIdx(sdi->playerPalette(this, isPlayer2()).secondary);
        m_originalSecondColor = m_playerColor2 = secondary;
        PlayerObject::setSecondColor(secondary);
        sdi->updateNormalStreakColor(this, isPlayer2());
    }

    void updatePlayerFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer())
            return PlayerObject::updatePlayerFrame(frame);
        if (SDIHelper::usesDefaultMiniIcon(this))
            return PlayerObject::updatePlayerFrame(frame);
        PlayerObject::updatePlayerFrame(
            RESOLVE_VALUE(frame, SDIHelper::get()->getCube(false), SDIHelper::get()->getCube(true)));
    }

    void updatePlayerShipFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer())
            return PlayerObject::updatePlayerShipFrame(frame);
        PlayerObject::updatePlayerShipFrame(
            RESOLVE_VALUE(frame, SDIHelper::get()->getShip(false), SDIHelper::get()->getShip(true)));
    }

    void updatePlayerRollFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer())
            return PlayerObject::updatePlayerRollFrame(frame);
        if (SDIHelper::usesDefaultMiniIcon(this))
            return PlayerObject::updatePlayerRollFrame(frame);
        PlayerObject::updatePlayerRollFrame(
            RESOLVE_VALUE(frame, SDIHelper::get()->getBall(false), SDIHelper::get()->getBall(true)));
    }

    void updatePlayerBirdFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer())
            return PlayerObject::updatePlayerBirdFrame(frame);
        if (SDIHelper::usesDefaultMiniIcon(this))
            return PlayerObject::updatePlayerBirdFrame(frame);
        PlayerObject::updatePlayerBirdFrame(
            RESOLVE_VALUE(frame, SDIHelper::get()->getUFO(false), SDIHelper::get()->getUFO(true)));
    }

    void updatePlayerDartFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer())
            return PlayerObject::updatePlayerDartFrame(frame);
        PlayerObject::updatePlayerDartFrame(
            RESOLVE_VALUE(frame, SDIHelper::get()->getWave(false), SDIHelper::get()->getWave(true)));
    }

    static bool hasAnimatedIcon(GJRobotSprite *sprite, CCSpriteBatchNode *batch, IconType type, int frame) {
        if (!sprite || !batch || sprite->m_iconType != type || batch->getTexture() != sprite->getTexture()) {
            return false;
        }

        // m_iconRequestID is a handle. The frame registered for this
        // handle can change even when the sprite pointer stays the same.
        auto const &requests = GameManager::get()->m_iconRequests;
        auto request = requests.find(sprite->m_iconRequestID);
        if (request == requests.end())
            return false;
        auto icon = request->second.find(static_cast<int>(type));
        return icon != request->second.end() && icon->second == frame;
    }

    template <class Sprite, class Create>
    void applyAnimatedIcon(Sprite *&sprite, CCSpriteBatchNode *batch, IconType type, int frame, bool active,
                           Create create) {
        if (hasAnimatedIcon(sprite, batch, type, frame))
            return;
        AnimatedIconRequest request(type, frame);
        if (!sprite || !active) {
            create(frame);
            return;
        }

        const auto position = sprite->getPosition();
        const auto scaleX = sprite->getScaleX();
        const auto scaleY = sprite->getScaleY();
        const auto rotation = sprite->getRotation();
        const auto flipX = sprite->isFlipX();
        const auto flipY = sprite->isFlipY();
        const auto visible = sprite->isVisible();
        auto manager = sprite->m_animationManager;
        const auto animation = manager ? manager->m_currentAnimation : std::string{};
        const auto speed = manager ? manager->m_speed : 1.f;

        bool restoreGhost = false;
        if (m_ghostType == GhostType::Enabled && m_ghostTrail) {
            for (CCNode *target = m_ghostTrail->m_iconSprite; target; target = target->getParent()) {
                if (target != sprite)
                    continue;
                toggleGhostEffect(GhostType::Disabled);
                restoreGhost = true;
                break;
            }
        }

        // The native method rebuilds both the parts and their texture batch.
        create(frame);
        if (sprite) {
            sprite->setPosition(position);
            sprite->setScaleX(scaleX);
            sprite->setScaleY(scaleY);
            sprite->setRotation(rotation);
            sprite->setFlipX(flipX);
            sprite->setFlipY(flipY);
            sprite->setVisible(visible);
            if (auto newManager = sprite->m_animationManager) {
                if (!animation.empty() && newManager->m_currentAnimation != animation) {
                    sprite->runAnimation(animation);
                }
                newManager->updateAnimationSpeed(speed);
            }
            if (restoreGhost)
                toggleGhostEffect(GhostType::Enabled);
        }
    }

    void createRobot(int frame) {
        auto slot = localKitSlot();
        if (!slot)
            return PlayerObject::createRobot(frame);
        int target = std::clamp(SDIHelper::get()->getRobot(*slot), 1, 68);
        applyAnimatedIcon(m_robotSprite, m_robotBatchNode, IconType::Robot, target, m_isRobot,
                          [this](int icon) { PlayerObject::createRobot(icon); });
    }

    void toggleRobotMode(bool enable, bool noEffects) {
        PlayerObject::toggleRobotMode(enable, noEffects);
        if (enable && m_isRobot && isVanillaPlayer()) {
            SDIHelper::get()->setPlayerAppearance(this, isPlayer2());
        }
    }

    void createSpider(int frame) {
        auto slot = localKitSlot();
        if (!slot)
            return PlayerObject::createSpider(frame);
        int target = std::clamp(SDIHelper::get()->getSpider(*slot), 1, 69);
        applyAnimatedIcon(m_spiderSprite, m_spiderBatchNode, IconType::Spider, target, m_isSpider,
                          [this](int icon) { PlayerObject::createSpider(icon); });
    }

    void toggleSpiderMode(bool enable, bool noEffects) {
        PlayerObject::toggleSpiderMode(enable, noEffects);
        if (enable && m_isSpider && isVanillaPlayer()) {
            SDIHelper::get()->setPlayerAppearance(this, isPlayer2());
        }
    }

    void updatePlayerSwingFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer())
            return PlayerObject::updatePlayerSwingFrame(frame);
        PlayerObject::updatePlayerSwingFrame(
            RESOLVE_VALUE(frame, SDIHelper::get()->getSwing(false), SDIHelper::get()->getSwing(true)));
    }

    void updatePlayerJetpackFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer())
            return PlayerObject::updatePlayerJetpackFrame(frame);
        PlayerObject::updatePlayerJetpackFrame(
            RESOLVE_VALUE(frame, SDIHelper::get()->getJetpack(false), SDIHelper::get()->getJetpack(true)));
    }

    void updateGlowColor() {
        auto slot = localKitSlot();
        if (!slot || (sdi::kits::modeColorsEnabled() && m_isDashing))
            return PlayerObject::updateGlowColor();
        auto sdi = SDIHelper::get();
        enableCustomGlowColor(GameManager::get()->colorForIdx(sdi->playerPalette(this, *slot).glowColor));
        PlayerObject::updateGlowColor();
        // GD also sets the regular streak color while recalculating glow.
        if (*slot || sdi->dualState.kitsSwapped()) {
            sdi->updateNormalStreakColor(this, *slot);
        }
    }
};
