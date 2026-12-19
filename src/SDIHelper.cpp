#include "SDIHelper.hpp"
#include "compatibility/MoreIcons.hpp"
#include "core/KitStorage.hpp"

SDIHelper *SDIHelper::get() {
    static SDIHelper instance;

    return &instance;
}

bool SDIHelper::usesDefaultMiniIcon(PlayerObject const *player) {
    return player -> m_defaultMiniIcon && player -> m_vehicleSize != 1.f;
}

int SDIHelper::iconFrame(IconType mode, bool isP2) {
    auto const *field = sdi::kits::iconField(mode);

    return sdi::kits::readEffective(dualState.kitFor(isP2), field ? *field : sdi::kits::cube);
}

void SDIHelper::setPlayerInfo(PlayerObject *player, bool isP2) {
    if (!player || !player -> isVanillaPlayer()) {
        return;
    }
    setPlayerAppearance(player, isP2);
    setupNormalStreak(player, isP2);
    setupShipFire(player, isP2);
}

void SDIHelper::setPlayerColors(PlayerObject *player, bool isP2) {
    if (!player || !player -> isVanillaPlayer()) {
        return;
    }

    auto gm = GameManager::get();
    auto palette = playerPalette(player, isP2);
    auto primary = gm -> colorForIdx(palette.primary);
    auto secondary = gm -> colorForIdx(palette.secondary);

    player -> m_originalMainColor = primary;
    player -> m_originalSecondColor = secondary;

    if (sdi::kits::modeColorsEnabled() && player -> m_isDashing) {
        return;
    }

    player -> m_playerColor1 = primary;
    player -> m_playerColor2 = secondary;
    player -> setColor(primary);
    player -> setSecondColor(secondary);
}

void SDIHelper::setPlayerAppearance(PlayerObject *player, bool isP2) {
    if (!player || !player -> isVanillaPlayer()) {
        return;
    }

    bool useDefaultMini = usesDefaultMiniIcon(player);

    if (player -> m_isShip) {
        if (player -> m_isPlatformer) {
            player -> updatePlayerJetpackFrame(iconFrame(IconType::Jetpack, isP2));
        } else {
            player -> updatePlayerShipFrame(iconFrame(IconType::Ship, isP2));
        }

        if (!useDefaultMini) {
            player -> updatePlayerFrame(iconFrame(IconType::Cube, isP2));
        }

    } else if (player -> m_isBall) {
        if (!useDefaultMini) {
            player -> updatePlayerRollFrame(iconFrame(IconType::Ball, isP2));
        }

    } else if (player -> m_isBird) {
        if (!useDefaultMini) {
            player -> updatePlayerBirdFrame(iconFrame(IconType::Ufo, isP2));
            player -> updatePlayerFrame(iconFrame(IconType::Cube, isP2));
        }

    } else if (player -> m_isDart) {
        player -> updatePlayerDartFrame(iconFrame(IconType::Wave, isP2));

    } else if (player -> m_isRobot) {
        player -> createRobot(iconFrame(IconType::Robot, isP2));

    } else if (player -> m_isSpider) {
        player -> createSpider(iconFrame(IconType::Spider, isP2));

    } else if (player -> m_isSwing) {
        player -> updatePlayerSwingFrame(iconFrame(IconType::Swing, isP2));

    } else if (!useDefaultMini) {
        player -> updatePlayerFrame(iconFrame(IconType::Cube, isP2));
    }

    auto mode = playerMode(player);

    if (!useDefaultMini) {
        sdi::compatibility::renderCustomIcon(player, mode, sdi::kits::customIcon(dualState.kitFor(isP2), mode, true));
    }

    setPlayerColors(player, isP2);
    setPlayerGlow(player, isP2);
}

void SDIHelper::setPlayerGlow(PlayerObject *player, bool isP2) {
    auto palette = playerPalette(player, isP2);

    if (sdi::kits::modeColorsEnabled() && player -> m_isDashing) {
        return;
    }

    player -> m_hasGlow = palette.glow;
    player -> enableCustomGlowColor(GameManager::get() -> colorForIdx(palette.glowColor));
    player -> updatePlayerGlow();
    player -> updateGlowColor();
}

IconType SDIHelper::playerMode(PlayerObject const *player) {
    if (player -> m_isShip) {
        return player -> m_isPlatformer ? IconType::Jetpack : IconType::Ship;
    }

    if (player -> m_isBall) {
        return IconType::Ball;
    }

    if (player -> m_isBird) {
        return IconType::Ufo;
    }

    if (player -> m_isDart) {
        return IconType::Wave;
    }

    if (player -> m_isRobot) {
        return IconType::Robot;
    }

    if (player -> m_isSpider) {
        return IconType::Spider;
    }

    if (player -> m_isSwing) {
        return IconType::Swing;
    }

    return IconType::Cube;
}

sdi::Palette SDIHelper::playerPalette(PlayerObject const *player, bool isP2) {
    return sdi::kits::resolvePalette(dualState.kitFor(isP2), playerMode(player));
}
