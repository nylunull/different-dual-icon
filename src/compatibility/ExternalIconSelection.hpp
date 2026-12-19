#pragma once

#include "../core/IconKit.hpp"
#include <bitset>

namespace sdi::compatibility {
    using ExternalIconSelection = std::bitset<18>;

    inline constexpr std::array externalIconFields {
        &IconKit::cube, &IconKit::ship, &IconKit::ball, &IconKit::ufo, &IconKit::wave,
        &IconKit::robot, &IconKit::spider, &IconKit::swing, &IconKit::jetpack,
        &IconKit::deathEffect, &IconKit::trail, &IconKit::shipFire,
    };

    inline IconKit applyExternalSelection(IconKit const &previousPrimary, IconKit const &primary, IconKit secondary, ExternalIconSelection selected, bool copy) {
        for (size_t i = 0; i < externalIconFields.size(); ++i) {
            auto member = externalIconFields[i];

            if (selected.test(i + 4) || (copy && primary.*member != previousPrimary.*member)) {
                if (primary.*member > 0) {
                    secondary.*member = primary.*member;
                }

                secondary.customIcons[i] = copy ? std::string{} : primary.customIcons[i];
            }
        }

        auto transfer = [&](size_t index, auto member) {
            if (selected.test(index) || (copy && primary.*member != previousPrimary.*member)) {
                secondary.*member = primary.*member;
            }
        };

        transfer(0, &IconKit::primary);
        transfer(1, &IconKit::secondary);
        transfer(2, &IconKit::glowColor);
        transfer(3, &IconKit::glow);
        transfer(17, &IconKit::explode);

        return secondary;
    }

    inline void applyRandomizedModeColors(IconKit &primary, IconKit &secondary, ExternalIconSelection const &selected, size_t previewMode) {
        for (size_t mode = 0; mode < primary.palettes.size(); ++mode) {
            if (mode != previewMode && !selected.test(mode + 4)) {
                continue;
            }

            auto update = [&](ModePalette &palette) {
                auto apply = [&](size_t index, auto member, auto value) {
                    if (selected.test(index) && (palette.*member).has_value()) {
                        palette.*member = value;
                    }
                };

                apply(0, &ModePalette::primary, primary.primary);
                apply(1, &ModePalette::secondary, primary.secondary);
                apply(2, &ModePalette::glowColor, primary.glowColor);
                apply(3, &ModePalette::glow, primary.glow);
            };
            update(primary.palettes[mode]);
            update(secondary.palettes[mode]);
        }
    }

}
