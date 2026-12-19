#include "Appearance.hpp"

#define GEODE_DEFINE_EVENT_EXPORTS
#include "DifferentDualIcon.hpp"
#undef GEODE_DEFINE_EVENT_EXPORTS
#include "IconSave.hpp"
#include "../SDIHelper.hpp"
#include "../core/KitStorage.hpp"
#include <Geode/loader/Dispatch.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <array>
#include <utility>

using namespace geode::prelude;

namespace api = different_dual_icon::v1;
namespace api2 = different_dual_icon::v2;
namespace api3 = different_dual_icon::v3;
namespace apiEvents = different_dual_icon::detail;

namespace {
    constexpr auto selectionKey = "2pselected";

    std::optional<api3::State> publishedState;

    bool updateQueued = false;

    api::Player player(sdi::KitSlot slot) {
        return slot == sdi::KitSlot::P2 ? api::Player::P2 : api::Player::P1;
    }

    api2::Palette effectivePalette(sdi::KitSlot slot, std::optional<IconType> mode = std::nullopt) {
        auto colors = sdi::kits::resolvePalette(slot, mode);

        return {colors.primary, colors.secondary, colors.glowColor, colors.glow};
    }

    api3::State::ModePalettes modePalettes(sdi::KitSlot slot) {
        api3::State::ModePalettes palettes{};

        for (std::size_t i = 0; i < palettes.size(); ++i) {
            palettes[i] = effectivePalette(slot, static_cast<IconType>(i));
        }

        return palettes;
    }

    api::Kit effectiveKit(sdi::KitSlot slot) {
        auto kit = sdi::kits::loadEffective(slot);

        return {
            .cube = kit.cube,
            .ship = kit.ship,
            .ball = kit.ball,
            .ufo = kit.ufo,
            .wave = kit.wave,
            .robot = kit.robot,
            .spider = kit.spider,
            .swing = kit.swing,
            .jetpack = kit.jetpack,
            .trail = kit.trail,
            .shipFire = kit.shipFire,
            .deathEffect = kit.deathEffect,
            .primary = kit.primary,
            .secondary = kit.secondary,
            .glowColor = kit.resolvedGlowColor(),
            .glow = kit.glow,
            .explode = kit.explode,
        };
    }
}

void sdi::appearance::selectGaragePlayer(bool secondPlayer) {
    Mod::get() -> setSavedValue<bool>(selectionKey, secondPlayer);
    queueUpdate();
}

void sdi::appearance::queueUpdate() {
    if (std::exchange(updateQueued, true)) {
        return;
    }

    // Read after the native action finishes, including swaps, checkpoint restoration
    // and presets that temporarily change GameManager or the garage selection.
    Loader::get() -> queueInMainThread([] {
        updateQueued = false;
        auto director = CCDirector::get();

        if (!director || !director -> getRunningScene()) {
            return;
        }

        auto layer = GJBaseGameLayer::get();
        auto const &dual = SDIHelper::get() -> dualState;

        api::Appearance snapshot{
            .garageSelection = Mod::get() -> getSavedValue<bool>(selectionKey, false) ? api::Player::P2 : api::Player::P1,
            .p1 = effectiveKit(sdi::KitSlot::P1),
            .p2 = effectiveKit(sdi::KitSlot::P2),
            .p1Assignment = layer ? player(dual.kitFor(false)) : api::Player::P1,
            .p2Assignment = layer ? player(dual.kitFor(true)) : api::Player::P2,
            .dualActive = layer && layer -> m_gameState.m_isDualMode,
        };

        api3::State state{
            .appearance = snapshot,
            .p1Palettes = modePalettes(sdi::KitSlot::P1),
            .p2Palettes = modePalettes(sdi::KitSlot::P2),
        };

        if (publishedState == state) {
            return;
        }

        bool appearanceChanged = !publishedState || publishedState -> appearance != state.appearance;
        publishedState = state;

        if (appearanceChanged) {
            api::appearanceChanged().send(state.appearance);
        }

        api3::StateChangedEvent{}.send(state);
    });
}

geode::Result<api3::State> api3::readState() {
    if (!publishedState) {
        sdi::appearance::queueUpdate();
        return geode::Err("Different Dual Icon has not published its first appearance state");
    }

    return geode::Ok(*publishedState);
}

$on_mod(Loaded) {
    Dispatch<api::Appearance &>(apiEvents::readAppearanceEvent).listen([](api::Appearance &result) {
        if (!publishedState) {
            sdi::appearance::queueUpdate();

            return ListenerResult::Propagate;
        }

        result = publishedState -> appearance;

        return ListenerResult::Stop;
    }).leak();

    sdi::kits::AppearanceChanged{}.listen([] {
        sdi::appearance::queueUpdate();
        api2::palettesChanged().send();
    }).leak();

    Dispatch<api2::Player, api2::Mode, api2::Palette &>(apiEvents::readPaletteEvent).listen([](api2::Player player, api2::Mode mode, api2::Palette &result) {
        if (player != api2::Player::P1 && player != api2::Player::P2) {
            return ListenerResult::Propagate;
        }

        auto type = static_cast<IconType>(mode);

        if (!sdi::kits::modeIndex(type)) {
            return ListenerResult::Propagate;
        }

        auto slot = player == api2::Player::P2 ? sdi::KitSlot::P2 : sdi::KitSlot::P1;
        result = effectivePalette(slot, type);

        return ListenerResult::Stop;
    }).leak();

    sdi::IconPresetApplied{}.listen(sdi::appearance::queueUpdate).leak();

    Dispatch<bool, std::array<int, 4> &>(apiEvents::legacyPaletteEvent).listen([](bool secondPlayer, std::array<int, 4> &palette) {
        auto colors = effectivePalette(secondPlayer ? sdi::KitSlot::P2 : sdi::KitSlot::P1);
        palette = {colors.primary, colors.secondary, colors.glowColor, colors.glow};

        return ListenerResult::Stop;
    }).leak();
}
