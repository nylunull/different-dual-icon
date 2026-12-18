#pragma once
#include "../../core/ModePalette.hpp"
#include <Geode/Geode.hpp>

namespace sdi::ui {
    using namespace geode::prelude;

    inline void applyPalette(SimplePlayer *icon, sdi::Palette const &palette) {
        auto gm = GameManager::get();

        icon -> setColor(gm -> colorForIdx(palette.primary));
        icon -> setSecondColor(gm -> colorForIdx(palette.secondary));
        icon -> enableCustomGlowColor(gm -> colorForIdx(palette.glowColor));
        icon -> m_hasGlowOutline = palette.glow;
        icon -> updateColors();
    }
}
