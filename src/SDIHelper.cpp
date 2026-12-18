#include "SDIHelper.hpp"
#include "core/KitStorage.hpp"
#include "compatibility/CompatibilityManager.hpp"
#include <Geode/binding/GhostTrailEffect.hpp>

SDIHelper *SDIHelper::get() {
    static SDIHelper instance;
    return &instance;
}

bool SDIHelper::usesDefaultMiniIcon(PlayerObject const *player) {
    return player->m_defaultMiniIcon && player->m_vehicleSize != 1.f;
}

void SDIHelper::repairGhostTrail(PlayerObject *player) {
    if (!player || !player->isVanillaPlayer() || player->m_ghostType != GhostType::Enabled)
        return;
    if (player->m_ghostTrail && player->m_ghostTrail->getParent())
        return;
    player->toggleGhostEffect(GhostType::Disabled);
    player->toggleGhostEffect(GhostType::Enabled);
}

void SDIHelper::loadDeathTextures(int id) {
    auto GM = GameManager::get();
    if (id < 1)
        id = 1;

    if (id != GM->m_loadedDeathEffect && id > 1) {
        CCTextureCache::sharedTextureCache()->addImage(
            CCString::createWithFormat("PlayerExplosion_%02d.png", id - 1)->getCString(), false);
        CCSpriteFrameCache::sharedSpriteFrameCache()->addSpriteFramesWithFile(
            CCString::createWithFormat("PlayerExplosion_%02d.plist", id - 1)->getCString());
    }
}

void SDIHelper::unloadDeathTextures(int id) {
    auto GM = GameManager::get();
    if (id < 1)
        id = 1;

    if (id != GM->m_loadedDeathEffect && id > 1) {
        CCTextureCache::sharedTextureCache()->removeTextureForKey(
            CCString::createWithFormat("PlayerExplosion_%02d.png", id - 1)->getCString());
    }
}

void SDIHelper::setPlayerInfo(PlayerObject *player, bool isP2) {
    if (!player || !player->isVanillaPlayer())
        return;
    setPlayerAppearance(player, isP2);
    setupNormalStreak(player, isP2);
    setupShipFire(player, isP2);
}

void SDIHelper::setPlayerColors(PlayerObject *player, bool isP2) {
    if (!player || !player->isVanillaPlayer())
        return;
    auto gm = GameManager::get();
    auto palette = playerPalette(player, isP2);
    auto primary = gm->colorForIdx(palette.primary);
    auto secondary = gm->colorForIdx(palette.secondary);
    player->m_originalMainColor = primary;
    player->m_originalSecondColor = secondary;
    if (sdi::kits::modeColorsEnabled() && player->m_isDashing)
        return;
    player->m_playerColor1 = primary;
    player->m_playerColor2 = secondary;
    player->setColor(primary);
    player->setSecondColor(secondary);
}

void SDIHelper::updateNormalStreakColor(PlayerObject *player, bool isP2) {
    auto trail = player->m_regularTrail;
    if (!trail || player->m_disableStreakTint)
        return;
    auto color = GameManager::get()->colorForIdx(playerPalette(player, isP2).secondary);
    // Existing segments retain the color they were drawn with.
    if (trail->getColor() != color)
        trail->setColor(color);
}

void SDIHelper::updateWaveTrailColor(PlayerObject *player) {
    if (player->m_waveTrail && player->isVanillaPlayer()) {
        bool isP2 = player->isPlayer2();
        // Let Custom Wave Trail draw its fixed color or animated RGB for this slot.
        if (sdi::compatibility::overridesWaveColor(isP2))
            return;

        auto gm = GameManager::get();
        // GD uses the primary color by default and the secondary color when switched.
        bool useSecondary = gm->getGameVariable("0096");
        auto palette = sdi::kits::resolvePalette(dualState.kitFor(isP2), IconType::Wave);
        auto color = gm->colorForIdx(useSecondary ? palette.secondary : palette.primary);
        if (player->m_waveTrail->getColor() != color)
            player->m_waveTrail->setColor(color);
    }
}

void SDIHelper::setPlayerAppearance(PlayerObject *player, bool isP2) {
    if (!player || !player->isVanillaPlayer())
        return;

    bool useDefaultMini = usesDefaultMiniIcon(player);
    if (player->m_isShip) {
        if (player->m_isPlatformer) {
            player->updatePlayerJetpackFrame(this->getJetpack(isP2));
            if (!useDefaultMini)
                player->updatePlayerFrame(getCube(isP2));
        } else {
            player->updatePlayerShipFrame(this->getShip(isP2));
            if (!useDefaultMini)
                player->updatePlayerFrame(getCube(isP2));
        }
    } else if (player->m_isBall) {
        if (!useDefaultMini)
            player->updatePlayerRollFrame(getBall(isP2));
    } else if (player->m_isBird) {
        if (!useDefaultMini) {
            player->updatePlayerBirdFrame(getUFO(isP2));
            player->updatePlayerFrame(getCube(isP2));
        }
    } else if (player->m_isDart) {
        player->updatePlayerDartFrame(this->getWave(isP2));
    } else if (player->m_isRobot) {
        player->createRobot(getRobot(isP2));
    } else if (player->m_isSpider) {
        player->createSpider(getSpider(isP2));
    } else if (player->m_isSwing) {
        player->updatePlayerSwingFrame(this->getSwing(isP2));
    } else if (!useDefaultMini) {
        player->updatePlayerFrame(getCube(isP2));
    }
    setPlayerColors(player, isP2);
    setPlayerGlow(player, isP2);
}

