#include "../SDIHelper.hpp"
#include "../compatibility/Appearance.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/CheckpointObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
using namespace geode::prelude;

class $modify(DualKitCheckpoint, CheckpointObject) {
    struct Fields {
        // The snapshot follows the lifetime of the native checkpoint.
        bool swapped = false;
    };
};

class $modify(PlayLayer) {
    struct Fields {
        bool loadedCheckpoint = false;
    };

    CheckpointObject *createCheckpoint() {
        bool swapped = SDIHelper::get() -> dualState.kitsSwapped();
        auto checkpoint = PlayLayer::createCheckpoint();

        if (checkpoint) {
            static_cast<DualKitCheckpoint *>(checkpoint) -> m_fields -> swapped = swapped;
        }

        return checkpoint;
    }

    void loadFromCheckpoint(CheckpointObject *checkpoint) {
        if (!checkpoint) {
            return PlayLayer::loadFromCheckpoint(checkpoint);
        }

        m_fields -> loadedCheckpoint = true;
        auto sdi = SDIHelper::get();
        bool swapped = static_cast<DualKitCheckpoint *>(checkpoint) -> m_fields -> swapped;

        // Restoring the checkpoint can toggle native dual mode.
        bool allowExitSwap = std::exchange(sdi -> dualState.allowExitSwap, false);

        sdi -> dualState.setKitsSwapped(swapped);
        PlayLayer::loadFromCheckpoint(checkpoint);
        sdi -> dualState.setKitsSwapped(swapped);
        sdi -> dualState.allowExitSwap = allowExitSwap;

        sdi -> setPlayerInfo(m_player1, false);
        sdi -> setPlayerInfo(m_player2, true);
        sdi::appearance::queueUpdate();
    }

    void resetLevel() {
        auto sdi = SDIHelper::get();
        auto &state = sdi -> dualState;

        bool allowExitSwap = std::exchange(state.allowExitSwap, false);

        state.setKitsSwapped(false);
        m_fields -> loadedCheckpoint = false;
        PlayLayer::resetLevel();

        // A restart can reuse the existing players without calling setupStreak.
        // At this point a checkpoint has already restored its saved kit assignment.
        sdi -> setupNormalStreak(m_player1, false);
        sdi -> setupNormalStreak(m_player2, true);
        state.allowExitSwap = allowExitSwap;
        sdi::appearance::queueUpdate();

        // A dual Start Pos can bypass the portal that activates P2's trail.
        if (!m_startPosObject || m_fields -> loadedCheckpoint || !m_gameState.m_isDualMode) {
            return;
        }

        auto player = m_player2;

        if (!player || !player -> isVanillaPlayer() || sdi -> getTrail(true) != 6 || player -> m_isDart || player -> m_isHidden || player -> m_isDead || !player -> isVisible()) {
            return;
        }
        auto trail = player -> m_regularTrail;

        if (trail && trail -> getParent() && !trail -> m_bStroke) {
            player -> activateStreak();
        }
    }

    void destroyPlayer(PlayerObject *player, GameObject *object) {
        if (player && !player -> isVanillaPlayer()) {
            return PlayLayer::destroyPlayer(player, object);
        }

        auto sdi = SDIHelper::get();
        bool shouldSwap = std::exchange(sdi -> dualState.allowExitSwap, false);

        PlayLayer::destroyPlayer(player, object);
        sdi -> dualState.allowExitSwap = shouldSwap;
    }
};
