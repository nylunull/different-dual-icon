#pragma once
#include "IconKit.hpp"
#include "LinkMigration.hpp"
#include <Geode/Geode.hpp>
#include <Geode/loader/Event.hpp>
#include <optional>
#include <type_traits>

namespace sdi::kits {
    enum class Link {
        Icons,
        Primary,
        Secondary,
        Glow,
        Effects,
        Invert
    };

    template <class T>
    struct Field {
        T IconKit::*member;
        char const *key;
        T fallback;
        Link link;
        T (*readPrimary)(GameManager *);
        void (*writePrimary)(GameManager *, T);
    };

#define SDI_KIT_FIELD(member, key, fallback, link, getter, setter) \
    inline constexpr Field member { \
        &IconKit::member, \
        key, \
        fallback, \
        Link::link, \
        +[](GameManager *gm) { \
            return gm -> getter(); \
        }, \
        +[](GameManager *gm, decltype(fallback) value) { \
            gm -> setter(value); \
        } \
    }

    SDI_KIT_FIELD(cube, "cube", 1, Icons, getPlayerFrame, setPlayerFrame);
    SDI_KIT_FIELD(ship, "ship", 1, Icons, getPlayerShip, setPlayerShip);
    SDI_KIT_FIELD(ball, "roll", 1, Icons, getPlayerBall, setPlayerBall);
    SDI_KIT_FIELD(ufo, "bird", 1, Icons, getPlayerBird, setPlayerBird);
    SDI_KIT_FIELD(wave, "dart", 1, Icons, getPlayerDart, setPlayerDart);
    SDI_KIT_FIELD(robot, "robot", 1, Icons, getPlayerRobot, setPlayerRobot);
    SDI_KIT_FIELD(spider, "spider", 1, Icons, getPlayerSpider, setPlayerSpider);
    SDI_KIT_FIELD(swing, "swing", 1, Icons, getPlayerSwing, setPlayerSwing);
    SDI_KIT_FIELD(jetpack, "jetpack", 1, Icons, getPlayerJetpack, setPlayerJetpack);
    SDI_KIT_FIELD(trail, "trail", 1, Effects, getPlayerStreak, setPlayerStreak);
    SDI_KIT_FIELD(shipFire, "shiptrail", 1, Effects, getPlayerShipFire, setPlayerShipStreak);
    SDI_KIT_FIELD(deathEffect, "death", 1, Effects, getPlayerDeathEffect, setPlayerDeathEffect);
    SDI_KIT_FIELD(primary, "color1", 0, Primary, getPlayerColor, setPlayerColor);
    SDI_KIT_FIELD(secondary, "color2", 0, Secondary, getPlayerColor2, setPlayerColor2);
    SDI_KIT_FIELD(glowColor, "colorglow", 0, Glow, getPlayerGlowColor, setPlayerColor3);
    SDI_KIT_FIELD(glow, "glow", false, Glow, getPlayerGlow, setPlayerGlow);
#undef SDI_KIT_FIELD

    inline constexpr Field<bool> explode{
        &IconKit::explode,
        "deathexplode",
        false,
        Link::Effects,
        +[](GameManager *gm) {
            return gm -> getGameVariable("0153");
        },
        +[](GameManager *gm, bool value) {
            gm -> setGameVariable("0153", value);
        },
    };

    template <class T>
    T read(KitSlot slot, Field<T> const &field) {
        if (slot == KitSlot::P1) {
            return field.readPrimary(GameManager::get());
        }

        using SavedType = std::conditional_t<std::is_same_v<T, bool>, bool, int64_t>;

        return static_cast<T>(geode::Mod::get()->getSavedValue<SavedType>(field.key, field.fallback));
    }

    template <class T>
    void write(KitSlot slot, Field<T> const &field, T value) {
        if (slot == KitSlot::P1) {
            field.writePrimary(GameManager::get(), value);
        } else {
            using SavedType = std::conditional_t<std::is_same_v<T, bool>, bool, int64_t>;
            geode::Mod::get()->setSavedValue<SavedType>(field.key, value);
        }
    }

    struct AppearanceChanged : geode::Event<AppearanceChanged, bool()>{ };

    bool isLinked(Link link);

    void setLink(Link link, bool enabled);

    LinkValues kitLinks();

    void saveKitLinks(LinkValues const &values);

    bool hasSavedP2Kit();

    bool modeColorsEnabled();

    std::optional<size_t> modeIndex(IconType mode);

    ModePalettes const &modePalettes(KitSlot slot);

    void saveModePalettes(KitSlot slot, ModePalettes const &palettes);

    matjson::Value encodeModePalettes(ModePalettes const &palettes);

    ModePalettes decodeModePalettes(matjson::Value const &value);

    Palette resolvePalette(KitSlot slot, std::optional<IconType> mode = std::nullopt);

    int effectiveGlowColor(KitSlot slot);

    template <class T>
    T readEffective(KitSlot slot, Field<T> const &field) {
        if (slot == KitSlot::P2) {
            auto linked = isLinked(field.link);

            if constexpr (std::is_same_v<T, int>) {
                if (field.member == &IconKit::glowColor) {
                    return effectiveGlowColor(slot);
                }

                if (linked && (field.link == Link::Primary || field.link == Link::Secondary) && isLinked(Link::Invert)) {

                    if (field.link == Link::Primary) {
                        return read(KitSlot::P1, secondary);
                    }

                    return read(KitSlot::P1, primary);
                }
            }

            if (linked) {
                return read(KitSlot::P1, field);
            }
        }

        return read(slot, field);
    }

    inline constexpr std::array customIconTypes{
        IconType::Cube,
        IconType::Ship,
        IconType::Ball,
        IconType::Ufo,
        IconType::Wave,
        IconType::Robot,
        IconType::Spider,
        IconType::Swing,
        IconType::Jetpack,
        IconType::DeathEffect,
        IconType::Special,
        IconType::ShipFire,
    };

    std::string customIcon(KitSlot slot, IconType type, bool effective = false);

    void setCustomIcon(KitSlot slot, IconType type, std::string const &name);

    IconKit load(KitSlot slot);

    IconKit loadEffective(KitSlot slot);

    void save(KitSlot slot, IconKit const &kit);

    enum class Category {
        All,
        Icons,
        Colors,
        Effects
    };

    void copy(KitSlot from, KitSlot to, Category category);

    matjson::Value encode(IconKit const &kit);

    std::optional<IconKit> decode(matjson::Value const &value);

    Field<int> const *iconField(IconType type);

    int IconKit::*frame(IconType type);
}
