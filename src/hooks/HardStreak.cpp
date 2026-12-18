#include "../SDIHelper.hpp"
#include <Geode/modify/HardStreak.hpp>

class $modify(SDIHardStreak, HardStreak) {
    void updateStroke(float dt) {
        if (m_drawStreak) {
            if (auto layer = GJBaseGameLayer::get()) {
                auto player = layer -> m_player1;

                if (!player || player -> m_waveTrail != this) {
                    player = layer -> m_player2;
                }

                if (player && player -> m_waveTrail == this) {
                    SDIHelper::get() -> updateWaveTrailColor(player);
                }
            }
        }
        HardStreak::updateStroke(dt);
    }
};
