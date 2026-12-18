#pragma once
#include <array>
#include <optional>
#include <string_view>

namespace sdi {
    inline constexpr std::array<std::string_view, 9> modeKeys {
        "cube",
        "ship",
        "ball",
        "ufo",
        "wave",
        "robot",
        "spider",
        "swing",
        "jetpack",
    };

    struct ModePalette {
        std::optional<int> primary;
        std::optional<int> secondary;
        std::optional<int> glowColor;
        std::optional<bool> glow;

        bool operator==(ModePalette const &) const = default;
    };

    using ModePalettes = std::array<ModePalette, modeKeys.size()>;

    struct Palette {
        int primary;
        int secondary;
        int glowColor;
        bool glow;

        bool operator==(Palette const &) const = default;
    };

    constexpr Palette withOverrides(Palette base, ModePalette const &mode) {
        return {
            mode.primary.value_or(base.primary),
            mode.secondary.value_or(base.secondary),
            mode.glowColor.value_or(base.glowColor),
            mode.glow.value_or(base.glow),
        };
    }

    constexpr Palette resolveLinkedPalette(Palette own, Palette p1, bool primary, bool secondary, bool glow, bool invert) {
        if (primary) {
            own.primary = invert ? p1.secondary : p1.primary;
        }

        if (secondary) {
            own.secondary = invert ? p1.primary : p1.secondary;
        }

        if (glow) {
            own.glow = p1.glow;
            own.glowColor = p1.glowColor == -1 ? p1.secondary : p1.glowColor;
        }
        else if (own.glowColor == -1) {
            own.glowColor = own.secondary;
        }

        return own;
    }
}
