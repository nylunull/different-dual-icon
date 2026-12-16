#pragma once
#include "IconKit.hpp"
#include <Geode/Geode.hpp>
#include <Geode/loader/Event.hpp>
#include <optional>
#include <type_traits>

namespace sdi::kits {
    template <class T>
    struct Field {
        T IconKit::*member;
        char const* key;
        T fallback;
        T (*readPrimary)(GameManager*);
        void (*writePrimary)(GameManager*, T);
    };

    #define SDI_KIT_FIELD(member, key, fallback, getter, setter) \
        inline constexpr Field member{&IconKit::member, key, fallback, \
            +[](GameManager* gm) { return gm->getter(); }, \
            +[](GameManager* gm, decltype(fallback) value) { gm->setter(value); }}

    SDI_KIT_FIELD(cube, "cube", 1, getPlayerFrame, setPlayerFrame);
    SDI_KIT_FIELD(ship, "ship", 1, getPlayerShip, setPlayerShip);
    SDI_KIT_FIELD(ball, "roll", 1, getPlayerBall, setPlayerBall);
    SDI_KIT_FIELD(ufo, "bird", 1, getPlayerBird, setPlayerBird);
    SDI_KIT_FIELD(wave, "dart", 1, getPlayerDart, setPlayerDart);
    SDI_KIT_FIELD(robot, "robot", 1, getPlayerRobot, setPlayerRobot);
    SDI_KIT_FIELD(spider, "spider", 1, getPlayerSpider, setPlayerSpider);
    SDI_KIT_FIELD(swing, "swing", 1, getPlayerSwing, setPlayerSwing);
    SDI_KIT_FIELD(jetpack, "jetpack", 1, getPlayerJetpack, setPlayerJetpack);
    SDI_KIT_FIELD(trail, "trail", 1, getPlayerStreak, setPlayerStreak);
    SDI_KIT_FIELD(shipFire, "shiptrail", 1, getPlayerShipFire, setPlayerShipStreak);
    SDI_KIT_FIELD(deathEffect, "death", 1, getPlayerDeathEffect, setPlayerDeathEffect);
    SDI_KIT_FIELD(primary, "color1", 0, getPlayerColor, setPlayerColor);
    SDI_KIT_FIELD(secondary, "color2", 0, getPlayerColor2, setPlayerColor2);
    SDI_KIT_FIELD(glowColor, "colorglow", 0, getPlayerGlowColor, setPlayerColor3);
    SDI_KIT_FIELD(glow, "glow", false, getPlayerGlow, setPlayerGlow);
    #undef SDI_KIT_FIELD

    inline constexpr Field<bool> explode{&IconKit::explode, "deathexplode", false,
        +[](GameManager* gm) { return gm->getGameVariable("0153"); },
        +[](GameManager* gm, bool value) { gm->setGameVariable("0153", value); }};

    template <class T>
    T read(KitSlot slot, Field<T> const& field) {
        if (slot == KitSlot::P1) return field.readPrimary(GameManager::get());
        using SavedType = std::conditional_t<std::is_same_v<T, bool>, bool, int64_t>;
        return static_cast<T>(geode::Mod::get()->getSavedValue<SavedType>(field.key, field.fallback));
    }

    template <class T>
    void write(KitSlot slot, Field<T> const& field, T value) {
        if (slot == KitSlot::P1) {
            field.writePrimary(GameManager::get(), value);
        } else {
            using SavedType = std::conditional_t<std::is_same_v<T, bool>, bool, int64_t>;
            geode::Mod::get()->setSavedValue<SavedType>(field.key, value);
        }
    }

    struct AppearanceChanged : geode::Event<AppearanceChanged, bool()> {};

    bool linksColors();
    bool linksGlow();
    int effectiveGlowColor(KitSlot slot);

    template <class T>
    T readEffective(KitSlot slot, Field<T> const& field) {
        if (slot == KitSlot::P2) {
            if constexpr (std::is_same_v<T, int>) {
                if (field.member == &IconKit::glowColor) return effectiveGlowColor(slot);
                if ((field.member == &IconKit::primary || field.member == &IconKit::secondary) && linksColors()) {
                    return read(KitSlot::P1, field);
                }
            } else if (field.member == &IconKit::glow && linksGlow()) {
                return read(KitSlot::P1, field);
            }
        }
        return read(slot, field);
    }

    IconKit load(KitSlot slot);
    IconKit loadEffective(KitSlot slot);
    void save(KitSlot slot, IconKit const& kit);
    matjson::Value encode(IconKit const& kit);
    std::optional<IconKit> decode(matjson::Value const& value);
    int IconKit::*frame(IconType type);
}
