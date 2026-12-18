#pragma once
#include "KitStorage.hpp"
#include <tuple>

namespace sdi::kits::detail {
    inline constexpr auto fields = std::tuple {
        cube, ship, ball, ufo, wave, robot, spider, swing, jetpack,
        trail, shipFire, deathEffect, primary, secondary, glowColor, glow, explode,
    };
}
