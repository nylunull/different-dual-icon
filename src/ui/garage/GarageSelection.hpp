#pragma once
#include "../../core/KitStorage.hpp"
#include <array>

namespace sdi::ui {
    struct GarageIcon {
        IconType mode;
        kits::Field<int> const &field;
        int savedMode;
        UnlockType unlock;
        float scale;
    };

    inline constexpr std::array garageIcons {
        GarageIcon { IconType::Cube, kits::cube, 0, UnlockType::Cube, 1.6f },
        GarageIcon { IconType::Ship, kits::ship, 1, UnlockType::Ship, 1.6f },
        GarageIcon { IconType::Ball, kits::ball, 2, UnlockType::Ball, 1.6f },
        GarageIcon { IconType::Ufo, kits::ufo, 3, UnlockType::Bird, 1.6f },
        GarageIcon { IconType::Wave, kits::wave, 4, UnlockType::Dart, 1.6f },
        GarageIcon { IconType::Robot, kits::robot, 5, UnlockType::Robot, 1.6f },
        GarageIcon { IconType::Spider, kits::spider, 6, UnlockType::Spider, 1.6f },
        GarageIcon { IconType::Swing, kits::swing, 7, UnlockType::Swing, 1.6f },
        GarageIcon { IconType::Jetpack, kits::jetpack, 8, UnlockType::Jetpack, 1.5f },
    };

    inline GarageIcon const *garageIcon(IconType mode) {
        for (auto const &icon : garageIcons) {
            if (icon.mode == mode) {
                return &icon;
            }
        }

        return nullptr;
    }
}
