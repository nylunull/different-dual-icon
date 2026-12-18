#pragma once

#include "Macros.hpp"
#include "core/DualState.hpp"
#include <Geode/Geode.hpp>
using namespace geode::prelude;

class SDIHelper {
  public:
    sdi::DualState dualState;
    WeakRef<CCMotionStreak> m_p1ShipFire;
    WeakRef<CCMotionStreak> m_p2ShipFire;

    static SDIHelper *get();
    static bool usesDefaultMiniIcon(PlayerObject const *player);
    static void repairGhostTrail(PlayerObject *player);

    void loadDeathTextures(int id);
    void unloadDeathTextures(int id);
    void setPlayerInfo(PlayerObject *player, bool isP2);
    void setPlayerAppearance(PlayerObject *player, bool isP2);
    void setPlayerColors(PlayerObject *player, bool isP2);
    void setPlayerGlow(PlayerObject *player, bool isP2);
    void updateNormalStreakColor(PlayerObject *player, bool isP2);
    void updateWaveTrailColor(PlayerObject *player);
    void setupNormalStreak(PlayerObject *player, bool isP2);
    void setupShipFire(PlayerObject *player, bool isP2);
    const char *getFrameForStreak(int shipFire, float delta);

    int getCube(bool isP2);
    int getShip(bool isP2);
    int getBall(bool isP2);
    int getUFO(bool isP2);
    int getWave(bool isP2);
    int getRobot(bool isP2);
    int getSpider(bool isP2);
    int getSwing(bool isP2);
    int getJetpack(bool isP2);
    int getTrail(bool isP2);
    int getShipTrail(bool isP2);
    int getDeathEffect(bool isP2);
    bool getDeathExplode(bool isP2);
    static IconType playerMode(PlayerObject const *player);
    sdi::Palette playerPalette(PlayerObject const *player, bool isP2);
    Ref<CCMotionStreak> getShipFireNode(bool isP2);

  private:
    SDIHelper() = default;
};
