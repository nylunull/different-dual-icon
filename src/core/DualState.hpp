#pragma once
#include "IconKit.hpp"

namespace sdi {
    class DualState {
        bool m_swapped = false;

    public:
        bool creatingPlayers = false;
        bool allowExitSwap = true;

        KitSlot kitFor(bool isPlayer2) const {
            return m_swapped != isPlayer2 ? KitSlot::P2 : KitSlot::P1;
        }

        bool kitsSwapped() const {
            return m_swapped;
        }

        void setKitsSwapped(bool swapped) {
            m_swapped = swapped;
        }

        void reset() {
            m_swapped = false;
            allowExitSwap = true;
        }

        void exit(bool triggeredByP2, bool enabled) {
            if (triggeredByP2 && enabled && allowExitSwap) {
                m_swapped = !m_swapped;
            }
        }
    };
}
