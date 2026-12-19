#include "../SDIHelper.hpp"
#include "../compatibility/CompatibilityManager.hpp"
#include "../core/KitStorage.hpp"
#include "ShipFire.hpp"
#include <Geode/binding/GhostTrailEffect.hpp>

void SDIHelper::repairGhostTrail(PlayerObject *player) {
    if (!player || !player -> isVanillaPlayer() || player -> m_ghostType != GhostType::Enabled) {
        return;
    }

    if (player -> m_ghostTrail && player -> m_ghostTrail -> getParent()) {
        return;
    }

    player -> toggleGhostEffect(GhostType::Disabled);
    player -> toggleGhostEffect(GhostType::Enabled);
}

void SDIHelper::loadDeathTextures(int id) {
    auto GM = GameManager::get();

    if (id < 1) {
        id = 1;
    }

    if (id != GM -> m_loadedDeathEffect && id > 1) {
        CCTextureCache::sharedTextureCache() -> addImage(CCString::createWithFormat("PlayerExplosion_%02d.png", id - 1) -> getCString(), false);
        CCSpriteFrameCache::sharedSpriteFrameCache() -> addSpriteFramesWithFile(CCString::createWithFormat("PlayerExplosion_%02d.plist", id - 1) -> getCString());
    }
}

void SDIHelper::unloadDeathTextures(int id) {
    auto GM = GameManager::get();

    if (id < 1) {
        id = 1;
    }

    if (id != GM -> m_loadedDeathEffect && id > 1) {
        CCTextureCache::sharedTextureCache() -> removeTextureForKey(CCString::createWithFormat("PlayerExplosion_%02d.png", id - 1) -> getCString());
    }
}

void SDIHelper::updateNormalStreakColor(PlayerObject *player, bool isP2) {
    auto trail = player -> m_regularTrail;

    if (!trail || player -> m_disableStreakTint) {
        return;
    }

    auto color = GameManager::get() -> colorForIdx(playerPalette(player, isP2).secondary);

    // Existing segments retain the color they were drawn with.
    if (trail -> getColor() != color) {
        trail -> setColor(color);
    }
}

void SDIHelper::updateWaveTrailColor(PlayerObject *player) {
    if (player -> m_waveTrail && player -> isVanillaPlayer()) {
        bool isP2 = player -> isPlayer2();
        bool swapped = dualState.kitsSwapped();
        auto kit = dualState.kitFor(isP2);

        // Custom Wave Trail uses the native player slot, which only matches the kit before a swap.
        if (!swapped && sdi::compatibility::overridesWaveColor(isP2)) {
            return;
        }

        bool kitP2 = kit == sdi::KitSlot::P2;
        auto custom = swapped ? sdi::compatibility::customWaveColor(kitP2, player -> m_totalTime) : std::nullopt;

        ccColor3B color;

        if (custom) {
            color = *custom;
        } else {
            auto gm = GameManager::get();
            auto palette = sdi::kits::resolvePalette(kit, IconType::Wave);

            color = gm -> colorForIdx(gm -> getGameVariable("0096") ? palette.secondary : palette.primary);
        }

        if (player -> m_waveTrail -> getColor() != color) {
            player -> m_waveTrail -> setColor(color);
        }

        if (swapped) {
            sdi::compatibility::applySwappedWaveBlend(player -> m_waveTrail, kitP2, color);
        }
    }
}

void SDIHelper::setupNormalStreak(PlayerObject *player, bool isP2) {
    if (!player || !player -> isVanillaPlayer()) {
        return;
    }

    auto trail = player -> m_regularTrail;

    if (!trail) {
        return;
    }

    int id = getTrail(isP2);

    if (player -> m_playerStreak == id) {
        updateNormalStreakColor(player, isP2);

        return;
    }

    bool wasDrawing = trail -> m_bStroke;
    auto blend = trail -> getBlendFunc();

    player -> m_disableStreakTint = false;
    player -> m_streakStrokeWidth = 10.0;
    player -> m_alwaysShowStreak = false;

    float streakFade = 0.3;
    float streakStroke = 10.0;

    switch (id) {
        case 2:
        case 7:
            streakStroke = 14.0;

            player -> m_disableStreakTint = true;
            player -> m_streakStrokeWidth = 14.0;

            break;
        case 3:
            streakStroke = 8.5;

            player -> m_streakStrokeWidth = 8.5;

            break;
        case 4:
            streakFade = 0.4;
            streakStroke = 10.0;

            break;
        case 5:
            streakFade = 0.6;
            streakStroke = 5.0;

            player -> m_streakStrokeWidth = 5.0;
            player -> m_alwaysShowStreak = true;

            break;
        case 6:
            streakFade = 1.0;
            streakStroke = 3.0;

            player -> m_streakStrokeWidth = 3.0;
            player -> m_alwaysShowStreak = true;

            break;
    }

    player -> m_playerStreak = id;

    auto color = player -> m_disableStreakTint ? ccc3(255, 255, 255) : GameManager::get() -> colorForIdx(playerPalette(player, isP2).secondary);

    trail -> initWithFade(streakFade, 5.0, streakStroke, color, CCString::createWithFormat("streak_%02d_001.png", id) -> getCString());
    trail -> m_bRepeatMode = false;

    if (id == 6) {
        trail -> enableRepeatMode(0.1);
    }

    trail -> m_fMaxSeg = 50.0;
    trail -> setBlendFunc(blend);

    if (wasDrawing) {
        trail -> resumeStroke();
    } else {
        trail -> stopStroke();
    }
}

void SDIHelper::setupShipFire(PlayerObject *player, bool isP2) {
    int shipFire = getShipTrail(isP2);

    player -> m_shipStreakType = static_cast<ShipStreak>(shipFire);

    auto streak = getShipFireNode(isP2);

    player -> m_shipStreak = nullptr;

    if (shipFire <= 1 || !streak || !streak -> getParent()) {
        return;
    }

    auto texture = CCTextureCache::get() -> addImage(sdi::shipFireFrame(shipFire, 0).c_str(), false);

    if (!texture) {
        return;
    }

    streak -> setTexture(texture);
    player -> m_shipStreak = streak.data();
}

int SDIHelper::getTrail(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::trail);
}

int SDIHelper::getShipTrail(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::shipFire);
}

int SDIHelper::getDeathEffect(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::deathEffect);
}

bool SDIHelper::getDeathExplode(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::explode);
}

Ref<CCMotionStreak> SDIHelper::getShipFireNode(bool isP2) {
    return (dualState.kitFor(isP2) == sdi::KitSlot::P2 ? m_p2ShipFire : m_p1ShipFire).lock();
}
