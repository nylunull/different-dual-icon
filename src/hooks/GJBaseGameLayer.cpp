#include "Macros.hpp"
#include "../compatibility/Appearance.hpp"
#include "../SDIHelper.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/binding/GhostTrailEffect.hpp>

using namespace geode::prelude;

class $modify(MyBaseGameLayer, GJBaseGameLayer) {
    struct Fields {
        int deathEffect = 1;

        ~Fields() {
            if (deathEffect > 1)
                SDIHelper::get()->unloadDeathTextures(deathEffect);
        }
    };

    void restoreDualEffects() {
        if (!m_gameState.m_isDualMode || !m_player1 || !m_player2 || !m_player2->isVanillaPlayer())
            return;

        auto p1 = m_player1;
        auto p2 = m_player2;
        // Leaving dual removes P2's emitters. Reattach only emitters that
        // the game installed for P1, preserving the render layer and order.
        auto attach = [](CCParticleSystemQuad *source, CCParticleSystemQuad *target) {
            if (source && target && source->getParent() && !target->getParent()) {
                source->getParent()->addChild(target, source->getZOrder());
            }
        };
        attach(p1->m_playerGroundParticles, p2->m_playerGroundParticles);
        attach(p1->m_vehicleGroundParticles, p2->m_vehicleGroundParticles);
        attach(p1->m_trailingParticles, p2->m_trailingParticles);
        attach(p1->m_shipClickParticles, p2->m_shipClickParticles);
        attach(p1->m_ufoClickParticles, p2->m_ufoClickParticles);
        attach(p1->m_robotBurstParticles, p2->m_robotBurstParticles);
        attach(p1->m_dashParticles, p2->m_dashParticles);
        attach(p1->m_swingBurstParticles1, p2->m_swingBurstParticles1);
        attach(p1->m_swingBurstParticles2, p2->m_swingBurstParticles2);
        attach(p1->m_landParticles0, p2->m_landParticles0);
        attach(p1->m_landParticles1, p2->m_landParticles1);

        // A stopped emitter can still have its old running flag.
        if (p2->m_playerGroundParticles && !p2->m_playerGroundParticles->isActive()) {
            p2->m_hasGroundParticles = false;
        }
        if (p2->m_shipClickParticles && !p2->m_shipClickParticles->isActive()) {
            p2->m_hasShipParticles = false;
        }
    }

    void resetPlayer() {
        if (!this->m_isPracticeMode) {
            SDIHelper::get()->dualState.setKitsSwapped(false);
        }
        GJBaseGameLayer::resetPlayer();
        auto sdi = SDIHelper::get();
        // setupStreak already runs through the PlayerObject hook during the reset.
        // Only reapply the icons and colors here to avoid rebuilding trails twice.
        sdi->setPlayerAppearance(this->m_player1, false);
        sdi->setPlayerAppearance(this->m_player2, true);
        restoreDualEffects();
        SDIHelper::repairGhostTrail(m_player1);
        if (m_gameState.m_isDualMode)
            SDIHelper::repairGhostTrail(m_player2);
        sdi::appearance::queueUpdate();
    }

    bool init() {
        auto sdi = SDIHelper::get();
        sdi->dualState.reset();
        sdi->m_p1ShipFire = nullptr;
        sdi->m_p2ShipFire = nullptr;
        m_fields->deathEffect = sdi->getDeathEffect(true);
        sdi->loadDeathTextures(m_fields->deathEffect);
        sdi::appearance::queueUpdate();
        return GJBaseGameLayer::init();
    }

    void onExit() {
        GJBaseGameLayer::onExit();
        auto sdi = SDIHelper::get();
        sdi->dualState.reset();
        sdi->m_p1ShipFire = nullptr;
        sdi->m_p2ShipFire = nullptr;
        sdi::appearance::queueUpdate();
    }

