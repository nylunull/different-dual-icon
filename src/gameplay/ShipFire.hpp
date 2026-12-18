#pragma once
#include <array>
#include <cmath>
#include <fmt/format.h>
#include <string>

namespace sdi {
    inline std::string shipFireFrame(int id, float elapsed) {
        struct Animation {
            int frameCount;
            float frameDuration;
        };

        constexpr std::array animations {
            Animation {9, static_cast<float>(3.0 / 96)},
            Animation {10, static_cast<float>(3.0 / 96)},
            Animation {6, static_cast<float>(5.0 / 12)},
            Animation {16, static_cast<float>(0.05)},
            Animation {5, static_cast<float>(5.0 / 12)},
        };

        if (id < 2 || id > 6) {
            return {};
        }

        auto animation = animations[id - 2];
        auto step = static_cast<int>(std::floor(elapsed / animation.frameDuration));
        auto frame = step % animation.frameCount + 1;

        return fmt::format("shipfire{:02}_{:03}.png", id, frame);
    }
}
