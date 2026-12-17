#pragma once

#include <Geode/loader/Dispatch.hpp>
#include <optional>

namespace different_dual_icon::v1 {
    enum class Player { P1, P2 };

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

        bool operator==(Kit const&) const = default;
    };

    struct Appearance {
        Player garageSelection;
        Kit p1;
        Kit p2;
        Player p1Assignment;
        Player p2Assignment;
        bool dualActive;

        Kit const& kitFor(Player player) const & {
            return player == Player::P1 ? p1 : p2;
        }
        Kit const& kitFor(Player) const && = delete;

        Kit const& gameplayKitFor(Player player) const & {
            return kitFor(player == Player::P1 ? p1Assignment : p2Assignment);
        }
        Kit const& gameplayKitFor(Player) const && = delete;

        bool operator==(Appearance const&) const = default;
    };

    inline std::optional<Appearance> readAppearance() {
        Appearance snapshot{};
        if (!geode::Dispatch<Appearance&>("nylunull.different_dual_icon/read-appearance-v1").send(snapshot)) {
            return std::nullopt;
        }
        return snapshot;
    }

    inline auto appearanceChanged() {
        return geode::Dispatch<Appearance const&>("nylunull.different_dual_icon/appearance-changed-v1");
    }
}