void SDIHelper::setPlayerGlow(PlayerObject *player, bool isP2) {
    auto palette = playerPalette(player, isP2);
    if (sdi::kits::modeColorsEnabled() && player->m_isDashing)
        return;
    player->m_hasGlow = palette.glow;
    player->enableCustomGlowColor(GameManager::get()->colorForIdx(palette.glowColor));
    player->updatePlayerGlow();
    player->updateGlowColor();
}

void SDIHelper::setupNormalStreak(PlayerObject *player, bool isP2) {
    auto trail = player->m_regularTrail;
    if (!trail)
        return;
    int id = getTrail(isP2);
    if (player->m_playerStreak == id) {
        updateNormalStreakColor(player, isP2);
        return;
    }
    bool wasDrawing = trail->m_bStroke;
    auto blend = trail->getBlendFunc();

    player->m_disableStreakTint = false;
    player->m_streakStrokeWidth = 10.0;
    player->m_alwaysShowStreak = false;

    float streakFade = 0.3;
    float streakStroke = 10.0;
    switch (id) {
    case 2:
    case 7:
        streakStroke = 14.0;
        player->m_disableStreakTint = true;
        player->m_streakStrokeWidth = 14.0;
        break;
    case 3:
        streakStroke = 8.5;
        player->m_streakStrokeWidth = 8.5;
        break;
    case 4:
        streakFade = 0.4;
        streakStroke = 10.0;
        break;
    case 5:
        streakFade = 0.6;
        streakStroke = 5.0;
        player->m_streakStrokeWidth = 5.0;
        player->m_alwaysShowStreak = true;
        break;
    case 6:
        streakFade = 1.0;
        streakStroke = 3.0;
        player->m_streakStrokeWidth = 3.0;
        player->m_alwaysShowStreak = true;
        break;
    }

    player->m_playerStreak = id;
    auto color = player->m_disableStreakTint ? ccc3(255, 255, 255)
                                             : GameManager::get()->colorForIdx(playerPalette(player, isP2).secondary);
    trail->initWithFade(streakFade, 5.0, streakStroke, color,
                        CCString::createWithFormat("streak_%02d_001.png", id)->getCString());
    trail->m_bRepeatMode = false;
    if (id == 6) {
        trail->enableRepeatMode(0.1);
    }
    trail->m_fMaxSeg = 50.0;
    trail->setBlendFunc(blend);
    if (wasDrawing)
        trail->resumeStroke();
    else
        trail->stopStroke();
}

void SDIHelper::setupShipFire(PlayerObject *player, bool isP2) {
    int shipFire = getShipTrail(isP2);
    player->m_shipStreakType = static_cast<ShipStreak>(shipFire);
    auto streak = getShipFireNode(isP2);
    player->m_shipStreak = nullptr;

    if (shipFire <= 1 || !streak || !streak->getParent())
        return;

    auto texture = CCTextureCache::get()->addImage(getFrameForStreak(shipFire, 0), false);
    if (!texture)
        return;
    streak->setTexture(texture);
    player->m_shipStreak = streak.data();
}

const char *SDIHelper::getFrameForStreak(int shipFire, float delta) {
    // robby toppy global func :/
    int spritesCount;
    float timeStep;
    if (shipFire == 4) {
        timeStep = 5.0 / 12;
    } else if (shipFire == 5) {
        timeStep = 0.05;
    } else if (shipFire == 6) {
        timeStep = 5.0 / 12;
    } else {
        timeStep = 3.0 / 96;
    }

    if (shipFire == 2) {
        spritesCount = 9;
    } else if (shipFire == 3) {
        spritesCount = 10;
    } else {
        if (shipFire == 4)
            spritesCount = 6;
        else if (shipFire == 5)
            spritesCount = 16;
        else if (shipFire == 6)
            spritesCount = 5;
        else
            spritesCount = 0;
    }

    if (spritesCount == 0)
        return "";
    int step = (int)floorf(delta / timeStep);
    int spriteStep = step % spritesCount + 1;

    return CCString::createWithFormat("shipfire%02d_%03d.png", shipFire, spriteStep)
        ->getCString(); // org actually uses fmt but i cba
}

int SDIHelper::getCube(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::cube);
}

int SDIHelper::getShip(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::ship);
}

int SDIHelper::getBall(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::ball);
}

int SDIHelper::getUFO(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::ufo);
}

int SDIHelper::getWave(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::wave);
}

int SDIHelper::getRobot(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::robot);
}

int SDIHelper::getSpider(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::spider);
}

int SDIHelper::getSwing(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::swing);
}

int SDIHelper::getJetpack(bool isP2) {
    return sdi::kits::readEffective(dualState.kitFor(isP2), sdi::kits::jetpack);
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

IconType SDIHelper::playerMode(PlayerObject const *player) {
    if (player->m_isShip)
        return player->m_isPlatformer ? IconType::Jetpack : IconType::Ship;
    if (player->m_isBall)
        return IconType::Ball;
    if (player->m_isBird)
        return IconType::Ufo;
    if (player->m_isDart)
        return IconType::Wave;
    if (player->m_isRobot)
        return IconType::Robot;
    if (player->m_isSpider)
        return IconType::Spider;
    if (player->m_isSwing)
        return IconType::Swing;
    return IconType::Cube;
}

sdi::Palette SDIHelper::playerPalette(PlayerObject const *player, bool isP2) {
    return sdi::kits::resolvePalette(dualState.kitFor(isP2), playerMode(player));
}

Ref<CCMotionStreak> SDIHelper::getShipFireNode(bool isP2) {
    return (dualState.kitFor(isP2) == sdi::KitSlot::P2 ? m_p2ShipFire : m_p1ShipFire).lock();
}
