#pragma once
#include "ModePalette.hpp"
#include <string>

namespace sdi {
    struct IconKit {
        int cube = 1;
        int ship = 1;
        int ball = 1;
        int ufo = 1;
        int wave = 1;
        int robot = 1;
        int spider = 1;
        int swing = 1;
        int jetpack = 1;
        int trail = 1;
        int shipFire = 1;
        int deathEffect = 1;
        int primary = 0;
        int secondary = 0;
        int glowColor = 0;
        bool glow = false;
        bool explode = false;

        ModePalettes palettes{};

        std::array<std::string, 12> customIcons{};

        bool operator == (IconKit const &) const = default;

        int resolvedGlowColor() const {
            return glowColor == -1 ? secondary : glowColor;
        }
    };

    enum class KitSlot { P1, P2 };
}