    void toggleDualMode(GameObject *object, bool dual, PlayerObject *player, bool noEffects) {
        bool wasDual = m_gameState.m_isDualMode;
        bool exitWithP2 = player && player == m_player2 && player->isVanillaPlayer();
        auto sdi = SDIHelper::get();

        GJBaseGameLayer::toggleDualMode(object, dual, player, noEffects);
        bool isDual = m_gameState.m_isDualMode;
        if (wasDual == isDual)
            return;

        // The game copies the surviving player's attributes into player 1 on exit.
        // Apply the chosen kits after that copy has finished.
        if (isDual) {
            sdi->setPlayerAppearance(m_player1, false);
            sdi->setPlayerAppearance(m_player2, true);
            restoreDualEffects();
            if (m_player1 && m_player2 && m_player2->isVanillaPlayer() &&
                m_player1->m_ghostType == GhostType::Enabled) {
                if (m_player2->m_ghostType == GhostType::Enabled &&
                    (!m_player2->m_ghostTrail || !m_player2->m_ghostTrail->getParent())) {
                    m_player2->toggleGhostEffect(GhostType::Disabled);
                }
                m_player2->toggleGhostEffect(GhostType::Enabled);
            }
        } else {
            sdi->dualState.exit(exitWithP2, Mod::get()->getSettingValue<bool>("exitDualSwitch"));
            sdi->setPlayerInfo(m_player1, false);
            sdi->setPlayerInfo(m_player2, true);
        }
        SDIHelper::repairGhostTrail(m_player1);
        sdi::appearance::queueUpdate();
    }

    void playExitDualEffect(PlayerObject *player) {
        if (!player || !player->isVanillaPlayer()) {
            return GJBaseGameLayer::playExitDualEffect(player);
        }

        auto sdi = SDIHelper::get();
        bool isP2 = player->isPlayer2();
        sdi->setPlayerColors(player, isP2);

        std::vector<CCNode *> previousEffects;
        if (auto children = getChildren()) {
            for (auto node : CCArrayExt<CCNode *>(children)) {
                if (node->getZOrder() == 100)
                    previousEffects.push_back(node);
            }
        }
        GJBaseGameLayer::playExitDualEffect(player);
        auto children = getChildren();
        if (!children)
            return;

        auto palette = sdi->playerPalette(player, isP2);
        auto type = SDIHelper::playerMode(player);
        int frame = sdi->getCube(isP2);
        switch (type) {
        case IconType::Ship:
            frame = sdi->getShip(isP2);
            break;
        case IconType::Jetpack:
            frame = sdi->getJetpack(isP2);
            break;
        case IconType::Ball:
            frame = sdi->getBall(isP2);
            break;
        case IconType::Ufo:
            frame = sdi->getUFO(isP2);
            break;
        case IconType::Wave:
            frame = sdi->getWave(isP2);
            break;
        case IconType::Robot:
            frame = sdi->getRobot(isP2);
            break;
        case IconType::Spider:
            frame = sdi->getSpider(isP2);
            break;
        case IconType::Swing:
            frame = sdi->getSwing(isP2);
            break;
        default:
            break;
        }

        for (auto node : CCArrayExt<CCNode *>(children)) {
            if (node->getZOrder() != 100 || std::ranges::find(previousEffects, node) != previousEffects.end())
                continue;
            if (auto icon = typeinfo_cast<SimplePlayer *>(node)) {
                bool nativeMiniFrame = SDIHelper::usesDefaultMiniIcon(player) &&
                                       (type == IconType::Cube || type == IconType::Ball || type == IconType::Ufo);
                if (!nativeMiniFrame)
                    icon->updatePlayerFrame(frame, type);
                icon->setColor(GameManager::get()->colorForIdx(palette.primary));
                icon->setSecondColor(GameManager::get()->colorForIdx(palette.secondary));
                icon->m_hasGlowOutline = palette.glow;
                icon->enableCustomGlowColor(GameManager::get()->colorForIdx(palette.glowColor));
                icon->updateColors();
            }
        }
    }

    void createPlayer() {
        auto sdi = SDIHelper::get();
        bool wasCreating = std::exchange(sdi->dualState.creatingPlayers, true);
        GJBaseGameLayer::createPlayer();
        sdi->dualState.creatingPlayers = wasCreating;
        sdi->setPlayerAppearance(m_player1, false);
        sdi->setPlayerAppearance(m_player2, true);
    }
};
