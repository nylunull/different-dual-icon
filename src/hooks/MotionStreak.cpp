#include "../SDIHelper.hpp"
#include <Geode/modify/CCMotionStreak.hpp>

using namespace geode::prelude;

class $modify(SDINormalStreak, CCMotionStreak) {
    static void onModify(auto &self) {
        (void)self.setHookPriority("CCMotionStreak::update", Priority::LatePre);
    }

    void update(float delta) {
        if (m_bStroke) {
            if (auto layer = GJBaseGameLayer::get()) {
                auto sdi = SDIHelper::get();

                bool swapped = sdi -> dualState.kitsSwapped();
                auto player = layer -> m_player2;

                if (player && player -> m_regularTrail == this && player -> isVanillaPlayer()) {
                    sdi -> updateNormalStreakColor(player, true);
                } else if (swapped) {
                    player = layer -> m_player1;

                    if (player && player -> m_regularTrail == this && player -> isVanillaPlayer()) {
                        sdi -> updateNormalStreakColor(player, false);
                    }
                }
            }
        }
        CCMotionStreak::update(delta);
    }
};
