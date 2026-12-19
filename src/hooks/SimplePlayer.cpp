#include "../core/KitStorage.hpp"
#include "../ui/garage/GaragePreviewPalette.hpp"
#include <Geode/modify/SimplePlayer.hpp>

using namespace geode::prelude;

class $modify(SDIGaragePreview, SimplePlayer) {
    void updatePlayerFrame(int frame, IconType mode) {
        auto state = sdi::ui::garagePreviewPalette(this);

        if (state && sdi::kits::modeIndex(mode)) {
            if (state -> mode != mode) {
                state -> lastApplied.reset();
                state -> mode = mode;
            }
        }

        SimplePlayer::updatePlayerFrame(frame, mode);

        if (state && sdi::kits::modeColorsEnabled()) {
            updateColors();
        }
    }

    void updateColors() {
        if (!sdi::kits::modeColorsEnabled()) {
            SimplePlayer::updateColors();
            return;
        }

        auto state = sdi::ui::garagePreviewPalette(this);

        if (state && m_firstLayer && m_secondLayer) {
            auto palette = sdi::kits::resolvePalette(state -> slot, state -> mode);
            auto manager = GameManager::get();
            auto primary = manager -> colorForIdx(palette.primary);
            auto secondary = manager -> colorForIdx(palette.secondary);

            // Set the source layers directly. The SimplePlayer color setters call updateColors.
            if (m_firstLayer -> getColor() != primary) {
                m_firstLayer -> setColor(primary);
            }

            if (m_secondLayer -> getColor() != secondary) {
                m_secondLayer -> setColor(secondary);
            }

            enableCustomGlowColor(manager -> colorForIdx(palette.glowColor));
            m_hasGlowOutline = palette.glow;

            if (state -> lastApplied != palette) {
                log::debug("Garage P{} mode {} palette: primary {}, secondary {}, glow {} ({})", state -> slot == sdi::KitSlot::P1 ? 1 : 2, static_cast<int>(state -> mode), palette.primary, palette.secondary, palette.glowColor, palette.glow);
                state -> lastApplied = palette;
            }
        }

        SimplePlayer::updateColors();
    }
};
