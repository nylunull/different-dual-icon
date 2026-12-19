#include "../SDIHelper.hpp"
#include "../compatibility/MoreIcons.hpp"
#include "../core/KitStorage.hpp"
#include <Geode/Geode.hpp>
#include "../gameplay/AnimatedIcons.hpp"
#include <Geode/modify/PlayerObject.hpp>
#include <optional>


using namespace geode::prelude;

namespace {
    template <class Restore>
    struct RestoreOnExit {
        Restore restore;
        ~RestoreOnExit() { restore(); }
    };
}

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
        return gameLayer && ((gameLayer -> m_player1 && !gameLayer -> m_player2 && this != gameLayer -> m_player1) || this == gameLayer -> m_player2);
    }

    std::optional<bool> localKitSlot() {
        if (auto slot = m_fields -> initializingP2) {
            return slot;
        }

        if (isVanillaPlayer()) {
            return isPlayer2();
        }

        return std::nullopt;
    }

    void setupStreak() {
        auto slot = localKitSlot();

        if (!slot) {
            return PlayerObject::setupStreak();
        }

        auto GM = GameManager::get();
        auto SDI = SDIHelper::get();

        int orgStreak = GM -> getPlayerStreak();
        int orgShipFire = GM -> getPlayerShipFire();

        GM -> m_playerStreak = SDI -> getTrail(*slot);
        GM -> m_playerShipFire = SDI -> getShipTrail(*slot);

        {
            auto restore = RestoreOnExit{[&] {
                GM -> m_playerStreak = orgStreak;
                GM -> m_playerShipFire = orgShipFire;
            }};
            PlayerObject::setupStreak();
        }

        SDI -> updateNormalStreakColor(this, *slot);

        if (SDI -> dualState.kitFor(*slot) == sdi::KitSlot::P2) {
            SDI -> m_p2ShipFire = this -> m_shipStreak;
        } else {
            SDI -> m_p1ShipFire = this -> m_shipStreak;
        }
    }

    void resetPlayerIcon() {
        PlayerObject::resetPlayerIcon();

        if (auto slot = localKitSlot()) {
            SDIHelper::get() -> updateNormalStreakColor(this, *slot);
        }
    }

    void copyAttributes(PlayerObject *source) {
        PlayerObject::copyAttributes(source);

        if (!isVanillaPlayer()) {
            return;
        }

        auto sdi = SDIHelper::get();

        if (m_isRobot || m_isSpider) {
            sdi -> setPlayerAppearance(this, isPlayer2());
        } else {
            sdi -> setPlayerColors(this, isPlayer2());
        }
    }

    void switchedToMode(GameObjectType type) {
        PlayerObject::switchedToMode(type);

        auto sdi = SDIHelper::get();

        if (auto slot = localKitSlot()) {
            auto mode = SDIHelper::playerMode(this);

            if (!SDIHelper::usesDefaultMiniIcon(this)) {
                sdi::compatibility::renderCustomIcon(this, mode, sdi::kits::customIcon(sdi -> dualState.kitFor(*slot), mode, true));
            }

            if (sdi::kits::modeColorsEnabled()) {
                sdi -> setPlayerColors(this, *slot);
                sdi -> updateNormalStreakColor(this, *slot);
            }

            if (*slot || sdi -> dualState.kitsSwapped() || sdi::kits::modeColorsEnabled()) {
                sdi -> setPlayerGlow(this, *slot);
            }
        }

        SDIHelper::repairGhostTrail(this);
    }

    void playSpawnEffect() {
        if (isVanillaPlayer()) {
            SDIHelper::get() -> setPlayerAppearance(this, isPlayer2());
        }

        PlayerObject::playSpawnEffect();
    }

    void createFadeOutDartStreak() {
        // The game copies the color to a detached trail before drawing the fade.
        SDIHelper::get() -> updateWaveTrailColor(this);
        PlayerObject::createFadeOutDartStreak();
    }

    void playDeathEffect() {
        if (!PlayerObject::isVanillaPlayer()) {
            return PlayerObject::playDeathEffect();
        }

        auto GM = GameManager::get();
        auto SDI = SDIHelper::get();

        int orgDeathEffect = GM -> getPlayerDeathEffect();
        bool orgDeathExplode = GM -> getGameVariable("0153");

        GM -> m_playerDeathEffect = SDI -> getDeathEffect(this -> isPlayer2SDI());
        GM -> setGameVariable("0153", SDI -> getDeathExplode(this -> isPlayer2SDI()));

        auto restore = RestoreOnExit{[&] {
            GM -> m_playerDeathEffect = orgDeathEffect;
            GM -> setGameVariable("0153", orgDeathExplode);
        }};

        PlayerObject::playDeathEffect();
    }

    void update(float delta) {
        if (!isVanillaPlayer()) {
            return PlayerObject::update(delta);
        }

        auto sdi = SDIHelper::get();

        bool secondPlayer = isPlayer2();

        auto originalShipStreak = m_shipStreakType;
        m_shipStreakType = static_cast<ShipStreak>(sdi -> getShipTrail(secondPlayer));

        bool wasDashing = m_isDashing;

        PlayerObject::update(delta);
        hideStaticIconInAnimatedMode();

        if (m_isDart && sdi -> dualState.kitsSwapped()) {
            sdi -> updateWaveTrailColor(this);
        }

        if (sdi::kits::modeColorsEnabled() && wasDashing && !m_isDashing) {
            sdi -> setPlayerColors(this, secondPlayer);
            sdi -> setPlayerGlow(this, secondPlayer);
        }

        m_shipStreakType = originalShipStreak;

        bool modeColors = sdi::kits::modeColorsEnabled();

        if (modeColors ? !m_isDashing : secondPlayer || sdi -> dualState.kitsSwapped()) {
            // Other update hooks can recolor the outline after GD resolves its palette.
            auto color = GameManager::get() -> colorForIdx(sdi -> playerPalette(this, secondPlayer).glowColor);
            for (auto glow : {m_iconGlow, m_vehicleGlow}) {
                if (glow && glow -> isVisible() && glow -> getColor() != color) {
                    glow -> setColor(color);
                }
            }
        }
    }

    bool init(int player, int ship, GJBaseGameLayer *gameLayer, CCLayer *layer, bool playLayer) {
        auto SDI = SDIHelper::get();

        if (!SDI -> dualState.creatingPlayers) {
            return PlayerObject::init(player, ship, gameLayer, layer, playLayer);
        }

        bool isP2 = isPlayer2SDI(gameLayer);

        m_fields -> initializingP2 = isP2;

        bool initialized = PlayerObject::init(isP2 ? SDI -> iconFrame(IconType::Cube, true) : player, isP2 ? SDI -> iconFrame(IconType::Ship, true) : ship, gameLayer, layer, playLayer);

        m_fields -> initializingP2.reset();

        return initialized;
    }

    void setColor(ccColor3B const &color) {
        if (!PlayerObject::isVanillaPlayer() || (sdi::kits::modeColorsEnabled() && m_isDashing)) {
            return PlayerObject::setColor(color);
        }

        auto sdi = SDIHelper::get();
        auto primary = GameManager::get() -> colorForIdx(sdi -> playerPalette(this, isPlayer2()).primary);
        m_originalMainColor = m_playerColor1 = primary;

        PlayerObject::setColor(primary);
    }

    void setSecondColor(ccColor3B const &color) {
        if (!PlayerObject::isVanillaPlayer() || (sdi::kits::modeColorsEnabled() && m_isDashing)) {
            return PlayerObject::setSecondColor(color);
        }

        auto sdi = SDIHelper::get();
        auto secondary = GameManager::get() -> colorForIdx(sdi -> playerPalette(this, isPlayer2()).secondary);

        m_originalSecondColor = m_playerColor2 = secondary;

        PlayerObject::setSecondColor(secondary);
        sdi -> updateNormalStreakColor(this, isPlayer2());
    }

    int resolveFrame(IconType mode, int frame) {
        if (!m_gameLayer) {
            return frame;
        }

        if (isPlayer1()) {
            return SDIHelper::get() -> iconFrame(mode, false);
        }

        if (isPlayer2()) {
            return SDIHelper::get() -> iconFrame(mode, true);
        }

        return frame;
    }

    void updatePlayerFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer()) {
            return PlayerObject::updatePlayerFrame(frame);
        }

        if (SDIHelper::usesDefaultMiniIcon(this)) {
            return PlayerObject::updatePlayerFrame(frame);
        }

        PlayerObject::updatePlayerFrame(resolveFrame(IconType::Cube, frame));
    }

    void updatePlayerShipFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer()) {
            return PlayerObject::updatePlayerShipFrame(frame);
        }

        PlayerObject::updatePlayerShipFrame(resolveFrame(IconType::Ship, frame));
    }

    void updatePlayerRollFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer()) {
            return PlayerObject::updatePlayerRollFrame(frame);
        }

        if (SDIHelper::usesDefaultMiniIcon(this)) {
            return PlayerObject::updatePlayerRollFrame(frame);
        }

        PlayerObject::updatePlayerRollFrame(resolveFrame(IconType::Ball, frame));
    }

    void updatePlayerBirdFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer()) {
            return PlayerObject::updatePlayerBirdFrame(frame);
        }

        if (SDIHelper::usesDefaultMiniIcon(this)) {
            return PlayerObject::updatePlayerBirdFrame(frame);
        }

        PlayerObject::updatePlayerBirdFrame(resolveFrame(IconType::Ufo, frame));
    }

    void updatePlayerDartFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer()) {
            return PlayerObject::updatePlayerDartFrame(frame);
        }

        PlayerObject::updatePlayerDartFrame(resolveFrame(IconType::Wave, frame));
    }

    void createRobot(int frame) {
        auto slot = localKitSlot();

        if (!slot) {
            return PlayerObject::createRobot(frame);
        }

        int target = std::clamp(SDIHelper::get() -> iconFrame(IconType::Robot, *slot), 1, 68);

        sdi::applyAnimatedIcon(this, m_robotSprite, m_robotBatchNode, IconType::Robot, target, m_isRobot, [this](int icon) {
            PlayerObject::createRobot(icon);
        });
    }

    void hideStaticIconInAnimatedMode() {
        GJRobotSprite *animated = m_isSpider ? m_spiderSprite : (m_isRobot ? m_robotSprite : nullptr);

        if (!animated || !animated -> isVisible()) {
            return;
        }

        auto batch = m_isSpider ? m_spiderBatchNode : m_robotBatchNode;

        if (!batch || !batch -> getParent() || !batch -> isVisible()) {
            return;
        }

        // The static icon remains the ghost trail's source in these modes.
        // Its artwork and separate glow must stay hidden behind the animated sprite.
        for (auto layer : {m_iconSprite, m_iconGlow}) {
            if (layer && layer -> isVisible()) {
                layer -> setVisible(false);
            }
        }
    }

    void toggleRobotMode(bool enable, bool noEffects) {
        auto slot = localKitSlot();
        auto sdi = SDIHelper::get();

        if (slot && enable && !m_isRobot) {
            createRobot(sdi -> iconFrame(IconType::Robot, *slot));
        }

        PlayerObject::toggleRobotMode(enable, noEffects);

        if (slot && enable && m_isRobot) {
            sdi -> setPlayerColors(this, *slot);
            sdi -> setPlayerGlow(this, *slot);
            hideStaticIconInAnimatedMode();
        }
    }

    void createSpider(int frame) {
        auto slot = localKitSlot();

        if (!slot) {
            return PlayerObject::createSpider(frame);
        }

        int target = std::clamp(SDIHelper::get() -> iconFrame(IconType::Spider, *slot), 1, 69);
        sdi::applyAnimatedIcon(this, m_spiderSprite, m_spiderBatchNode, IconType::Spider, target, m_isSpider, [this](int icon) { PlayerObject::createSpider(icon); });
    }

    void toggleSpiderMode(bool enable, bool noEffects) {
        auto slot = localKitSlot();
        auto sdi = SDIHelper::get();

        // Let GD start the portal animation on the final sprite and texture batch.
        if (slot && enable && !m_isSpider) {
            createSpider(sdi -> iconFrame(IconType::Spider, *slot));
        }

        PlayerObject::toggleSpiderMode(enable, noEffects);

        if (slot && enable && m_isSpider) {
            sdi -> setPlayerColors(this, *slot);
            sdi -> setPlayerGlow(this, *slot);

            hideStaticIconInAnimatedMode();
        }
    }

    void updatePlayerSwingFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer()) {
            return PlayerObject::updatePlayerSwingFrame(frame);
        }

        PlayerObject::updatePlayerSwingFrame(resolveFrame(IconType::Swing, frame));
    }

    void updatePlayerJetpackFrame(int frame) {
        if (!PlayerObject::isVanillaPlayer()) {
            return PlayerObject::updatePlayerJetpackFrame(frame);
        }

        PlayerObject::updatePlayerJetpackFrame(resolveFrame(IconType::Jetpack, frame));
    }

    void updateGlowColor() {
        auto slot = localKitSlot();

        if (!slot || (sdi::kits::modeColorsEnabled() && m_isDashing)) {
            return PlayerObject::updateGlowColor();
        }

        auto sdi = SDIHelper::get();

        enableCustomGlowColor(GameManager::get() -> colorForIdx(sdi -> playerPalette(this, *slot).glowColor));

        PlayerObject::updateGlowColor();

        // GD also sets the regular streak color while recalculating glow.
        if (*slot || sdi -> dualState.kitsSwapped()) {
            sdi -> updateNormalStreakColor(this, *slot);
        }
    }
};
