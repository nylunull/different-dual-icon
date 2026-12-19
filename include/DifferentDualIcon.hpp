#pragma once

#include <Geode/loader/EventExport.hpp>
#include <array>
#include <optional>

namespace different_dual_icon::detail {
    inline constexpr auto readAppearanceEvent = "nylunull.different_dual_icon/read-appearance-v1";
    inline constexpr auto appearanceChangedEvent = "nylunull.different_dual_icon/appearance-changed-v1";
    inline constexpr auto legacyPaletteEvent = "nylunull.different_dual_icon/palette-v1";
    inline constexpr auto readPaletteEvent = "nylunull.different_dual_icon/palette-v2";
    inline constexpr auto palettesChangedEvent = "nylunull.different_dual_icon/palettes-changed-v2";
    inline constexpr auto readStateEvent = "nylunull.different_dual_icon/read-state-v3";

    template <class Result, class... Args>
    std::optional<Result> read(char const *event, Args... args) {
        Result result{};
        if (geode::Dispatch<Args..., Result &>(event).send(args..., result)) {
            return result;
        }

        return std::nullopt;
    }
}

namespace different_dual_icon::v1 {
    enum class Player {
        P1,
        P2
    };

    struct Kit {
        int cube;
        int ship;
        int ball;
        int ufo;
        int wave;
        int robot;
        int spider;
        int swing;
        int jetpack;
        int trail;
        int shipFire;
        int deathEffect;
        int primary;
        int secondary;
        int glowColor;
        bool glow;
        bool explode;

        bool operator == (Kit const &) const = default;
    };

    struct Appearance {
        Player garageSelection;
        Kit p1;
        Kit p2;

        Player p1Assignment;
        Player p2Assignment;

        bool dualActive;

        constexpr Kit const &kitFor(Player player) const & {
            return player == Player::P1 ? p1 : p2;
        }

        constexpr Kit const &kitFor(Player) const && = delete;

        constexpr Player kitAssignmentFor(Player player) const {
            return player == Player::P1 ? p1Assignment : p2Assignment;
        }

        constexpr Kit const &gameplayKitFor(Player player) const & {
            return kitFor(kitAssignmentFor(player));
        }

        constexpr Kit const &gameplayKitFor(Player) const && = delete;

        bool operator==(Appearance const &) const = default;
    };

    inline std::optional<Appearance> readAppearance() {
        return detail::read<Appearance>(detail::readAppearanceEvent);
    }

    inline auto appearanceChanged() {
        return geode::Dispatch<Appearance const &>(detail::appearanceChangedEvent);
    }
}

namespace different_dual_icon::v2 {
    using Player = v1::Player;

    enum class Mode { Cube, Ship, Ball, UFO, Wave, Robot, Spider, Swing, Jetpack };

    struct Palette {
        int primary;
        int secondary;
        int glowColor;
        bool glow;

        bool operator == (Palette const &) const = default;
    };

    inline std::optional<Palette> readPalette(Player player, Mode mode) {
        return detail::read<Palette>(detail::readPaletteEvent, player, mode);
    }

    // Sent when effective mode colors change. Read the palette on the game thread.
    inline auto palettesChanged() {
        return geode::Dispatch<>(detail::palettesChangedEvent);
    }
}

namespace different_dual_icon::v3 {
    using v1::Appearance;
    using v1::Kit;
    using v1::Player;
    using v2::Mode;
    using v2::Palette;

    struct State {
        static constexpr auto modeCount = static_cast<std::size_t>(Mode::Jetpack) + 1;
        using ModePalettes = std::array<Palette, modeCount>;

        Appearance appearance{};
        ModePalettes p1Palettes{};
        ModePalettes p2Palettes{};

        constexpr std::optional<Palette> paletteFor(Player kit, Mode mode) const {
            auto index = static_cast<std::size_t>(mode);

            if ((kit != Player::P1 && kit != Player::P2) || index >= modeCount) {
                return std::nullopt;
            }

            return (kit == Player::P1 ? p1Palettes : p2Palettes)[index];
        }

        constexpr std::optional<Palette> gameplayPaletteFor(Player player, Mode mode) const {
            if (player != Player::P1 && player != Player::P2) {
                return std::nullopt;
            }

            return paletteFor(appearance.kitAssignmentFor(player), mode);
        }

        bool operator==(State const &) const = default;
    };

    // Read on the game thread after Geode loads the participating mods.
    GEODE_EVENT_EXPORT_ID(geode::Result<State>, readState, (), (), detail::readStateEvent);

    struct StateChangedEvent : geode::Event<StateChangedEvent, bool(State const &)> {
        using Event::Event;
    };
}
